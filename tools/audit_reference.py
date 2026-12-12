"""Run the plain-C candidate census against an independent PsyQ assembly.

Run from the repo root after make check. CSV is written to standard output.
Exact rows cover whole linked functions. Grouped functions must jointly match
their complete map contribution and their recorded pre-grouping boundaries.
"""
import csv
import hashlib
import re
import subprocess
import sys
import tempfile
from collections import Counter, defaultdict
from pathlib import Path

import aspsx_oracle as oracle
import match_integrity
from psyq_libmatch import parse_lnk

TARGET = Path('SCUS_942.49')
MAP = Path(match_integrity.MAP)
ELF = 'build/scus_942.49.elf'
SYMBOLS = re.compile(r'^([\da-f]+)\s+(?:([\da-f]+)\s+)?(\w) (\S+)$', re.M)
# Game code lives below the Sony PsyQ SDK / BIOS / libgcc boundary (0x8005650C).
# Stock ASPSX 2.77 is always attempted first for every function; maspsx --aspsx-version=2.56
# is strictly restricted to PsyQ library functions (addr >= GAME_END_VRAM) whose prebuilt
# Sony .lib objects were originally assembled with ASPSX 2.5x.
GAME_END_VRAM = 0x8005650C
MASPSX = Path('tools/maspsx-sdata/maspsx.py')
MASPSX_INIT = Path('tools/maspsx-sdata/maspsx/__init__.py')
MASPSX_VERSION = '2.56'
MASPSX_AS_FLAGS = (
    '-EL', '-mips1', '-march=r3000', '-mtune=r3000', '-G8',
    '-no-pad-sections', '-I', 'include',
)
GAS_MIPS1_FLAGS = (
    '-EL', '-march=r3000', '-mabi=32', '-mno-pdr', '-G0',
    '-no-pad-sections', '-I', 'include',
)
# Pre-Binutils-2.27 MIPS-I `move` encoding (addu rd, rs, $0) matching Sony PsyQ libraries.
GAS_MIPS1_MOVE_MACRO = b'.macro move dst, src\n\taddu \\dst, \\src, $0\n.endm\n'
GAS_281 = Path('tools/gas-2.8.1/as')
GAS_281_FLAGS = ('-EL', '-G0', '-mcpu=r3000', '-I', 'include')

# Sizes a tentative small-data symbol may have, with the alignment its retail
# address must show. The eight-byte objects in this program are pairs of words
# or structs of halfwords, so a word boundary is the most they need. The size
# belongs to the symbol; ACCESS_WIDTH below belongs to one instruction.
COMMON_ALIGNMENT = {2: 2, 4: 4, 8: 4}
# A data label generated from an address, with or without the splitter's suffix.
ADDRESS_LABEL = re.compile(r'D_[0-9A-F]{8}(?:\.NON_MATCHING)?')
# Bytes moved by each MIPS I load or store that may carry a GP displacement.
# Tentative small-data objects whose declared size spans a splitter-made
# address label. Each entry documents its size and supporting observations below.
SPAN_EVIDENCE = {
    # Four halfword stores (x, y, w, h) and a LoadImage call that takes the
    # object's address; the next object starts 8 bytes on. No other
    # instruction in the executable touches either range.
    'cardIconUploadRect': 8,
    'D_80089CC0': 8,
    'cardPaletteUploadRect': 8,
    'D_80089CC8': 8,
}

# These functions reproduce retail only with a source construct introduced to
# influence code generation. Verify their bytes and record hashes separately.
CODEGEN_ONLY_SOURCE = {
    'scattered_effect_spawn': 'spawnScatteredRisingParticle',
    'ring_effect_draw': 'drawRingEffect',
    'traveling_quad': 'drawTravelingQuad',
    'polygon_debris_update': 'updatePolygonDebris',
    'card_save_step': 'stepCardSave',
    'wait_80056d80': '_Pad1',
}
HELD_OUT = 'exact; held out (code-generation-only source construct)'
GTE_INTRINSICS = 'exact; C + GTE intrinsics (not assembly-free)'
SECONDARY_ASSEMBLER = 'exact; secondary assembler (not stock ASPSX)'
ACCESS_WIDTH = {0x20: 1, 0x24: 1, 0x28: 1, 0x21: 2, 0x25: 2, 0x29: 2, 0x23: 4, 0x2b: 4}


def expression_symbols(expr):
    """Return the symbol ids a relocation expression names."""
    found = []

    def read(pos):
        op = expr[pos]
        if op == 0:
            return pos + 5
        if op == 2:
            found.append(int.from_bytes(expr[pos+1:pos+3], 'little'))
            return pos + 3
        if op == 4:
            return pos + 3
        if op in (44, 46):
            return read(read(pos + 1))
        raise ValueError(f'unsupported expression {op}')
    if read(0) != len(expr):
        raise ValueError('relocation expression length')
    return found


def relocation_value(expr, imports, addresses, bases):
    """Resolve LNK literals, imported addresses and symbol-plus-offset expressions."""
    def read(pos):
        op = expr[pos]
        if op == 0:
            return int.from_bytes(expr[pos+1:pos+5], 'little'), pos+5
        if op == 2:
            symbol = imports[int.from_bytes(expr[pos+1:pos+3], 'little')]
            return addresses[symbol], pos+3
        if op == 4:
            section = int.from_bytes(expr[pos+1:pos+3], 'little')
            if section not in bases:
                raise ValueError('unresolved section base')
            return bases[section], pos+3
        if op in (44, 46):
            # LNK serializes the right operand first, including for subtraction.
            right, mid = read(pos+1)
            left, end = read(mid)
            return (left + right if op == 44 else left - right), end
        raise ValueError(f'unsupported expression {op}')
    value, end = read(0)
    if end != len(expr):
        raise ValueError('relocation expression length')
    return value & 0xffffffff


def verify_group(group, base, size, text_symbols):
    """Require the archived function ranges to tile this one C map contribution."""
    cursor = base
    for name, addr, length in group:
        if addr != cursor or length <= 0 or text_symbols.get((addr, length)) != [name]:
            raise ValueError('grouped ELF symbol boundary')
        cursor += length
    if cursor != base + size:
        raise ValueError('grouped map range')


def reference_bytes(obj, name, addresses, rodata=None, *, image=None, linked_sdata=None,
                    group=(), function_sections=()):
    imports, patches, commons = {}, [], {}
    data = obj.read_bytes()
    sections, names, exports, _, end = parse_lnk(data, 0, imports=imports, patches=patches, commons=commons)
    if end != len(data) or data[-1:] != b'\0':
        raise ValueError('incomplete LNK parse')
    # A tentative small-data symbol is resolved by the retail definition of
    # the same name. Accept it only where the retail layout can hold an object
    # of the declared size: aligned for that size, and with no other named
    # object starting inside it. A label the splitter made from an address
    # (D_ plus that address) marks a place some instruction reaches, such as a
    # struct member; it says nothing about where an object ends, so it does
    # not count as a neighbour.
    common_ranges = {}
    for symid, (symbol, sid, size) in commons.items():
        alignment = COMMON_ALIGNMENT.get(size)
        if names[sid] != '.sbss' or alignment is None or addresses[symbol] % alignment:
            raise ValueError('unresolved or misaligned small-data symbol')
        start = addresses[symbol]
        spans_label = False
        for other, where in addresses.items():
            if start < where < start + size:
                if not (ADDRESS_LABEL.fullmatch(other) and int(other[2:10], 16) == where):
                    raise ValueError('small-data symbol overlaps its neighbour')
                spans_label = True
        # An address-style name does not say whether the label is a field of
        # this object or the start of the next one, so a declaration that
        # spans one needs recorded evidence for this object's own extent.
        if spans_label and SPAN_EVIDENCE.get(symbol) != size:
            raise ValueError('small-data symbol spans an address label without extent evidence')
        imports[symid] = symbol
        common_ranges[symid] = (start, size)
    target_section = '.' + name if function_sections else '.text'
    text_id, = [key for key in names if names[key] == target_section]
    if (text_id, 0, name) not in exports:
        raise ValueError('reference symbol boundary')
    if group:
        actual = sorted((offset, symbol) for sid, offset, symbol in exports if sid == text_id)
        expected = [(addr - addresses[name], symbol) for symbol, addr, _ in group]
        if actual != expected:
            raise ValueError('grouped reference symbol boundary')
    text = sections[text_id]
    bases = {text_id: addresses[name]}
    tables = {}
    if function_sections:
        load = int.from_bytes(image[0x18:0x1c], 'little')
        for symbol, addr, length in function_sections:
            sid, = [key for key in names if names[key] == '.' + symbol]
            entries = [(offset, sym) for sec, offset, sym in exports if sec == sid]
            if entries != [(0, symbol)] or len(sections[sid]) != length or addresses[symbol] != addr:
                raise ValueError('named function section boundary')
            bases[sid] = addr
            start = addr - load + 0x800
            tables[sid] = image[start:start + length]
        if any(data for sid, data in sections.items()
               if sid not in bases and names[sid] not in ('.rdata', '.sdata')):
            raise ValueError('unaccounted named-section object bytes')
    reference_sdata = (0, 0)
    for section, section_name in names.items():
        if section_name == '.rdata' and sections[section]:
            if rodata is None or len(sections[section]) != len(rodata[1]):
                raise ValueError('unresolved read-only data')
            bases[section] = rodata[0]
            tables[section] = rodata[1]
        if section_name == '.sdata' and sections[section] and image is not None:
            # Anchor the initialized data by its exports in the linked ELF.
            # Every export must agree on the section start. An unexported local
            # literal (such as an aggregate initializer) anchors from the map.
            anchors = {addresses[symbol] - offset for sid, offset, symbol in exports
                       if sid == section}
            if not anchors and linked_sdata and linked_sdata[1] == len(sections[section]):
                anchors = {linked_sdata[0]}
            if len(anchors) != 1:
                raise ValueError('ambiguous small-data section address')
            base, = anchors
            reference_sdata = (base, len(sections[section]))
            offset = base - int.from_bytes(image[0x18:0x1c], 'little') + 0x800
            if offset < 0x800 or offset + len(sections[section]) > len(image):
                raise ValueError('small-data outside executable')
            bases[section] = base
            tables[section] = image[offset:offset + len(sections[section])]
    if linked_sdata is not None and reference_sdata != linked_sdata:
        raise ValueError('small-data ownership differs')
    for section, offset, kind, expr in patches:
        if section not in bases:
            continue
        buf = sections[section]
        if offset % 4 or offset + 4 > len(buf):
            raise ValueError('relocation range')
        addr = relocation_value(expr, imports, addresses, bases)
        word = int.from_bytes(buf[offset:offset + 4], 'little')
        if kind == 74 and word in (0x08000000, 0x0c000000):
            if addr % 4 or addr >> 28 != (bases[section] + offset + 4) >> 28:
                raise ValueError('jump target range')
            word |= (addr >> 2) & 0x3ffffff
        elif kind in (82, 84) and not word & 0xffff:
            word |= ((addr + 0x8000) >> 16 if kind == 82 else addr) & 0xffff
        elif kind == 100 and image is not None:
            displacement = addr - addresses['_gp']
            # MIPS I byte, halfword and word loads/stores with signed GP displacement.
            width = ACCESS_WIDTH.get(word >> 26)
            if (width is None or ((word >> 21) & 31) != 28
                    or word & 0xffff or not -32768 <= displacement <= 32767):
                raise ValueError('invalid GP-relative relocation')
            # Every byte the instruction touches must lie inside the tentative
            # symbol it names, whatever the symbol's own size is.
            for symid in expression_symbols(expr):
                if symid in common_ranges:
                    start, size = common_ranges[symid]
                    if not start <= addr or addr + width > start + size:
                        raise ValueError('access outside small-data symbol')
            word |= displacement & 0xffff
        elif kind == 16 and word == 0:
            word = addr
        else:
            raise ValueError(f'unsupported relocation {kind}')
        buf[offset:offset + 4] = word.to_bytes(4, 'little')
    for section, expected in tables.items():
        if sections[section] != expected:
            if function_sections and names[section].startswith('.func_'):
                raise ValueError(f'{names[section]} bytes differ')
            raise ValueError('small-data differs' if names[section] == '.sdata' else 'read-only data differs')
    return bytes(text)


_COMMENT_OR_STRING_RE = re.compile(
    r"""("(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*')|/\*.*?\*/|//[^\n]*""", re.S
)
_COP2_TEMPLATE_REG = r'(?:%[0-9]+|\$(?:[0-9]|[12][0-9]|3[01]))'
_COP2_TEMPLATE_INSN_RE = re.compile(
    rf'^(?:'
    rf'(?:mtc2|mfc2|ctc2|cfc2)\s+{_COP2_TEMPLATE_REG}\s*,\s*\$(?:[0-9]|[12][0-9]|3[01])|'
    rf'(?:lwc2|swc2)\s+\$(?:[0-9]|[12][0-9]|3[01])\s*,\s*(?:-?(?:0x[0-9a-fA-F]+|[0-9]+)\({_COP2_TEMPLATE_REG}\)|%[0-9]+)|'
    rf'cop2\s+(?:0x[0-9a-fA-F]+|[0-9]+)'
    rf')$'
)
_COP2_TEMPLATE_LW_RE = re.compile(
    r'^lw\s+(%[0-9]+)\s*,\s*-?(?:0x[0-9a-fA-F]+|[0-9]+)\((%[0-9]+)\)$'
)
_COP2_TEMPLATE_CTC2_RE = re.compile(
    r'^ctc2\s+(%[0-9]+)\s*,\s*\$(?:[0-9]|[12][0-9]|3[01])$'
)
_COP2_OUT_LIST = r'"=&?r"\s*\([^;{}]*?\)(?:\s*,\s*"=&?r"\s*\([^;{}]*?\))*'
_COP2_IN_LIST = r'"[rm]"\s*\([^;{}]*?\)(?:\s*,\s*"[rm]"\s*\([^;{}]*?\))*'
_COP2_VOLATILE_ASM_RE = re.compile(
    r'\b__asm__\s+volatile\s*\(\s*"((?:\\.|[^"\\])*)"'
    rf'(?:\s*:\s*(?:(?:{_COP2_OUT_LIST})?\s*(?::\s*(?:{_COP2_IN_LIST})?\s*(?::\s*"memory"\s*)?)?)?)?\s*\)',
    re.S,
)


def _strip_allowed_cop2_asm(expanded):
    """Strip only __asm__ volatile(...) statements whose template consists
    strictly of PS1 GTE/COP2 hardware ops (plus lw->ctc2 pairs using compiler-
    allocated %N placeholders for COP2 control-register matrix loads)."""
    def replace(match):
        template = match.group(1).replace(r'\n', '\n').replace(r'\t', ' ')
        lines = [line.strip() for line in template.splitlines() if line.strip()]
        if not lines:
            return match.group(0)
        pending_lw = set()
        for line in lines:
            m_lw = _COP2_TEMPLATE_LW_RE.fullmatch(line)
            if m_lw:
                pending_lw.add(m_lw.group(1))
                continue
            if _COP2_TEMPLATE_INSN_RE.fullmatch(line) is None:
                return match.group(0)
            m_ctc = _COP2_TEMPLATE_CTC2_RE.fullmatch(line)
            if m_ctc:
                pending_lw.discard(m_ctc.group(1))
        if pending_lw:
            return match.group(0)
        return ''
    return _COP2_VOLATILE_ASM_RE.sub(replace, expanded)


def _count_gte_asm_blocks(asm_text):
    """Verify every #APP/#NO_APP block is either the common header .include or an
    approved GTE macro block, and return the count of non-header GTE #APP blocks."""
    blocks = re.findall(r'^\s*#APP[ \t]*\n(.*?)^\s*#NO_APP[ \t]*$', asm_text, re.M | re.S)
    if len(blocks) != len(re.findall(r'^\s*#APP\s*$', asm_text, re.M)):
        raise ValueError('malformed assembly block in compiled output')
    gte_blocks = 0
    for block in blocks:
        stripped = block.strip()
        if stripped in ('.include "include/labels.inc"', '.include "include/macro.inc"'):
            continue
        if not match_integrity.is_cop2_only_asm_block(block):
            raise ValueError('non-COP2 assembly in compiled output')
        gte_blocks += 1
    return gte_blocks


def _verify_compiled_asm_blocks(asm_text):
    """Require every #APP/#NO_APP block emitted by cc1psx to be either the
    common header .include or approved GTE macro blocks (COP2 instructions,
    plus paired lw->ctc2 loads in gte_SetRotTransMatrix).

    Returns True iff any non-header GTE inline-asm block was emitted.
    """
    return _count_gte_asm_blocks(asm_text) > 0


def _gte_asm_status(asm_text):
    """Return (gte_functions, unassigned_gte).

    Maps every non-header GTE #APP block inside `.ent <fn> ... .end <fn>` to
    `<fn>`. If any GTE #APP block exists outside recognized `.ent`/`.end`
    boundaries (e.g. under `-finhibit-size-directive`), `unassigned_gte` is
    True so callers fail closed and withhold strict assembly-free credit.
    """
    total_blocks = _count_gte_asm_blocks(asm_text)
    if total_blocks == 0:
        return set(), False
    assigned_blocks = 0
    gte_functions = set()
    for match in re.finditer(r'^\s*\.ent\s+(\w+)\b(.*?)^\s*\.end\s+\1\b', asm_text, re.M | re.S):
        fn, body = match.groups()
        n = _count_gte_asm_blocks(body)
        if n > 0:
            gte_functions.add(fn)
            assigned_blocks += n
    return gte_functions, assigned_blocks != total_blocks


def compile_to_asm(source, flags, work):
    # Raw C source must never contain inline asm directly; GTE intrinsics are
    # allowed only via include/gte_macros.h and verified at both stages below.
    raw_code = _COMMENT_OR_STRING_RE.sub(
        lambda m: m.group(1) or ' ', Path(source).read_text()
    )
    if re.search(r'\b(?:asm|__asm|__asm__)\b', raw_code):
        raise ValueError('assembly in raw source')
    expanded = subprocess.check_output([
        oracle.CPP, '-nostdinc', '-undef', '-I', 'include', source
    ]).decode()
    # Drop only the common file-scope macro-definition import and strictly
    # COP2-only GTE intrinsic macros from include/gte_macros.h. Reject every
    # other asm spelling (including barriers, register pins, and integer asm).
    expanded = expanded.replace(r'__asm__(".include \"include/labels.inc\"\n");', '')
    checked = _strip_allowed_cop2_asm(expanded)
    if re.search(r'\b(?:asm|__asm|__asm__)\b', checked):
        raise ValueError('assembly in expanded source')
    unit = work / 'input.i'
    unit.write_text(expanded)
    asm = oracle.run_cc1psx(unit, flags.split(), work)
    _verify_compiled_asm_blocks(asm.read_text())
    return asm


def compile_candidate(source, flags, work, assembler_flags=("-G8",)):
    asm = compile_to_asm(source, flags, work)
    return oracle.assemble_object(asm, assembler_flags, work)


def _link_and_verify_library_elf(obj, name, addr, addresses, work, *, rodata=None,
                                 group=(), tag='lib'):
    """Verify symbol boundaries, allocatable sections, optional .rodata, and
    return linked .text bytes for an ELF object built from stock cc1psx asm."""
    nm_out = subprocess.check_output(['mipsel-linux-gnu-nm', '-g', '-S', obj], text=True)
    defined_text = []
    undefined = []
    for line in nm_out.splitlines():
        parts = line.split()
        if len(parts) == 2 and parts[0] == 'U':
            undefined.append(parts[1])
        elif len(parts) >= 3 and parts[-2] == 'C':
            undefined.append(parts[-1])
        elif len(parts) >= 3 and parts[-2] == 'T':
            defined_text.append((int(parts[0], 16), parts[-1]))
    defined_text.sort()
    if group:
        expected_syms = [(sym_addr - addr, sym) for sym, sym_addr, _ in group]
        if defined_text != expected_syms:
            raise ValueError('grouped reference symbol boundary')
    elif (0, name) not in defined_text:
        raise ValueError('reference symbol boundary')

    sec_out = subprocess.check_output(['mipsel-linux-gnu-readelf', '-SW', obj], text=True)
    has_rodata = False
    for line in sec_out.splitlines():
        m = re.match(r'^\s*\[\s*\d+\]\s+(\S+)\s+\S+\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)\s+[0-9a-f]+\s+(\S*)', line)
        if not m:
            continue
        sec_name, sec_size_hex, sec_flags = m.groups()
        sec_size = int(sec_size_hex, 16)
        if sec_size == 0 or 'A' not in sec_flags:
            continue
        if sec_name in ('.text', '.reginfo', '.MIPS.abiflags'):
            continue
        if sec_name == '.rodata':
            has_rodata = True
            if rodata is None or not (len(rodata[1]) - 3 <= sec_size <= len(rodata[1])):
                raise ValueError('unresolved read-only data')
            continue
        raise ValueError(f'unaccounted section in {tag} object: {sec_name}')

    missing = [sym for sym in undefined if sym not in addresses]
    if missing:
        raise KeyError(','.join(missing))

    script = work / f'{tag}.ld'
    elf = work / f'{tag}.elf'
    lines = []
    if '_gp' in addresses:
        lines.append(f'_gp = {addresses["_gp"]:#x};')
    for sym in undefined:
        if sym != '_gp':
            lines.append(f'{sym} = {addresses[sym]:#x};')
    sec_defs = [f'.text {addr:#x} : SUBALIGN(4) {{ *(.text) }}']
    if has_rodata:
        sec_defs.append(f'.rodata {rodata[0]:#x} : SUBALIGN(4) {{ *(.rodata) }}')
    sec_defs.append('/DISCARD/ : { *(.reginfo) *(.MIPS.abiflags) *(.pdr) *(.gnu.attributes) *(.comment) }')
    lines.append('SECTIONS { ' + ' '.join(sec_defs) + ' }')
    script.write_text('\n'.join(lines) + '\n')

    subprocess.run(['mipsel-linux-gnu-ld', '-EL', '-e', '0', '-T', script, '-o', elf, obj],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    if has_rodata:
        ro_bin = work / f'{tag}.rodata'
        subprocess.run(['mipsel-linux-gnu-objcopy', '-O', 'binary', '-j', '.rodata', elf, ro_bin], check=True)
        ro_bytes = ro_bin.read_bytes()
        expected_ro = rodata[1]
        if ro_bytes != expected_ro[:len(ro_bytes)] or any(expected_ro[len(ro_bytes):]):
            raise ValueError('read-only data differs')
    text_bin = work / f'{tag}.bin'
    subprocess.run(['mipsel-linux-gnu-objcopy', '-O', 'binary', '-j', '.text', elf, text_bin], check=True)
    return text_bin.read_bytes()


def assemble_maspsx_library(asm, name, addr, addresses, work, *, rodata=None,
                            group=(), function_sections=(), linked_sdata=(0, 0)):
    """Assemble stock-PsyQ cc1psx output with the pinned small-patch maspsx --aspsx-version=2.56
    and GNU as, strictly for PsyQ library code (addr >= GAME_END_VRAM)."""
    if addr < GAME_END_VRAM:
        raise ValueError('maspsx-2.56 is restricted to PsyQ library code')
    if function_sections or linked_sdata != (0, 0):
        raise ValueError('maspsx-2.56 does not support named sections or sdata')
    obj = work / 'maspsx_256.o'
    cmd = [
        sys.executable, str(MASPSX), f'--aspsx-version={MASPSX_VERSION}',
        '--dont-force-G0', '--sdata-range=0x80087C7C..0x800AF800',
        '--syms-file=build/all_syms.txt', '--run-assembler',
        '--gnu-as-path=mipsel-linux-gnu-as', *MASPSX_AS_FLAGS, '-o', str(obj),
    ]
    subprocess.run(cmd, input=asm.read_bytes(), check=True,
                   stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    return _link_and_verify_library_elf(obj, name, addr, addresses, work,
                                        rodata=rodata, group=group, tag='maspsx_256')


def assemble_gas_mips1_library(asm, name, addr, addresses, work, *, rodata=None,
                               group=(), function_sections=(), linked_sdata=(0, 0)):
    """Assemble stock-PsyQ cc1psx output directly with stock GNU as (using the
    pre-Binutils-2.27 MIPS-I move=addu encoding), strictly for PsyQ library code."""
    if addr < GAME_END_VRAM:
        raise ValueError('gas-mips1 is restricted to PsyQ library code')
    if function_sections or linked_sdata != (0, 0):
        raise ValueError('gas-mips1 does not support named sections or sdata')
    asm_in = work / 'gas_mips1.s'
    asm_in.write_bytes(GAS_MIPS1_MOVE_MACRO + asm.read_bytes().replace(b'\r\n', b'\n'))
    obj = work / 'gas_mips1.o'
    subprocess.run(['mipsel-linux-gnu-as', *GAS_MIPS1_FLAGS, '-o', str(obj), str(asm_in)],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    return _link_and_verify_library_elf(obj, name, addr, addresses, work,
                                        rodata=rodata, group=group, tag='gas_mips1')


def assemble_gas_281_library(asm, name, addr, addresses, work, *, rodata=None,
                             group=(), function_sections=(), linked_sdata=(0, 0)):
    """Assemble stock-PsyQ cc1psx output directly with unmodified historical GNU as 2.8.1
    (pre-1998-01-14 MIPS-I div/divu and native move=addu), strictly for PsyQ library code."""
    if addr < GAME_END_VRAM:
        raise ValueError('gas-2.8.1 is restricted to PsyQ library code')
    if function_sections or linked_sdata != (0, 0):
        raise ValueError('gas-2.8.1 does not support named sections or sdata')
    if not GAS_281.is_file():
        raise ValueError('missing tools/gas-2.8.1/as (run tools/build_gas_281.sh)')
    asm_in = work / 'gas_281.s'
    asm_in.write_bytes(asm.read_bytes().replace(b'\r\n', b'\n'))
    obj = work / 'gas_281.o'
    subprocess.run([str(GAS_281), *GAS_281_FLAGS, '-o', str(obj), str(asm_in)],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    subprocess.run(['mipsel-linux-gnu-objcopy', str(obj), str(obj)],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    return _link_and_verify_library_elf(obj, name, addr, addresses, work,
                                        rodata=rodata, group=group, tag='gas_281')


def verify_held_receipts(decisions, matches):
    """Cross-check the owner's held-out decisions against freshly matched bodies."""
    remaining = dict(matches)
    for row in decisions:
        stem = row['object']
        if stem not in remaining:
            raise ValueError(f'{stem}: extra, duplicate or unmatched held-out decision')
        match = remaining.pop(stem)
        for field, value in match.items():
            if row[field] != str(value):
                raise ValueError(f'{stem}: held-out {field} should be {value}')
    if remaining:
        raise ValueError(f'missing held-out decisions: {", ".join(sorted(remaining))}')


def main():
    # Fail before producing a ledger if the reference binaries change.
    binaries = {
        oracle.PSYQ / '4.1/cc1psx.exe': '17b0d9dc6a80b2aaec90f912bb442321ec8bc5cecaf7071f5bd187e1d6525d49',
        oracle.PSYQ / '4.4/cc1psx.exe': '26eb8259fa3e077d1980eb1e0c942006752135953dd03173200bf99ef6f5b6c9',
        oracle.PSYQ / '4.3/cc1psx.exe': '5594a2241d1ddaa26a61a68597d529faf9a843f89b7c288671bb325b8bc72f90',
        oracle.compiler_path('4.6'): '0755e509f148b6018e97e89e798493af37c290a44fc97ecd1ec661182ed56e65',
        oracle.ASPSX: '60a72cc29aa556cd45db1224669583e0e00ecb7b19ecc2efa5da63a6e1598bbb',
        oracle.CPP: 'e3e1e53a9c19a6c1defa76da40cb50b922d5c4711e41b637211fbaf3fae60df4',
        MASPSX: 'd2915677148b65b5970bdf1a7fccb74f5989887225d07bd1f78844a6900e9bed',
        MASPSX_INIT: '0d938559139f008f24e656c83874110b2e27dce69032a292a7ceaa15da973f10',
    }
    for path, digest in binaries.items():
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise SystemExit(f'unexpected reference tool: {path}')
    rom = TARGET.read_bytes()
    if hashlib.sha1(rom).hexdigest() != '4678e922e50d5725fcf81b233b32ad13d43d3f80':
        raise SystemExit('unexpected original')
    if Path('build/scus_942.49').read_bytes() != rom:
        raise SystemExit('whole-image mismatch')
    with tempfile.TemporaryDirectory() as tmp:
        image = Path(tmp, 'linked.bin')
        subprocess.run(['mipsel-linux-gnu-objcopy', '-O', 'binary', ELF, image], check=True)
        if image.read_bytes() != rom:
            raise SystemExit('linked ELF mismatch')
    load = int.from_bytes(rom[0x18:0x1c], 'little')
    symbols = SYMBOLS.findall(subprocess.check_output(['mipsel-linux-gnu-nm', '-g', '-S', ELF], text=True))
    addresses = {name: int(addr, 16) for addr, _, _, name in symbols}
    sizes = {name: int(size, 16) for _, size, kind, name in symbols if size and kind == 'T'}
    text_symbols = defaultdict(list)
    for name, size in sizes.items():
        if name.isidentifier():
            text_symbols[addresses[name], size].append(name)
    link_map = MAP.read_text()
    tables = {}
    for address, size, stem in re.findall(
        r'^\s*\.rodata\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+build/src/(\w+)\.o$', link_map, re.M
    ):
        addr = int(address, 16)
        offset = addr - load + 0x800
        tables[stem] = addr, rom[offset:offset + int(size, 16)]
    small_data = {
        stem: (int(address, 16), int(size, 16))
        for address, size, stem in re.findall(
            r'^\s*\.sdata\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+build/src/(\w+)\.o$',
            link_map, re.M)
        if int(size, 16)
    }
    groups = defaultdict(list)
    with Path(__file__).with_name('grouped_function_ranges.csv').open() as manifest:
        for row in csv.DictReader(manifest):
            groups[row['object']].append((row['function'], int(row['address'], 16), int(row['bytes'])))
    overrides = match_integrity.per_function_vars()
    out = csv.writer(sys.stdout, lineterminator='\n')
    out.writerow(['object', 'function', 'address', 'bytes', 'shipping_tier', 'reference_compiler', 'reference_flags', 'result', 'source_sha256', 'text_sha256', 'reference_size', 'different_words', 'first_difference_offset', 'reference_assembler_flags'])
    counts = Counter()
    held_matches = {}
    last_end = 0
    contributions = list(match_integrity.linked_text_sections(link_map))
    named_groups = defaultdict(list)
    for section, addr, size, stem in contributions:
        if section != 'text':
            named_groups[stem].append((section, addr, size))
    for stem, members in named_groups.items():
        if groups.pop(stem, None) != members:
            raise SystemExit(f'named function ranges differ from original boundaries: {stem}')
        for symbol, addr, size in members:
            verify_group([(symbol, addr, size)], addr, size, text_symbols)
    for section, addr, size, stem in contributions:
        tier = match_integrity.classify(stem, overrides)
        named = named_groups.get(stem, ())
        if named and section == 'text':
            raise SystemExit(f'unregistered text in named-section object: {stem}')
        if addr < last_end or addr < load or addr - load + 0x800 + size > len(rom):
            raise SystemExit(f'invalid or overlapping text range: {stem}')
        last_end = addr + size
        matches = text_symbols[addr, size]
        name = matches[0] if len(matches) == 1 else ''
        group = groups.pop(stem, ())
        source = Path('src', stem + '.c')
        digest = ''
        flags = ''
        assembler_flags = ['-G8'] + overrides[stem].get('ASPSXFLAGS', '').split()
        if assembler_flags not in (['-G8'], ['-G8', '-0']):
            raise ValueError(f'unsupported reference assembler option for {stem}')
        assembler_label = ' '.join(assembler_flags)
        compiler = ''
        best = None
        first = ''
        length = ''
        different = ''
        try:
            if not (tier.startswith('CANDIDATE_') or tier == 'REVIEW'):
                raise ValueError('excluded by source screen')
            if group:
                verify_group(group, addr, size, text_symbols)
                name = group[0][0]
            elif sizes.get(name) != size or addresses.get(name) != addr or not size:
                raise ValueError('symbol boundary')
            preferred = overrides[stem].get('CFLAGS', '-O2 -G 8') if any(cc in overrides[stem].get('CC1', '') for cc in ('CC1PSX41', 'CC1PSX43', 'psyq_cc1 4.3', 'CC1PSX44', 'CC1PSX46')) else '-O2 -G 8'
            configured = overrides[stem].get('CFLAGS', '').split()
            optimization = next((f for f in configured if f in ('-O0', '-O1', '-O2', '-O3', '-Os')), '-O2')
            options = dict.fromkeys([preferred, '-O2 -G 8', '-O2 -G 0',
                                     '-O2 -G 8 -mno-split-addresses',
                                     '-O2 -G 0 -mno-split-addresses',
                                     '-O2 -G 8 -fno-schedule-insns2',
                                     f'{optimization} -G 8 -fsigned-char -msoft-float',
                                     '-O1 -G 8'])
            start = addr - load + 0x800
            expected = rom[start:start + size]
            failures = set()
            attempts = [(version, flags) for version in ('4.4', '4.3', '4.1') for flags in options]
            attempts.append(('4.1', '-O2 -G 0 -fpic'))
            if overrides[stem].get('CC1') == '$(CC1PSX46)':
                attempts.insert(0, ('4.6', preferred))
            matched = False
            gte_functions = set()
            unassigned_gte = False
            for version, attempt in attempts:
                oracle.CC1PSX = oracle.compiler_path(version)
                try:
                    with tempfile.TemporaryDirectory() as tmp:
                        work = Path(tmp)
                        asm = compile_to_asm(source, attempt, work)
                        asm_text = asm.read_text()
                        obj = oracle.assemble_object(asm, assembler_flags, work)
                        ref = reference_bytes(obj, name, addresses, tables.get(stem),
                                              image=rom, group=group, function_sections=named,
                                              linked_sdata=small_data.get(stem, (0, 0)))
                except (ValueError, KeyError, subprocess.CalledProcessError) as exc:
                    failures.add('tool failed' if isinstance(exc, subprocess.CalledProcessError) else str(exc))
                    continue
                offsets = [i for i in range(0, max(size, len(ref)), 4)
                           if ref[i:i+4] != expected[i:i+4]]
                score = len(offsets), abs(len(ref) - size)
                if best is None or score < best:
                    best = score
                    compiler, flags = version, attempt
                    length, different = len(ref), len(offsets)
                    first = hex(offsets[0]) if offsets else ''
                if not offsets and len(ref) == size:
                    gte_functions, unassigned_gte = _gte_asm_status(asm_text)
                    uses_gte = unassigned_gte or (not group and name in gte_functions)
                    result = GTE_INTRINSICS if uses_gte else 'exact'
                    digest = hashlib.sha256(ref).hexdigest()
                    if stem in CODEGEN_ONLY_SOURCE:
                        if name != CODEGEN_ONLY_SOURCE[stem] or group:
                            raise SystemExit(f'held-out object changed: {stem}')
                        result = HELD_OUT
                    matched = True
                    break
                failures.add('reference bytes differ')
            # Strictly for PsyQ library TUs (>= GAME_END_VRAM) that did not match under
            # ASPSX 2.77: test stock cc1psx output with fixed maspsx --aspsx-version=2.56
            # and then stock GNU as (pre-2.27 MIPS-I move=addu encoding). Preserved as
            # secondary-assembler checks with zero strict stock-assembler credit.
            if not matched and addr >= GAME_END_VRAM and not named and small_data.get(stem, (0, 0)) == (0, 0):
                for lib_label, lib_asm_fn in (
                    (f'maspsx-{MASPSX_VERSION}', assemble_maspsx_library),
                    ('gas-mips1', assemble_gas_mips1_library),
                    ('gas-2.8.1', assemble_gas_281_library),
                ):
                    if matched:
                        break
                    for version, attempt in attempts:
                        oracle.CC1PSX = oracle.compiler_path(version)
                        try:
                            with tempfile.TemporaryDirectory() as tmp:
                                work = Path(tmp)
                                asm = compile_to_asm(source, attempt, work)
                                ref = lib_asm_fn(
                                    asm, name, addr, addresses, work,
                                    rodata=tables.get(stem), group=group,
                                    function_sections=named,
                                    linked_sdata=small_data.get(stem, (0, 0)),
                                )
                        except (ValueError, KeyError, subprocess.CalledProcessError) as exc:
                            failures.add('tool failed' if isinstance(exc, subprocess.CalledProcessError) else str(exc))
                            continue
                        offsets = [i for i in range(0, max(size, len(ref)), 4)
                                   if ref[i:i+4] != expected[i:i+4]]
                        if not offsets and len(ref) == size:
                            compiler, flags = version, attempt
                            length, different, first = len(ref), 0, ''
                            assembler_label = lib_label
                            result = SECONDARY_ASSEMBLER
                            digest = hashlib.sha256(ref).hexdigest()
                            if stem in CODEGEN_ONLY_SOURCE:
                                if name != CODEGEN_ONLY_SOURCE[stem] or group:
                                    raise SystemExit(f'held-out object changed: {stem}')
                                result = HELD_OUT
                            matched = True
                            break
            if not matched:
                result = 'reference bytes differ' if best else ' / '.join(sorted(failures))
        except ValueError as exc:
            result = str(exc)
        source_digest = hashlib.sha256(source.read_bytes()).hexdigest()
        if group and result in ('exact', GTE_INTRINSICS, SECONDARY_ASSEMBLER):
            for symbol, address, length in group:
                offset = address - addr
                body = ref[offset:offset + length]
                if result == SECONDARY_ASSEMBLER:
                    sym_result = SECONDARY_ASSEMBLER
                elif unassigned_gte or symbol in gte_functions:
                    sym_result = GTE_INTRINSICS
                else:
                    sym_result = 'exact'
                out.writerow([stem, symbol, hex(address), length, tier, compiler, flags, sym_result,
                              source_digest, hashlib.sha256(body).hexdigest(), length, 0, '', assembler_label])
                counts[sym_result] += 1
            continue
        single_symbol = sizes.get(name) == size and addresses.get(name) == addr
        out.writerow([stem, name if single_symbol else '', hex(addr), size, tier, compiler, flags, result,
                      source_digest, digest, length, different, first, assembler_label if compiler else ''])
        counts[result] += 1
        if result == HELD_OUT:
            held_matches[stem] = dict(function=name, address=hex(addr), bytes=size,
                                      reference_compiler=compiler, reference_flags=flags,
                                      source_sha256=source_digest, text_sha256=digest)
    if groups:
        raise SystemExit(f'grouped objects missing from map: {", ".join(groups)}')
    if held_matches.keys() != CODEGEN_ONLY_SOURCE.keys():
        raise SystemExit('held-out functions missing from the linked stock matches')
    with Path('docs/held_out_credits.csv').open() as decisions:
        verify_held_receipts(csv.DictReader(decisions), held_matches)
    print(dict(counts), file=sys.stderr)


if __name__ == '__main__':
    main()

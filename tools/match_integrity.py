#!/usr/bin/env python3
"""Screen linked source objects for assembly and per-object build overrides.

Object-wide evidence is conservative for files containing multiple functions.
Candidate tiers do not certify the compiler, assembler or original bytes.
Usage: match_integrity.py [--json] [--list TIER]
"""
from pathlib import Path
import csv, re, sys, json, subprocess
from collections import Counter, defaultdict

MAP = 'build/scus_942.49.map'
MAKEFILE = 'Makefile'
ROM_LOAD_ADDR = 0x80010000
ROM_HEADER_BYTES = 0x800

STREAM_EDIT = (
    "rewrite-insn", "insert-insn", "delete-insn", "rename-dead-def",
    "rename-region", "rename-dead-li", "rename-block-copy-quartet",
    "dup-sw-pair-const", "swap-adjacent-defs", "split-off-copy",
    "remat-const-store", "remat-const-arg", "chain-shift-imm",
    "chain-li-from-reg", "chain-zero-arg", "retarget-move-src",
    "rotate-cond-delay", "swap-commutative", "coalesce-tail-move",
    "zero-and-swap", "frame-offset-via-held-reg", "reorder-prologue-sched",
    "reorder-call-block", "swap-setup-groups", "sink-insn-into-nop-delay",
    "hoist-insn-into-nop-delay", "nop-self-modify", "rewrite-mflo",
    "rewrite-cond-arm", "rewrite-setup-const", "rewrite-known-zero",
    "remask-narrowed-return", "reaccumulate-chain",
)

def per_function_vars():
    pervar = defaultdict(dict)
    for m in re.finditer(
            r'^((?:CFLAGS|ASPSXFLAGS|CC1|GCC_[A-Z_]+|MASPSX)_)([A-Za-z0-9_]+)\s*:?=\s*(.*)$',
            Path(MAKEFILE).read_text(), re.M):
        kind = m.group(1)[:-1]
        pervar[m.group(2)][kind] = m.group(3)
    # Mirror the Makefile's target-specific defaults before screening each unit.
    group = pervar.pop('PSYQ44_GAME')
    manifest = Path(MAKEFILE).parent / 'config/psyq44_game_units.txt'
    for stem in manifest.read_text().split():
        pervar[stem] = group | pervar[stem]
    return pervar

def linked_text_sections(link_map):
    # GNU ld wraps long input-section names onto a separate line.
    pattern = (r'^ +\.(\w+)\s+0x([0-9a-f]+)\s+'
               r'0x([0-9a-f]+) build/src/(\w+)\.o$')
    for match in re.finditer(pattern, link_map, re.M):
        section, addr, size, stem = match.groups()
        if not int(size, 16):
            continue
        if section != 'text' and not re.fullmatch(r'func_[0-9A-Fa-f]{8}', section):
            # Named function sections start with an exported symbol of the same
            # name. The reference audit also checks its size and archived range.
            symbol_line = rf'\n[ \t]+0x{addr}[ \t]+{re.escape(section)}(?:\n|$)'
            if not re.compile(symbol_line).match(link_map, match.end()):
                continue
        yield section, int(addr, 16), int(size, 16), stem


def linked_functions():
    sizes = defaultdict(int)
    for _, _, size, stem in linked_text_sections(Path(MAP).read_text()):
        sizes[stem] += size
    if not sizes:
        raise ValueError(f'No linked src text sections found in {MAP}')
    return list(sizes.items())

import importlib.util as _ilu, os as _os
_spec = _ilu.spec_from_file_location(
    'audit_asm_wrappers', _os.path.join(_os.path.dirname(__file__), 'audit_asm_wrappers.py'))
_aw = _ilu.module_from_spec(_spec); _spec.loader.exec_module(_aw)

def wrapper_kind(func):
    """'gte'/'pure' -> ASM_WRAPPER, 'bios' -> LIBAPI_ASM, None -> not a wrapper.
    Delegates to the dedicated audit (>=15 asm insns, <=4 real C stmts)."""
    path = f'src/{func}.c'
    if not _os.path.exists(path):
        return None
    r = _aw.classify(path)
    return r[0] if r else None

_MIPS_REG = r'\$(?:[0-9]|[12][0-9]|3[01]|zero|at|v[01]|a[0-3]|t[0-9]|s[0-8]|k[01]|gp|sp|fp|ra)'
_COP2_REG = r'\$(?:[0-9]|[12][0-9]|3[01])'
_COP2_INSN_RE = re.compile(
    rf'^(?:'
    rf'(?:mtc2|mfc2|ctc2|cfc2)\s+{_MIPS_REG}\s*,\s*{_COP2_REG}|'
    rf'(?:lwc2|swc2)\s+{_COP2_REG}\s*,\s*-?(?:0x[0-9a-fA-F]+|[0-9]+)\({_MIPS_REG}\)|'
    rf'cop2\s+(?:0x[0-9a-fA-F]+|[0-9]+)'
    rf')$'
)
_CTC2_FEED_LW_RE = re.compile(
    rf'^lw\s+({_MIPS_REG})\s*,\s*-?(?:0x[0-9a-fA-F]+|[0-9]+)\({_MIPS_REG}\)$'
)
_CTC2_INSN_RE = re.compile(rf'^ctc2\s+({_MIPS_REG})\s*,\s*{_COP2_REG}$')


def is_cop2_only_asm_block(block):
    """Return True iff every non-empty line in a #APP/#NO_APP block is a single
    PS1 GTE/COP2 hardware instruction (mtc2/mfc2/ctc2/cfc2/lwc2/swc2/cop2), or a
    lw feeding a ctc2 control-register load in the same block (PS1 R3000 lacks
    lwc2 for COP2 control registers). Rejects empty blocks, nop, directives,
    labels, stores, arithmetic, branches, and unpaired lw instructions."""
    lines = [line.strip() for line in block.splitlines() if line.strip()]
    if not lines:
        return False
    pending_lw_regs = set()
    for line in lines:
        m_lw = _CTC2_FEED_LW_RE.fullmatch(line)
        if m_lw:
            pending_lw_regs.add(m_lw.group(1))
            continue
        if _COP2_INSN_RE.fullmatch(line) is None:
            return False
        m_ctc = _CTC2_INSN_RE.fullmatch(line)
        if m_ctc:
            pending_lw_regs.discard(m_ctc.group(1))
    return not pending_lw_regs


_CONST_POOL_LINE_RE = re.compile(
    r'^(?:\.sdata|\.rdata|\.align\s+\d+|\$LC\d+:|\.(?:byte|half|word|space)\s+-?(?:0x[0-9a-fA-F]+|\d+))$'
)


def is_labels_inc_with_const_pool(block):
    """GCC 2.8.1 omits #NO_APP before emitting a compiler-generated $LCn constant
    pool (.sdata/.rdata) immediately after the common header's labels.inc import.
    Accept ONLY that exact header include followed by pure data directives."""
    lines = [line.strip() for line in block.splitlines() if line.strip()]
    if not lines or lines[0] not in ('.include "include/labels.inc"', '.include "include/macro.inc"'):
        return False
    return all(_CONST_POOL_LINE_RE.fullmatch(line) is not None for line in lines[1:])


def trailing_file_asm(assembly):
    """Stock GCC can end at file-scope asm without writing another #NO_APP."""
    before, separator, tail = assembly.rpartition('#APP')
    if separator and re.search(r'^[ \t]*\.end[ \t]+\w+[ \t]*\n[ \t]*\Z', before, re.M):
        if tail.startswith('\n') and '#NO_APP' not in tail:
            return before, tail
    return assembly, None


def source_tier(func):
    source = Path(f'src/{func}.c')
    assembly = Path(f'build/src/{func}.s')
    if not source.is_file() or not assembly.is_file():
        return 'REVIEW'
    # Preserve quoted tokens when stripping comments, including asm strings.
    tokens = re.compile(r"""("(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*')|/\*.*?\*/|//[^\n]*""", re.S)
    code = tokens.sub(lambda m: m.group(1) or ' ', source.read_text())
    if re.search(r'\bINCLUDE_ASM\s*\(', code):
        return 'ASM_IMPORT'
    # APP regions include assembly introduced by header macros. The common
    # header imports assembler macro definitions in every translation unit,
    # and include/gte_macros.h emits strictly COP2-only GTE hardware intrinsics.
    emitted, file_asm = trailing_file_asm(assembly.read_text())
    if file_asm is not None:
        # File-scope instructions after the compiler's function never earn C credit.
        return 'INLINE_ASM'
    blocks = re.findall(r'^\s*#APP[ \t]*\n(.*?)^\s*#NO_APP[ \t]*$', emitted, re.M | re.S)
    if not blocks or len(blocks) != len(re.findall(r'^\s*#APP\s*$', emitted, re.M)):
        return 'REVIEW'
    barrier = False
    for block in blocks:
        lines = block.strip()
        if is_labels_inc_with_const_pool(block):
            continue
        if is_cop2_only_asm_block(block):
            continue
        if lines:
            return 'INLINE_ASM'
        barrier = True
    # These compilers emit no APP block for a register binding or extern alias.
    asm = r'\b(?:asm|__asm|__asm__)\b\s*'
    alias = r'\bextern\b[^;{}]*?' + asm + r'\(\s*"\.L[0-9A-Fa-f]+"\s*\)\s*;'
    without_alias = re.sub(alias, '', code)
    if barrier or re.search(asm + r'\(\s*"\$[0-9]+"', without_alias):
        return 'ASM_CONSTRAINT'
    if re.search(asm, without_alias):
        return 'REVIEW'
    if without_alias != code:
        return 'SYMBOL_ALIAS'
    return None


def classify(func, pervar):
    wk = wrapper_kind(func)
    if wk in ('gte', 'pure'):
        return 'ASM_WRAPPER'
    if wk == 'bios':
        return 'LIBAPI_ASM'
    v = pervar.get(func, {})
    mas = v.get('MASPSX', '')
    if mas and any(('--' + e) in mas for e in STREAM_EDIT):
        return 'RECON_STREAM'
    if any(k.startswith('GCC_') for k in v):
        return 'RECON_CC1'
    cc1 = v.get('CC1', '')
    if mas:
        return 'RECON_MASPSX'
    if cc1 and cc1 not in ('tools/psyq_cc1 4.3', '$(CC1PSX46)') and not any(x in cc1 for x in ('CC1PSX41', 'CC1PSX44', 'cc1psx44', 'ORIG', 'original')):
        return 'RECON_CC1'
    evidence = source_tier(func)
    if evidence:
        return evidence
    if cc1 == 'tools/psyq_cc1 4.3':
        return 'CANDIDATE_PSYQ43'
    if cc1 == '$(CC1PSX46)':
        return 'CANDIDATE_PSYQ46'
    if cc1 == '$(CC1PSX41)':
        return 'CANDIDATE_PSYQ41'
    if 'CC1PSX44' in cc1 or 'cc1psx44' in cc1:
        return 'CANDIDATE_SN28'
    if 'CFLAGS' in v or cc1:
        return 'CANDIDATE_CFLAGS'   # CC1_ORIG alone = the UNPATCHED faithful compiler
    return 'CANDIDATE_DEFAULT'

_SPLAT_BANNER_RE = re.compile(r'Generated by spimdisasm\b', re.I)
_SPLAT_DUMP_COMMENT_RE = re.compile(r'/\*\s*[0-9A-Fa-f]{3,6}\s+80[0-9A-Fa-f]{6}(?:\s+[0-9A-Fa-f]{8})?\s*\*/')
_SPLAT_NONMATCHING_RE = re.compile(r'^\s*nonmatching\b', re.M)
_SPLAT_ADDR_LABEL_RE = re.compile(r'^\s*\.L80[0-9A-Fa-f]{6}\s*:', re.M)
_RAW_DATA_DIRECTIVE_RE = re.compile(
    r'^\s*\.(?:word|byte|half|short|hword|2byte|4byte|incbin|ascii|asciiz|string)\b',
    re.M | re.I,
)
_REAL_INSN_RE = re.compile(
    r'^\s*(?:lw|lh|lhu|lb|lbu|sw|sh|sb|addu|addiu|addi|subu|sub|neg|mult|multu|'
    r'mflo|mfhi|sll|srl|sra|sllv|srlv|srav|and|andi|or|ori|xor|xori|lui|slt|slti|'
    r'beq|bne|bgez|bltz|bgtz|blez|j|jal|jr|jalr|mtc2|mfc2|ctc2|cfc2|lwc2|swc2|'
    r'sqr|gpf|gpl|rtps|rtpt|nclip|avsz3|avsz4|mvmva|op|nop)\b',
    re.M,
)


def screen_game_asm_source(text):
    """Screen project-authored game assembly source under asm/game/*.s.

    Returns a list of violation strings (empty list means valid).
    Rejects commented copies of splat/spimdisasm output, nonmatching markers,
    auto-generated .L80xxxxxx labels, embedded raw byte/word directives in
    .text, and uncommented or instruction-free stubs.
    """
    violations = []
    if _SPLAT_BANNER_RE.search(text):
        violations.append('contains spimdisasm generated-output banner')
    if _SPLAT_DUMP_COMMENT_RE.search(text):
        violations.append('contains splat address/opcode dump comments')
    if _SPLAT_NONMATCHING_RE.search(text):
        violations.append('contains splat nonmatching directive')
    if _SPLAT_ADDR_LABEL_RE.search(text):
        violations.append('contains splat auto-generated .L80xxxxxx label')
    # Strip /* ... */ and # ... comments before checking directives & instructions.
    stripped = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    stripped = re.sub(r'#[^\n]*', '', stripped)
    if _RAW_DATA_DIRECTIVE_RE.search(stripped):
        violations.append('contains raw embedded byte/word data directive')
    if not _REAL_INSN_RE.search(stripped):
        violations.append('contains no recognizable MIPS instructions')
    comments = re.findall(r'/\*(.*?)\*/', text, flags=re.S)
    if not any(len(c.strip()) >= 20 for c in comments):
        violations.append('lacks project-authored explanatory documentation comments')
    return violations


def _makefile_preserves_game_asm(makefile_text):
    """Return True iff both split and distclean preserve asm/game."""
    for target in ('split', 'distclean'):
        m = re.search(rf'^{target}:[^\n]*\n((?:\t[^\n]*\n)+)', makefile_text, re.M)
        if not m or '! -name game' not in m.group(1):
            return False
    return True


def _yaml_hasm_game_segments(yaml_text):
    """Return {stem: rom_offset} for all `- [0xOFF, hasm, game/<stem>]` entries."""
    out = {}
    for m in re.finditer(r'^\s*-\s*\[\s*0x([0-9A-Fa-f]+)\s*,\s*hasm\s*,\s*game/([A-Za-z0-9_]+)\s*\]', yaml_text, re.M):
        out[m.group(2)] = int(m.group(1), 16)
    return out


def _linked_game_asm_sections(link_map):
    """Return {stem: (vram, size)} for build/asm/game/<stem>.o(.text) in link_map."""
    out = {}
    pattern = r'^ +\.text\s+0x([0-9a-f]+)\s+0x([0-9a-f]+) build/asm/game/(\w+)\.o$'
    for m in re.finditer(pattern, link_map, re.M):
        addr, size, stem = int(m.group(1), 16), int(m.group(2), 16), m.group(3)
        if size:
            out[stem] = (addr, size)
    return out


def _nm_text_symbols(obj_path, declared_map):
    """Return {canonical_func_name: (offset, size)} for global T symbols in obj_path."""
    out = subprocess.run(
        ['mipsel-linux-gnu-nm', '-S', str(obj_path)],
        capture_output=True, text=True, check=True,
    ).stdout
    syms = {}
    for ln in out.splitlines():
        m = re.match(r'^([0-9a-f]+)\s+([0-9a-f]+)\s+T\s+(\w+)$', ln)
        if not m:
            continue
        off, size, sym = int(m.group(1), 16), int(m.group(2), 16), m.group(3)
        canon = declared_map.get(sym, sym)
        syms[canon] = (off, size)
    return syms


def verify_game_asm_entries(
    root=Path('.'),
    inventory_path='docs/open_function_inventory.csv',
    yaml_path='config/scus_942.49.yaml',
    makefile_path='Makefile',
    map_path=MAP,
    built_bin='build/scus_942.49',
    retail_bin='SCUS_942.49',
    symbols_path='symbol_addrs.txt',
    check_git=True,
):
    """Verify every `linked_as == game_asm` inventory row fail-closed.

    Requires:
      1. Makefile split & distclean preserve asm/game/
      2. config yaml maps each stem as `hasm, game/<stem>` (survives clean split)
      3. asm/game/<stem>.s exists, is tracked in git (when check_git=True), and
         passes screen_game_asm_source() (not copied disassembly or raw bytes)
      4. build/asm/game/<stem>.o owns the exact linker-map .text range and nm -S
         symbol boundaries for every inventory row in that unit
      5. build/scus_942.49 matches retail SCUS_942.49 on every byte of each entry

    Returns {vram: dict(function, bytes, source, object)}. Raises ValueError on failure.
    """
    root = Path(root)
    with open(root / inventory_path, newline='') as fh:
        rows = [r for r in csv.DictReader(fh) if r['linked_as'] == 'game_asm']
    yaml_segs = _yaml_hasm_game_segments((root / yaml_path).read_text())
    map_secs = _linked_game_asm_sections((root / map_path).read_text())
    if not rows:
        if yaml_segs or map_secs:
            raise ValueError('Empty game_asm inventory with assembly still configured or linked')
        return {}

    if not _makefile_preserves_game_asm((root / makefile_path).read_text()):
        raise ValueError('Makefile split/distclean does not preserve asm/game')

    # Load declared function name -> func_XXXXXXXX map from symbol_addrs.txt
    declared = {}
    sym_file = root / symbols_path
    if sym_file.is_file():
        for name, addr in re.findall(
            r'^(\w+)\s*=\s*0x([\da-fA-F]+);[^\n]*\btype:func\b',
            sym_file.read_text(), re.M,
        ):
            declared[name] = f'func_{int(addr, 16):08X}'

    retail_bytes = (root / retail_bin).read_bytes()
    built_bytes = (root / built_bin).read_bytes()

    # Map each stem -> verified metadata & ELF symbol table
    stem_info = {}
    for stem, rom_off in yaml_segs.items():
        src_rel = f'asm/game/{stem}.s'
        src_path = root / src_rel
        if not src_path.is_file():
            raise ValueError(f'Missing tracked game_asm source: {src_rel}')
        if check_git:
            rc = subprocess.run(
                ['git', 'ls-files', '--error-unmatch', src_rel],
                cwd=root, capture_output=True,
            ).returncode
            if rc != 0:
                raise ValueError(f'game_asm source is not tracked in git: {src_rel}')
        violations = screen_game_asm_source(src_path.read_text())
        if violations:
            raise ValueError(f'{src_rel} failed game_asm screening: {"; ".join(violations)}')
        if stem not in map_secs:
            raise ValueError(f'build/asm/game/{stem}.o has no linked .text section in {map_path}')
        sec_vram, sec_size = map_secs[stem]
        expected_vram = ROM_LOAD_ADDR + (rom_off - ROM_HEADER_BYTES)
        if sec_vram != expected_vram:
            raise ValueError(
                f'build/asm/game/{stem}.o linked at {sec_vram:#x}, expected {expected_vram:#x}'
            )
        obj_path = root / f'build/asm/game/{stem}.o'
        if not obj_path.is_file():
            raise ValueError(f'Missing built game_asm object: {obj_path}')
        syms = _nm_text_symbols(obj_path, declared)
        stem_info[stem] = (sec_vram, sec_size, src_rel, f'build/asm/game/{stem}.o', syms)

    verified = {}
    covered_by_stem = defaultdict(int)
    for row in rows:
        if row['region'] != 'game':
            raise ValueError(f'game_asm row must be in game region: {row["function"]}')
        vram = int(row['address'], 16)
        size = int(row['bytes'])
        fn = row['function']
        matched = None
        for stem, (sec_vram, sec_size, src_rel, obj_rel, syms) in stem_info.items():
            if sec_vram <= vram and vram + size <= sec_vram + sec_size:
                if fn not in syms:
                    raise ValueError(f'{fn} not exported with size in {obj_rel}')
                sym_off, sym_size = syms[fn]
                if (sec_vram + sym_off, sym_size) != (vram, size):
                    raise ValueError(
                        f'{fn} ELF span ({sec_vram + sym_off:#x}, {sym_size}) != inventory ({vram:#x}, {size})'
                    )
                matched = (stem, src_rel, obj_rel)
                break
        if matched is None:
            raise ValueError(f'game_asm inventory row {fn} ({vram:#x}, {size} B) not owned by any hasm game/ object')
        stem, src_rel, obj_rel = matched
        rom_pos = (vram - ROM_LOAD_ADDR) + ROM_HEADER_BYTES
        if built_bytes[rom_pos : rom_pos + size] != retail_bytes[rom_pos : rom_pos + size]:
            raise ValueError(f'game_asm row {fn} ({vram:#x}, {size} B) does not match retail bytes')
        if vram in verified:
            raise ValueError(f'Duplicate game_asm inventory address: {vram:#x}')
        verified[vram] = {
            'function': fn,
            'bytes': size,
            'source': src_rel,
            'object': obj_rel,
            'classification': row.get('classification', ''),
        }
        covered_by_stem[stem] += size

    for stem, (sec_vram, sec_size, src_rel, _, _) in stem_info.items():
        if covered_by_stem[stem] != sec_size:
            raise ValueError(
                f'{src_rel} linked .text size ({sec_size} B) != inventory coverage ({covered_by_stem[stem]} B)'
            )
    return verified


def _yaml_sdkfunc_segments(yaml_text):
    """Return {stem: rom_offset} for all `- [0xOFF, o, sdkfunc/<stem>.o]` entries."""
    out = {}
    for m in re.finditer(
        r'^\s*-\s*\[\s*0x([0-9A-Fa-f]+)\s*,\s*o\s*,\s*sdkfunc/([A-Za-z0-9_]+)\.o\s*\]',
        yaml_text,
        re.M,
    ):
        stem = m.group(2)
        if stem in out:
            raise ValueError(f'Duplicate sdkfunc yaml entry: {stem}')
        out[stem] = int(m.group(1), 16)
    return out


def _linked_sdkfunc_sections(link_map):
    """Return {stem: (vram, size)} for build/sdkfunc/<stem>.o(.text) in link_map."""
    out = {}
    pattern = r'^ +\.text\s+0x([0-9a-f]+)\s+0x([0-9a-f]+) build/sdkfunc/(\w+)\.o$'
    for m in re.finditer(pattern, link_map, re.M):
        addr, size, stem = int(m.group(1), 16), int(m.group(2), 16), m.group(3)
        if size:
            if stem in out:
                raise ValueError(f'Multiple linked .text sections for sdkfunc/{stem}.o')
            out[stem] = (addr, size)
    return out


def verify_sdkfunc_entries(
    root=Path('.'),
    inventory_path='docs/open_function_inventory.csv',
    receipt_path='docs/sdk_func_reuse.csv',
    yaml_path='config/scus_942.49.yaml',
    map_path=MAP,
    built_bin='build/scus_942.49',
    retail_bin='SCUS_942.49',
    reference_audit_path='docs/reference_audit.csv',
    mixed_audit_path='docs/mixed_source_audit.csv',
):
    """Verify every `linked_as == sdkfunc` inventory row fail-closed.

    Requires:
      1. Receipt row in docs/sdk_func_reuse.csv with strict_credit_from_func == '0'
      2. config yaml maps each stem as `o, sdkfunc/<stem>.o` at the exact ROM offset
      3. build/sdkfunc/<stem>.o is the sole linker-map .text owner of (vram, size)
      4. build/scus_942.49 matches retail SCUS_942.49 on every byte of each entry
      5. Zero overlap with C credit ledgers (reference_audit.csv / mixed_source_audit.csv)

    Returns {vram: dict(stem, function, sdk_symbol, bytes, object, archive, member)}.
    """
    root = Path(root)
    with open(root / inventory_path, newline='') as fh:
        rows = [r for r in csv.DictReader(fh) if r['linked_as'] == 'sdkfunc']
    if not rows:
        return {}

    with open(root / receipt_path, newline='') as fh:
        receipts = {}
        for row in csv.DictReader(fh):
            if row['strict_credit_from_func'] != '0':
                raise ValueError(f'sdkfunc receipt carries nonzero C credit: {row["stem"]}')
            addr = int(row['address'], 16)
            if addr in receipts:
                raise ValueError(f'Duplicate sdkfunc receipt address: {addr:#x}')
            receipts[addr] = row

    yaml_segs = _yaml_sdkfunc_segments((root / yaml_path).read_text())
    map_secs = _linked_sdkfunc_sections((root / map_path).read_text())
    retail_bytes = (root / retail_bin).read_bytes()
    built_bytes = (root / built_bin).read_bytes()

    credited_addrs = set()
    for ledger_rel in (reference_audit_path, mixed_audit_path):
        p = root / ledger_rel
        if p.is_file():
            with open(p, newline='') as fh:
                for lr in csv.DictReader(fh):
                    if 'address' in lr and lr['address']:
                        credited_addrs.add(int(lr['address'], 16))

    verified = {}
    seen_stems = set()
    for row in rows:
        if row['region'] != 'library':
            raise ValueError(f'sdkfunc row must be in library region: {row["function"]}')
        vram = int(row['address'], 16)
        size = int(row['bytes'])
        fn = row['function']
        if vram in credited_addrs:
            raise ValueError(f'sdkfunc address {vram:#x} ({fn}) overlaps C credit ledger')
        if vram not in receipts:
            raise ValueError(f'sdkfunc inventory row {fn} ({vram:#x}) missing receipt in {receipt_path}')
        rec = receipts[vram]
        stem = rec['stem']
        if int(rec['bytes']) != size or rec['tm3_function'] != fn:
            raise ValueError(f'sdkfunc receipt disagrees with inventory for {fn}')
        if stem not in yaml_segs:
            raise ValueError(f'sdkfunc/{stem}.o missing from {yaml_path}')
        expected_vram = ROM_LOAD_ADDR + (yaml_segs[stem] - ROM_HEADER_BYTES)
        if expected_vram != vram:
            raise ValueError(f'sdkfunc/{stem}.o yaml VRAM {expected_vram:#x} != {vram:#x}')
        if stem not in map_secs:
            raise ValueError(f'build/sdkfunc/{stem}.o missing from {map_path}')
        if map_secs[stem] != (vram, size):
            raise ValueError(
                f'build/sdkfunc/{stem}.o map span {map_secs[stem]} != ({vram:#x}, {size})'
            )
        rom_pos = (vram - ROM_LOAD_ADDR) + ROM_HEADER_BYTES
        if built_bytes[rom_pos : rom_pos + size] != retail_bytes[rom_pos : rom_pos + size]:
            raise ValueError(f'sdkfunc row {fn} ({vram:#x}, {size} B) does not match retail bytes')
        if vram in verified:
            raise ValueError(f'Duplicate sdkfunc inventory address: {vram:#x}')
        seen_stems.add(stem)
        verified[vram] = {
            'stem': stem,
            'function': fn,
            'sdk_symbol': rec['sdk_symbol'],
            'bytes': size,
            'object': f'build/sdkfunc/{stem}.o',
            'archive': rec['archive_release'],
            'member': rec['member'],
        }

    if seen_stems != set(yaml_segs) or seen_stems != set(map_secs):
        raise ValueError(
            f'sdkfunc stem mismatch: inventory={len(seen_stems)}, yaml={len(yaml_segs)}, map={len(map_secs)}'
        )
    return verified


def main():
    pervar = per_function_vars()
    rows = []
    for func, size in linked_functions():
        rows.append({'func': func, 'size': size, 'tier': classify(func, pervar)})
    cnt = Counter(); mass = Counter()
    for r in rows:
        cnt[r['tier']] += 1; mass[r['tier']] += r['size']
    if '--json' in sys.argv:
        print(json.dumps(rows, indent=1)); return
    if '--list' in sys.argv:
        want = sys.argv[sys.argv.index('--list') + 1]
        for r in rows:
            if r['tier'] == want:
                print(r['func'], r['size'])
        return
    print("Linked src object .text contributions (source and build screening)")
    for tier in sorted(cnt):
        print(f"  {tier:18s} {cnt[tier]:4d} objects  {mass[tier]:7d} bytes")
    game_asm = verify_game_asm_entries()
    if game_asm:
        units = len({v['source'] for v in game_asm.values()})
        gbytes = sum(v['bytes'] for v in game_asm.values())
        open_c = sum(1 for v in game_asm.values() if 'open C target' in v.get('classification', ''))
        unknown_orig = len(game_asm) - open_c
        print(f"Project-authored game assembly: {len(game_asm)} functions ({gbytes} bytes) "
              f"across {units} units [0 C credit; {unknown_orig} original authorship unknown, "
              f"{open_c} inferred compiler origin / open C targets]")
    sdkfunc = verify_sdkfunc_entries()
    if sdkfunc:
        sbytes = sum(v['bytes'] for v in sdkfunc.values())
        print(f"Verified function-level SDK reuse (sdkfunc): {len(sdkfunc)} functions ({sbytes} bytes) "
              f"[0 C credit; distinct from whole-object sdkobj]")
    print("Run tools/audit_reference.py for exact C byte matches and make check for executable identity.")

if __name__ == '__main__':
    main()

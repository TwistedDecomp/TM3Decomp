"""Check LNK relocation handling used by the byte-match audit."""
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path

from audit_reference import (
    GAME_END_VRAM,
    _gte_asm_status,
    _strip_allowed_cop2_asm,
    _verify_compiled_asm_blocks,
    assemble_gas_281_library,
    assemble_gas_mips1_library,
    assemble_maspsx_library,
    compile_candidate,
    compile_to_asm,
    reference_bytes,
    verify_group,
    verify_held_receipts,
)
from psyq_libmatch import parse_lnk
from psyq_text_object import as_elf


class HeldReceipts(unittest.TestCase):
    def test_stale_alias_hash_and_omitted_or_duplicate_rows(self):
        match = dict(function='spawnScatteredRisingParticle', source_sha256='new')
        live = {'scattered_effect_spawn': match}
        decision = dict(object='scattered_effect_spawn', reason='untouched slot', **match)
        verify_held_receipts([decision], live)
        for rows, error in (([dict(decision, function='func_80028C7C')], 'function'),
                            ([dict(decision, source_sha256='old')], 'source_sha256'),
                            ([decision, decision], 'duplicate'),
                            ([], 'missing')):
            with self.subTest(error=error), self.assertRaisesRegex(ValueError, error):
                verify_held_receipts(rows, live)


class ReferenceRelocations(unittest.TestCase):
    def test_debug_records_do_not_change_text_or_replace_end_record(self):
        data = (b'LNK\x02' + bytes.fromhex('10 0200 0000 04 05') + b'.text'
                + bytes.fromhex('06 0200 02 0400 0800e003')
                + bytes.fromhex('0c 0100 0200 00000000 04') + b'leaf')
        debug = (bytes([74]) + struct.pack('<HIHIHIHII', 2, 0, 1, 4, 29, 0, 31, 0, 0)
                 + b'\x04leaf' + struct.pack('<BHII', 76, 2, 4, 6))
        with tempfile.TemporaryDirectory() as tmp:
            obj = Path(tmp, 'leaf.obj')
            for tail, error in [(b'\x3c\0\0\0', None), (b'\x3c\0\0', 'missing LNK end'),
                                (b'\x3c\0', 'invalid END_SLD'), (b'\x3c\x01\0\0', 'invalid END_SLD')]:
                obj.write_bytes(data + debug + tail)
                if error:
                    with self.assertRaisesRegex(ValueError, error):
                        reference_bytes(obj, 'leaf', {'leaf': 0x80010000})
                else:
                    self.assertEqual(reference_bytes(obj, 'leaf', {'leaf': 0x80010000}),
                                     bytes.fromhex('0800e003'))

    def test_debug_types_and_lines_preserve_following_text(self):
        section = bytes.fromhex('10 0200 0000 04 05') + b'.text' + bytes.fromhex('06 0200')
        first = bytes.fromhex('02 0400 0800e003')
        second = bytes.fromhex('02 0400 21100000')
        symbol = struct.pack('<HIHHI', 2, 0, 10, 4, 30)
        simple = bytes([82]) + symbol + b'\x04Grid'
        array = (bytes([84]) + symbol + struct.pack('<HII', 2, 3, 5)
                 + b'\x04Grid\x05cells')
        block = struct.pack('<HII', 2, 4, 300)
        lines = (struct.pack('<BHIH', 58, 0, 300, 1) + struct.pack('<BH', 50, 0)
                 + struct.pack('<BHB', 52, 0, 4) + struct.pack('<BHH', 54, 0, 256)
                 + struct.pack('<BHI', 56, 4, 900))
        data = (b'LNK\x02' + section + first + bytes([78]) + block + simple + array
                + lines + bytes([80]) + block + bytes.fromhex('3c 0000') + second + b'\0')
        sections, _, exports, relocs, end = parse_lnk(data, 0)
        self.assertEqual(end, len(data))
        self.assertEqual(sections[2], first[3:] + second[3:])
        self.assertEqual((exports, relocs[2]), ([], []))
        for bad in (bytes([84]) + symbol + b'\x02',
                    bytes([84]) + symbol + struct.pack('<HI', 2, 3),
                    array[:-1], simple[:-1]):
            with self.subTest(bad=bad), self.assertRaisesRegex(ValueError, 'truncated LNK'):
                parse_lnk(b'LNK\x02' + section + bad, 0)

    def test_group_requires_complete_distinct_ranges(self):
        group = [('first', 0x1000, 8), ('second', 0x1008, 4)]
        symbols = {(addr, size): [name] for name, addr, size in group}
        verify_group(group, 0x1000, 12, symbols)
        with self.assertRaises(ValueError):
            verify_group(group[:1], 0x1000, 12, symbols)
        with self.assertRaises(ValueError):
            verify_group(group + group[-1:], 0x1000, 12, symbols)
        symbols[0x1008, 4].append('alias')
        with self.assertRaises(ValueError):
            verify_group(group, 0x1000, 12, symbols)

    def test_disjoint_sections_require_every_sibling(self):
        group = [('func_80010000', 0x80010000, 4), ('func_80010010', 0x80010010, 4)]
        addresses = {name: addr for name, addr, size in group}
        data = bytearray(b'LNK\x02')
        image = bytearray(0x814)
        struct.pack_into('<I', image, 0x18, 0x80010000)
        for sid, (name, addr, size) in enumerate(group, 1):
            section = ('.' + name).encode()
            data.extend(struct.pack('<BHHBB', 16, sid, 0, 4, len(section)) + section)
            data.extend(struct.pack('<BHBHI', 6, sid, 2, size, sid))
            data.extend(struct.pack('<BHHIB', 12, sid, sid, 0, len(name)) + name.encode())
            struct.pack_into('<I', image, addr - 0x80010000 + 0x800, sid)
        with tempfile.TemporaryDirectory() as tmp:
            obj = Path(tmp, 'disjoint.obj')
            obj.write_bytes(data + b'\0')
            first = group[0][0]
            self.assertEqual(reference_bytes(obj, first, addresses, image=image,
                                             function_sections=group), struct.pack('<I', 1))
            with self.assertRaisesRegex(ValueError, 'unaccounted'):
                reference_bytes(obj, first, addresses, image=image, function_sections=group[:1])
            image[0x810] ^= 1
            with self.assertRaisesRegex(ValueError, 'func_80010010 bytes differ'):
                reference_bytes(obj, first, addresses, image=image, function_sections=group)

    def test_link_imported_field_relocations(self):
        # Both the field offset and its eventual address can carry into HI16.
        for symbol, addend in [(0x800d2cb0, 0x98), (0x80017ff0, 0x8010),
                               (0x800d1e10, -16), (0x80018008, -16)]:
            expr = bytes([46 if addend < 0 else 44, 0]) + struct.pack('<I', abs(addend)) + bytes([2, 11, 0])
            data = (b'LNK\x02' + bytes.fromhex('10 0200 0000 04 05') + b'.text'
                    + bytes.fromhex('06 0200 02 0800 0000023c 0000428c')
                    + bytes.fromhex('0a 52 0000') + expr
                    + bytes.fromhex('0a 54 0400') + expr
                    + bytes.fromhex('0e 0b00 04') + b'base'
                    + bytes.fromhex('0c 0a00 0200 00000000 06') + b'getter' + b'\0')
            with self.subTest(addend=addend), tempfile.TemporaryDirectory() as tmp:
                lnk = Path(tmp, 'getter.obj')
                lnk.write_bytes(data)
                resolved = reference_bytes(lnk, 'getter', {'getter': 0x80010000, 'base': symbol})
                obj = Path(tmp, 'getter.o')
                obj.write_bytes(as_elf(data))
                elf = obj.with_suffix('.elf')
                subprocess.run(['mipsel-linux-gnu-ld', '-EL', '-e', 'getter',
                                '--defsym', f'base={symbol}', '-o', elf, obj], check=True)
                binary = obj.with_suffix('.bin')
                subprocess.run(['mipsel-linux-gnu-objcopy', '-j', '.text', '-O', 'binary',
                                elf, binary], check=True)
                self.assertEqual(resolved, binary.read_bytes())
                addr = symbol + addend
                self.assertEqual(binary.read_bytes(), struct.pack(
                    '<II', 0x3c020000 | (((addr + 0x8000) >> 16) & 0xffff),
                    0x8c420000 | (addr & 0xffff)))

    def test_loop_delay_slot_shares_earlier_low_relocation(self):
        # Two loads from the same symbol straddle the signed LO16 boundary.
        # The loop branch reloads the high half for the first load.
        base = bytes([2, 11, 0])
        field = bytes([44, 0]) + struct.pack('<I', 16) + base
        data = (b'LNK\x02' + bytes.fromhex('10 0200 0000 04 05') + b'.text'
                + bytes.fromhex('06 0200 02 1800 0000023c 0000438c 0000043c 0000858c fcff6014 0000023c')
                + bytes.fromhex('0a 52 0000') + field
                + bytes.fromhex('0a 54 0400') + field
                + bytes.fromhex('0a 52 0800') + base
                + bytes.fromhex('0a 54 0c00') + base
                + bytes.fromhex('0a 52 1400') + field
                + bytes.fromhex('0e 0b00 04') + b'base'
                + bytes.fromhex('0c 0a00 0200 00000000 04') + b'loop' + b'\0')
        with tempfile.TemporaryDirectory() as tmp:
            obj = Path(tmp, 'loop.o')
            obj.write_bytes(as_elf(data))
            elf = obj.with_suffix('.elf')
            subprocess.run(['mipsel-linux-gnu-ld', '--fatal-warnings', '-EL', '-e', 'loop',
                            '--defsym', 'base=0x80017ff0', '-o', elf, obj], check=True)
            binary = obj.with_suffix('.bin')
            subprocess.run(['mipsel-linux-gnu-objcopy', '-j', '.text', '-O', 'binary',
                            elf, binary], check=True)
            self.assertEqual(struct.unpack('<6I', binary.read_bytes()),
                             (0x3c028002, 0x8c438000, 0x3c048001, 0x8c857ff0, 0x1460fffc, 0x3c028002))

    def test_switch_table_round_trip(self):
        def section_offset(sid, offset):
            return bytes([44, 4]) + struct.pack('<HBI', sid, 0, offset)

        def patch(kind, offset, expr):
            return struct.pack('<BBH', 10, kind, offset) + expr

        # Each table entry points to a distinct word of the function.
        data = (b'LNK\x02' + bytes.fromhex('10 0100 0000 04 06') + b'.rdata'
                + bytes.fromhex('10 0200 0000 04 05') + b'.text'
                + bytes.fromhex('06 0100 02 0800') + bytes(8)
                + patch(16, 0, section_offset(2, 0)) + patch(16, 4, section_offset(2, 4))
                + bytes.fromhex('06 0200 02 0800 0000023c 00004224')
                + patch(82, 0, section_offset(1, 4)) + patch(84, 4, section_offset(1, 4))
                + bytes.fromhex('0c 0100 0200 00000000 08') + b'dispatch' + b'\0')
        with tempfile.TemporaryDirectory() as tmp:
            obj = Path(tmp, 'dispatch.o')
            obj.write_bytes(as_elf(data))
            elf = obj.with_suffix('.elf')
            subprocess.run(['mipsel-linux-gnu-ld', '-EL', '-e', 'dispatch', '-Ttext', '0x80010000',
                            '--section-start=.rodata=0x80017ffc', '-o', elf, obj], check=True)
            for section, expected in [('.text', (0x3c028002, 0x24428000)),
                                      ('.rodata', (0x80010000, 0x80010004))]:
                binary = obj.with_suffix('.bin')
                subprocess.run(['mipsel-linux-gnu-objcopy', '-j', section, '-O', 'binary',
                                elf, binary], check=True)
                self.assertEqual(binary.read_bytes(), struct.pack('<II', *expected))

    def test_call_after_first_text_chunk(self):
        # Section 2 contains a NOP followed by a separate JAL chunk. The patch
        # offset in the LNK record is relative to the start of that chunk.
        data = (
            b'LNK\x02'
            + bytes.fromhex('10 0200 0000 04 05') + b'.text'
            + bytes.fromhex('06 0200 02 0400 00000000 02 0400 0000000c')
            + bytes.fromhex('0a 4a 0000 02 0b00')
            + bytes.fromhex('0e 0b00 06') + b'callee'
            + bytes.fromhex('0c 0a00 0200 00000000 06') + b'caller'
            + b'\0'
        )
        with tempfile.TemporaryDirectory() as tmp:
            obj = Path(tmp, 'call.obj')
            obj.write_bytes(data)
            addresses = {'caller': 0x800133FC, 'callee': 0x80013420}
            self.assertEqual(reference_bytes(obj, 'caller', addresses),
                             struct.pack('<II', 0, 0x0c004d08))
            # A matching byte sequence cannot invent an additional function.
            with self.assertRaisesRegex(ValueError, 'grouped reference symbol boundary'):
                reference_bytes(obj, 'caller', addresses, group=[
                    ('caller', addresses['caller'], 4), ('extra', addresses['caller'] + 4, 4)])
            addresses['callee'] += 4
            self.assertEqual(reference_bytes(obj, 'caller', addresses),
                             struct.pack('<II', 0, 0x0c004d09))
            del addresses['callee']
            with self.assertRaises(KeyError):
                reference_bytes(obj, 'caller', addresses)

    def test_common_word_resolves_to_strong_definition(self):
        data = (b'LNK\x02' + bytes.fromhex('10 0200 0000 04 05') + b'.text'
                + bytes.fromhex('10 0300 0000 04 05') + b'.sbss'
                + bytes.fromhex('10 0400 0000 04 06') + b'.sdata'
                + bytes.fromhex('30 0b00 0300 04000000 04') + b'slot'
                + bytes.fromhex('06 0200 02 0400 0000828f')
                + bytes.fromhex('0a 64 0000 02 0b00')
                + bytes.fromhex('0c 0100 0200 00000000 04') + b'read'
                + bytes.fromhex('06 0400 02 0400 00000000')
                + bytes.fromhex('0a 10 0000 02 0b00')
                + bytes.fromhex('0c 0200 0400 00000000 04') + b'link' + b'\0')
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            obj = root / 'common.o'
            obj.write_bytes(as_elf(data))
            symbols = subprocess.check_output(['mipsel-linux-gnu-readelf', '-sW', obj], text=True)
            self.assertRegex(symbols, r'00000004\s+4 OBJECT\s+GLOBAL DEFAULT\s+COM slot')
            strong = root / 'strong.o'
            subprocess.run(['mipsel-linux-gnu-as', '-EL', '-o', strong, '-'],
                           input=b'.section .fixture,"aw"\n.balign 4\n.globl slot\nslot: .word 7\n', check=True)
            layout = root / 'layout.ld'
            layout.write_text('SECTIONS { . = 0x80010000; .text : { *(.text) } '
                              '. = 0x80010100; .sdata : { *(.sdata) *(.fixture) } _gp = 0x80010200; }')
            elf = root / 'out.elf'
            subprocess.run(['mipsel-linux-gnu-ld', '-EL', '-T', layout, '-o', elf, obj, strong],
                           check=True)
            def contents(section):
                path = root / 'bytes'
                subprocess.run(['mipsel-linux-gnu-objcopy', '-j', section, '-O', 'binary',
                                elf, path], check=True)
                return path.read_bytes()
            self.assertEqual(contents('.sdata'), struct.pack('<II', 0x80010104, 7))
            self.assertEqual(contents('.text')[:4], struct.pack('<I', 0x8f82ff04))
            source = root / 'common.obj'
            source.write_bytes(data)
            image = bytearray(0x908)
            struct.pack_into('<I', image, 0x18, 0x80010000)
            image[0x900:] = contents('.sdata')
            addresses = dict(read=0x80010000, link=0x80010100, slot=0x80010104, _gp=0x80010200)
            self.assertEqual(reference_bytes(source, 'read', addresses, image=image),
                             contents('.text')[:4])

    def test_frame_counter_gp_relocation(self):
        # Load from the first word of the object's initialized .sdata section.
        data = (
            b'LNK\x02'
            + bytes.fromhex('10 0200 0000 04 05') + b'.text'
            + bytes.fromhex('10 0400 0000 04 06') + b'.sdata'
            + bytes.fromhex('06 0200 02 0400 0000828f')
            + bytes.fromhex('0a 64 0000 04 0400')
            + bytes.fromhex('0c 0100 0200 00000000 03') + b'get'
            + bytes.fromhex('06 0400 02 0400 00000000')
            + bytes.fromhex('0c 0200 0400 00000000 05') + b'frame' + b'\0'
        )
        image = bytearray(0x808)
        struct.pack_into('<I', image, 0x18, 0x80010000)
        addresses = {'get': 0x80010000, 'frame': 0x80010004, '_gp': 0x80010010}
        with tempfile.TemporaryDirectory() as tmp:
            obj = Path(tmp, 'frame.obj')
            obj.write_bytes(data)
            self.assertEqual(reference_bytes(obj, 'get', addresses, image=image),
                             struct.pack('<I', 0x8f82fff4))
            for opcode in (0x20, 0x21, 0x23, 0x24, 0x25, 0x28, 0x29, 0x2b):
                word = (opcode << 26) | (28 << 21) | (2 << 16)
                obj.write_bytes(data.replace(struct.pack('<I', 0x8f820000), struct.pack('<I', word)))
                with self.subTest(opcode=opcode):
                    self.assertEqual(reference_bytes(obj, 'get', addresses, image=image),
                                     struct.pack('<I', word | 0xfff4))
            for invalid in (0xa4440000, 0xa7840001, 0x13820000):
                obj.write_bytes(data.replace(struct.pack('<I', 0x8f820000), struct.pack('<I', invalid)))
                with self.assertRaisesRegex(ValueError, 'invalid GP-relative relocation'):
                    reference_bytes(obj, 'get', addresses, image=image)
            obj.write_bytes(data)
            image[0x804] = 1
            with self.assertRaisesRegex(ValueError, 'small-data differs'):
                reference_bytes(obj, 'get', addresses, image=image)
            image[0x804] = 0
            addresses['_gp'] -= 0x10000
            with self.assertRaisesRegex(ValueError, 'GP-relative'):
                reference_bytes(obj, 'get', addresses, image=image)

    def test_cop2_only_gate_in_reference_compiler(self):
        # Allowed COP2-only expanded statements are stripped; everything else remains and fails.
        ok = (
            '__asm__ volatile("lwc2 $0, 0(%0)\\n\\tlwc2 $1, 4(%0)" : : "r"(v));'
            '__asm__ volatile("cop2 0x0180001");'
            '__asm__ volatile("mfc2 %0, $19" : "=r"(z));'
            '__asm__ volatile("swc2 $14, 0(%0)" : : "r"(out) : "memory");'
            '__asm__ volatile("lw %0, 0(%2)\\n\\tlw %1, 4(%2)\\n\\tctc2 %0, $0\\n\\tctc2 %1, $1" : "=&r"(a), "=&r"(b) : "r"(m));'
        )
        self.assertNotIn('__asm__', _strip_allowed_cop2_asm(ok))
        for bad in (
            '__asm__ volatile("");',
            '__asm__ volatile("nop");',
            '__asm__ volatile("addu %0, %0, $0" : "=r"(x));',
            '__asm__ volatile("li $8, 4096\\n\\tsw $0, 4(%0)" : : "r"(p) : "$8");',
            '__asm__ volatile("lw %0, 0(%1)" : "=r"(a) : "r"(m));',
            '__asm__ volatile("lw $2, 0(%0)\\n\\tctc2 $2, $0" : : "r"(m));',
            'register int x __asm__("$16");',
            '__asm__("cop2 0x0180001");',
        ):
            with self.subTest(bad=bad):
                self.assertIn('asm', _strip_allowed_cop2_asm(bad))

        # Compiled #APP/#NO_APP verification rejects non-COP2 or empty blocks.
        _verify_compiled_asm_blocks(
            '#APP\n.include "include/labels.inc"\n#NO_APP\n'
            '#APP\n\tlwc2 $0, 0($4)\n\tcop2 0x0180001\n#NO_APP\n'
        )
        for bad_asm in (
            '#APP\n#NO_APP\n',
            '#APP\n\tnop\n#NO_APP\n',
            '#APP\n\tlwc2 $0, 0($4)\n\tlw $2, 0($4)\n#NO_APP\n',
        ):
            with self.subTest(bad_asm=bad_asm), self.assertRaisesRegex(ValueError, 'non-COP2'):
                _verify_compiled_asm_blocks(bad_asm)

        # End-to-end compile_candidate accepts clean C + gte_macros.h and rejects raw asm in source.
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            good = root / 'good_gte.c'
            good.write_text(
                '#include "common.h"\n#include "gte_macros.h"\n'
                's32 *rot(const s16 *v, s32 *out) {\n'
                '    gte_ldv0(v); gte_rtv0(); gte_stlvnl(out); return out;\n}\n'
            )
            work_good = root / 'work_good'
            work_good.mkdir()
            obj = compile_candidate(good, '-O2 -G 8', work_good, ('-G8', '-0'))
            self.assertTrue(obj.is_file())
            raw_asm = root / 'raw_gte.c'
            raw_asm.write_text('void f(void) { __asm__ volatile("cop2 0x0180001"); }\n')
            work_bad = root / 'work_bad'
            work_bad.mkdir()
            with self.assertRaisesRegex(ValueError, 'assembly in raw source'):
                compile_candidate(raw_asm, '-O2 -G 8', work_bad, ('-G8', '-0'))

    def test_maspsx_256_restricted_to_psyq_library(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            src = root / 'leaf.c'
            src.write_text('int leaf(int x) { return x + 1; }\n')
            work = root / 'work'
            work.mkdir()
            asm = compile_to_asm(src, '-O2 -G 8', work)
            # Any game-code address (< GAME_END_VRAM) MUST be rejected by both library assemblers.
            with self.assertRaisesRegex(ValueError, 'restricted to PsyQ library code'):
                assemble_maspsx_library(asm, 'leaf', GAME_END_VRAM - 4, {'leaf': GAME_END_VRAM - 4}, work)
            with self.assertRaisesRegex(ValueError, 'restricted to PsyQ library code'):
                assemble_gas_mips1_library(asm, 'leaf', GAME_END_VRAM - 4, {'leaf': GAME_END_VRAM - 4}, work)
            # PsyQ library address (>= GAME_END_VRAM) succeeds and checks exact symbol boundary.
            text = assemble_maspsx_library(asm, 'leaf', GAME_END_VRAM, {'leaf': GAME_END_VRAM}, work)
            self.assertEqual(len(text), 8)
            text_gas = assemble_gas_mips1_library(asm, 'leaf', GAME_END_VRAM, {'leaf': GAME_END_VRAM}, work)
            self.assertEqual(len(text_gas), 8)
            with self.assertRaisesRegex(ValueError, 'reference symbol boundary'):
                assemble_maspsx_library(asm, 'wrong_name', GAME_END_VRAM, {'leaf': GAME_END_VRAM}, work)
            with self.assertRaisesRegex(ValueError, 'reference symbol boundary'):
                assemble_gas_mips1_library(asm, 'wrong_name', GAME_END_VRAM, {'leaf': GAME_END_VRAM}, work)

    def test_unexported_sdata_literal_anchors_from_linked_sdata(self):
        # An unexported .sdata literal (e.g. local aggregate initializer $LC0)
        # anchors using linked_sdata from the linker map and verifies its exact bytes.
        data = (
            b'LNK\x02'
            + bytes.fromhex('10 0200 0000 04 05') + b'.text'
            + bytes.fromhex('10 0400 0000 04 06') + b'.sdata'
            + bytes.fromhex('06 0200 02 0400 0000023c')   # lui $v0, %hi(.sdata)
            + bytes.fromhex('0a 52 0000 04 0400')         # R_MIPS_HI16 (.sdata)
            + bytes.fromhex('0c 0100 0200 00000000 03') + b'get'
            + bytes.fromhex('06 0400 02 0400 01ff0100')   # 4-byte local .sdata literal
            + b'\0'
        )
        image = bytearray(0x808)
        struct.pack_into('<I', image, 0x18, 0x80010000)
        image[0x804:0x808] = bytes.fromhex('01ff0100')
        addresses = {'get': 0x80010000, '_gp': 0x80010010}
        with tempfile.TemporaryDirectory() as tmp:
            obj = Path(tmp, 'lit.obj')
            obj.write_bytes(data)
            self.assertEqual(
                reference_bytes(obj, 'get', addresses, image=image, linked_sdata=(0x80010004, 4)),
                struct.pack('<I', 0x3c028001),
            )
            with self.assertRaisesRegex(ValueError, 'ambiguous small-data section address'):
                reference_bytes(obj, 'get', addresses, image=image, linked_sdata=(0, 0))
            image[0x804] = 0
            with self.assertRaisesRegex(ValueError, 'small-data differs'):
                reference_bytes(obj, 'get', addresses, image=image, linked_sdata=(0x80010004, 4))

    def test_cop2_memory_operand_lwc2_allowed(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            src = root / 'ldv0m.c'
            src.write_text(
                '#include "common.h"\n'
                '#include "gte_macros.h"\n'
                's32 load_z(const void *p) {\n'
                '    s32 z;\n'
                '    gte_ldv0_m(p);\n'
                '    gte_rtv0tr();\n'
                '    gte_stlvnl2(z);\n'
                '    return z;\n'
                '}\n'
            )
            work = root / 'work'
            work.mkdir()
            asm = compile_to_asm(src, '-O2 -G 8', work)
            self.assertIn('lwc2 $0,', asm.read_text())

    def test_unassigned_gte_asm_fails_closed(self):
        # Assembly with .ent/.end assigns GTE blocks to their owning function only.
        with_markers = (
            '#APP\n.include "include/labels.inc"\n#NO_APP\n'
            '\t.ent\tfoo\nfoo:\n#APP\n\tcop2 0x0180001\n#NO_APP\n\t.end\tfoo\n'
            '\t.ent\tbar\nbar:\n\tjr\t$31\n\t.end\tbar\n'
        )
        self.assertEqual(_gte_asm_status(with_markers), ({'foo'}, False))

        # Without .ent/.end markers (e.g. -finhibit-size-directive), fail closed.
        without_markers = (
            '#APP\n.include "include/labels.inc"\n#NO_APP\n'
            'foo:\n#APP\n\tcop2 0x0180001\n#NO_APP\n\tjr\t$31\n'
        )
        self.assertEqual(_gte_asm_status(without_markers), (set(), True))

        # Pure assembly-free output has no GTE functions and no unassigned blocks.
        pure = '#APP\n.include "include/labels.inc"\n#NO_APP\nfoo:\n\tjr\t$31\n'
        self.assertEqual(_gte_asm_status(pure), (set(), False))

    def test_gas_281_restricted_to_library_code(self):
        with tempfile.TemporaryDirectory() as tmp:
            work = Path(tmp)
            asm = work / 'dummy.s'
            asm.write_text('\t.text\nfoo:\n\tjr\t$31\n\tnop\n')
            with self.assertRaisesRegex(ValueError, 'restricted to PsyQ library code'):
                assemble_gas_281_library(asm, 'foo', GAME_END_VRAM - 4, {'foo': GAME_END_VRAM - 4}, work)
            with self.assertRaisesRegex(ValueError, 'does not support named sections or sdata'):
                assemble_gas_281_library(asm, 'foo', GAME_END_VRAM, {'foo': GAME_END_VRAM}, work,
                                         linked_sdata=(0x80089000, 4))


if __name__ == '__main__':
    unittest.main()

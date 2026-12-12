"""Regression tests for hash-verified Sony PsyQ SDK archive object reuse."""
import hashlib
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest

import extract_sdk_obj
import psyq_text_object

ROOT = Path(__file__).resolve().parent.parent
ARCHIVE_DIR = ROOT / 'tools/psyq_lib'


class ExtractSdkObjTests(unittest.TestCase):
    def test_unknown_stem_rejected(self):
        with self.assertRaises(ValueError):
            extract_sdk_obj.extract_verified_elf('libapi_does_not_exist')

    def test_missing_archive_fails_closed(self):
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(FileNotFoundError):
                extract_sdk_obj.extract_verified_elf('libapi_a71', archive_dir=Path(tmp))

    def test_unverified_archive_hash_fails_closed(self):
        with tempfile.TemporaryDirectory() as tmp:
            for stem, archive in [
                ('libapi_a71', 'libapi.lib'),
                ('libgte_mtx_09', 'libgte.lib'),
                ('libgte44_smp_01', '4.4/libgte.lib'),
                ('libsn45_udivmoddi4', '4.5/libsn.lib'),
            ]:
                bad = Path(tmp) / archive
                bad.parent.mkdir(parents=True, exist_ok=True)
                bad.write_bytes(b'LIB\x01corrupted-archive-data')
                with self.subTest(stem=stem), self.assertRaisesRegex(ValueError, f'unverified {archive} SHA-256'):
                    extract_sdk_obj.extract_verified_elf(stem, archive_path=bad)
        # Cross-version guards: passing 4.7 libgte.lib/libsn.lib for 4.4/4.5 members must fail closed.
        lib47 = ARCHIVE_DIR / 'libgte.lib'
        if lib47.is_file():
            with self.assertRaisesRegex(ValueError, 'unverified 4.4/libgte.lib SHA-256'):
                extract_sdk_obj.extract_verified_elf('libgte44_smp_01', archive_path=lib47)
        libsn47 = ARCHIVE_DIR / 'libsn.lib'
        if libsn47.is_file():
            with self.assertRaisesRegex(ValueError, 'unverified 4.5/libsn.lib SHA-256'):
                extract_sdk_obj.extract_verified_elf('libsn45_udivmoddi4', archive_path=libsn47)

    def test_multi_function_text_object_preserves_all_symbols_and_aliases(self):
        # Construct a minimal LNK2 object with two .text functions (16 B + 12 B) + 4 B trailing nop pad.
        fn1 = b'\x08\x00\xe0\x03\x00\x00\x00\x00' * 2
        fn2 = b'\x08\x00\xe0\x03\x00\x00\x00\x00\x00\x00\x00\x00'
        pad = b'\x00\x00\x00\x00'
        text = fn1 + fn2 + pad
        lnk = bytearray(b'LNK\x02')
        lnk.extend(bytes([16, 1, 0, 0, 0, 4, 5]) + b'.text')
        lnk.extend(bytes([6, 1, 0]))
        lnk.extend(bytes([2]) + struct.pack('<H', len(text)) + text)
        lnk.extend(bytes([12, 1, 0, 1, 0]) + struct.pack('<I', 0) + bytes([3]) + b'FnA')
        lnk.extend(bytes([12, 2, 0, 1, 0]) + struct.pack('<I', len(fn1)) + bytes([3]) + b'FnB')
        lnk.append(0)

        with self.assertRaises(ValueError):
            psyq_text_object.as_elf(bytes(lnk))

        elf = psyq_text_object.as_elf(
            bytes(lnk),
            symbol_sizes={'FnA': len(fn1), 'FnB': len(fn2)},
            aliases=[('func_8005C07C', 'FnA'), ('func_8005C08C', 'FnB')],
            allow_multi_text_exports=True,
        )
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / 'multi.o'
            out.write_bytes(elf)
            nm = subprocess.run(
                ['mipsel-linux-gnu-nm', '-S', str(out)],
                capture_output=True, text=True, check=True,
            ).stdout.splitlines()
            syms = {parts[-1]: (int(parts[0], 16), int(parts[1], 16), parts[2])
                    for parts in (line.split() for line in nm)}
            self.assertEqual(syms['FnA'], (0, 16, 'T'))
            self.assertEqual(syms['func_8005C07C'], (0, 16, 'T'))
            self.assertEqual(syms['FnB'], (16, 12, 'T'))
            self.assertEqual(syms['func_8005C08C'], (16, 12, 'T'))

    def test_all_registered_receipts_have_zero_strict_credit(self):
        for stem, spec in extract_sdk_obj.SDK_OBJECTS.items():
            for _, row in extract_sdk_obj.load_receipt_rows(spec):
                self.assertEqual(row['strict_credit_from_object'], '0', stem)

    @unittest.skipUnless(
        all((ARCHIVE_DIR / name).is_file() for name in extract_sdk_obj.VERIFIED_ARCHIVES),
        'user-supplied tools/psyq_lib archives not present',
    )
    def test_extract_all_verified_objects(self):
        rom = (ROOT / 'SCUS_942.49').read_bytes()
        base = struct.unpack_from('<I', rom, 0x18)[0]
        with tempfile.TemporaryDirectory() as tmp:
            for stem, spec in extract_sdk_obj.SDK_OBJECTS.items():
                with self.subTest(stem=stem):
                    elf, info = extract_sdk_obj.extract_verified_elf(stem, archive_dir=ARCHIVE_DIR)
                    out = Path(tmp) / f'{stem}.o'
                    out.write_bytes(elf)

                    # Verify ELF symbols and exact function offsets/sizes via nm -S.
                    nm = subprocess.run(
                        ['mipsel-linux-gnu-nm', '-S', str(out)],
                        capture_output=True, text=True, check=True,
                    ).stdout.splitlines()
                    syms = {}
                    undef = []
                    for line in nm:
                        parts = line.split()
                        if parts[0] == 'U':
                            undef.append(parts[1])
                        elif len(parts) == 4:
                            syms[parts[-1]] = (int(parts[0], 16), int(parts[1], 16), parts[2])
                        else:
                            syms[parts[-1]] = (int(parts[0], 16), 0, parts[1])
                    self.assertEqual(sorted(undef), sorted(spec.get('allowed_imports', ())))
                    for fn_info in info['functions']:
                        self.assertEqual(syms[fn_info['symbol']], (fn_info['offset'], fn_info['bytes'], 'T'))
                        if fn_info['alias']:
                            self.assertEqual(syms[fn_info['alias']], (fn_info['offset'], fn_info['bytes'], 'T'))
                    for data_off, data_sym in info['data_symbols']:
                        self.assertEqual(syms[data_sym], (data_off, 0, 'D'))
                    for ro_off, ro_sym in info['rodata_symbols']:
                        self.assertEqual(syms[ro_sym], (ro_off, 0, 'R'))

                    # Verify relocations and linked/unrelocated .text (and .data/.rodata) bytes against retail SCUS_942.49.
                    rel = subprocess.run(
                        ['mipsel-linux-gnu-objdump', '-r', str(out)],
                        capture_output=True, text=True, check=True,
                    ).stdout
                    reloc_lines = [ln for ln in rel.splitlines() if 'R_MIPS_' in ln]
                    self.assertEqual(len(reloc_lines), info['reloc_count'])

                    text_bin = Path(tmp) / f'{stem}.bin'
                    if info['reloc_count'] == 0 and info['data_bytes'] == 0 and info['rodata_bytes'] == 0:
                        subprocess.run(
                            ['mipsel-linux-gnu-objcopy', '-O', 'binary', '--only-section=.text',
                             str(out), str(text_bin)],
                            check=True,
                        )
                    else:
                        linked_elf = Path(tmp) / f'{stem}.elf'
                        if info['rodata_bytes']:
                            ld_script = Path(tmp) / f'{stem}.ld'
                            sec_lines = [f".text {hex(info['address'])} : {{ *(.text) }}"]
                            sec_lines.append(f".rodata {hex(info['rodata_address'])} : {{ *(.rodata) }}")
                            if info['data_bytes']:
                                sec_lines.append(f".data {hex(info['data_address'])} : {{ *(.data) }}")
                            ld_script.write_text('SECTIONS { ' + ' '.join(sec_lines) + ' }\n')
                            ld_cmd = ['mipsel-linux-gnu-ld', '-EL', '-T', str(ld_script),
                                      '-e', info['symbol'], '-o', str(linked_elf), str(out)]
                        else:
                            ld_cmd = ['mipsel-linux-gnu-ld', '-EL', '-Ttext', hex(info['address']),
                                      '-e', info['symbol'], '-o', str(linked_elf), str(out)]
                            if info['data_bytes']:
                                ld_cmd.extend(['-Tdata', hex(info['data_address'])])
                        for imp_name, imp_addr in spec.get('receipt_import_addresses', {}).items():
                            ld_cmd.extend(['--defsym', f'{imp_name}={hex(imp_addr)}'])
                        subprocess.run(ld_cmd, check=True)
                        subprocess.run(
                            ['mipsel-linux-gnu-objcopy', '-O', 'binary', '--only-section=.text',
                             str(linked_elf), str(text_bin)],
                            check=True,
                        )
                        if info['data_bytes']:
                            data_bin = Path(tmp) / f'{stem}.data.bin'
                            subprocess.run(
                                ['mipsel-linux-gnu-objcopy', '-O', 'binary', '--only-section=.data',
                                 str(linked_elf), str(data_bin)],
                                check=True,
                            )
                            data_out = data_bin.read_bytes()
                            self.assertEqual(len(data_out), info['data_bytes'])
                            self.assertEqual(hashlib.sha256(data_out).hexdigest(), info['data_sha256'])
                            data_rom_off = 0x800 + (info['data_address'] - base)
                            self.assertEqual(data_out, rom[data_rom_off:data_rom_off + len(data_out)])
                        if info['rodata_bytes']:
                            ro_bin = Path(tmp) / f'{stem}.rodata.bin'
                            subprocess.run(
                                ['mipsel-linux-gnu-objcopy', '-O', 'binary', '--only-section=.rodata',
                                 str(linked_elf), str(ro_bin)],
                                check=True,
                            )
                            ro_out = ro_bin.read_bytes()
                            self.assertEqual(len(ro_out), info['rodata_bytes'])
                            self.assertEqual(hashlib.sha256(ro_out).hexdigest(), info['rodata_sha256'])
                            ro_rom_off = 0x800 + (info['rodata_address'] - base)
                            self.assertEqual(ro_out, rom[ro_rom_off:ro_rom_off + len(ro_out)])
                    text = text_bin.read_bytes()
                    self.assertEqual(len(text), info['member_text_bytes'])
                    if info['reloc_count'] == 0:
                        self.assertEqual(hashlib.sha256(text).hexdigest(), info['member_text_sha256'])
                    rom_off = 0x800 + (info['address'] - base)
                    self.assertEqual(text, rom[rom_off:rom_off + len(text)])

    @unittest.skipUnless(
        (ARCHIVE_DIR / '4.4/libgte.lib').is_file(),
        'user-supplied PsyQ 4.4 libgte.lib not present',
    )
    def test_msc01_and_msc09_symbolic_sqrt_relocations_across_sign_boundary(self):
        expected_psylink_sha = {
            'libgte44_msc01': '655c37107bb20c0a57c70f430a0ff282b2d94207535d44a56cd2457391e97365',
            'libgte44_msc09': 'ec6aee049f40e5e6384b52195b02d5f54ced01215eb819463aa544487649a0be',
        }
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            for stem, psylink_sha in expected_psylink_sha.items():
                elf, info = extract_sdk_obj.extract_verified_elf(stem, archive_dir=ARCHIVE_DIR)
                obj = tmp / f'{stem}.o'
                obj.write_bytes(elf)
                rel = subprocess.run(
                    ['mipsel-linux-gnu-objdump', '-r', str(obj)],
                    capture_output=True, text=True, check=True,
                ).stdout
                self.assertIn('0000005c R_MIPS_HI16       SQRT', rel)
                self.assertIn('00000064 R_MIPS_LO16       SQRT', rel)

                # Test retail address (must match PSYLINK output SHA-256) and low-half sign boundary.
                for tbl_addr in (0x800817D0, 0x80087FF0, 0x80088000, 0x8008FFFF):
                    out_elf = tmp / f'{stem}_{tbl_addr:08x}.elf'
                    out_bin = tmp / f'{stem}_{tbl_addr:08x}.bin'
                    subprocess.run([
                        'mipsel-linux-gnu-ld', '-EL', '-Ttext', hex(info['address']),
                        '--defsym', f'SQRT={hex(tbl_addr)}', '-e', info['symbol'],
                        '-o', str(out_elf), str(obj),
                    ], check=True)
                    subprocess.run([
                        'mipsel-linux-gnu-objcopy', '-O', 'binary', '--only-section=.text',
                        str(out_elf), str(out_bin),
                    ], check=True)
                    linked = out_bin.read_bytes()
                    hi = ((tbl_addr + 0x8000) >> 16) & 0xffff
                    lo = tbl_addr & 0xffff
                    w5c, = struct.unpack_from('<I', linked, 0x5C)
                    w64, = struct.unpack_from('<I', linked, 0x64)
                    self.assertEqual(w5c, 0x3C0D0000 | hi, (stem, hex(tbl_addr)))
                    self.assertEqual(w64, 0x85AD0000 | lo, (stem, hex(tbl_addr)))
                    if tbl_addr == 0x800817D0:
                        self.assertEqual(hashlib.sha256(linked).hexdigest(), psylink_sha)

    @unittest.skipUnless(
        (ARCHIVE_DIR / '4.4/libgte.lib').is_file(),
        'user-supplied PsyQ 4.4 libgte.lib not present',
    )
    def test_fgo_rotation_symbolic_table_and_jump_relocations(self):
        cases = [
            ('libgte44_fgo_04', '258055e43563df49ac84c6ea67dff8e3846c06d5a2f0e69ccf6b32e5f5ee2d8e',
             [(0x3C, 0x64)], [(0x20, 0x28), (0x48, 0x50)]),
            ('libgte44_fgo_05', '77dff872d9287a656a9bbe43a8045d51a6388e458c219f22dc61dc13e4a20de9',
             [(0x38, 0x64)], [(0x20, 0x28), (0x44, 0x4C)]),
            ('libgte44_fgo_06', 'a7f678ed96444c28441db1bdf4edc2d974d28a154c2f78200dfc9805b2c2efc7',
             [(0x3C, 0x64)], [(0x20, 0x28), (0x48, 0x50)]),
            ('libgte44_fgo_01', 'cbb060ebeb69cbe2dde468da03a71597bc5fd75fe5a3e919e12cb3d99957d1f2',
             [(0x3C, 0x64), (0xA0, 0xCC), (0x12C, 0x160)],
             [(0x20, 0x28), (0x48, 0x50), (0x84, 0x8C), (0xAC, 0xB4), (0x110, 0x118), (0x144, 0x14C)]),
        ]
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            for stem, psylink_sha, jumps, tbl_pairs in cases:
                elf, info = extract_sdk_obj.extract_verified_elf(stem, archive_dir=ARCHIVE_DIR)
                obj = tmp / f'{stem}.o'
                obj.write_bytes(elf)
                rel = subprocess.run(
                    ['mipsel-linux-gnu-objdump', '-r', str(obj)],
                    capture_output=True, text=True, check=True,
                ).stdout
                self.assertIn('R_MIPS_HI16       rcossin_tbl', rel)
                self.assertIn('R_MIPS_LO16       rcossin_tbl', rel)
                self.assertIn(f"R_MIPS_26         {info['symbol']}", rel)

                # Test retail link (must match PSYLINK SHA-256) plus shifted text base & sign-boundary table.
                for test_vram, test_tbl in (
                    (info['address'], 0x80081C60),
                    (0x80071234, 0x80087FF0),
                    (0x80094000, 0x80088000),
                ):
                    out_elf = tmp / f'{stem}_{test_vram:08x}_{test_tbl:08x}.elf'
                    out_bin = tmp / f'{stem}_{test_vram:08x}_{test_tbl:08x}.bin'
                    subprocess.run([
                        'mipsel-linux-gnu-ld', '-EL', '-Ttext', hex(test_vram),
                        '--defsym', f'rcossin_tbl={hex(test_tbl)}', '-e', info['symbol'],
                        '-o', str(out_elf), str(obj),
                    ], check=True)
                    subprocess.run([
                        'mipsel-linux-gnu-objcopy', '-O', 'binary', '--only-section=.text',
                        str(out_elf), str(out_bin),
                    ], check=True)
                    linked = out_bin.read_bytes()
                    for jpos, joff in jumps:
                        w, = struct.unpack_from('<I', linked, jpos)
                        self.assertEqual(w, 0x08000000 | (((test_vram + joff) >> 2) & 0x03ffffff))
                    hi = ((test_tbl + 0x8000) >> 16) & 0xffff
                    lo = test_tbl & 0xffff
                    for hpos, lpos in tbl_pairs:
                        wh, = struct.unpack_from('<I', linked, hpos)
                        wl, = struct.unpack_from('<I', linked, lpos)
                        self.assertEqual(wh, 0x3C190000 | hi)
                        self.assertEqual(wl, 0x8F390000 | lo)
                    if test_vram == info['address'] and test_tbl == 0x80081C60:
                        self.assertEqual(hashlib.sha256(linked).hexdigest(), psylink_sha)

    @unittest.skipUnless(
        (ARCHIVE_DIR / '4.4/libgte.lib').is_file(),
        'user-supplied PsyQ 4.4 libgte.lib not present',
    )
    def test_ratan_and_mtx_006_shifted_text_data_and_printf_relocations(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)

            # RATAN: ratan2 + 2,064 B .data (ratan_tbl / D_80085C60), 3 R_MIPS_26 + 4 .data HI16/LO16.
            ratan_elf, ratan_info = extract_sdk_obj.extract_verified_elf('libgte44_ratan', archive_dir=ARCHIVE_DIR)
            ratan_obj = tmp / 'libgte44_ratan.o'
            ratan_obj.write_bytes(ratan_elf)
            ratan_rel = subprocess.run(
                ['mipsel-linux-gnu-objdump', '-r', str(ratan_obj)],
                capture_output=True, text=True, check=True,
            ).stdout
            self.assertIn('R_MIPS_26         ratan2', ratan_rel)
            self.assertIn('R_MIPS_HI16       .data', ratan_rel)
            self.assertIn('R_MIPS_LO16       .data', ratan_rel)

            ratan_jumps = [(0x78, 0xB4), (0xC0, 0x150), (0x100, 0x13C)]
            ratan_data_pairs = [(0xB4, 0xBC), (0x13C, 0x144)]
            for text_addr, data_addr in (
                (0x8005CBAC, 0x80085C60),
                (0x80071230, 0x80087FF0),
                (0x80094000, 0x80088000),
            ):
                out_elf = tmp / f'ratan_{text_addr:08x}_{data_addr:08x}.elf'
                out_bin = tmp / f'ratan_{text_addr:08x}_{data_addr:08x}.bin'
                subprocess.run([
                    'mipsel-linux-gnu-ld', '-EL', '-Ttext', hex(text_addr), '-Tdata', hex(data_addr),
                    '-e', 'ratan2', '-o', str(out_elf), str(ratan_obj),
                ], check=True)
                subprocess.run([
                    'mipsel-linux-gnu-objcopy', '-O', 'binary', '--only-section=.text',
                    str(out_elf), str(out_bin),
                ], check=True)
                linked = out_bin.read_bytes()
                for jpos, joff in ratan_jumps:
                    w, = struct.unpack_from('<I', linked, jpos)
                    self.assertEqual(w, 0x08000000 | (((text_addr + joff) >> 2) & 0x03ffffff))
                hi = ((data_addr + 0x8000) >> 16) & 0xffff
                lo = data_addr & 0xffff
                for hpos, lpos in ratan_data_pairs:
                    wh, = struct.unpack_from('<I', linked, hpos)
                    wl, = struct.unpack_from('<I', linked, lpos)
                    self.assertEqual(wh, 0x3C030000 | hi)
                    self.assertEqual(wl, 0x84630000 | lo)
                if (text_addr, data_addr) == (0x8005CBAC, 0x80085C60):
                    self.assertEqual(
                        hashlib.sha256(linked).hexdigest(),
                        'f2393a01ce5866f8567e0cfa90971a537b03075c9c4a80615fec47877c61392d',
                    )

            # MTX_006: PushMatrix + PopMatrix + 784 B .data, 2 R_MIPS_26 printf + 24 .data HI16/LO16.
            mtx_elf, _ = extract_sdk_obj.extract_verified_elf('libgte44_mtx_006', archive_dir=ARCHIVE_DIR)
            mtx_obj = tmp / 'libgte44_mtx_006.o'
            mtx_obj.write_bytes(mtx_elf)
            mtx_rel = subprocess.run(
                ['mipsel-linux-gnu-objdump', '-r', str(mtx_obj)],
                capture_output=True, text=True, check=True,
            ).stdout
            self.assertIn('00000024 R_MIPS_26         printf', mtx_rel)
            self.assertIn('000000c4 R_MIPS_26         printf', mtx_rel)
            self.assertIn('R_MIPS_HI16       .data', mtx_rel)
            self.assertIn('R_MIPS_LO16       .data', mtx_rel)

            mtx_data_pairs = [
                (0x00, 0x04, 0x00C, 0x3C0E0000, 0x8DCE0000),
                (0x18, 0x1C, 0x000, 0x3C010000, 0xAC3F0000),
                (0x20, 0x28, 0x290, 0x3C040000, 0x24840000),
                (0x2C, 0x30, 0x000, 0x3C1F0000, 0x8FFF0000),
                (0x40, 0x44, 0x010, 0x3C0F0000, 0x25EF0000),
                (0x94, 0x98, 0x00C, 0x3C010000, 0xAC2E0000),
                (0xA4, 0xA8, 0x00C, 0x3C0E0000, 0x8DCE0000),
                (0xB8, 0xBC, 0x000, 0x3C010000, 0xAC3F0000),
                (0xC0, 0xC8, 0x2C1, 0x3C040000, 0x24840000),
                (0xCC, 0xD0, 0x000, 0x3C1F0000, 0x8FFF0000),
                (0xE4, 0xE8, 0x00C, 0x3C010000, 0xAC2E0000),
                (0xEC, 0xF0, 0x010, 0x3C0F0000, 0x25EF0000),
            ]
            # Include shifted .data bases (0x80087FF8, 0x80087D50) where offsets inside .data straddle 0x8000.
            for text_addr, data_addr, printf_addr in (
                (0x8005B71C, 0x80081950, 0x8005A4EC),
                (0x80071230, 0x80087FF8, 0x80064320),
                (0x80094000, 0x80087D50, 0x80081234),
                (0x80098000, 0x80088000, 0x80050000),
            ):
                out_elf = tmp / f'mtx_{text_addr:08x}_{data_addr:08x}.elf'
                out_bin = tmp / f'mtx_{text_addr:08x}_{data_addr:08x}.bin'
                subprocess.run([
                    'mipsel-linux-gnu-ld', '-EL', '-Ttext', hex(text_addr), '-Tdata', hex(data_addr),
                    '--defsym', f'printf={hex(printf_addr)}', '-e', 'PushMatrix',
                    '-o', str(out_elf), str(mtx_obj),
                ], check=True)
                subprocess.run([
                    'mipsel-linux-gnu-objcopy', '-O', 'binary', '--only-section=.text',
                    str(out_elf), str(out_bin),
                ], check=True)
                linked = out_bin.read_bytes()
                for jpos in (0x24, 0xC4):
                    w, = struct.unpack_from('<I', linked, jpos)
                    self.assertEqual(w, 0x0C000000 | ((printf_addr >> 2) & 0x03ffffff))
                for hpos, lpos, doff, hop, lop in mtx_data_pairs:
                    target = data_addr + doff
                    hi = ((target + 0x8000) >> 16) & 0xffff
                    lo = target & 0xffff
                    wh, = struct.unpack_from('<I', linked, hpos)
                    wl, = struct.unpack_from('<I', linked, lpos)
                    self.assertEqual(wh, hop | hi, (hex(data_addr), hex(doff)))
                    self.assertEqual(wl, lop | lo, (hex(data_addr), hex(doff)))
                if (text_addr, data_addr, printf_addr) == (0x8005B71C, 0x80081950, 0x8005A4EC):
                    self.assertEqual(
                        hashlib.sha256(linked).hexdigest(),
                        '7bb6b731a287d9a38d1faa94cc65610238e9bf689c7f6dfa940c70e81599d2c7',
                    )

    @unittest.skipUnless(
        (ARCHIVE_DIR / 'libc2.lib').is_file(),
        'user-supplied LIBC2.LIB not present',
    )
    def test_libc2_prnt_shifted_text_rodata_jtbl_and_import_relocations(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            elf, info = extract_sdk_obj.extract_verified_elf('libc2_prnt', archive_dir=ARCHIVE_DIR)
            obj = tmp / 'libc2_prnt.o'
            obj.write_bytes(elf)

            rel = subprocess.run(
                ['mipsel-linux-gnu-objdump', '-r', str(obj)],
                capture_output=True, text=True, check=True,
            ).stdout
            jtbl_relocs = [ln for ln in rel.splitlines() if 'R_MIPS_32' in ln and 'prnt' in ln]
            self.assertEqual(len(jtbl_relocs), 121)
            self.assertIn('R_MIPS_HI16       .rodata', rel)
            self.assertIn('R_MIPS_LO16       .rodata', rel)
            self.assertIn('R_MIPS_HI16       _ctype_', rel)
            self.assertIn('R_MIPS_LO16       _ctype_', rel)
            for callee in ('memchr', 'strlen', '_putchar', '_putchar_flash'):
                self.assertIn(f'R_MIPS_26         {callee}', rel)

            rodata_pairs = [
                (0x040, 0x044, 0x000, 0x3C070000, 0x24E70000),
                (0x094, 0x09C, 0x030, 0x3C010000, 0x8C220000),
                (0x2F0, 0x2F4, 0x014, 0x3C120000, 0x26520000),
                (0x374, 0x378, 0x01C, 0x3C070000, 0x24E70000),
                (0x428, 0x42C, 0x000, 0x3C070000, 0x24E70000),
            ]
            ctype_pairs = [
                (0x120, 0x128, 0x3C020000, 0x90420000),
                (0x1B4, 0x1BC, 0x3C010000, 0x90220000),
            ]
            callee_sites = [
                (0x304, 'memchr'),
                (0x328, 'strlen'),
                (0x4C4, '_putchar'),
                (0x630, '_putchar_flash'),
                (0x654, '_putchar'),
            ]

            retail_jtbl_offsets = None
            cases = [
                (0x8005A52C, 0x80088CC0, {
                    '_ctype_': 0x80080D50, 'memchr': 0x8005663C, 'strlen': 0x8005692C,
                    '_putchar': 0x8005ABCC, '_putchar_flash': 0x8005ACC8,
                }),
                # .rodata straddles 0x8000 between strings (+0x000..+0x01C) and jtbl (+0x030);
                # _ctype_ + 1 crosses 0x80087FFF -> 0x80088000 sign boundary.
                (0x80071230, 0x80087FE0, {
                    '_ctype_': 0x80087FFF, 'memchr': 0x80061100, 'strlen': 0x80062204,
                    '_putchar': 0x80063308, '_putchar_flash': 0x8006440C,
                }),
                (0x80094000, 0x80088000, {
                    '_ctype_': 0x80087FFE, 'memchr': 0x80050010, 'strlen': 0x80050020,
                    '_putchar': 0x80081110, '_putchar_flash': 0x80082220,
                }),
            ]
            for text_addr, ro_addr, syms in cases:
                ld_script = tmp / f'prnt_{text_addr:08x}.ld'
                ld_script.write_text(
                    f'SECTIONS {{ .text 0x{text_addr:x} : {{ *(.text) }} '
                    f'.rodata 0x{ro_addr:x} : {{ *(.rodata) }} }}\n'
                )
                out_elf = tmp / f'prnt_{text_addr:08x}.elf'
                out_text = tmp / f'prnt_{text_addr:08x}.text'
                out_ro = tmp / f'prnt_{text_addr:08x}.rodata'
                cmd = ['mipsel-linux-gnu-ld', '-EL', '-T', str(ld_script), '-e', 'prnt',
                       '-o', str(out_elf), str(obj)]
                for name, addr in syms.items():
                    cmd.extend(['--defsym', f'{name}=0x{addr:x}'])
                subprocess.run(cmd, check=True)
                subprocess.run(['mipsel-linux-gnu-objcopy', '-O', 'binary', '--only-section=.text',
                                str(out_elf), str(out_text)], check=True)
                subprocess.run(['mipsel-linux-gnu-objcopy', '-O', 'binary', '--only-section=.rodata',
                                str(out_elf), str(out_ro)], check=True)
                linked_text = out_text.read_bytes()
                linked_ro = out_ro.read_bytes()

                # Verify all 121 jump-table entries target the exact same .text offsets.
                entries = struct.unpack_from('<121I', linked_ro, 0x30)
                offsets = [entry - text_addr for entry in entries]
                for off in offsets:
                    self.assertTrue(0 <= off < 1684 and off % 4 == 0)
                if retail_jtbl_offsets is None:
                    retail_jtbl_offsets = offsets
                    self.assertEqual(
                        hashlib.sha256(linked_text).hexdigest(),
                        '071a0412ac854b5b0c5ae1d7ef0d484109944ff738e7d001f040e36ee5fa7caa',
                    )
                    self.assertEqual(
                        hashlib.sha256(linked_ro).hexdigest(),
                        '48605e26bf1ac9270edb10ff653ff8d7f26b273fb5c69cf16beb6f6000d83080',
                    )
                else:
                    self.assertEqual(offsets, retail_jtbl_offsets)

                # Verify .rodata HI16/LO16 pairs, _ctype_+1 HI16/LO16 pairs, and imported jal sites.
                for hpos, lpos, roff, hop, lop in rodata_pairs:
                    target = ro_addr + roff
                    hi = ((target + 0x8000) >> 16) & 0xffff
                    lo = target & 0xffff
                    wh, = struct.unpack_from('<I', linked_text, hpos)
                    wl, = struct.unpack_from('<I', linked_text, lpos)
                    self.assertEqual(wh, hop | hi, (hex(ro_addr), hex(roff)))
                    self.assertEqual(wl, lop | lo, (hex(ro_addr), hex(roff)))
                ct_target = syms['_ctype_'] + 1
                ct_hi = ((ct_target + 0x8000) >> 16) & 0xffff
                ct_lo = ct_target & 0xffff
                for hpos, lpos, hop, lop in ctype_pairs:
                    wh, = struct.unpack_from('<I', linked_text, hpos)
                    wl, = struct.unpack_from('<I', linked_text, lpos)
                    self.assertEqual(wh, hop | ct_hi, hex(syms['_ctype_']))
                    self.assertEqual(wl, lop | ct_lo, hex(syms['_ctype_']))
                for jpos, callee in callee_sites:
                    w, = struct.unpack_from('<I', linked_text, jpos)
                    self.assertEqual(w, 0x0C000000 | ((syms[callee] >> 2) & 0x03ffffff))

    @unittest.skipUnless(
        (ARCHIVE_DIR / '4.5/libsn.lib').is_file(),
        'user-supplied PsyQ 4.5 libsn.lib not present',
    )
    def test_libsn45_udivmoddi4_shifted_text_and_rodata_relocations(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            elf, info = extract_sdk_obj.extract_verified_elf('libsn45_udivmoddi4', archive_dir=ARCHIVE_DIR)
            obj = tmp / 'libsn45_udivmoddi4.o'
            obj.write_bytes(elf)

            rel = subprocess.run(
                ['mipsel-linux-gnu-objdump', '-r', str(obj)],
                capture_output=True, text=True, check=True,
            ).stdout
            self.assertEqual(len([ln for ln in rel.splitlines() if 'R_MIPS_26' in ln and '__udivmoddi4' in ln]), 9)
            self.assertEqual(len([ln for ln in rel.splitlines() if 'R_MIPS_HI16' in ln and '.rodata' in ln]), 3)
            self.assertEqual(len([ln for ln in rel.splitlines() if 'R_MIPS_LO16' in ln and '.rodata' in ln]), 3)

            jumps = [
                (0x040, 0x060), (0x168, 0x3B4), (0x1A8, 0x1C8), (0x1F8, 0x2E4),
                (0x3BC, 0x5E4), (0x3DC, 0x5E4), (0x3FC, 0x41C), (0x470, 0x47C), (0x488, 0x5E4),
            ]
            ro_pairs = [(0x064, 0x068), (0x1CC, 0x1D0), (0x420, 0x424)]
            for text_addr, ro_addr in (
                (0x80062544, 0x80089340),
                (0x80071230, 0x80087FF0),
                (0x80094000, 0x80088000),
            ):
                ld_script = tmp / f'udiv_{text_addr:08x}.ld'
                ld_script.write_text(
                    f'SECTIONS {{ .text 0x{text_addr:x} : {{ *(.text) }} '
                    f'.rodata 0x{ro_addr:x} : {{ *(.rodata) }} }}\n'
                )
                out_elf = tmp / f'udiv_{text_addr:08x}.elf'
                out_text = tmp / f'udiv_{text_addr:08x}.text'
                out_ro = tmp / f'udiv_{text_addr:08x}.rodata'
                subprocess.run([
                    'mipsel-linux-gnu-ld', '-EL', '-T', str(ld_script), '-e', '__udivmoddi4',
                    '-o', str(out_elf), str(obj),
                ], check=True)
                subprocess.run(['mipsel-linux-gnu-objcopy', '-O', 'binary', '--only-section=.text',
                                str(out_elf), str(out_text)], check=True)
                subprocess.run(['mipsel-linux-gnu-objcopy', '-O', 'binary', '--only-section=.rodata',
                                str(out_elf), str(out_ro)], check=True)
                linked_text = out_text.read_bytes()
                linked_ro = out_ro.read_bytes()
                self.assertEqual(
                    hashlib.sha256(linked_ro).hexdigest(),
                    '14a5d850c255623f9472e3c650abce0c78d32f0276b315b3a276a0462d97a1ac',
                )
                for jpos, joff in jumps:
                    w, = struct.unpack_from('<I', linked_text, jpos)
                    self.assertEqual(w, 0x08000000 | (((text_addr + joff) >> 2) & 0x03ffffff))
                hi = ((ro_addr + 0x8000) >> 16) & 0xffff
                lo = ro_addr & 0xffff
                for hpos, lpos in ro_pairs:
                    wh, = struct.unpack_from('<I', linked_text, hpos)
                    wl, = struct.unpack_from('<I', linked_text, lpos)
                    self.assertEqual(wh, 0x3C010000 | hi)
                    self.assertEqual(wl, 0x24210000 | lo)
                if (text_addr, ro_addr) == (0x80062544, 0x80089340):
                    self.assertEqual(
                        hashlib.sha256(linked_text).hexdigest(),
                        'a4823df8b7124c6015d9367c34070bc664ce5895d7920b5f3611316a1a7f24b6',
                    )


if __name__ == '__main__':
    unittest.main()

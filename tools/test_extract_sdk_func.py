"""Regression and relocation-proof tests for verified function-level SDK reuse (`sdkfunc`)."""
import hashlib
from pathlib import Path
import re
import struct
import subprocess
import tempfile
import unittest

import extract_sdk_func
import verify_sdk_text

ROOT = Path(__file__).resolve().parent.parent
ARCHIVE_DIR = ROOT / 'tools/psyq_lib'
WIBO = ROOT / 'tools/psyq_real/wibo'
PSYLINK_CANDIDATES = tuple(ROOT / 'tools/psyq_real' / version / 'PSYLINK.EXE'
                           for version in ('4.5', '4.4'))


def _find_psylink():
    if not WIBO.is_file():
        return None
    for cand in PSYLINK_CANDIDATES:
        if cand.is_file():
            return cand
    return None


def _psylink_member_text(archive_path, member_name, text_addr, sections, symbols):
    """Link a complete LNK2 member with stock Sony PSYLINK at arbitrary addresses."""
    psylink = _find_psylink()
    if psylink is None:
        return None
    lnk = verify_sdk_text.read_member(archive_path, member_name)
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        (tmp / 'member.obj').write_bytes(lnk)
        lines = [
            f'text group org({hex(text_addr)})',
            ' section .text,text',
        ]
        for idx, (sec_name, addr) in enumerate(sections.items()):
            lines.append(f'g{idx} group org({hex(addr)})')
            lines.append(f' section {sec_name},g{idx}')
        for sym_name, addr in symbols.items():
            lines.append(f'{sym_name} equ {hex(addr)}')
        lines.append(' include member.obj')
        (tmp / 'link.lnk').write_text('\n'.join(lines) + '\n')
        subprocess.run(
            [str(WIBO), str(psylink), '/m', '@link.lnk,out.cpe,,out.map'],
            cwd=tmp,
            capture_output=True,
            text=True,
            check=True,
        )
        map_text = (tmp / 'out.map').read_text(errors='replace')
        m = re.search(
            r'^\s*([0-9A-Fa-f]+)\s+([0-9A-Fa-f]+)\s+([0-9A-Fa-f]+)\s+[0-9A-Fa-f]+\s+TEXT\s+\.TEXT\b',
            map_text,
            re.M | re.I,
        )
        if not m:
            raise AssertionError(f'missing .text section in PSYLINK map:\n{map_text}')
        sec_addr = int(m.group(1), 16)
        sec_size = int(m.group(3), 16)
        assert sec_addr == text_addr
        cpe = (tmp / 'out.cpe').read_bytes()
        assert cpe[:4] == b'CPE\x01'
        pos = 4
        chunks = {}
        while pos < len(cpe):
            kind = cpe[pos]
            pos += 1
            if kind == 0:
                break
            if kind == 1:
                addr, length = struct.unpack_from('<II', cpe, pos)
                pos += 8
                chunks[addr] = cpe[pos : pos + length]
                pos += length
            elif kind == 3:
                pos += 6
            elif kind == 8:
                pos += 1
            else:
                raise AssertionError(f'unexpected CPE chunk {kind}')
        out = bytearray(sec_size)
        for addr, chunk in chunks.items():
            if text_addr <= addr < text_addr + sec_size:
                end = min(len(chunk), text_addr + sec_size - addr)
                out[addr - text_addr : addr - text_addr + end] = chunk[:end]
        return bytes(out)


def _gnu_link_text(elf_bytes, text_addr, entry_sym, symbols):
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        obj = tmp / 'fn.o'
        obj.write_bytes(elf_bytes)
        out_elf = tmp / 'fn.elf'
        out_bin = tmp / 'fn.bin'
        cmd = [
            'mipsel-linux-gnu-ld', '-EL',
            '-Ttext', hex(text_addr),
            '-e', entry_sym,
            '-o', str(out_elf),
            str(obj),
        ]
        for sym_name, addr in symbols.items():
            cmd.extend(['--defsym', f'{sym_name}={hex(addr)}'])
        subprocess.run(cmd, check=True)
        subprocess.run(
            ['mipsel-linux-gnu-objcopy', '-O', 'binary', '--only-section=.text', str(out_elf), str(out_bin)],
            check=True,
        )
        return out_bin.read_bytes()


class ExtractSdkFuncTests(unittest.TestCase):
    def test_unknown_stem_rejected(self):
        with self.assertRaises(ValueError):
            extract_sdk_func.extract_verified_func_elf('libcd_does_not_exist')

    def test_missing_archive_fails_closed(self):
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(FileNotFoundError):
                extract_sdk_func.extract_verified_func_elf('libcd_toc_cdgettoc2', archive_dir=Path(tmp))

    def test_corrupted_archive_hash_fails_closed(self):
        with tempfile.TemporaryDirectory() as tmp:
            bad = Path(tmp) / 'libcd.lib'
            bad.write_bytes(b'LIB\x01corrupted-archive')
            with self.assertRaisesRegex(ValueError, 'unverified libcd.lib SHA-256'):
                extract_sdk_func.extract_verified_func_elf('libcd_toc_cdgettoc2', archive_path=bad)

    def test_all_registered_receipts_have_zero_strict_credit(self):
        for stem, spec in extract_sdk_func.SDK_FUNCS.items():
            row = extract_sdk_func.load_receipt_row(stem, spec)
            self.assertEqual(row['strict_credit_from_func'], '0', stem)

    def test_synthetic_slice_boundary_and_relocation_checks(self):
        # Construct a 2-function LNK2 member: FnA (8B @ 0x0) + FnB (20B @ 0x8) + 4B pad.
        # FnB has an internal jump at +0x0 -> FnB+0xC (member+0x14) and ends with jr $ra + nop.
        fn_a = struct.pack('<II', 0x03E00008, 0x00000000)
        fn_b = struct.pack('<IIIII', 0x08000005, 0x00000000, 0x00000000, 0x03E00008, 0x00000000)
        pad = struct.pack('<I', 0x00000000)
        text = fn_a + fn_b + pad

        lnk = bytearray(b'LNK\x02')
        lnk.extend(bytes([16, 1, 0, 0, 0, 4, 5]) + b'.text')
        lnk.extend(bytes([6, 1, 0]))
        lnk.extend(bytes([2]) + struct.pack('<H', len(text)) + text)
        # Patch at .text+0x8 (FnB+0x0), kind 74 (R_MIPS_26), expr: SEC(.text) + 0x14 (FnB+0xC)
        expr = bytes([44, 4, 1, 0, 0]) + struct.pack('<I', 0x14)
        lnk.extend(bytes([10, 74]) + struct.pack('<H', 0x8) + expr)
        lnk.extend(bytes([12, 1, 0, 1, 0]) + struct.pack('<I', 0x0) + bytes([3]) + b'FnA')
        lnk.extend(bytes([12, 2, 0, 1, 0]) + struct.pack('<I', 0x8) + bytes([3]) + b'FnB')
        lnk.append(0)

        # Overlapping export inside slice must fail closed.
        with self.assertRaisesRegex(ValueError, 'unexpected LNK2 export'):
            extract_sdk_func.slice_function_to_elf(
                bytes(lnk), sdk_symbol='FnA', text_offset=0, fn_bytes=28, exported_in_lnk=True
            )
        # Missing jr $ra tail must fail closed.
        with self.assertRaisesRegex(ValueError, 'expected jr \\$ra'):
            extract_sdk_func.slice_function_to_elf(
                bytes(lnk), sdk_symbol='FnB', text_offset=8, fn_bytes=12, exported_in_lnk=True
            )
        # Valid slice rebases internal R_MIPS_26 from member+0x14 to FnB+0xC.
        elf, rel_cnt = extract_sdk_func.slice_function_to_elf(
            bytes(lnk), sdk_symbol='FnB', tm3_function='func_80070008',
            text_offset=8, fn_bytes=20, exported_in_lnk=True,
        )
        self.assertEqual(rel_cnt, 1)
        for base_addr in (0x80070008, 0x80091234):
            linked = _gnu_link_text(elf, base_addr, 'FnB', {})
            w0, = struct.unpack_from('<I', linked, 0)
            self.assertEqual(w0, 0x08000000 | (((base_addr + 0xC) >> 2) & 0x03FFFFFF))

    @unittest.skipUnless(
        (ARCHIVE_DIR / 'libcd.lib').is_file(),
        'user-supplied tools/psyq_lib/libcd.lib not present',
    )
    def test_cdgettoc2_pilot_relocation_and_psylink_equivalence(self):
        elf, info = extract_sdk_func.extract_verified_func_elf('libcd_toc_cdgettoc2', archive_dir=ARCHIVE_DIR)
        self.assertEqual(info['bytes'], 548)
        self.assertEqual(info['reloc_count'], 22)

        with tempfile.TemporaryDirectory() as tmp:
            obj = Path(tmp) / 'libcd_toc_cdgettoc2.o'
            obj.write_bytes(elf)
            # Confirm ELF contains ONLY .text (no .data/.rodata/.bss) and exact symbols/extent.
            sec_out = subprocess.run(
                ['mipsel-linux-gnu-readelf', '-S', '-W', str(obj)],
                capture_output=True, text=True, check=True,
            ).stdout
            self.assertIn('.text', sec_out)
            self.assertNotIn('.rodata', sec_out)
            self.assertNotIn('.data', sec_out)
            self.assertNotIn('.bss', sec_out)

            nm_out = subprocess.run(
                ['mipsel-linux-gnu-nm', '-S', str(obj)],
                capture_output=True, text=True, check=True,
            ).stdout.splitlines()
            defined = {}
            undef = []
            for line in nm_out:
                parts = line.split()
                if parts[0] == 'U':
                    undef.append(parts[1])
                else:
                    defined[parts[-1]] = (int(parts[0], 16), int(parts[1], 16), parts[2])
            self.assertEqual(defined, {
                'CdGetToc2': (0, 548, 'T'),
                'func_8005CE30': (0, 548, 'T'),
            })
            self.assertEqual(sorted(undef), sorted([
                'CD_debug', 'CdControlB', 'CdSyncCallback', 'printf', 'D_80088EE0',
            ]))

            rel_out = subprocess.run(
                ['mipsel-linux-gnu-objdump', '-r', str(obj)],
                capture_output=True, text=True, check=True,
            ).stdout
            rel_lines = [ln for ln in rel_out.splitlines() if 'R_MIPS_' in ln]
            self.assertEqual(len(rel_lines), 22)

        # Test retail layout, shifted layout, and HI16/LO16 low-half sign-boundary crossings.
        # At rdata_base = 0x80087FF0:
        #   D_80088EE0 (+0x00) = 0x80087FF0 -> lo = +0x7FF0 (NO carry -> hi = 0x8008)
        #   D_80088EF0 (+0x10) = 0x80088000 -> lo = -0x8000 (CARRY!   -> hi = 0x8009)
        #   D_80088F0C (+0x2C) = 0x8008801C -> lo = -0x7FE4 (CARRY!   -> hi = 0x8009)
        cases = [
            # (label, member_text_addr, rdata_addr, CD_debug, CdControlB, CdSyncCallback, printf_addr)
            ('retail', 0x8005CE0C, 0x80088EE0, 0x80086504, 0x8005D588, 0x8005D2F0, 0x8005A4EC),
            ('shifted', 0x80071210, 0x80091400, 0x80092344, 0x80074000, 0x80073800, 0x80072000),
            ('sign_boundary_carry', 0x80067FE0, 0x80087FF0, 0x80088000, 0x80069000, 0x80068800, 0x8006A000),
            ('sign_boundary_nocarry', 0x80068100, 0x80087FD0, 0x80087FFC, 0x8006B000, 0x8006B400, 0x8006B800),
        ]

        rom = (ROOT / 'SCUS_942.49').read_bytes()
        rom_base = struct.unpack_from('<I', rom, 0x18)[0]

        for label, member_addr, rdata_addr, cd_debug, cd_ctrl, cd_sync, printf_addr in cases:
            with self.subTest(case=label):
                fn_addr = member_addr + 0x24
                gnu_syms = {
                    'CD_debug': cd_debug,
                    'CdControlB': cd_ctrl,
                    'CdSyncCallback': cd_sync,
                    'printf': printf_addr,
                    'D_80088EE0': rdata_addr,
                }
                linked = _gnu_link_text(elf, fn_addr, 'CdGetToc2', gnu_syms)
                self.assertEqual(len(linked), 548)

                # Verify HI16/LO16 carry arithmetic explicitly for CD_debug and all 3 .rdata strings.
                def check_hl(hpos, lpos, target_addr, hop, lop):
                    hi = ((target_addr + 0x8000) >> 16) & 0xFFFF
                    lo = target_addr & 0xFFFF
                    wh, = struct.unpack_from('<I', linked, hpos)
                    wl, = struct.unpack_from('<I', linked, lpos)
                    self.assertEqual(wh, hop | hi, (label, hex(hpos), hex(target_addr)))
                    self.assertEqual(wl, lop | lo, (label, hex(lpos), hex(target_addr)))

                for hpos, lpos in ((0x8C, 0x90), (0x174, 0x178), (0x1D0, 0x1D4)):
                    check_hl(hpos, lpos, cd_debug, 0x3C020000, 0x8C420000)
                check_hl(0xA4, 0xA8, rdata_addr + 0x00, 0x3C040000, 0x24840000)
                check_hl(0x198, 0x19C, rdata_addr + 0x10, 0x3C040000, 0x24840000)
                check_hl(0x1E4, 0x1EC, rdata_addr + 0x2C, 0x3C040000, 0x24840000)

                # Verify internal R_MIPS_26 jump at +0x1C8 -> fn_addr + 0x1FC.
                wj, = struct.unpack_from('<I', linked, 0x1C8)
                self.assertEqual(wj, 0x08000000 | (((fn_addr + 0x1FC) >> 2) & 0x03FFFFFF))

                # Compare byte-for-byte against stock Sony PSYLINK linking the complete TOC member!
                psylink_text = _psylink_member_text(
                    ARCHIVE_DIR / 'libcd.lib',
                    'TOC',
                    member_addr,
                    {'.rdata': rdata_addr},
                    {
                        'CD_debug': cd_debug,
                        'CdControlB': cd_ctrl,
                        'CdSyncCallback': cd_sync,
                        'printf': printf_addr,
                    },
                )
                if psylink_text is not None:
                    self.assertEqual(linked, psylink_text[0x24 : 0x24 + 548], f'PSYLINK mismatch ({label})')

                if label == 'retail':
                    self.assertEqual(hashlib.sha256(linked).hexdigest(), info['function_sha256'])
                    rom_off = 0x800 + (0x8005CE30 - rom_base)
                    self.assertEqual(linked, rom[rom_off : rom_off + 548])

    @unittest.skipUnless(
        (ARCHIVE_DIR / '4.4/libcd.lib').is_file(),
        'user-supplied tools/psyq_lib/4.4/libcd.lib not present',
    )
    def test_libcd44_bios_cd_cw_and_cd_init_relocation_and_psylink_equivalence(self):
        rom = (ROOT / 'SCUS_942.49').read_bytes()
        rom_base = struct.unpack_from('<I', rom, 0x18)[0]

        # Cross-version guard: passing 4.7 libcd.lib for 4.4 BIOS must fail closed.
        lib47 = ARCHIVE_DIR / 'libcd.lib'
        if lib47.is_file():
            with self.assertRaisesRegex(ValueError, 'unverified 4.4/libcd.lib SHA-256'):
                extract_sdk_func.extract_verified_func_elf('libcd44_bios_cd_cw', archive_path=lib47)

        for stem in ('libcd44_bios_cd_cw', 'libcd44_bios_cd_init'):
            elf, info = extract_sdk_func.extract_verified_func_elf(stem, archive_dir=ARCHIVE_DIR)
            spec = extract_sdk_func.SDK_FUNCS[stem]
            text_off = spec['text_offset']
            fn_bytes = spec['bytes']

            # 1. Compare GNU-linked slice against stock Sony PSYLINK linking complete 4.4 BIOS member
            #    at retail-like, shifted, and HI16/LO16 low-half sign-boundary section origins!
            for label, mtext, mrdata, mdata, mbss, imp_base in (
                ('member_base', 0x8005D8FC, 0x80088F50, 0x800864F4, 0x800D8208, 0x8005A000),
                ('shifted', 0x80071000, 0x80091200, 0x80092400, 0x800E1000, 0x8007A000),
                ('sign_boundary', 0x80067F00, 0x80087E00, 0x80087FE0, 0x800D7FF0, 0x8006C000),
            ):
                with self.subTest(stem=stem, case=label):
                    psylink_imps = {
                        'CheckCallback': imp_base + 0x100,
                        'InterruptCallback': imp_base + 0x200,
                        'ResetCallback': imp_base + 0x300,
                        'VSync': imp_base + 0x400,
                        'printf': imp_base + 0x500,
                        'puts': imp_base + 0x600,
                    }
                    sec_bases = {'.text': mtext, '.rdata': mrdata, '.data': mdata, '.bss': mbss}
                    gnu_syms = dict(psylink_imps)
                    for (sec_nm, sec_off), (sym_nm, sym_add) in spec['section_refs'].items():
                        gnu_syms[sym_nm] = sec_bases[sec_nm] + sec_off - sym_add
                    linked = _gnu_link_text(elf, mtext + text_off, spec['sdk_symbol'], gnu_syms)
                    psylink_text = _psylink_member_text(
                        ARCHIVE_DIR / '4.4/libcd.lib',
                        'BIOS',
                        mtext,
                        {'.rdata': mrdata, '.data': mdata, '.bss': mbss},
                        psylink_imps,
                    )
                    if psylink_text is not None:
                        self.assertEqual(linked, psylink_text[text_off : text_off + fn_bytes])

            # 2. Link with TM3's real retail symbols and verify exact retail bytes & SHA-256.
            with self.subTest(stem=stem, case='retail_tm3'):
                retail_syms = {
                    'CheckCallback': 0x8005FBE0,
                    'InterruptCallback': 0x8005FABC,
                    'ResetCallback': 0x8005FA8C,
                    'VSync': 0x8005F86C,
                    'printf': 0x8005A4EC,
                    'puts': 0x8005F05C,
                    'func_8005D8FC': 0x8005D8FC,
                    'func_8005DE58': 0x8005DE58,
                    'CD_cw': 0x8005E3A0,
                    'func_8005E834': 0x8005E834,
                    'func_8005EF84': 0x8005EF84,
                    'D_800D8208': 0x800D8208, 'D_800D8210': 0x800D8210,
                    'D_800D8220': 0x800D8220, 'D_800D8224': 0x800D8224, 'D_800D8228': 0x800D8228,
                    'D_800864F8': 0x800864F8, 'D_800864FC': 0x800864FC, 'D_80086504': 0x80086504,
                    'D_80086508': 0x80086508, 'D_8008650C': 0x8008650C, 'D_80086514': 0x80086514,
                    'D_80086518': 0x80086518, 'D_80086519': 0x80086519, 'D_80086520': 0x80086520,
                    'D_800865A0': 0x800865A0, 'D_80086640': 0x80086640, 'D_80086740': 0x80086740,
                    'D_800867C0': 0x800867C0, 'D_800867C4': 0x800867C4, 'D_800867C8': 0x800867C8,
                    'D_800867CC': 0x800867CC, 'D_800867D0': 0x800867D0, 'D_800867D8': 0x800867D8,
                    'D_800867DC': 0x800867DC,
                    'D_8008908C': 0x8008908C, 'D_8008909C': 0x8008909C, 'D_80089128': 0x80089128,
                    'D_80089130': 0x80089130, 'D_80089140': 0x80089140,
                    'D_8008917C': 0x8008917C, 'D_80089188': 0x80089188,
                }
                linked = _gnu_link_text(elf, spec['address'], spec['sdk_symbol'], retail_syms)
                self.assertEqual(hashlib.sha256(linked).hexdigest(), info['function_sha256'])
                rom_off = 0x800 + (spec['address'] - rom_base)
                self.assertEqual(linked, rom[rom_off : rom_off + fn_bytes])

    @unittest.skipUnless(
        (ARCHIVE_DIR / 'libcomb.lib').is_file(),
        'user-supplied tools/psyq_lib/libcomb.lib not present',
    )
    def test_libcomb_siosyncrowrite_and_r_sioinit_relocation_and_psylink_equivalence(self):
        rom = (ROOT / 'SCUS_942.49').read_bytes()
        rom_base = struct.unpack_from('<I', rom, 0x18)[0]

        for stem in ('libcomb_comb_siosyncrowrite', 'libcomb_comb_r_sioinit'):
            elf, info = extract_sdk_func.extract_verified_func_elf(stem, archive_dir=ARCHIVE_DIR)
            spec = extract_sdk_func.SDK_FUNCS[stem]
            text_off = spec['text_offset']
            fn_bytes = spec['bytes']

            # Test retail, shifted, and low-half sign-boundary origins (.bss=0x800D7FF0 straddles 0x800D8000!).
            for label, mtext, mrdata, mdata, mbss, imps in (
                (
                    'retail', 0x80062BA8, 0x80089440, 0x80087B3C, 0x800D8260,
                    {
                        'EnterCriticalSection': 0x80056AFC, 'AddDrv': 0x80063C84,
                        'ExitCriticalSection': 0x80056B0C, 'DeliverEvent': 0x8005D15C,
                        'ResetGraph': 0x800574CC, 'SysDeqIntRP': 0x80056E7C,
                        'SysEnqIntRP': 0x80056E6C,
                    },
                ),
                (
                    'shifted', 0x80072000, 0x80091000, 0x80092200, 0x800E1400,
                    {
                        'EnterCriticalSection': 0x8007A000, 'AddDrv': 0x8007A100,
                        'ExitCriticalSection': 0x8007A200, 'DeliverEvent': 0x8007A300,
                        'ResetGraph': 0x8007A400, 'SysDeqIntRP': 0x8007A500,
                        'SysEnqIntRP': 0x8007A600,
                    },
                ),
                (
                    'sign_boundary', 0x80067F00, 0x80087F80, 0x80087FF0, 0x800D7FF0,
                    {
                        'EnterCriticalSection': 0x8006B000, 'AddDrv': 0x8006B100,
                        'ExitCriticalSection': 0x8006B200, 'DeliverEvent': 0x8006B300,
                        'ResetGraph': 0x8006B400, 'SysDeqIntRP': 0x8006B500,
                        'SysEnqIntRP': 0x8006B600,
                    },
                ),
            ):
                with self.subTest(stem=stem, case=label):
                    sec_bases = {'.text': mtext, '.rdata': mrdata, '.data': mdata, '.bss': mbss}
                    gnu_syms = dict(imps)
                    for (sec_nm, sec_off), (sym_nm, sym_add) in spec['section_refs'].items():
                        gnu_syms[sym_nm] = sec_bases[sec_nm] + sec_off - sym_add
                    linked = _gnu_link_text(elf, mtext + text_off, spec['sdk_symbol'], gnu_syms)
                    psylink_text = _psylink_member_text(
                        ARCHIVE_DIR / 'libcomb.lib',
                        'COMB',
                        mtext,
                        {'.rdata': mrdata, '.data': mdata, '.bss': mbss},
                        imps,
                    )
                    if psylink_text is not None:
                        self.assertEqual(linked, psylink_text[text_off : text_off + fn_bytes])
                    if label == 'retail':
                        self.assertEqual(hashlib.sha256(linked).hexdigest(), info['function_sha256'])
                        rom_off = 0x800 + (spec['address'] - rom_base)
                        self.assertEqual(linked, rom[rom_off : rom_off + fn_bytes])

    @unittest.skipUnless(
        (ARCHIVE_DIR / '4.4/libpad.lib').is_file(),
        'user-supplied tools/psyq_lib/4.4/libpad.lib not present',
    )
    def test_libpad44_padcmd_and_padportm_relocation_and_psylink_equivalence(self):
        rom = (ROOT / 'SCUS_942.49').read_bytes()
        rom_base = struct.unpack_from('<I', rom, 0x18)[0]

        # Cross-version guard: passing 4.7 libpad.lib for 4.4 PADCMD must fail closed.
        lib47 = ARCHIVE_DIR / 'libpad.lib'
        if lib47.is_file():
            with self.assertRaisesRegex(ValueError, 'unverified 4.4/libpad.lib SHA-256'):
                extract_sdk_func.extract_verified_func_elf('libpad44_padcmd_loadactinfo', archive_path=lib47)

        padcmd_imps_retail = {
            '_padFuncChkEng': 0x80087BF0,
            '_padFuncClrInfo': 0x80087BD8,
        }
        padportm_imps_retail = {
            '_mtapFailAuto': 0x80067050, '_padChanStop': 0x80087C28, '_padFixResult': 0x80087C2C,
            '_padFuncClrCmdNo': 0x80087BF8, '_padFuncClrInfo': 0x80087BD8, '_padFuncCurrLimit': 0x80087BE0,
            '_padFuncGetTxd': 0x80087BDC, '_padFuncNextPort': 0x80087BD4, '_padFuncPort2Info': 0x80087BE8,
            '_padFuncPtr2Port': 0x80087BE4, '_padInfoDir': 0x80087C08, '_padInitMtapSeq': 0x800669C4,
            '_padInitSioMode': 0x800645C4, '_padIntExec': 0x80087C0C, '_padModeMtap': 0x80087C20,
            '_padSetVsyncParam': 0x8006427C, '_padSioChan': 0x80087C14, '_padSioState': 0x80087C18,
            '_padTotalCurr': 0x80087C1C, 'bzero': 0x8005659C,
        }

        groups = [
            (
                'PADCMD',
                ('libpad44_padcmd_loadactinfo', 'libpad44_padcmd_setmainmode'),
                [
                    ('retail', 0x80064F34, {'.bss': 0x800D82C0}, padcmd_imps_retail),
                    ('shifted', 0x80073000, {'.bss': 0x800E1000}, {'_padFuncChkEng': 0x80091200, '_padFuncClrInfo': 0x80091210}),
                    ('sign_boundary', 0x80067E00, {'.bss': 0x800D7FF0}, {'_padFuncChkEng': 0x80088000, '_padFuncClrInfo': 0x80087FFC}),
                ],
            ),
            (
                'PADPORTM',
                ('libpad44_padportm_padinitmtap', 'libpad44_padportm_800663f0', 'libpad44_padportm_8006665c'),
                [
                    ('retail', 0x80066144, {'.bss': 0x800D82D0, '.data': 0x80087C6C}, padportm_imps_retail),
                    ('shifted', 0x80074000, {'.bss': 0x800E2000, '.data': 0x80092000}, {k: 0x8007A000 + i * 0x10 for i, k in enumerate(sorted(padportm_imps_retail))}),
                    ('sign_boundary', 0x80067F00, {'.bss': 0x800D7F80, '.data': 0x80087FFC}, {k: 0x80087FC0 + i * 0x8 for i, k in enumerate(sorted(padportm_imps_retail))}),
                ],
            ),
        ]

        for member, stems, cases in groups:
            for stem in stems:
                elf, info = extract_sdk_func.extract_verified_func_elf(stem, archive_dir=ARCHIVE_DIR)
                spec = extract_sdk_func.SDK_FUNCS[stem]
                text_off = spec['text_offset']
                fn_bytes = spec['bytes']
                for label, mtext, secs, imps in cases:
                    with self.subTest(stem=stem, case=label):
                        sec_bases = {'.text': mtext, **secs}
                        gnu_syms = dict(imps)
                        for (sec_nm, sec_off), (sym_nm, sym_add) in spec['section_refs'].items():
                            gnu_syms[sym_nm] = sec_bases[sec_nm] + sec_off - sym_add
                        linked = _gnu_link_text(elf, mtext + text_off, spec['sdk_symbol'], gnu_syms)
                        psylink_text = _psylink_member_text(
                            ARCHIVE_DIR / '4.4/libpad.lib', member, mtext, secs, imps
                        )
                        if psylink_text is not None:
                            self.assertEqual(linked, psylink_text[text_off : text_off + fn_bytes])
                        if label == 'retail':
                            self.assertEqual(hashlib.sha256(linked).hexdigest(), info['function_sha256'])
                            rom_off = 0x800 + (spec['address'] - rom_base)
                            self.assertEqual(linked, rom[rom_off : rom_off + fn_bytes])

    @unittest.skipUnless(
        (ARCHIVE_DIR / 'libgpu.lib').is_file(),
        'user-supplied tools/psyq_lib/libgpu.lib not present',
    )
    def test_libgpu_sys_dws_and_drs_relocation_and_psylink_equivalence(self):
        rom = (ROOT / 'SCUS_942.49').read_bytes()
        rom_base = struct.unpack_from('<I', rom, 0x18)[0]

        sys_imps = {
            'DMACallback': 0x8005FAEC, 'GPU_cw': 0x8005A4DC, 'GetVideoMode': 0x800605F0,
            'ResetCallback': 0x8005FA8C, 'SetIntrMask': 0x8005FC08, 'VSync': 0x8005F86C,
            'memcpy': 0x800566DC, 'printf': 0x8005A4EC,
        }

        for stem in ('libgpu_sys_dws', 'libgpu_sys_drs'):
            elf, info = extract_sdk_func.extract_verified_func_elf(stem, archive_dir=ARCHIVE_DIR)
            spec = extract_sdk_func.SDK_FUNCS[stem]
            text_off = spec['text_offset']
            fn_bytes = spec['bytes']

            # 1. Compare GNU-linked slice against stock Sony PSYLINK linking complete 4.7 SYS member
            #    across 4-byte-aligned sign boundaries:
            #    - mdata=0x80087FA8 -> D_80080E54=0x80087FFC / +2=0x80087FFE (no carry), D_80080F54=0x800880FC (carry)
            #    - mdata=0x80087FAC -> D_80080E54=0x80088000 / +2=0x80088002 (carry!)
            for label, mtext, mrdata, mdata, mbss in (
                ('member_base', 0x800575A8, 0x80088A9C, 0x80080E00, 0x800D6888),
                ('shifted', 0x80071000, 0x80091000, 0x80092000, 0x800E1000),
                ('sign_boundary_nocarry', 0x80067F00, 0x80087E00, 0x80087FA8, 0x800D7FF0),
                ('sign_boundary_carry', 0x80067F00, 0x80087E00, 0x80087FAC, 0x800D7FF0),
            ):
                with self.subTest(stem=stem, case=label):
                    sec_bases = {'.text': mtext, '.rdata': mrdata, '.data': mdata, '.bss': mbss}
                    gnu_syms = {}
                    for (sec_nm, sec_off), (sym_nm, sym_add) in spec['section_refs'].items():
                        gnu_syms[sym_nm] = sec_bases[sec_nm] + sec_off - sym_add
                    linked = _gnu_link_text(elf, mtext + text_off, spec['sdk_symbol'], gnu_syms)
                    psylink_text = _psylink_member_text(
                        ARCHIVE_DIR / 'libgpu.lib',
                        'SYS',
                        mtext,
                        {'.rdata': mrdata, '.data': mdata, '.bss': mbss},
                        sys_imps,
                    )
                    if psylink_text is not None:
                        self.assertEqual(linked, psylink_text[text_off : text_off + fn_bytes])

            # 2. Link with TM3's real retail symbols (where set_alarm/get_alarm live at 0x80059E58/0x80059E8C).
            with self.subTest(stem=stem, case='retail_tm3'):
                retail_syms = {
                    'D_80080E54': 0x80080E54,
                    'D_80080F54': 0x80080F54, 'D_80080F58': 0x80080F58,
                    'D_80080F5C': 0x80080F5C, 'D_80080F60': 0x80080F60,
                    'D_80080F64': 0x80080F64,
                    'func_80059E58': 0x80059E58, 'func_80059E8C': 0x80059E8C,
                }
                linked = _gnu_link_text(elf, spec['address'], spec['sdk_symbol'], retail_syms)
                self.assertEqual(hashlib.sha256(linked).hexdigest(), info['function_sha256'])
                rom_off = 0x800 + (spec['address'] - rom_base)
                self.assertEqual(linked, rom[rom_off : rom_off + fn_bytes])

    @unittest.skipUnless(
        (ARCHIVE_DIR / 'libetc.lib').is_file(),
        'user-supplied tools/psyq_lib/libetc.lib not present',
    )
    def test_libetc_intr_8005fcf8_relocation_and_psylink_equivalence(self):
        rom = (ROOT / 'SCUS_942.49').read_bytes()
        rom_base = struct.unpack_from('<I', rom, 0x18)[0]

        stem = 'libetc_intr_8005fcf8'
        elf, info = extract_sdk_func.extract_verified_func_elf(stem, archive_dir=ARCHIVE_DIR)
        spec = extract_sdk_func.SDK_FUNCS[stem]
        text_off = spec['text_offset']
        fn_bytes = spec['bytes']

        retail_imps = {
            'ChangeClearPAD': 0x80056B1C, 'ChangeClearRCnt': 0x8005FA7C,
            'EnterCriticalSection': 0x80056AFC, 'ExitCriticalSection': 0x80056B0C,
            'HookEntryInt': 0x8006018C, 'ResetEntryInt': 0x8006017C,
            'ReturnFromException': 0x8006016C, '_96_remove': 0x80060154,
            'printf': 0x8005A4EC, 'setjmp': 0x8006019C,
            'startIntrDMA': 0x8006033C, 'startIntrVSync': 0x8006021C,
        }
        shifted_imps = {k: 0x8007A000 + i * 0x20 for i, k in enumerate(sorted(retail_imps))}

        # Test retail, shifted, and HI16/LO16 sign-boundary origins:
        # mdata=0x80087FA4 -> D_800868D8=0x80087FFC / +2=0x80087FFE (no carry), D_80086908=0x8008802C (carry!)
        # mrdata=0x80087FC0 -> D_80089244=0x80087FF4 (no carry), D_80089260=0x80088010 (carry!)
        for label, mtext, mrdata, mdata, imps in (
            ('retail', 0x8005FA8C, 0x80089210, 0x80086880, retail_imps),
            ('shifted', 0x80072000, 0x80091200, 0x80092400, shifted_imps),
            ('sign_boundary', 0x80067E00, 0x80087FC0, 0x80087FA4, shifted_imps),
        ):
            with self.subTest(case=label):
                sec_bases = {'.text': mtext, '.rdata': mrdata, '.data': mdata}
                gnu_syms = dict(imps)
                for (sec_nm, sec_off), (sym_nm, sym_add) in spec['section_refs'].items():
                    gnu_syms[sym_nm] = sec_bases[sec_nm] + sec_off - sym_add
                linked = _gnu_link_text(elf, mtext + text_off, spec['sdk_symbol'], gnu_syms)
                psylink_text = _psylink_member_text(
                    ARCHIVE_DIR / 'libetc.lib', 'INTR', mtext, {'.rdata': mrdata, '.data': mdata}, imps
                )
                if psylink_text is not None:
                    self.assertEqual(linked, psylink_text[text_off : text_off + fn_bytes])
                if label == 'retail':
                    self.assertEqual(hashlib.sha256(linked).hexdigest(), info['function_sha256'])
                    rom_off = 0x800 + (spec['address'] - rom_base)
                    self.assertEqual(linked, rom[rom_off : rom_off + fn_bytes])

    @unittest.skipUnless(
        (ARCHIVE_DIR / '4.1/libcd.lib').is_file(),
        'user-supplied tools/psyq_lib/4.1/libcd.lib not present',
    )
    def test_libcd41_cdread_relocation_and_psylink_equivalence(self):
        rom = (ROOT / 'SCUS_942.49').read_bytes()
        rom_base = struct.unpack_from('<I', rom, 0x18)[0]

        # Cross-version guards: passing 4.4 or 4.7 libcd.lib for 4.1 CDREAD must fail closed.
        for bad_rel in ('libcd.lib', '4.4/libcd.lib'):
            bad_path = ARCHIVE_DIR / bad_rel
            if bad_path.is_file():
                with self.assertRaisesRegex(ValueError, 'unverified 4.1/libcd.lib SHA-256'):
                    extract_sdk_func.extract_verified_func_elf('libcd41_cdread_retry', archive_path=bad_path)

        retail_imps = {
            'CdDataCallback': 0x8005D734, 'CdGetSector2': 0x8005D714,
            'CdDataSync': 0x8005D758, 'CdGetSector': 0x8005D6F4,
            'CdPosToInt': 0x8005D87C, 'puts': 0x8005F05C,
            'VSync': 0x8005F86C, 'CdSyncCallback': 0x8005D2F0,
            'CdReadyCallback': 0x8005D304, 'CdControlF': 0x8005D454,
            'CdStatus': 0x8005D16C, 'CdControl': 0x8005D318,
            'CdLastPos': 0x8005D19C, 'CdFlush': 0x8005D214,
            'CdMode': 0x8005D17C, 'CdControlB': 0x8005D588,
            'CdReady': 0x8005D2D0,
        }
        shifted_imps = {k: 0x8007A000 + i * 0x20 for i, k in enumerate(sorted(retail_imps))}

        stems = [s for s in ('libcd41_cdread_retry', 'libcd41_cdread_cdread') if s in extract_sdk_func.SDK_FUNCS]
        for stem in stems:
            elf, info = extract_sdk_func.extract_verified_func_elf(stem, archive_dir=ARCHIVE_DIR)
            spec = extract_sdk_func.SDK_FUNCS[stem]
            text_off = spec['text_offset']
            fn_bytes = spec['bytes']

            # Test retail, shifted, and HI16/LO16 sign-boundary origins:
            # mdata=0x80087FF0 -> .data+0x4=0x80087FF4 (no carry), .data+0x10=0x80088000 (carry!)
            # mrdata=0x80087FE0 -> .rdata+0x18=0x80087FF8 (no carry), .rdata+0x30=0x80088010 (carry!)
            for label, mtext, mrdata, mdata, imps in (
                ('retail', 0x8005F0BC, 0x800891B0, 0x80086820, retail_imps),
                ('shifted', 0x80072000, 0x80091200, 0x80092400, shifted_imps),
                ('sign_boundary', 0x80067F00, 0x80087FE0, 0x80087FF0, shifted_imps),
            ):
                with self.subTest(stem=stem, case=label):
                    sec_bases = {'.text': mtext, '.rdata': mrdata, '.data': mdata}
                    gnu_syms = dict(imps)
                    for (sec_nm, sec_off), (sym_nm, sym_add) in spec['section_refs'].items():
                        gnu_syms[sym_nm] = sec_bases[sec_nm] + sec_off - sym_add
                    linked = _gnu_link_text(elf, mtext + text_off, spec['sdk_symbol'], gnu_syms)
                    psylink_text = _psylink_member_text(
                        ARCHIVE_DIR / '4.1/libcd.lib', 'CDREAD', mtext,
                        {'.rdata': mrdata, '.data': mdata}, imps,
                    )
                    if psylink_text is not None:
                        self.assertEqual(linked, psylink_text[text_off : text_off + fn_bytes])
                    if label == 'retail':
                        self.assertEqual(hashlib.sha256(linked).hexdigest(), info['function_sha256'])
                        rom_off = 0x800 + (spec['address'] - rom_base)
                        self.assertEqual(linked, rom[rom_off : rom_off + fn_bytes])


if __name__ == '__main__':
    unittest.main()

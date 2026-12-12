#!/usr/bin/env python3
"""Extract a verified single-function relocatable ELF .o from a Sony PsyQ archive.

Function-level SDK archive reuse (`sdkfunc`) is tracked distinctly from whole-object
SDK archive reuse (`sdkobj`) and earns zero strict C credit. It is used only when a
multi-function Sony archive member overlaps credited C neighbors that must remain
linked from C.

Every extraction fails closed:
  - archive SHA-256 must match the pinned Sony PsyQ release archive
  - LNK2 member SHA-256 must match the pinned member payload
  - function boundaries [text_offset, text_offset + bytes) are checked against LNK2
    exports and trailing return instructions
  - every LNK2 relocation inside the function is translated to a standard MIPS ELF
    REL relocation against a real linked symbol (never a raw retail address)
  - every receipt row in docs/sdk_func_reuse.csv must record strict_credit_from_func=0
"""
import argparse
import csv
import hashlib
from pathlib import Path
import struct

from psyq_libmatch import parse_lnk
import verify_sdk_text

ROOT = Path(__file__).resolve().parent.parent

# Hash-pinned Sony PsyQ archives stored outside Git under tools/psyq_lib/.
VERIFIED_ARCHIVES = {
    'libcd.lib': 'b4d405f648b8b3debd078d56e38793235f05ded2abee966881f060bd5dd315bf',
    '4.1/libcd.lib': '59621335ea14ecf67064a283292ac8d261ac3ae1ac52fd0b51f3432bd6197653',
    '4.4/libcd.lib': '762ba6f3b955ce2c8b34224575169c570afbeb935d433f8e076c1495d3b8f313',
    'libcomb.lib': 'a3736c31b3c00d4638325a9d4f358d6db2d9b3314c21e34844cb26614a5a50fe',
    '4.4/libpad.lib': '926f7ceabef9e9be0a285747761a1335531ff034204ac5652ccf3bc74cbf199e',
    'libgpu.lib': 'a52baa4d226b3bcbd64277a3c751929286eda4ab0492d98a2b956a4c0ba28f32',
    'libetc.lib': 'd8d6e5ad670ae6811c261bc2253c1df595a1d461d04282e9cebc8d967c6ddb8a',
}

RELOC_TYPES = {
    74: 4,   # R_MIPS_26
    82: 5,   # R_MIPS_HI16
    84: 6,   # R_MIPS_LO16
}

# Verified function-level SDK reuse registry (build/sdkfunc/<stem>.o, 0 C credit).
SDK_FUNCS = {
    'libcd_toc_cdgettoc2': {
        'archive': 'libcd.lib',
        'archive_release': 'PsyQ 4.7 LIBCD.LIB',
        'member': 'TOC',
        'member_sha256': 'f6ff1d773f792825423a513be136ea7e97e6cf0500001b3f1efe1d87f1bbd06d',
        'receipt_csv': 'docs/sdk_func_reuse.csv',
        'sdk_symbol': 'CdGetToc2',
        'tm3_function': 'func_8005CE30',
        'exported_in_lnk': True,
        'address': 0x8005CE30,
        'text_offset': 0x24,
        'bytes': 548,
        'allowed_imports': ('CD_debug', 'CdControlB', 'CdSyncCallback', 'printf'),
        'section_refs': {
            ('.rdata', 0x0): ('D_80088EE0', 0x0),
            ('.rdata', 0x10): ('D_80088EE0', 0x10),
            ('.rdata', 0x2C): ('D_80088EE0', 0x2C),
        },
        'reloc_count': 22,
    },
    'libcd44_bios_cd_cw': {
        'archive': '4.4/libcd.lib',
        'archive_release': 'PsyQ 4.4 LIBCD.LIB',
        'member': 'BIOS',
        'member_sha256': '16868c7d8ef2018df1f9bbbce478ea220ef4bb7f1d334aebd9b91467ad363b14',
        'receipt_csv': 'docs/sdk_func_reuse.csv',
        'sdk_symbol': 'CD_cw',
        'tm3_function': 'func_8005E3A0',
        'exported_in_lnk': True,
        'address': 0x8005E3A0,
        'text_offset': 0xAA4,
        'bytes': 1036,
        'allowed_imports': ('CheckCallback', 'VSync', 'printf', 'puts'),
        'section_refs': {
            ('.text', 0x0): ('func_8005D8FC', 0),
            ('.text', 0x55C): ('func_8005DE58', 0),
            ('.text', 0xF38): ('func_8005E834', 0),
            ('.bss', 0x0): ('D_800D8208', 0),
            ('.bss', 0x8): ('D_800D8210', 0),
            ('.bss', 0x18): ('D_800D8220', 0),
            ('.bss', 0x1C): ('D_800D8224', 0),
            ('.bss', 0x20): ('D_800D8228', 0),
            ('.data', 0x8): ('D_800864F8', 0),
            ('.data', 0xC): ('D_800864FC', 0),
            ('.data', 0x10): ('D_80086504', 0),
            ('.data', 0x20): ('D_80086514', 0),
            ('.data', 0x24): ('D_80086518', 0),
            ('.data', 0x25): ('D_80086519', 0),
            ('.data', 0x2C): ('D_80086520', 0),
            ('.data', 0xAC): ('D_800865A0', 0),
            ('.data', 0x14C): ('D_80086640', 0),
            ('.data', 0x24C): ('D_80086740', 0),
            ('.data', 0x2CC): ('D_800867C0', 0),
            ('.data', 0x2D0): ('D_800867C4', 0),
            ('.data', 0x2D4): ('D_800867C8', 0),
            ('.data', 0x2E4): ('D_800867D8', 0),
            ('.rdata', 0x13C): ('D_8008908C', 0),
            ('.rdata', 0x14C): ('D_8008909C', 0),
            ('.rdata', 0x1D8): ('D_80089128', 0),
            ('.rdata', 0x1E0): ('D_80089130', 0),
            ('.rdata', 0x1F0): ('D_80089140', 0),
        },
        'reloc_count': 89,
    },
    'libcd44_bios_cd_init': {
        'archive': '4.4/libcd.lib',
        'archive_release': 'PsyQ 4.4 LIBCD.LIB',
        'member': 'BIOS',
        'member_sha256': '16868c7d8ef2018df1f9bbbce478ea220ef4bb7f1d334aebd9b91467ad363b14',
        'receipt_csv': 'docs/sdk_func_reuse.csv',
        'sdk_symbol': 'CD_init',
        'tm3_function': 'func_8005EA44',
        'exported_in_lnk': True,
        'address': 0x8005EA44,
        'text_offset': 0x1148,
        'bytes': 480,
        'allowed_imports': ('InterruptCallback', 'ResetCallback', 'printf', 'puts'),
        'section_refs': {
            ('.text', 0x55C): ('func_8005DE58', 0),
            ('.text', 0xAA4): ('CD_cw', 0),
            ('.text', 0x1688): ('func_8005EF84', 0),
            ('.data', 0x8): ('D_800864F8', 0),
            ('.data', 0xC): ('D_800864FC', 0),
            ('.data', 0x14): ('D_80086508', 0),
            ('.data', 0x18): ('D_8008650C', 0),
            ('.data', 0x24): ('D_80086518', 0),
            ('.data', 0x25): ('D_80086519', 0),
            ('.data', 0x2CC): ('D_800867C0', 0),
            ('.data', 0x2D4): ('D_800867C8', 0),
            ('.data', 0x2D8): ('D_800867CC', 0),
            ('.data', 0x2DC): ('D_800867D0', 0),
            ('.data', 0x2E4): ('D_800867D8', 0),
            ('.data', 0x2E8): ('D_800867DC', 0),
            ('.rdata', 0x230): ('D_8008917C', 0),
            ('.rdata', 0x23C): ('D_80089188', 0),
        },
        'reloc_count': 52,
    },
    'libcd41_cdread_retry': {
        'archive': '4.1/libcd.lib',
        'archive_release': 'PsyQ 4.1 LIBCD.LIB',
        'member': 'CDREAD',
        'member_sha256': '36fe02951e70def6a7b70eab2d3e5442e3615fed871c66a4795726afb0cb7a9a',
        'receipt_csv': 'docs/sdk_func_reuse.csv',
        'sdk_symbol': 'cd_read_retry',
        'tm3_function': 'func_8005F3E8',
        'exported_in_lnk': False,
        'address': 0x8005F3E8,
        'text_offset': 0x32C,
        'bytes': 496,
        'allowed_imports': (
            'CdControl', 'CdControlF', 'CdDataCallback', 'CdFlush', 'CdLastPos',
            'CdMode', 'CdPosToInt', 'CdReadyCallback', 'CdStatus', 'CdSyncCallback',
            'VSync', 'puts',
        ),
        'section_refs': {
            ('.data', 0x4): ('D_80086824', 0),
            ('.data', 0x10): ('D_80086830', 0),
            ('.data', 0x34): ('D_80086854', 0),
            ('.rdata', 0x18): ('D_800891C8', 0),
            ('.rdata', 0x30): ('D_800891E0', 0),
            ('.text', 0x0): ('func_8005F0BC', 0),
            ('.text', 0x260): ('func_8005F31C', 0),
        },
        'reloc_count': 38,
    },
    'libcd41_cdread_cdread': {
        'archive': '4.1/libcd.lib',
        'archive_release': 'PsyQ 4.1 LIBCD.LIB',
        'member': 'CDREAD',
        'member_sha256': '36fe02951e70def6a7b70eab2d3e5442e3615fed871c66a4795726afb0cb7a9a',
        'receipt_csv': 'docs/sdk_func_reuse.csv',
        'sdk_symbol': 'CdRead',
        'tm3_function': 'func_8005F66C',
        'exported_in_lnk': True,
        'address': 0x8005F66C,
        'text_offset': 0x5B0,
        'bytes': 256,
        'allowed_imports': (
            'CdControlB', 'CdDataCallback', 'CdReadyCallback',
            'CdStatus', 'CdSyncCallback', 'VSync',
        ),
        'section_refs': {
            ('.data', 0x4): ('D_80086824', 0),
            ('.text', 0x32C): ('func_8005F3E8', 0),
        },
        'reloc_count': 16,
    },
    'libcomb_comb_siosyncrowrite': {
        'archive': 'libcomb.lib',
        'archive_release': 'PsyQ 4.7 LIBCOMB.LIB',
        'member': 'COMB',
        'member_sha256': '3acb466c8147bf7dacb78f812ec83e3d285ed88f4ddba329a44ac1801a99dc6f',
        'receipt_csv': 'docs/sdk_func_reuse.csv',
        'sdk_symbol': 'SioSyncroWrite',
        'tm3_function': 'func_80062EF0',
        'exported_in_lnk': False,
        'address': 0x80062EF0,
        'text_offset': 0x348,
        'bytes': 604,
        'allowed_imports': ('DeliverEvent',),
        'section_refs': {
            ('.bss', 0xA): ('D_800D8260', 0xA),
            ('.bss', 0x10): ('D_800D8270', 0),
            ('.bss', 0x18): ('serialTransmitRequest', 0x0),
            ('.bss', 0x1C): ('serialTransmitRequest', 0x4),
            ('.bss', 0x20): ('serialTransmitRequest', 0x8),
            ('.bss', 0x24): ('serialTransmitRequest', 0xC),
            ('.data', 0x8): ('serialPort', 0),
            ('.data', 0x38): ('D_80087B74', 0),
        },
        'reloc_count': 37,
    },
    'libcomb_comb_r_sioinit': {
        'archive': 'libcomb.lib',
        'archive_release': 'PsyQ 4.7 LIBCOMB.LIB',
        'member': 'COMB',
        'member_sha256': '3acb466c8147bf7dacb78f812ec83e3d285ed88f4ddba329a44ac1801a99dc6f',
        'receipt_csv': 'docs/sdk_func_reuse.csv',
        'sdk_symbol': 'r_sioinit',
        'tm3_function': 'func_800639F8',
        'exported_in_lnk': False,
        'address': 0x800639F8,
        'text_offset': 0xE50,
        'bytes': 244,
        'allowed_imports': ('SysDeqIntRP', 'SysEnqIntRP'),
        'section_refs': {
            ('.bss', 0x0): ('D_800D8260', 0),
            ('.bss', 0x10): ('D_800D8270', 0),
            ('.bss', 0x18): ('serialTransmitRequest', 0),
            ('.bss', 0x28): ('serialReceiveRequest', 0),
            ('.data', 0x8): ('serialPort', 0),
            ('.data', 0x10): ('D_80087B4C', 0),
            ('.data', 0x20): ('serialInterruptRegisters', 0),
        },
        'reloc_count': 16,
    },
    'libpad44_padcmd_loadactinfo': {
        'archive': '4.4/libpad.lib',
        'archive_release': 'PsyQ 4.4 LIBPAD.LIB',
        'member': 'PADCMD',
        'member_sha256': '6789bd7c84fadd2faabc55ab027da7d3485ff37f79c33fcb4668840459b54720',
        'receipt_csv': 'docs/sdk_func_reuse.csv',
        'sdk_symbol': '_padLoadActInfo',
        'tm3_function': 'func_8006527C',
        'exported_in_lnk': True,
        'address': 0x8006527C,
        'text_offset': 0x348,
        'bytes': 212,
        'allowed_imports': ('_padFuncChkEng',),
        'section_refs': {
            ('.text', 0x41C): ('sendAtLoadAct', 0),
            ('.text', 0x4C4): ('recvAtLoadAct', 0),
        },
        'reloc_count': 7,
    },
    'libpad44_padcmd_setmainmode': {
        'archive': '4.4/libpad.lib',
        'archive_release': 'PsyQ 4.4 LIBPAD.LIB',
        'member': 'PADCMD',
        'member_sha256': '6789bd7c84fadd2faabc55ab027da7d3485ff37f79c33fcb4668840459b54720',
        'receipt_csv': 'docs/sdk_func_reuse.csv',
        'sdk_symbol': '_padSetMainMode',
        'tm3_function': 'func_8006593C',
        'exported_in_lnk': True,
        'address': 0x8006593C,
        'text_offset': 0xA08,
        'bytes': 152,
        'allowed_imports': ('_padFuncChkEng',),
        'section_refs': {
            ('.text', 0xAA0): ('sendAtMainMode', 0),
            ('.text', 0xAF4): ('recvAtMainMode', 0),
        },
        'reloc_count': 6,
    },
    'libpad44_padportm_padinitmtap': {
        'archive': '4.4/libpad.lib',
        'archive_release': 'PsyQ 4.4 LIBPAD.LIB',
        'member': 'PADPORTM',
        'member_sha256': 'e6d6f0b103e7be29983d40ac3c1844dd860f60042f0abbf851969b56c9d7fd95',
        'receipt_csv': 'docs/sdk_func_reuse.csv',
        'sdk_symbol': 'PadInitMtap',
        'tm3_function': 'func_80066144',
        'exported_in_lnk': True,
        'address': 0x80066144,
        'text_offset': 0x0,
        'bytes': 568,
        'allowed_imports': (
            '_padFuncClrCmdNo', '_padFuncClrInfo', '_padFuncCurrLimit', '_padFuncGetTxd',
            '_padFuncNextPort', '_padFuncPort2Info', '_padFuncPtr2Port', '_padInfoDir',
            '_padInitMtapSeq', '_padIntExec', '_padModeMtap', '_padSetVsyncParam', 'bzero',
        ),
        'section_refs': {
            ('.bss', 0x0): ('D_800D8360', -0x90),
            ('.bss', 0x48): ('D_800D8360', -0x48),
            ('.bss', 0x90): ('D_800D8360', 0),
            ('.bss', 0x270): ('D_800D8540', 0),
            ('.data', 0x0): ('D_80087C6C', 0),
            ('.text', 0x238): ('resetPadPortState', 0),
            ('.text', 0x2AC): ('func_800663F0', 0),
            ('.text', 0x3C4): ('func_80066508', 0),
            ('.text', 0x408): ('func_8006654C', 0),
            ('.text', 0x518): ('func_8006665C', 0),
            ('.text', 0x794): ('func_800668D8', 0),
            ('.text', 0x810): ('func_80066954', 0),
        },
        'reloc_count': 50,
    },
    'libpad44_padportm_800663f0': {
        'archive': '4.4/libpad.lib',
        'archive_release': 'PsyQ 4.4 LIBPAD.LIB',
        'member': 'PADPORTM',
        'member_sha256': 'e6d6f0b103e7be29983d40ac3c1844dd860f60042f0abbf851969b56c9d7fd95',
        'receipt_csv': 'docs/sdk_func_reuse.csv',
        'sdk_symbol': 'func_800663F0',
        'tm3_function': 'func_800663F0',
        'exported_in_lnk': False,
        'address': 0x800663F0,
        'text_offset': 0x2AC,
        'bytes': 280,
        'allowed_imports': (
            '_mtapFailAuto', '_padChanStop', '_padFixResult',
            '_padInitSioMode', '_padSioChan', '_padSioState',
        ),
        'section_refs': {
            ('.bss', 0x90): ('D_800D8360', 0),
            ('.data', 0x0): ('D_80087C6C', 0),
            ('.data', 0x8): ('D_80087C74', 0),
        },
        'reloc_count': 22,
    },
    'libpad44_padportm_8006665c': {
        'archive': '4.4/libpad.lib',
        'archive_release': 'PsyQ 4.4 LIBPAD.LIB',
        'member': 'PADPORTM',
        'member_sha256': 'e6d6f0b103e7be29983d40ac3c1844dd860f60042f0abbf851969b56c9d7fd95',
        'receipt_csv': 'docs/sdk_func_reuse.csv',
        'sdk_symbol': 'func_8006665C',
        'tm3_function': 'func_8006665C',
        'exported_in_lnk': False,
        'address': 0x8006665C,
        'text_offset': 0x518,
        'bytes': 636,
        'allowed_imports': ('_padTotalCurr', 'bzero'),
        'section_refs': {},
        'reloc_count': 16,
    },
    'libgpu_sys_dws': {
        'archive': 'libgpu.lib',
        'archive_release': 'PsyQ 4.7 LIBGPU.LIB',
        'member': 'SYS',
        'member_sha256': '5cbf7c3040b5e60a788ebb4e7d26081968128b9cd6519b60a3bde3818e5c6678',
        'receipt_csv': 'docs/sdk_func_reuse.csv',
        'sdk_symbol': '_dws',
        'tm3_function': 'func_800590EC',
        'exported_in_lnk': False,
        'address': 0x800590EC,
        'text_offset': 0x1B44,
        'bytes': 572,
        'allowed_imports': (),
        'section_refs': {
            ('.data', 0x54): ('D_80080E54', 0),
            ('.data', 0x56): ('D_80080E54', 2),
            ('.data', 0x154): ('D_80080F54', 0),
            ('.data', 0x158): ('D_80080F58', 0),
            ('.data', 0x15C): ('D_80080F5C', 0),
            ('.data', 0x160): ('D_80080F60', 0),
            ('.data', 0x164): ('D_80080F64', 0),
            ('.text', 0x2880): ('func_80059E58', 0),
            ('.text', 0x28B4): ('func_80059E8C', 0),
        },
        'reloc_count': 37,
    },
    'libgpu_sys_drs': {
        'archive': 'libgpu.lib',
        'archive_release': 'PsyQ 4.7 LIBGPU.LIB',
        'member': 'SYS',
        'member_sha256': '5cbf7c3040b5e60a788ebb4e7d26081968128b9cd6519b60a3bde3818e5c6678',
        'receipt_csv': 'docs/sdk_func_reuse.csv',
        'sdk_symbol': '_drs',
        'tm3_function': 'func_80059328',
        'exported_in_lnk': False,
        'address': 0x80059328,
        'text_offset': 0x1D80,
        'bytes': 640,
        'allowed_imports': (),
        'section_refs': {
            ('.data', 0x54): ('D_80080E54', 0),
            ('.data', 0x56): ('D_80080E54', 2),
            ('.data', 0x154): ('D_80080F54', 0),
            ('.data', 0x158): ('D_80080F58', 0),
            ('.data', 0x15C): ('D_80080F5C', 0),
            ('.data', 0x160): ('D_80080F60', 0),
            ('.data', 0x164): ('D_80080F64', 0),
            ('.text', 0x2880): ('func_80059E58', 0),
            ('.text', 0x28B4): ('func_80059E8C', 0),
        },
        'reloc_count': 42,
    },
    'libetc_intr_8005fcf8': {
        'archive': 'libetc.lib',
        'archive_release': 'PsyQ 4.7 LIBETC.LIB',
        'member': 'INTR',
        'member_sha256': '70caba638002f48528e895c37cc56eeef509fee91bd8cb91e1854283df542eee',
        'receipt_csv': 'docs/sdk_func_reuse.csv',
        'sdk_symbol': 'func_8005FCF8',
        'tm3_function': 'func_8005FCF8',
        'exported_in_lnk': False,
        'address': 0x8005FCF8,
        'text_offset': 0x26C,
        'bytes': 464,
        'allowed_imports': ('ReturnFromException', 'printf'),
        'section_refs': {
            ('.data', 0x58): ('D_800868D8', 0),
            ('.data', 0x5A): ('D_800868D8', 2),
            ('.data', 0x88): ('D_80086908', 0),
            ('.data', 0x10E4): ('D_80087964', 0),
            ('.data', 0x10E8): ('D_80087968', 0),
            ('.data', 0x10F0): ('D_80087970', 0),
            ('.rdata', 0x34): ('D_80089244', 0),
            ('.rdata', 0x50): ('D_80089260', 0),
        },
        'reloc_count': 39,
    },
}


def decode_lnk_expr(expr, names, imports):
    """Decode a Sony LNK2 relocation expression into (kind, target_name, addend)."""
    if len(expr) == 3 and expr[0] == 2:
        symid = int.from_bytes(expr[1:3], 'little')
        return 'IMP', imports[symid], 0
    if len(expr) == 3 and expr[0] == 4:
        secid = int.from_bytes(expr[1:3], 'little')
        return 'SEC', names[secid], 0
    if len(expr) == 9 and expr[0] in (44, 46):
        sign = -1 if expr[0] == 46 else 1
        if expr[1] == 0 and expr[6] == 2:
            addend = sign * int.from_bytes(expr[2:6], 'little')
            return 'IMP', imports[int.from_bytes(expr[7:9], 'little')], addend
        if expr[1] == 2 and expr[4] == 0:
            addend = sign * int.from_bytes(expr[5:9], 'little')
            return 'IMP', imports[int.from_bytes(expr[2:4], 'little')], addend
        if expr[1] == 4 and expr[4] == 0:
            addend = sign * int.from_bytes(expr[5:9], 'little')
            return 'SEC', names[int.from_bytes(expr[2:4], 'little')], addend
        if expr[1] == 0 and expr[6] == 4:
            addend = sign * int.from_bytes(expr[2:6], 'little')
            return 'SEC', names[int.from_bytes(expr[7:9], 'little')], addend
    raise ValueError(f'unsupported LNK2 relocation expression: {expr.hex()}')


def _ecoff_section_bases(sections, names):
    """Compute cumulative ECOFF section bases Sony coff2obj leaves in LO16 fields."""
    by_name = {names[sid]: len(data) for sid, data in sections.items()}
    order = ('.text', '.rdata', '.data', '.sdata', '.sbss', '.bss')
    bases = {}
    cursor = 0
    for name in order:
        if name in by_name:
            bases[name] = cursor
            cursor += by_name[name]
    for name, size in by_name.items():
        if name not in bases:
            bases[name] = cursor
            cursor += size
    return bases


def slice_function_to_elf(
    lnk,
    *,
    sdk_symbol,
    tm3_function=None,
    text_offset,
    fn_bytes,
    exported_in_lnk=True,
    allowed_imports=(),
    section_refs=None,
    require_jr_ra_tail=True,
):
    """Slice one verified function from a Sony LNK2 object into a relocatable ELF .o."""
    imports = {}
    commons = {}
    patches = []
    sections, names, exports, _, end = parse_lnk(
        lnk, 0, imports=imports, patches=patches, commons=commons
    )
    if end != len(lnk) or lnk[-1:] != b'\0':
        raise ValueError('incomplete LNK2 object')

    text_sids = [sid for sid, nm in names.items() if nm == '.text']
    if len(text_sids) != 1:
        raise ValueError(f'expected one .text section, found {len(text_sids)}')
    text_sid = text_sids[0]
    member_text = bytes(sections.get(text_sid, b''))

    if (
        text_offset < 0
        or fn_bytes <= 0
        or text_offset % 4
        or fn_bytes % 4
        or text_offset + fn_bytes > len(member_text)
    ):
        raise ValueError(
            f'invalid function slice [{hex(text_offset)}, {hex(text_offset + fn_bytes)}) '
            f'within .text length {len(member_text)}'
        )

    text_exports = sorted((off, nm) for sid, off, nm in exports if sid == text_sid)
    if exported_in_lnk:
        if (text_offset, sdk_symbol) not in text_exports:
            raise ValueError(
                f'expected LNK2 export {sdk_symbol!r} at .text+{hex(text_offset)}'
            )
    for exp_off, exp_name in text_exports:
        if text_offset < exp_off < text_offset + fn_bytes:
            raise ValueError(
                f'unexpected LNK2 export {exp_name!r} at {hex(exp_off)} inside slice'
            )

    payload = bytearray(member_text[text_offset : text_offset + fn_bytes])
    if require_jr_ra_tail:
        if fn_bytes < 8:
            raise ValueError('function slice too short for jr $ra tail')
        ret_word, = struct.unpack_from('<I', payload, fn_bytes - 8)
        if ret_word != 0x03E00008:
            raise ValueError(
                f'expected jr $ra (0x03e00008) at +{hex(fn_bytes - 8)}, got {hex(ret_word)}'
            )

    ecoff_bases = _ecoff_section_bases(sections, names)
    allowed_import_set = set(allowed_imports)
    sec_ref_map = dict(section_refs or {})

    # Validate and translate every patch falling inside [text_offset, text_offset + fn_bytes).
    rel_records = []  # (rel_pos, elf_rtype, target_sym)
    needed_externs = []
    seen_externs = set()

    def note_extern(sym_name):
        if sym_name != sdk_symbol and sym_name not in seen_externs:
            seen_externs.add(sym_name)
            needed_externs.append(sym_name)

    hi_addends = []  # (rel_pos, target_sym, addend)
    lo_addends = []  # (rel_pos, target_sym, addend)

    for sid, pos, kind, expr in patches:
        if sid != text_sid:
            continue
        if not (text_offset <= pos < text_offset + fn_bytes):
            continue
        if kind not in RELOC_TYPES:
            raise ValueError(f'unsupported LNK2 relocation kind {kind} at +{hex(pos - text_offset)}')
        rel_pos = pos - text_offset
        if rel_pos % 4 or rel_pos + 4 > fn_bytes:
            raise ValueError(f'unaligned relocation at +{hex(rel_pos)}')

        etype, ename, addend = decode_lnk_expr(expr, names, imports)
        word, = struct.unpack_from('<I', payload, rel_pos)
        elf_rtype = RELOC_TYPES[kind]

        if etype == 'IMP':
            if ename not in allowed_import_set:
                raise ValueError(f'unexpected LNK2 import {ename!r} at +{hex(rel_pos)}')
            target_sym = ename
            sym_addend = addend
            if kind == 74:
                opcode = word & ~0x03FFFFFF
                if opcode not in (0x08000000, 0x0C000000) or (word & 0x03FFFFFF) != 0 or sym_addend != 0:
                    raise ValueError(f'invalid J26 import relocation at +{hex(rel_pos)}')
            else:
                half = (((sym_addend + 0x8000) >> 16) if kind == 82 else sym_addend) & 0xFFFF
                if (word & 0xFFFF) not in (0, half):
                    raise ValueError(f'unexpected HI16/LO16 import immediate at +{hex(rel_pos)}')
                struct.pack_into('<I', payload, rel_pos, (word & ~0xFFFF) | half)
        elif etype == 'SEC' and ename == '.text' and text_offset <= addend < text_offset + fn_bytes:
            # Intra-function jump/branch target: rebase relative to slice start (offset 0).
            if kind != 74 or addend % 4:
                raise ValueError(f'unsupported intra-function .text relocation kind={kind} at +{hex(rel_pos)}')
            opcode = word & ~0x03FFFFFF
            raw_imm = word & 0x03FFFFFF
            if opcode not in (0x08000000, 0x0C000000) or raw_imm not in (0, addend >> 2):
                raise ValueError(f'invalid intra-function J26 addend at +{hex(rel_pos)}')
            rebased_target = (addend - text_offset) >> 2
            struct.pack_into('<I', payload, rel_pos, opcode | rebased_target)
            target_sym = sdk_symbol
            sym_addend = 0
        elif etype == 'SEC':
            key = (ename, addend)
            if key not in sec_ref_map:
                raise ValueError(
                    f'unmapped member section reference {ename}+{hex(addend)} at +{hex(rel_pos)}'
                )
            target_sym, sym_addend = sec_ref_map[key]
            if kind == 74:
                if ename != '.text' or sym_addend != 0:
                    raise ValueError(f'invalid external J26 section reference at +{hex(rel_pos)}')
                opcode = word & ~0x03FFFFFF
                raw_imm = word & 0x03FFFFFF
                if opcode not in (0x08000000, 0x0C000000) or raw_imm not in (0, addend >> 2):
                    raise ValueError(f'invalid external J26 raw field at +{hex(rel_pos)}')
                struct.pack_into('<I', payload, rel_pos, opcode)
            elif kind == 82:
                if (word & 0xFFFF) != 0:
                    raise ValueError(f'nonzero HI16 raw field at +{hex(rel_pos)}: {hex(word & 0xFFFF)}')
                half = ((sym_addend + 0x8000) >> 16) & 0xFFFF
                struct.pack_into('<I', payload, rel_pos, (word & ~0xFFFF) | half)
            elif kind == 84:
                raw_imm = word & 0xFFFF
                expected_ecoff = (ecoff_bases.get(ename, 0) + addend) & 0xFFFF
                if raw_imm not in (0, expected_ecoff):
                    raise ValueError(
                        f'unexpected LO16 raw field at +{hex(rel_pos)}: '
                        f'got {hex(raw_imm)}, expected 0 or {hex(expected_ecoff)}'
                    )
                half = sym_addend & 0xFFFF
                struct.pack_into('<I', payload, rel_pos, (word & ~0xFFFF) | half)
        else:
            raise ValueError(f'unsupported expression type {etype!r}')

        if kind == 82:
            hi_addends.append((rel_pos, target_sym, sym_addend))
        elif kind == 84:
            lo_addends.append((rel_pos, target_sym, sym_addend))

        note_extern(target_sym)
        rel_records.append((rel_pos, elf_rtype, target_sym))

    # Sanity-check any non-zero HI16 addend has a matching LO16 against the same symbol.
    lo_pairs = {(sym, add) for _, sym, add in lo_addends}
    for rel_pos, sym, add in hi_addends:
        if add != 0 and (sym, add) not in lo_pairs:
            raise ValueError(
                f'HI16 with nonzero addend {sym}+{hex(add)} at +{hex(rel_pos)} lacks matching LO16'
            )

    # Assemble minimal 32-bit little-endian MIPS relocatable ELF (.text only).
    strings = bytearray(b'\0')
    symbols = bytearray(16)
    indices = {}
    headers = [None]
    section_names = bytearray(b'\0')

    def add_section(name, data, sh_type, flags, link=0, info=0, align=4, entsize=0):
        name_off = len(section_names)
        section_names.extend(name.encode('ascii') + b'\0')
        headers.append((name_off, data, sh_type, flags, link, info, align, entsize))
        return len(headers) - 1

    def add_symbol(name, value, size, st_type, shndx):
        if name in indices:
            raise ValueError(f'duplicate ELF symbol {name!r}')
        indices[name] = len(symbols) // 16
        symbols.extend(struct.pack('<IIIBBH', len(strings), value, size, 0x10 | st_type, 0, shndx))
        strings.extend(name.encode('ascii') + b'\0')

    first_global = 1
    text_shndx = add_section('.text', payload, 1, 6, align=4)

    add_symbol(sdk_symbol, 0, fn_bytes, 2, text_shndx)
    if tm3_function and tm3_function != sdk_symbol:
        add_symbol(tm3_function, 0, fn_bytes, 2, text_shndx)
    for ext_name in needed_externs:
        add_symbol(ext_name, 0, 0, 0, 0)

    rel_bytes = bytearray()
    for rel_pos, elf_rtype, target_sym in rel_records:
        rel_bytes.extend(struct.pack('<II', rel_pos, (indices[target_sym] << 8) | elf_rtype))

    symtab_shndx = 2 + (1 if rel_bytes else 0)
    if rel_bytes:
        add_section('.rel.text', rel_bytes, 9, 0, link=symtab_shndx, info=text_shndx, align=4, entsize=8)
    add_section('.symtab', symbols, 2, 0, link=symtab_shndx + 1, info=first_global, align=4, entsize=16)
    add_section('.strtab', strings, 3, 0, align=1)
    shstr_shndx = add_section('.shstrtab', section_names, 3, 0, align=1)

    elf = bytearray(52)
    shdrs = bytearray(40)
    for name_off, data, sh_type, flags, link, info, align, entsize in headers[1:]:
        elf.extend(bytes(-len(elf) % align))
        shdrs.extend(
            struct.pack('<10I', name_off, sh_type, flags, 0, len(elf), len(data), link, info, align, entsize)
        )
        elf.extend(data)
    elf.extend(bytes(-len(elf) % 4))
    struct.pack_into(
        '<16sHHIIIIIHHHHHH',
        elf,
        0,
        b'\x7fELF\x01\x01\x01' + bytes(9),
        1,        # ET_REL
        8,        # EM_MIPS
        1,        # EV_CURRENT
        0,        # e_entry
        0,        # e_phoff
        len(elf), # e_shoff
        0x1000,   # EF_MIPS_ABI_O32 (matches psyq_text_object.py)
        52,       # e_ehsize
        0,        # e_phentsize
        0,        # e_phnum
        40,       # e_shentsize
        len(headers),
        shstr_shndx,
    )
    return bytes(elf + shdrs), len(rel_records)


def load_receipt_row(stem, spec):
    receipt_path = ROOT / spec['receipt_csv']
    with receipt_path.open(newline='') as fh:
        matches = [row for row in csv.DictReader(fh) if row['stem'] == stem]
    if len(matches) != 1:
        raise ValueError(f'expected one receipt row for {stem} in {receipt_path}, found {len(matches)}')
    row = matches[0]
    if row['strict_credit_from_func'] != '0':
        raise ValueError(f'SDK function reuse must carry zero strict C credit: {stem}')
    return row


def extract_verified_func_elf(stem, *, archive_dir=None, archive_path=None):
    """Extract and hash-verify one single-function SDK ELF object."""
    if stem not in SDK_FUNCS:
        raise ValueError(f'unknown SDK function stem: {stem}')
    spec = SDK_FUNCS[stem]
    receipt = load_receipt_row(stem, spec)

    archive_name = spec['archive']
    expected_archive_sha = VERIFIED_ARCHIVES[archive_name]
    if archive_path is not None:
        lib_path = Path(archive_path)
    else:
        base_dir = Path(archive_dir) if archive_dir is not None else ROOT / 'tools/psyq_lib'
        lib_path = base_dir / archive_name
    if not lib_path.is_file():
        raise FileNotFoundError(
            f'missing user-supplied PsyQ archive {lib_path} (expected {archive_name} SHA-256 {expected_archive_sha})'
        )
    actual_archive_sha = hashlib.sha256(lib_path.read_bytes()).hexdigest()
    if actual_archive_sha != expected_archive_sha:
        raise ValueError(
            f'unverified {archive_name} SHA-256: got {actual_archive_sha}, expected {expected_archive_sha}'
        )
    if receipt['archive_sha256'] != expected_archive_sha:
        raise ValueError(f'receipt archive SHA-256 mismatch for {stem}')

    lnk = verify_sdk_text.read_member(lib_path, spec['member'])
    actual_member_sha = hashlib.sha256(lnk).hexdigest()
    if actual_member_sha != spec['member_sha256'] or actual_member_sha != receipt['member_sha256']:
        raise ValueError(
            f'member {spec["member"]} SHA-256 mismatch for {stem}: got {actual_member_sha}'
        )
    if int(receipt['address'], 0) != spec['address'] or int(receipt['bytes']) != spec['bytes']:
        raise ValueError(f'receipt address/bytes mismatch for {stem}')
    if int(receipt['text_offset'], 0) != spec['text_offset']:
        raise ValueError(f'receipt text_offset mismatch for {stem}')

    elf, reloc_count = slice_function_to_elf(
        lnk,
        sdk_symbol=spec['sdk_symbol'],
        tm3_function=spec['tm3_function'],
        text_offset=spec['text_offset'],
        fn_bytes=spec['bytes'],
        exported_in_lnk=spec.get('exported_in_lnk', True),
        allowed_imports=spec.get('allowed_imports', ()),
        section_refs=spec.get('section_refs', {}),
        require_jr_ra_tail=spec.get('require_jr_ra_tail', True),
    )
    if reloc_count != spec['reloc_count'] or reloc_count != int(receipt['reloc_count']):
        raise ValueError(
            f'relocation count mismatch for {stem}: got {reloc_count}, expected {spec["reloc_count"]}'
        )

    info = {
        'stem': stem,
        'archive': archive_name,
        'archive_sha256': actual_archive_sha,
        'member': spec['member'],
        'member_sha256': actual_member_sha,
        'sdk_symbol': spec['sdk_symbol'],
        'tm3_function': spec['tm3_function'],
        'address': spec['address'],
        'text_offset': spec['text_offset'],
        'bytes': spec['bytes'],
        'reloc_count': reloc_count,
        'function_sha256': receipt['function_sha256'],
    }
    return elf, info


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--archive-dir', type=Path, default=ROOT / 'tools/psyq_lib')
    parser.add_argument('--archive', type=Path, default=None)
    parser.add_argument('stem')
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    elf, _ = extract_verified_func_elf(
        args.stem, archive_dir=args.archive_dir, archive_path=args.archive
    )
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(elf)


if __name__ == '__main__':
    main()

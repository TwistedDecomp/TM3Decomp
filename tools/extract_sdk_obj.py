#!/usr/bin/env python3
"""Extract a hash-verified Sony PsyQ LIB1 archive member into a relocatable MIPS-I ELF .o.

This tool implements the verified SDK object reuse tier (0 strict assembly-free C
credit). It reads a user-supplied, gitignored Sony PsyQ archive (default directory:
tools/psyq_lib/), verifies BOTH the archive SHA-256 and the extracted member against
the committed CSV receipts (docs/libapi_sdk_object_reuse.csv,
docs/libcard_sdk_object_reuse.csv), rejects unexpected sections/relocations/padding,
and emits a standard MIPS-I ELF relocatable object for GNU ld.
"""
import argparse
import csv
import hashlib
from pathlib import Path
import struct

from psyq_libmatch import parse_lnk
import psyq_text_object
import verify_sdk_text

ROOT = Path(__file__).resolve().parent.parent

# Pinned SHA-256 digests of verified user-supplied Sony PsyQ SDK archives.
VERIFIED_ARCHIVES = {
    'libapi.lib': {
        'f4c2d61cbe1c55f01f7e0fdfe652a0771fc943f0e95e002ea1069a2774e7c41f': 'PsyQ LIBAPI.LIB (22,836 B)',
    },
    'libcard.lib': {
        '99b6b3f584836ddf156656f06c4b6d94108b802198dd2c3ef4c177e6376b7a38': 'PsyQ LIBCARD.LIB (6,148 B)',
    },
    'libc2.lib': {
        '3965220b722b90beb14445ee99591c344c05e338e7e7af2063c19f5fc5853e4f': 'PsyQ LIBC2.LIB (23,443 B)',
    },
    'libgte.lib': {
        'fe3987823fe668f36b572ebceec017f930881c9480eab786e2ca9219573ea48f': 'PsyQ 4.7 LIBGTE.LIB (364,068 B)',
    },
    '4.4/libgte.lib': {
        '419696c4f45156775e29f476ecee3daddd11bb82359004d9af7ef61ffc6493a2': 'PsyQ 4.4 LIBGTE.LIB (336,352 B)',
    },
    '4.5/libsn.lib': {
        '1ef99108b065166613a4bf6c5b46a74bd0f584e8a570926e8e0c66497e64f547': 'PsyQ 4.5 LIB/LIBSN.LIB',
    },
}

# Verified single-member archive objects eligible for direct object-reuse linking.
# Each entry is cross-checked at build time against its committed CSV receipt.
SDK_OBJECTS = {
    'libapi_a71': {
        'archive': 'libapi.lib',
        'receipt': 'docs/libapi_sdk_object_reuse.csv',
        'member_col': 'LIBAPI_member',
        'member': 'A71',
        'symbol': 'AddDrv',
        'address': 0x80063C84,
        'alias': 'func_80063C84',
    },
    'libapi_a72': {
        'archive': 'libapi.lib',
        'receipt': 'docs/libapi_sdk_object_reuse.csv',
        'member_col': 'LIBAPI_member',
        'member': 'A72',
        'symbol': 'DelDrv',
        'address': 0x80063C94,
        'alias': 'func_80063C94',
    },
    'libcard_a79': {
        'archive': 'libcard.lib',
        'receipt': 'docs/libcard_sdk_object_reuse.csv',
        'member_col': 'LIBCARD_member',
        'member': 'A79',
        'symbol': '_card_read',
        'address': 0x800569FC,
        'alias': 'func_800569FC',
    },
    'libcard_a92': {
        'archive': 'libcard.lib',
        'receipt': 'docs/libcard_sdk_object_reuse.csv',
        'member_col': 'LIBCARD_member',
        'member': 'A92',
        'symbol': '_card_status',
        'address': 0x80056A1C,
        'alias': 'func_80056A1C',
    },
    'libapi_a40': {
        'archive': 'libapi.lib',
        'receipt': 'docs/libapi_sdk_object_reuse.csv',
        'member_col': 'LIBAPI_member',
        'member': 'A40',
        'symbol': 'SwEnterCriticalSection',
        'address': 0x8005650C,
        'alias': 'func_8005650C',
    },
    'libapi_a41': {
        'archive': 'libapi.lib',
        'receipt': 'docs/libapi_sdk_object_reuse.csv',
        'member_col': 'LIBAPI_member',
        'member': 'A41',
        'symbol': 'SwExitCriticalSection',
        'address': 0x8005652C,
        'alias': 'func_8005652C',
    },
    'libc2_prnt': {
        'archive': 'libc2.lib',
        'receipt': 'docs/libc2_sdk_object_reuse.csv',
        'member_col': 'LIBC2_member',
        'member': 'PRNT',
        'object_sha256': '0f0a58e251aba8b0c728da01e7002e6ed2bc93ef62d98c2c1cfff6ed10c0287e',
        'member_text_bytes': 1696,
        'symbol': 'prnt',
        'address': 0x8005A52C,
        'alias': 'func_8005A52C',
        'allowed_imports': ['_ctype_', '_putchar', '_putchar_flash', 'memchr', 'strlen'],
        'allowed_reloc_kinds': [16, 74, 82, 84],
        'receipt_import_addresses': {
            '_ctype_': 0x80080D50,
            'memchr': 0x8005663C,
            'strlen': 0x8005692C,
            '_putchar': 0x8005ABCC,
            '_putchar_flash': 0x8005ACC8,
        },
        'rodata_address': 0x80088CC0,
        'rodata_bytes': 544,
        'rodata_raw_sha256': '1093cb304410fc2c739ec9b16d9385ac027fb2f880d8c54b12c175777e2dbe29',
        'rodata_sha256': '48605e26bf1ac9270edb10ff653ff8d7f26b273fb5c69cf16beb6f6000d83080',
        'rodata_exports': [],
        'extra_rodata_symbols': [
            (0x000, 'D_80088CC0'),
            (0x014, 'D_80088CD4'),
            (0x01C, 'D_80088CDC'),
            (0x030, 'jtbl_80088CF0'),
        ],
    },
    'libc2_setjmp': {
        'archive': 'libc2.lib',
        'receipt': 'docs/libc2_sdk_object_reuse.csv',
        'member_col': 'LIBC2_member',
        'member': 'SETJMP',
        'object_sha256': '960745fc35cdbda49db4acaf25eac753a870b27f29b05abafcc2a06a08669390',
        'member_text_bytes': 128,
        'functions': [
            {'symbol': 'setjmp',  'address': 0x8006019C, 'alias': 'func_8006019C', 'offset': 0x00},
            {'symbol': 'longjmp', 'address': 0x800601D8, 'alias': 'func_800601D8', 'offset': 0x3C},
        ],
    },
    'libsn45_udivmoddi4': {
        'archive': '4.5/libsn.lib',
        'receipt': 'docs/libsn_sdk_object_reuse.csv',
        'member_col': 'LIBSN_member',
        'member': '_UDIVMOD',
        'object_sha256': '641fa78fe535be3aee75a8c24a556f37381e080aca3a0444bb7581fb80082d4b',
        'member_text_bytes': 1552,
        'symbol': '__udivmoddi4',
        'address': 0x80062544,
        'alias': 'func_80062544',
        'allowed_reloc_kinds': [74, 82, 84],
        'rodata_address': 0x80089340,
        'rodata_bytes': 256,
        'rodata_raw_sha256': '14a5d850c255623f9472e3c650abce0c78d32f0276b315b3a276a0462d97a1ac',
        'rodata_sha256': '14a5d850c255623f9472e3c650abce0c78d32f0276b315b3a276a0462d97a1ac',
        'rodata_exports': [],
        'extra_rodata_symbols': [(0x000, 'D_80089340')],
    },
    'libgte44_msc01': {
        'archive': '4.4/libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'MSC01',
        'symbol': 'SquareRoot0',
        'address': 0x8005B21C,
        'alias': 'func_8005B21C',
        'allowed_imports': ['SQRT'],
        'allowed_reloc_kinds': [82, 84],
        'receipt_import_addresses': {'SQRT': 0x800817D0},
    },
    'libgte44_msc09': {
        'archive': '4.4/libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'MSC09',
        'symbol': 'SquareRoot12',
        'address': 0x8005B2AC,
        'alias': 'func_8005B2AC',
        'allowed_imports': ['SQRT'],
        'allowed_reloc_kinds': [82, 84],
        'receipt_import_addresses': {'SQRT': 0x800817D0},
    },
    'libgte_mtx_000': {
        'archive': 'libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'MTX_000',
        'symbol': 'MulMatrix0',
        'address': 0x8005B34C,
        'alias': 'func_8005B34C',
    },
    'libgte_mtx_003': {
        'archive': 'libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'MTX_003',
        'symbol': 'CompMatrix',
        'address': 0x8005B45C,
        'alias': 'func_8005B45C',
    },
    'libgte_mtx_004': {
        'archive': 'libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'MTX_004',
        'symbol': 'ApplyMatrixLV',
        'address': 0x8005B5BC,
        'alias': 'func_8005B5BC',
    },
    'libgte44_mtx_006': {
        'archive': '4.4/libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'MTX_006',
        'allowed_imports': ['printf'],
        'allowed_reloc_kinds': [74, 82, 84],
        'receipt_import_addresses': {'printf': 0x8005A4EC},
        'data_address': 0x80081950,
        'data_bytes': 784,
        'data_sha256': '788ef916e81e4b06dae6fb7e231f41243d4b511e92bad5936cb1edde488cb5ec',
        'data_exports': [],
        'extra_data_symbols': [
            (0x000, 'D_80081950'),
            (0x00C, 'D_8008195C'),
            (0x010, 'D_80081960'),
            (0x290, 'D_80081BE0'),
            (0x2C1, 'D_80081C11'),
        ],
        'functions': [
            {'symbol': 'PushMatrix', 'address': 0x8005B71C, 'alias': 'func_8005B71C', 'offset': 0x00},
            {'symbol': 'PopMatrix',  'address': 0x8005B7C0, 'alias': 'func_8005B7C0', 'offset': 0xA4},
        ],
    },
    'libgte_mtx_03': {
        'archive': 'libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'MTX_03',
        'symbol': 'MulMatrix',
        'address': 0x8005B86C,
        'alias': 'func_8005B86C',
    },
    'libgte_mtx_05': {
        'archive': 'libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'MTX_05',
        'symbol': 'ApplyMatrix',
        'address': 0x8005B97C,
        'alias': 'func_8005B97C',
    },
    'libgte_mtx_06': {
        'archive': 'libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'MTX_06',
        'symbol': 'ApplyMatrixSV',
        'address': 0x8005B9CC,
        'alias': 'func_8005B9CC',
    },
    'libgte_mtx_08': {
        'archive': 'libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'MTX_08',
        'symbol': 'ScaleMatrix',
        'address': 0x8005BA2C,
        'alias': 'func_8005BA2C',
    },
    'libgte_mtx_09': {
        'archive': 'libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'MTX_09',
        'symbol': 'SetRotMatrix',
        'address': 0x8005BB6C,
        'alias': 'func_8005BB6C',
    },
    'libgte_mtx_10': {
        'archive': 'libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'MTX_10',
        'symbol': 'SetLightMatrix',
        'address': 0x8005BB9C,
        'alias': 'func_8005BB9C',
    },
    'libgte_mtx_11': {
        'archive': 'libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'MTX_11',
        'symbol': 'SetColorMatrix',
        'address': 0x8005BBCC,
        'alias': 'func_8005BBCC',
    },
    'libgte_mtx_12': {
        'archive': 'libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'MTX_12',
        'symbol': 'SetTransMatrix',
        'address': 0x8005BBFC,
        'alias': 'func_8005BBFC',
    },
    'libgte_reg08': {
        'archive': 'libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'REG08',
        'symbol': 'ReadGeomOffset',
        'address': 0x8005BC1C,
        'alias': 'func_8005BC1C',
    },
    'libgte_reg10': {
        'archive': 'libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'REG10',
        'symbol': 'SetBackColor',
        'address': 0x8005BC3C,
        'alias': 'func_8005BC3C',
    },
    'libgte_smp_02': {
        'archive': 'libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'SMP_02',
        'symbol': 'RotTransPers',
        'address': 0x8005C17C,
        'alias': 'func_8005C17C',
    },
    'libgte_smp_03': {
        'archive': 'libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'SMP_03',
        'symbol': 'RotTransPers3',
        'address': 0x8005C1AC,
        'alias': 'func_8005C1AC',
    },
    'libgte_smp_04': {
        'archive': 'libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'SMP_04',
        'symbol': 'RotTrans',
        'address': 0x8005C20C,
        'alias': 'func_8005C20C',
    },
    'libgte_cmb_00': {
        'archive': 'libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'CMB_00',
        'symbol': 'RotTransPers4',
        'address': 0x8005C23C,
        'alias': 'func_8005C23C',
    },
    'libgte_cmb_04': {
        'archive': 'libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'CMB_04',
        'symbol': 'RotNclip3',
        'address': 0x8005C2BC,
        'alias': 'func_8005C2BC',
    },
    'libgte_cmb_05': {
        'archive': 'libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'CMB_05',
        'symbol': 'RotNclip4',
        'address': 0x8005C34C,
        'alias': 'func_8005C34C',
    },
    'libgte_fgo_00': {
        'archive': 'libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'FGO_00',
        'symbol': 'TransposeMatrix',
        'address': 0x8005C3FC,
        'alias': 'func_8005C3FC',
    },
    'libgte44_fgo_01': {
        'archive': '4.4/libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'FGO_01',
        'symbol': 'RotMatrix',
        'address': 0x8005C43C,
        'alias': 'func_8005C43C',
        'allowed_imports': ['rcossin_tbl'],
        'allowed_reloc_kinds': [74, 82, 84],
        'receipt_import_addresses': {'rcossin_tbl': 0x80081C60},
    },
    'libgte44_fgo_04': {
        'archive': '4.4/libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'FGO_04',
        'symbol': 'RotMatrixX',
        'address': 0x8005C6CC,
        'alias': 'func_8005C6CC',
        'allowed_imports': ['rcossin_tbl'],
        'allowed_reloc_kinds': [74, 82, 84],
        'receipt_import_addresses': {'rcossin_tbl': 0x80081C60},
    },
    'libgte44_fgo_05': {
        'archive': '4.4/libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'FGO_05',
        'symbol': 'RotMatrixY',
        'address': 0x8005C86C,
        'alias': 'func_8005C86C',
        'allowed_imports': ['rcossin_tbl'],
        'allowed_reloc_kinds': [74, 82, 84],
        'receipt_import_addresses': {'rcossin_tbl': 0x80081C60},
    },
    'libgte44_fgo_06': {
        'archive': '4.4/libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'FGO_06',
        'symbol': 'RotMatrixZ',
        'address': 0x8005CA0C,
        'alias': 'func_8005CA0C',
        'allowed_imports': ['rcossin_tbl'],
        'allowed_reloc_kinds': [74, 82, 84],
        'receipt_import_addresses': {'rcossin_tbl': 0x80081C60},
    },
    'libgte44_ratan': {
        'archive': '4.4/libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'RATAN',
        'symbol': 'ratan2',
        'address': 0x8005CBAC,
        'alias': 'func_8005CBAC',
        'allowed_reloc_kinds': [74, 82, 84],
        'data_address': 0x80085C60,
        'data_bytes': 2064,
        'data_sha256': '423668b6164114405675398f08d4623fee2dad1a203d0e4958d4b70341969d02',
        'data_exports': [(0x0, 'ratan_tbl')],
        'extra_data_symbols': [(0x0, 'D_80085C60')],
    },
    'libgte44_smp': {
        'archive': '4.4/libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'SMP',
        'functions': [
            {'symbol': 'LocalLight',      'address': 0x8005BC8C, 'alias': 'func_8005BC8C', 'offset': 0x000},
            {'symbol': 'DpqColor',        'address': 0x8005BCB0, 'alias': 'func_8005BCB0', 'offset': 0x024},
            {'symbol': 'NormalColor',     'address': 0x8005BCCC, 'alias': 'func_8005BCCC', 'offset': 0x040},
            {'symbol': 'NormalColor3',    'address': 0x8005BCE8, 'alias': 'func_8005BCE8', 'offset': 0x05C},
            {'symbol': 'NormalColorDpq',  'address': 0x8005BD24, 'alias': 'func_8005BD24', 'offset': 0x098},
            {'symbol': 'NormalColorDpq3', 'address': 0x8005BD48, 'alias': 'func_8005BD48', 'offset': 0x0BC},
            {'symbol': 'NormalColorCol',  'address': 0x8005BD90, 'alias': 'func_8005BD90', 'offset': 0x104},
            {'symbol': 'NormalColorCol3', 'address': 0x8005BDB0, 'alias': 'func_8005BDB0', 'offset': 0x124},
            {'symbol': 'ColorDpq',        'address': 0x8005BDF4, 'alias': 'func_8005BDF4', 'offset': 0x168},
            {'symbol': 'ColorCol',        'address': 0x8005BE1C, 'alias': 'func_8005BE1C', 'offset': 0x190},
            {'symbol': 'AverageSZ3',      'address': 0x8005BE40, 'alias': 'func_8005BE40', 'offset': 0x1B4},
            {'symbol': 'AverageSZ4',      'address': 0x8005BE50, 'alias': 'func_8005BE50', 'offset': 0x1C4},
        ],
    },
    'libgte44_smp_00': {
        'archive': '4.4/libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'SMP_00',
        'functions': [
            {'symbol': 'LightColor',     'address': 0x8005BE6C, 'alias': 'func_8005BE6C', 'offset': 0x000},
            {'symbol': 'DpqColorLight',  'address': 0x8005BE94, 'alias': 'func_8005BE94', 'offset': 0x028},
            {'symbol': 'DpqColor3',      'address': 0x8005BEBC, 'alias': 'func_8005BEBC', 'offset': 0x050},
            {'symbol': 'Intpl',          'address': 0x8005BEF8, 'alias': 'func_8005BEF8', 'offset': 0x08C},
            {'symbol': 'Square12',       'address': 0x8005BF1C, 'alias': 'func_8005BF1C', 'offset': 0x0B0},
            {'symbol': 'Square0',        'address': 0x8005BF44, 'alias': 'func_8005BF44', 'offset': 0x0D8},
            {'symbol': 'AverageZ3',      'address': 0x8005BF6C, 'alias': 'func_8005BF6C', 'offset': 0x100},
            {'symbol': 'AverageZ4',      'address': 0x8005BF8C, 'alias': 'func_8005BF8C', 'offset': 0x120},
            {'symbol': 'OuterProduct12', 'address': 0x8005BFB0, 'alias': 'func_8005BFB0', 'offset': 0x144},
            {'symbol': 'OuterProduct0',  'address': 0x8005C008, 'alias': 'func_8005C008', 'offset': 0x19C},
            {'symbol': 'Lzc',            'address': 0x8005C060, 'alias': 'func_8005C060', 'offset': 0x1F4},
        ],
    },
    'libgte44_smp_01': {
        'archive': '4.4/libgte.lib',
        'receipt': 'docs/libgte_sdk_object_reuse.csv',
        'member_col': 'LIBGTE_member_44',
        'member': 'SMP_01',
        'functions': [
            {'symbol': 'RotTransSV', 'address': 0x8005C07C, 'alias': 'func_8005C07C', 'offset': 0x000},
            {'symbol': 'SquareSS12', 'address': 0x8005C0AC, 'alias': 'func_8005C0AC', 'offset': 0x030},
            {'symbol': 'SquareSS0',  'address': 0x8005C0E4, 'alias': 'func_8005C0E4', 'offset': 0x068},
            {'symbol': 'SquareSL12', 'address': 0x8005C11C, 'alias': 'func_8005C11C', 'offset': 0x0A0},
            {'symbol': 'SquareSL0',  'address': 0x8005C14C, 'alias': 'func_8005C14C', 'offset': 0x0D0},
        ],
    },
}


def spec_functions(spec):
    """Return the normalized list of function descriptors for a single- or multi-function spec."""
    if 'functions' in spec:
        return list(spec['functions'])
    return [{
        'symbol': spec['symbol'],
        'address': spec['address'],
        'alias': spec.get('alias'),
        'offset': spec.get('offset', 0),
    }]


def load_receipt_rows(spec, root=ROOT):
    """Load and cross-check every receipt row belonging to this archive member."""
    receipt_path = root / spec['receipt']
    with receipt_path.open(newline='') as handle:
        all_rows = list(csv.DictReader(handle))
    matched = []
    for fn in spec_functions(spec):
        rows = [
            row for row in all_rows
            if (row.get('sdk_symbol') or row.get('function')) == fn['symbol']
            and row[spec['member_col']].upper() == spec['member'].upper()
        ]
        if len(rows) != 1:
            raise ValueError(
                f"expected 1 receipt row for {fn['symbol']} ({spec['member']}) in {receipt_path}, found {len(rows)}"
            )
        row = rows[0]
        if int(row['address'], 16) != fn['address']:
            raise ValueError(f"receipt address mismatch for {fn['symbol']}: {row['address']}")
        if 'tm3_function' in row and fn.get('alias') and row['tm3_function'] != fn['alias']:
            raise ValueError(f"receipt alias mismatch for {fn['symbol']}: {row['tm3_function']}")
        if spec['member_col'] == 'LIBGTE_member_44' and 'member_offset_44' in row:
            if int(row['member_offset_44'], 0) != fn.get('offset', 0):
                raise ValueError(
                    f"receipt offset mismatch for {fn['symbol']}: {row['member_offset_44']} != {fn.get('offset', 0)}"
                )
        if 'text_offset' in row:
            if int(row['text_offset'], 0) != fn.get('offset', 0):
                raise ValueError(
                    f"receipt text_offset mismatch for {fn['symbol']}: {row['text_offset']} != {fn.get('offset', 0)}"
                )
        if row['strict_credit_from_object'] != '0':
            raise ValueError(f"SDK object reuse must carry 0 strict credit: {row['strict_credit_from_object']}")
        matched.append((fn, row))
    return matched


def load_receipt_row(spec, root=ROOT):
    rows = load_receipt_rows(spec, root=root)
    if len(rows) != 1:
        raise ValueError(f"expected single-function spec for load_receipt_row, got {len(rows)}")
    return rows[0][1]


def _eval_lnk_expr(expr, imports, import_addrs, section_bases):
    """Evaluate a minimal LNK2 relocation expression for receipt hash checking only."""
    def read(pos):
        op = expr[pos]
        if op == 0:
            return int.from_bytes(expr[pos + 1:pos + 5], 'little'), pos + 5
        if op == 2:
            sym = imports[int.from_bytes(expr[pos + 1:pos + 3], 'little')]
            return import_addrs[sym], pos + 3
        if op == 4:
            sid = int.from_bytes(expr[pos + 1:pos + 3], 'little')
            return section_bases[sid], pos + 3
        if op in (44, 46):
            right, mid = read(pos + 1)
            left, end = read(mid)
            return (left + right if op == 44 else left - right), end
        raise ValueError(f'unsupported LNK2 relocation op {op}')
    value, end = read(0)
    if end != len(expr):
        raise ValueError('trailing bytes in LNK2 relocation expression')
    return value & 0xffffffff


def _relocate_sections_for_receipt(text, text_id, base_addr, patches, imports, import_addrs,
                                   extra_section_bases=None, rdata=b'', rdata_id=None):
    """Apply LNK2 patches to copies of .text (and .rdata) purely to verify committed retail hashes."""
    bufs = {text_id: bytearray(text)}
    if rdata_id is not None:
        bufs[rdata_id] = bytearray(rdata)
    section_bases = {text_id: base_addr}
    if extra_section_bases:
        section_bases.update(extra_section_bases)
    for sid, pos, kind, expr in patches:
        if sid not in bufs or pos % 4 or pos + 4 > len(bufs[sid]):
            raise ValueError(f'invalid relocation site sid={sid} pos=0x{pos:X}')
        buf = bufs[sid]
        addr = _eval_lnk_expr(expr, imports, import_addrs, section_bases)
        word, = struct.unpack_from('<I', buf, pos)
        if kind == 16:
            if sid != rdata_id:
                raise ValueError(f'unexpected kind=16 relocation outside .rdata (sid={sid})')
            if word not in (0, (addr - base_addr) & 0xffffffff):
                raise ValueError(f'unexpected .rdata kind=16 word 0x{word:08X} for target 0x{addr:08X}')
            word = addr
        elif kind == 74:
            if sid != text_id:
                raise ValueError(f'unexpected jump relocation outside .text (sid={sid})')
            if (word & ~0x03ffffff) not in (0x08000000, 0x0c000000):
                raise ValueError(f'unexpected jump opcode 0x{word:08X}')
            if addr % 4 or (addr >> 28) != ((base_addr + pos + 4) >> 28):
                raise ValueError(f'jump target 0x{addr:08X} out of range')
            word = (word & ~0x03ffffff) | ((addr >> 2) & 0x03ffffff)
        elif kind == 82:
            if sid != text_id:
                raise ValueError(f'unexpected HI16 relocation outside .text (sid={sid})')
            if word & 0xffff:
                raise ValueError(f'nonzero HI16 immediate in 0x{word:08X}')
            word |= ((addr + 0x8000) >> 16) & 0xffff
        elif kind == 84:
            if sid != text_id:
                raise ValueError(f'unexpected LO16 relocation outside .text (sid={sid})')
            imm = word & 0xffff
            if imm:
                # Sony LNK2 archive objects may leave (len(text) + sec_off) in LO16 for local
                # .data/.rdata references, or the explicit addend for import+const expressions.
                valid_local_imm = extra_section_bases and any(
                    imm == (len(text) + (addr - sec_base)) & 0xffff
                    for sec_base in extra_section_bases.values()
                )
                valid_import_imm = (
                    len(expr) == 9 and expr[0] in (44, 46) and expr[1] == 0 and expr[6] == 2
                    and imm == (
                        (-int.from_bytes(expr[2:6], 'little') if expr[0] == 46
                         else int.from_bytes(expr[2:6], 'little')) & 0xffff
                    )
                )
                if not (valid_local_imm or valid_import_imm):
                    raise ValueError(f'nonzero LO16 immediate in 0x{word:08X}')
            word = (word & ~0xffff) | (addr & 0xffff)
        else:
            raise ValueError(f'unsupported relocation kind {kind}')
        struct.pack_into('<I', buf, pos, word)
    return bytes(bufs[text_id]), (bytes(bufs[rdata_id]) if rdata_id is not None else b'')


def extract_verified_elf(stem, archive_dir=None, archive_path=None, root=ROOT):
    if stem not in SDK_OBJECTS:
        raise ValueError(f'unknown verified SDK object stem: {stem!r}')
    spec = SDK_OBJECTS[stem]
    fn_rows = load_receipt_rows(spec, root=root)

    lib_path = Path(archive_path) if archive_path is not None else Path(archive_dir or (root / 'tools/psyq_lib')) / spec['archive']
    if not lib_path.is_file():
        raise FileNotFoundError(
            f"missing user-supplied Sony PsyQ archive {lib_path}; "
            f"place verified {spec['archive']} in tools/psyq_lib/ or set PSYQ_LIB_DIR"
        )

    archive_bytes = lib_path.read_bytes()
    archive_sha = hashlib.sha256(archive_bytes).hexdigest()
    allowed = VERIFIED_ARCHIVES[spec['archive']]
    if archive_sha not in allowed:
        raise ValueError(
            f"unverified {spec['archive']} SHA-256 {archive_sha}; "
            f"expected one of {sorted(allowed)}"
        )

    lnk = verify_sdk_text.read_member(lib_path, spec['member'])
    object_sha = hashlib.sha256(lnk).hexdigest()
    expected_obj_sha = spec.get('object_sha256')
    if expected_obj_sha is None and spec['member_col'] == 'LIBGTE_member_44':
        expected_obj_sha = fn_rows[0][1].get('object_sha256_44')
    if expected_obj_sha is not None and object_sha != expected_obj_sha:
        raise ValueError(f"{stem} object SHA-256 mismatch: {object_sha} != {expected_obj_sha}")

    imports, patches, commons = {}, [], {}
    sections, names, exports, _, end = parse_lnk(lnk, 0, imports=imports, patches=patches, commons=commons)
    if end != len(lnk) or lnk[-1:] != b'\0':
        raise ValueError(f"incomplete LNK2 parse for {spec['archive']}::{spec['member']}")

    has_data = spec.get('data_address') is not None
    has_rodata = spec.get('rodata_address') is not None
    expected_sections = {'.text'}
    if has_data:
        expected_sections.add('.data')
    if has_rodata:
        expected_sections.add('.rdata')
    non_empty = {names[sid]: bytes(data) for sid, data in sections.items() if data}
    if set(non_empty) != expected_sections:
        raise ValueError(f"expected {sorted(expected_sections)} member for {stem}, got {sorted(non_empty)}")

    allowed_imports = sorted(spec.get('allowed_imports', ()))
    allowed_reloc_kinds = set(spec.get('allowed_reloc_kinds', ()))
    if commons:
        raise ValueError(f"unexpected commons in {stem}: {commons}")
    if sorted(set(imports.values())) != allowed_imports:
        raise ValueError(
            f"unexpected imports in {stem}: {sorted(set(imports.values()))} != {allowed_imports}"
        )
    if patches and not allowed_reloc_kinds:
        raise ValueError(f"unexpected relocations in {stem}: {len(patches)}")
    bad_kinds = sorted({kind for _, _, kind, _ in patches if kind not in allowed_reloc_kinds})
    if bad_kinds:
        raise ValueError(f"unexpected relocation kinds in {stem}: {bad_kinds}")

    text_id, = [sid for sid, name in names.items() if name == '.text']
    text_exports = sorted((off, name) for sid, off, name in exports if sid == text_id)
    expected_exports = sorted((fn.get('offset', 0), fn['symbol']) for fn, _ in fn_rows)
    if text_exports != expected_exports:
        raise ValueError(f"unexpected .text exports in {stem}: {text_exports!r} != {expected_exports!r}")

    data_id = None
    data_bytes = 0
    data_sha = None
    data_symbols = []
    rodata_id = None
    rodata_bytes = 0
    rodata_sha = None
    rodata_symbols = []
    rdata = b''
    extra_section_bases = {}
    if has_data:
        data_id, = [sid for sid, name in names.items() if name == '.data']
        data = non_empty['.data']
        data_bytes = len(data)
        if data_bytes != spec['data_bytes']:
            raise ValueError(f"{stem} .data size {data_bytes} != expected {spec['data_bytes']}")
        data_sha = hashlib.sha256(data).hexdigest()
        if data_sha != spec['data_sha256']:
            raise ValueError(f"{stem} .data SHA-256 mismatch: {data_sha} != {spec['data_sha256']}")
        data_exports = sorted((off, name) for sid, off, name in exports if sid == data_id)
        expected_data_exports = sorted(spec.get('data_exports', ()))
        if data_exports != expected_data_exports:
            raise ValueError(f"unexpected .data exports in {stem}: {data_exports!r} != {expected_data_exports!r}")
        data_symbols = sorted(set(data_exports) | set(spec.get('extra_data_symbols', ())))
        extra_section_bases[data_id] = spec['data_address']

    if has_rodata:
        rodata_id, = [sid for sid, name in names.items() if name == '.rdata']
        rdata = non_empty['.rdata']
        rodata_bytes = len(rdata)
        if rodata_bytes != spec['rodata_bytes']:
            raise ValueError(f"{stem} .rdata size {rodata_bytes} != expected {spec['rodata_bytes']}")
        rodata_raw_sha = hashlib.sha256(rdata).hexdigest()
        if 'rodata_raw_sha256' in spec and rodata_raw_sha != spec['rodata_raw_sha256']:
            raise ValueError(f"{stem} raw .rdata SHA-256 mismatch: {rodata_raw_sha} != {spec['rodata_raw_sha256']}")
        rodata_exports = sorted((off, name) for sid, off, name in exports if sid == rodata_id)
        expected_rodata_exports = sorted(spec.get('rodata_exports', ()))
        if rodata_exports != expected_rodata_exports:
            raise ValueError(f"unexpected .rdata exports in {stem}: {rodata_exports!r} != {expected_rodata_exports!r}")
        rodata_symbols = sorted(set(rodata_exports) | set(spec.get('extra_rodata_symbols', ())))
        extra_section_bases[rodata_id] = spec['rodata_address']

    other_exports = [
        (names[sid], off, name) for sid, off, name in exports
        if sid not in (text_id, data_id, rodata_id)
    ]
    if other_exports:
        raise ValueError(f"unexpected non-.text/.data/.rdata exports in {stem}: {other_exports!r}")

    text = non_empty['.text']
    if 'member_text_bytes' in spec:
        expected_member_bytes = spec['member_text_bytes']
    else:
        expected_member_bytes = int(fn_rows[0][1].get('member_text_bytes') or fn_rows[0][1]['member_text_bytes_44'])
    if len(text) != expected_member_bytes:
        raise ValueError(f"{stem} .text size {len(text)} != expected {expected_member_bytes}")

    member_sha = hashlib.sha256(text).hexdigest()
    if len(fn_rows) == 1 and 'member_text_sha256' in fn_rows[0][1]:
        if member_sha != fn_rows[0][1]['member_text_sha256']:
            raise ValueError(f"{stem} member_text_sha256 mismatch: {member_sha} != {fn_rows[0][1]['member_text_sha256']}")

    ordered_fn_rows = sorted(fn_rows, key=lambda pair: pair[0].get('offset', 0))
    base_addr = ordered_fn_rows[0][0]['address'] - ordered_fn_rows[0][0].get('offset', 0)
    if patches:
        receipt_text, receipt_rdata = _relocate_sections_for_receipt(
            text, text_id, base_addr, patches, imports, spec.get('receipt_import_addresses', {}),
            extra_section_bases=extra_section_bases or None,
            rdata=rdata, rdata_id=rodata_id,
        )
    else:
        receipt_text, receipt_rdata = text, rdata

    if has_rodata:
        rodata_sha = hashlib.sha256(receipt_rdata).hexdigest()
        if rodata_sha != spec['rodata_sha256']:
            raise ValueError(f"{stem} relocated .rdata SHA-256 mismatch: {rodata_sha} != {spec['rodata_sha256']}")

    symbol_sizes = {}
    aliases = []
    covered = bytearray(len(text))
    total_fn_bytes = 0
    fn_infos = []
    for fn, row in ordered_fn_rows:
        off = fn.get('offset', 0)
        fn_bytes = int(row['bytes'])
        if off < 0 or fn_bytes <= 0 or fn_bytes % 4 != 0 or off + fn_bytes > len(text):
            raise ValueError(f"invalid function range {off}+{fn_bytes} for {fn['symbol']} in {stem}")
        if any(covered[off:off + fn_bytes]):
            raise ValueError(f"overlapping function range for {fn['symbol']} in {stem}")
        covered[off:off + fn_bytes] = b'\x01' * fn_bytes
        fn_sha = hashlib.sha256(receipt_text[off:off + fn_bytes]).hexdigest()
        expected_fn_sha = row.get('function_sha256') or row['text_sha256']
        if fn_sha != expected_fn_sha:
            raise ValueError(f"{stem}::{fn['symbol']} function_sha256 mismatch: {fn_sha} != {expected_fn_sha}")
        symbol_sizes[fn['symbol']] = fn_bytes
        if fn.get('alias') and fn['alias'] != fn['symbol']:
            aliases.append((fn['alias'], fn['symbol']))
        total_fn_bytes += fn_bytes
        fn_infos.append({
            'symbol': fn['symbol'],
            'alias': fn.get('alias'),
            'address': fn['address'],
            'offset': off,
            'bytes': fn_bytes,
            'function_sha256': fn_sha,
        })

    uncovered_bytes = bytes(b for b, used in zip(text, covered) if not used)
    if any(uncovered_bytes):
        raise ValueError(f"{stem} has nonzero uncovered padding bytes: {uncovered_bytes.hex()}")

    elf = psyq_text_object.as_elf(
        lnk,
        symbol_sizes=symbol_sizes,
        aliases=aliases,
        allow_multi_text_exports=len(fn_rows) > 1,
        allow_data_section=has_data,
        extra_data_symbols=spec.get('extra_data_symbols'),
        extra_rodata_symbols=spec.get('extra_rodata_symbols'),
    )
    first = fn_infos[0]
    return bytes(elf), {
        'stem': stem,
        'archive': spec['archive'],
        'archive_sha256': archive_sha,
        'member': spec['member'],
        'symbol': first['symbol'],
        'alias': first['alias'],
        'address': first['address'],
        'functions': fn_infos,
        'function_bytes': total_fn_bytes,
        'member_text_bytes': expected_member_bytes,
        'trailing_pad_bytes': len(uncovered_bytes),
        'data_address': spec.get('data_address'),
        'data_bytes': data_bytes,
        'data_sha256': data_sha,
        'data_symbols': data_symbols,
        'rodata_address': spec.get('rodata_address'),
        'rodata_bytes': rodata_bytes,
        'rodata_sha256': rodata_sha,
        'rodata_symbols': rodata_symbols,
        'reloc_count': len(patches),
        'imports': allowed_imports,
        'object_sha256': object_sha,
        'member_text_sha256': member_sha,
        'function_sha256': first['function_sha256'],
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('stem', nargs='?', help='Verified SDK object stem (e.g. libapi_a71)')
    parser.add_argument('output', nargs='?', type=Path, help='Output ELF .o path')
    parser.add_argument('--archive-dir', type=Path, default=ROOT / 'tools/psyq_lib',
                        help='Directory containing user-supplied Sony PsyQ .lib archives')
    parser.add_argument('--archive', type=Path, default=None,
                        help='Explicit path to the Sony PsyQ .lib archive')
    parser.add_argument('--list', action='store_true', help='List registered verified SDK object stems')
    parser.add_argument('--quiet', action='store_true', help='Suppress summary output')
    args = parser.parse_args()

    if args.list:
        for stem in sorted(SDK_OBJECTS):
            print(stem)
        return
    if not args.stem or args.output is None:
        parser.error('stem and output are required unless --list is given')

    try:
        elf, info = extract_verified_elf(args.stem, archive_dir=args.archive_dir, archive_path=args.archive)
    except (OSError, ValueError) as exc:
        parser.exit(1, f'extract_sdk_obj: {exc}\n')

    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(elf)
    if not args.quiet:
        extra_notes = []
        if info['data_bytes']:
            extra_notes.append(f"{info['data_bytes']} B .data @ 0x{info['data_address']:08X}")
        if info['rodata_bytes']:
            extra_notes.append(f"{info['rodata_bytes']} B .rodata @ 0x{info['rodata_address']:08X}")
        extra_suffix = (', ' + ', '.join(extra_notes)) if extra_notes else ''
        print(
            f"sdkobj {info['stem']}: {info['archive']}::{info['member']} -> {args.output} "
            f"({info['symbol']}/{info['alias']} @ 0x{info['address']:08X}, "
            f"{info['function_bytes']} B fn + {info['trailing_pad_bytes']} B pad = {info['member_text_bytes']} B .text{extra_suffix})"
        )


if __name__ == '__main__':
    main()

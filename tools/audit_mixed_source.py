"""Verify the project's approved mixed C/assembly functions against retail.

Run from the repo root after make check. CSV is written to standard output.

A mixed-source function keeps its game logic in C but contains a small,
explicitly approved piece of inline assembly. It is never part of the
assembly-free C census in audit_reference.py, which screens such objects out.
This ledger is separate so that a combined total counts each byte once.

Approved entries:

  * main and scratchpad_entity_update (func_8004AB6C; owner approved
    2026-11-27), whose scratchpad stack switch comes from the two macros in
    include/scratchpad_stack.h;
  * collision_grid (checkEntityGridCollisions, 0x8004A82C; owner approved
    2026-12-08), whose asynchronous HI/LO square multiply and deferred LO read
    come from include/lo_multiply.h alongside COP2 GTE macros;
  * gte_dot_vec16, gte_dot_vec16_q12 and gte_vec_length_sq, with two
    explicit GTE transfer registers per routine;
  * ten additional GTE geometry helpers with C register bindings, the identity
    initializer, three single-axis matrix builders, and rounded scalar multiplication;
  * eight rounded integer vector functions, two Q12 dot products and two vector lengths
    with explicit square-root tail transfers;
  * all thirteen individually verified uses of the identity-rotation macro in
    include/identity_rotation.h (owner approved at the thirteen confirmed
    retail sites on 2026-11-21);
  * background_quads_draw (func_8003E314; owner approved 2026-11-27), which
    uses the PsyQ INLINE_C.H interface in include/gte_inline_c.h.
    The screen verifies exact instruction
    order, fixed operands, and selected register relationships, and the retail
    byte comparison verifies every encoded operand.

Every check below must pass:

  * the reference tools and the original executable have their known hashes;
  * the linked executable equals the original, and the linker map gives the
    object's .text exactly the function's symbol range;
  * after preprocessing, the source contains the exact approved assembly
    statements and register bindings in order, with no extra assembly or aliases;
  * the compiler's output contains the exact approved instructions in order
    between its #APP markers, with consistent pointer/scratch registers;
  * stock PsyQ and ASPSX reproduce every byte of the function.

The exit status is 0 only when every listed function is byte-exact.
"""
import csv
import hashlib
import json
import re
import subprocess
import sys
import tempfile
from pathlib import Path

import audit_reference as audit
from check_vector_length_tail import PROTOTYPES, TAILS, check_tail
import match_integrity

oracle = audit.oracle

SCRATCHPAD_STACK_MAIN = (
    '__asm__ volatile("move %0,$29" : "=r"(savedStackPointer) : : "memory");',
    '__asm__ volatile("move $29,%0" : : "r"(0x1F800400) : "memory");',
    '__asm__ volatile("move $29,%0" : : "r"(savedStackPointer) : "memory");',
)

SCRATCHPAD_STACK_ENTITY_UPDATE = (
    '__asm__ volatile("move %0,$29" : "=r"(savedEntityStackPointer) : : "memory");',
    '__asm__ volatile("move $29,%0" : : "r"(0x1F800400) : "memory");',
    '__asm__ volatile("move $29,%0" : : "r"(savedEntityStackPointer) : "memory");',
)


def identity_rotation_stmt(expr):
    return (
        '__asm__ volatile("li $8,4096\\n\\tsw $0,4(%0)\\n\\tsw $0,12(%0)\\n\\tsw $8,0(%0)\\n\\tsw $8,8(%0)\\n\\tsh $8,16(%0)"'
        f' : : "r"({expr}) : "$8", "memory");',
    )


IDENTITY_EMITTED = (
    r'li \$8,4096',
    r'sw \$0,4\(\$(\d+)\)',
    r'sw \$0,12\(\$(\d+)\)',
    r'sw \$8,0\(\$(\d+)\)',
    r'sw \$8,8\(\$(\d+)\)',
    r'sh \$8,16\(\$(\d+)\)',
)


def _bg_quad_loop_statements(stsxy3_body, fourth_screen):
    """Exact 12 preprocessed inline-asm statements for one background_quads_draw loop."""
    return (
        '__asm__ volatile("lwc2 $0, 0(%0)\\n\\tlwc2 $1, 4(%0)\\n\\tlwc2 $2, 8(%0)\\n\\t'
        'lwc2 $3, 12(%0)\\n\\tlwc2 $4, 16(%0)\\n\\tlwc2 $5, 20(%0)" : : "r"(record->vertices));',
        '__asm__ volatile("cop2 0x0280030");',
        f'__asm__ volatile("{stsxy3_body}" : : "r"(packet) : "memory");',
        '__asm__ volatile("nop\\n\\tnop\\n\\tcop2 0x158002d");',
        '__asm__ volatile("mfc2 $12, $19\\n\\tnop\\n\\tsra $12, $12, 2\\n\\tsw $12, 0(%0)" : : "r"(&otz) : "$12", "memory");',
        '__asm__ volatile("nop\\n\\tnop\\n\\tcop2 0x1400006");',
        '__asm__ volatile("swc2 $24, 0(%0)" : : "r"(&opz1) : "memory");',
        '__asm__ volatile("lwc2 $0, 0(%0)\\n\\tlwc2 $1, 4(%0)" : : "r"(&record->vertices[3]));',
        '__asm__ volatile("cop2 0x0280030");',
        '__asm__ volatile("nop\\n\\tnop\\n\\tcop2 0x1400006");',
        '__asm__ volatile("swc2 $24, 0(%0)" : : "r"(&opz2) : "memory");',
        f'__asm__ volatile("swc2 $12, 0(%0)" : : "r"(&packet->{fourth_screen}) : "memory");',
    )


def _bg_quad_loop_emitted(off1, off2):
    """Exact 29 emitted #APP instructions for one background_quads_draw loop."""
    return (
        r'lwc2 \$0, 0\(\$(\d+)\)',
        r'lwc2 \$1, 4\(\$(\d+)\)',
        r'lwc2 \$2, 8\(\$(\d+)\)',
        r'lwc2 \$3, 12\(\$(\d+)\)',
        r'lwc2 \$4, 16\(\$(\d+)\)',
        r'lwc2 \$5, 20\(\$(\d+)\)',
        r'cop2 0x0280030',
        r'swc2 \$12, 8\(\$(\d+)\)',
        rf'swc2 \$13, {off1}\(\$(\d+)\)',
        rf'swc2 \$14, {off2}\(\$(\d+)\)',
        r'nop',
        r'nop',
        r'cop2 0x158002d',
        r'mfc2 \$12, \$19',
        r'nop',
        r'sra \$12, \$12, 2',
        r'sw \$12, 0\(\$(\d+)\)',
        r'nop',
        r'nop',
        r'cop2 0x1400006',
        r'swc2 \$24, 0\(\$(\d+)\)',
        r'lwc2 \$0, 0\(\$(\d+)\)',
        r'lwc2 \$1, 4\(\$(\d+)\)',
        r'cop2 0x0280030',
        r'nop',
        r'nop',
        r'cop2 0x1400006',
        r'swc2 \$24, 0\(\$(\d+)\)',
        r'swc2 \$12, 0\(\$(\d+)\)',
    )


_FT_STSXY3 = 'swc2 $12, 8(%0)\\n\\tswc2 $13, 16(%0)\\n\\tswc2 $14, 24(%0)'
_F_STSXY3 = 'swc2 $12, 8(%0)\\n\\tswc2 $13, 12(%0)\\n\\tswc2 $14, 16(%0)'

GTE_INLINE_C_BG_QUADS = (
    _bg_quad_loop_statements(_FT_STSXY3, 'vertex[3].screen')
    + _bg_quad_loop_statements(_FT_STSXY3, 'vertex[3].screen.word')
    + _bg_quad_loop_statements(_F_STSXY3, 'xy[6]')
)

GTE_INLINE_C_BG_EMITTED = (
    _bg_quad_loop_emitted(16, 24)
    + _bg_quad_loop_emitted(16, 24)
    + _bg_quad_loop_emitted(12, 16)
)

COLLISION_GRID_STATEMENTS = (
    '__asm__ volatile("mult %0, %0" : : "r"(sum));',
    '__asm__ volatile("mtc2 %0, $9" : : "r"(dx));',
    '__asm__ volatile("mtc2 %0, $10" : : "r"(dy));',
    '__asm__ volatile("mtc2 %0, $11" : : "r"(dz));',
    '__asm__ volatile("cop2 0x0a00428");',
    '__asm__ volatile("mfc2 %0, $25" : "=r"(sx));',
    '__asm__ volatile("mfc2 %0, $26" : "=r"(dy));',
    '__asm__ volatile("mfc2 %0, $27" : "=r"(dz));',
    '__asm__ volatile("mflo %0" : "=r"(radiusSq));',
)

COLLISION_GRID_EMITTED = (
    r'mult \$(\d+), \$(\d+)',
    r'mtc2 \$(\d+), \$9',
    r'mtc2 \$(\d+), \$10',
    r'mtc2 \$(\d+), \$11',
    r'cop2 0x0a00428',
    r'mfc2 \$(\d+), \$25',
    r'mfc2 \$(\d+), \$26',
    r'mfc2 \$(\d+), \$27',
    r'mflo \$(\d+)',
)


def validates_collision_grid_registers(registers):
    """Verify square operands match and GTE/LO inputs and outputs use distinct GPRs."""
    if len(registers) != 9:
        raise ValueError('unexpected register capture count in collision_grid')
    if registers[0] != registers[1]:
        raise ValueError('mult operands in collision_grid do not match')
    if len(set(registers[2:5])) != 3:
        raise ValueError('mtc2 inputs in collision_grid do not use distinct registers')
    if len(set(registers[5:9])) != 4:
        raise ValueError('mfc2/mflo outputs in collision_grid do not use distinct registers')


def saves_and_restores_one_register(registers):
    """The pointer saved by the first instruction is the one restored by the last."""
    if registers[0] != registers[-1] or registers[0] == registers[1]:
        raise ValueError('inline instructions do not save and restore one register')


def saves_and_restores_stack_global(registers):
    """Scratchpad save/set/restore through a global: three GPRs, never $sp."""
    if len(registers) != 3 or '29' in registers:
        raise ValueError('inline stack switch registers invalid')


def writes_one_matrix(registers):
    """All five stores go through the same pointer register, and it is not $t0."""
    if len(set(registers)) != 1 or registers[0] == '8':
        raise ValueError('inline stores do not share one pointer register')


def validates_background_quads_registers(registers):
    """Verify per-loop base-register consistency across all 3 background quad loops."""
    if len(registers) != 45:
        raise ValueError('unexpected register capture count in background_quads_draw')
    for loop in range(3):
        chunk = registers[loop * 15:(loop + 1) * 15]
        v3_regs = chunk[0:6]
        pkt_regs = chunk[6:9]
        otz_reg = chunk[9]
        v0_regs = chunk[11:13]
        if len(set(v3_regs)) != 1:
            raise ValueError('gte_ldv3_contiguous loads do not share one base register')
        if len(set(pkt_regs)) != 1 or pkt_regs[0] == v3_regs[0]:
            raise ValueError('gte_stsxy3 stores do not share one distinct packet register')
        if otz_reg == '12':
            raise ValueError('gte_stszotz base register collides with $12')
        if len(set(v0_regs)) != 1:
            raise ValueError('gte_ldv0 loads do not share one base register')


def identity_entry(function, expr, assembler_flags=None, caveats=''):
    return {
        'function': function,
        'compiler': '4.4',
        'flags': '-O2 -G 8',
        'assembler_flags': assembler_flags or ['-G8'],
        'header': Path('include/identity_rotation.h'),
        'statements': identity_rotation_stmt(expr),
        'emitted': IDENTITY_EMITTED,
        'registers': writes_one_matrix,
        'caveats': caveats,
    }


def vector_entry(function, names, statements, instructions, header):
    # These three leaf routines have no variable register fields in the
    # inline blocks. Check each emitted operand literally.
    bindings = tuple(f'register u32 {name} __asm__("${reg}");'
                     for name, reg in zip(names, (8, 9), strict=True))
    return {
        'function': function, 'compiler': '4.4', 'flags': '-O2 -G 8',
        'assembler_flags': ['-G8'], 'tier': 'ASM_CONSTRAINT',
        'header': Path(header), 'statements': bindings + statements,
        'emitted': tuple(map(re.escape, instructions)), 'registers': None,
        'caveats': 'Explicit $t0/$t1 GTE operands. Original implementation unknown.',
    }


def dot_entry(function, command):
    return vector_entry(function, ('xy', 'zPad'), (
        r'__asm__ volatile("lwc2 $0, 0(%0)\n\tlwc2 $1, 4(%0)" : : "r"(left));',
        r'__asm__ volatile("ctc2 $0,$2\n\tctc2 $0,$3\n\tctc2 $0,$4");',
        '__asm__ volatile("ctc2 %0, $0" : : "r"(xy));',
        '__asm__ volatile("ctc2 %0, $1" : : "r"(zPad));',
        f'__asm__ volatile("cop2 {command}");',
        '__asm__ volatile("mfc2 %0, $25" : "=r"(dot));',
    ), (
        'lwc2 $0, 0($4)', 'lwc2 $1, 4($4)',
        'ctc2 $0,$2', 'ctc2 $0,$3', 'ctc2 $0,$4', 'ctc2 $8, $0', 'ctc2 $9, $1',
        f'cop2 {command}', 'mfc2 $2, $25',
    ), 'include/gte_dot_row.h')


def geometry_entry(function, command, pins, transfers, flags=''):
    """GTE instructions use the stock COP2 screen. Only the listed C locals may pin registers."""
    statements = tuple(f'{name} __asm__("${reg}")' for name, reg in pins)
    return {
        'function': function, 'compiler': '4.4', 'flags': ('-O2 -G 8 ' + flags).strip(),
        'assembler_flags': ['-G8'], 'tier': 'ASM_CONSTRAINT', 'cop2_intrinsics': True,
        'header': Path('include/gte_macros.h'), 'statements': statements,
        'emitted': tuple(re.escape(line.replace('COMMAND', command)) for line in transfers),
        'registers': None,
        'caveats': 'Register-bound C locals and COP2 hardware intrinsics. Original implementation unknown.',
    }


def vector_geometry_entries():
    def xyz(prefix, first=8):
        return [(prefix + axis, first + i) for i, axis in enumerate('xyz')]

    def transfer(op, first_cpu, first_gte):
        return [f'{op} ${first_cpu+i}, ${first_gte+i}' for i in range(3)]

    inputs = transfer('mtc2', 8, 9)
    outputs = transfer('mfc2', 8, 25)
    result = {}
    for suffix, command in (('_q12', '0x178000c'), ('', '0x170000c')):
        result['gte_cross_vec16' + suffix] = geometry_entry(
            'gteCrossVec16' + ('Q12' if suffix else ''), command, xyz('a') + xyz('b', 11) + xyz('r'),
            ['ctc2 $8, $0', 'ctc2 $9, $2', 'ctc2 $10, $4'] + transfer('mtc2', 11, 9)
            + ['cop2 COMMAND'] + outputs)
    for bits in (32, 16):
        stores = [f'swc2 ${25+i}, {4*i}($5)' for i in range(3)]
        flags = '-fno-schedule-insns2' if bits == 16 else ''
        result[f'gte_rotate_vec16_to{bits}'] = geometry_entry(
            f'gteRotateVec16To{bits}', '0x0486012', [('output', 5)] + (xyz('') if bits == 16 else []),
            ['lwc2 $0, 0($4)', 'lwc2 $1, 4($4)', 'cop2 COMMAND'] + (outputs if bits == 16 else stores), flags)
    for accumulate, operation, symbol, commands in (
        (False, 'scale', 'Scale', ('0x190003d', '0x198003d')),
        (True, 'add_scaled', 'AddScaled', ('0x1a0003e', '0x1a8003e')),
    ):
        for bits, q12 in ((32, False), (32, True), (16, True)):
            pins = [('out', 4)] + xyz('v' if accumulate and bits == 16 else '')
            instructions = ['mtc2 $5, $8']
            if accumulate and bits == 32:
                instructions += [f'lwc2 ${25+i}, {4*i}($7)' for i in range(3)]
            instructions += inputs
            if accumulate and bits == 16:
                pins += xyz('b', 11)
                instructions += transfer('mtc2', 11, 25)
            instructions.append('cop2 COMMAND')
            if bits == 16:
                pins += xyz('r')
                instructions += outputs
            else:
                instructions += [f'swc2 ${25+i}, {4*i}($4)' for i in range(3)]
            stem = f'gte_{operation}_vec16_to{bits}' + ('_q12' if q12 else '')
            result[stem] = geometry_entry(
                f'gte{symbol}Vec16To{bits}' + ('Q12' if q12 else ''), commands[q12], pins, instructions,
                '-fno-schedule-insns2' if bits == 16 else '')
    return result


def math_entry(function, header, pins, statements, instructions, caveats, flags='-O2 -G 8'):
    bindings = tuple(f'{name} __asm__("${reg}")' for name, reg in pins)
    return {
        'function': function, 'compiler': '4.4', 'flags': flags, 'assembler_flags': ['-G8'],
        'header': Path(header), 'tier': 'INLINE_ASM' if instructions else 'ASM_CONSTRAINT',
        'statements': bindings + tuple(statements), 'emitted': tuple(map(re.escape, instructions)),
        'registers': None, 'caveats': caveats,
    }


def rounded_vector_entries():
    """Check the hardware operations in the shared C implementation and each linked variant."""
    start = '__asm__ volatile("mult %0,%1" : : "r"(component), "r"(scale) : "hi", "lo");'
    read_and_shift = (
        r'__asm__ volatile("mflo %0\n\tmfhi %1" : "=r"(low), "=r"(high));',
        '__asm__("srlv %0,%0,%1" : "=r"(low) : "r"(lowShift), "0"(low));',
        '__asm__("sllv %0,%0,%1" : "=r"(high) : "r"(highShift), "0"(high));',
    )
    entries = {}
    for accumulate in (True, False):
        prefix = 'addScaled' if accumulate else 'scale'
        stem = 'add_scaled' if accumulate else 'scale'
        lo, hi, z = (11, 12, 8) if accumulate else (8, 9, 5)
        reads = [f'mflo ${lo}', f'mfhi ${hi}', f'srlv ${lo},${lo},$7']
        align = f'sllv ${hi},${hi},$2'
        for src_bits in (16, 32):
            x = 2 if src_bits == 16 else (14 if accumulate else 11)
            # The next mult follows each rounding-bit extraction, before aligning HI.
            instructions = [f'mult ${x},$6', *reads, 'mult $3,$6', align,
                            *reads, f'mult ${z},$6', align, *reads, align]
            for dst_bits in (16, 32):
                name = f'{prefix}Vec{src_bits}To{dst_bits}'
                entries[f'{stem}_vec{src_bits}_to{dst_bits}'] = math_entry(
                    name, 'include/rounded_vector_product.h', (), (start,) + read_and_shift * 3,
                    instructions, 'Pipelined HI:LO products and hardware shifts. C snapshots inputs and rounds each component.')
    return entries


def dot_q12_entry(function):
    pins = [('xzLeft', 10), ('xzRight', 11), ('yLeft', 12), ('yRight', 13),
            ('highShift', 9), ('high', 2), ('productLow', 14), ('productHigh', 15), ('carry', 8)]
    read = r'__asm__ volatile("mflo %0\n\tmfhi %1" : "=r"(productLow), "=r"(productHigh));'
    mult = '__asm__ volatile("mult %0,%1" : : "r"(xzLeft), "r"(xzRight) : "hi", "lo");'
    entry = math_entry(function, 'include/dot_vec32_q12.h', pins, (
        mult, '__asm__("li %0,12" : "=r"(lowShift));',
        r'__asm__ volatile("mflo %0\n\tmfhi %1" : "=r"(low), "=r"(high));',
        '__asm__ volatile("mult %0,%1" : : "r"(yLeft), "r"(yRight) : "hi", "lo");',
        read, mult, read,
        '__asm__ volatile(".set noreorder" : "=r"(high) : "0"(high), "r"(carry));',
        r'__asm__("add $2,$2,$8\n\t.set reorder");',
    ), ('mult $10,$11', 'li $6,12', 'mflo $3', 'mfhi $2', 'mult $12,$13',
        'mflo $14', 'mfhi $15', 'mult $10,$11', 'mflo $14', 'mfhi $15',
        '.set noreorder', 'add $2,$2,$8', '.set reorder'),
        'C propagates the 64-bit carries. The signed rounding add occupies the return delay slot.',
        '-O2 -G 0 -fno-schedule-insns -fno-schedule-insns2')
    entry['return_slot_function'] = function
    return entry


def vector_length_entry(q12):
    name = 'vec32LengthQ12' if q12 else 'vec32Length'
    pins = [('components', 6 if q12 else 7), ('xz', 9), ('y', 10),
            ('low', 4 if q12 else 5), ('high', 13 if q12 else 4),
            ('squareLow', 11), ('squareHigh', 12), ('carry', 8), ('fractionBits', 5 if q12 else 6)]
    if q12:
        pins += [('highShift', 14), ('lowShift', 15)]

    def square(value):
        return f'__asm__ volatile("mult %0,%0" : : "r"({value}) : "lo", "hi");'

    def read(low, high):
        return rf'__asm__ volatile("mflo %0\n\tmfhi %1" : "=r"({low}), "=r"({high}));'

    if q12:
        setup = ['__asm__("li %0,12" : "=r"(fractionBits));', read('low', 'high')]
        emitted = ['li $5,12', 'mflo $4', 'mfhi $13']
        tail = (r'__asm__ volatile(".set noreorder\n\tj sqrtQ12\n\tadd %0,%0,%1\n\t.set reorder"'
                r' "\n\t.if 0" : : "r"(low), "r"(carry), "r"(fractionBits));')
    else:
        setup = [read('low', 'high'), '__asm__("xor %0,%0,%0" : "=r"(fractionBits));']
        emitted = ['mflo $5', 'mfhi $4', 'xor $6,$6,$6']
        tail = (r'__asm__ volatile(".set noreorder\n\tj sqrt64Fixed\n\taddu %0,%0,%1\n\t.set reorder"'
                r' "\n\t.if 0" : : "r"(high), "r"(squareHigh), "r"(low), "r"(fractionBits));')
    parts = read('squareLow', 'squareHigh')
    statements = [square('xz'), *setup, square('y')]
    instructions = ['mult $9,$9', *emitted, 'mult $10,$10']
    if q12:
        statements.append('__asm__ volatile("nop");')
        instructions.append('nop')
    statements += [parts, square('xz'), parts, tail, '__asm__(".endif");']
    instructions += ['mflo $11', 'mfhi $12', 'mult $9,$9', 'mflo $11', 'mfhi $12',
                     '.set noreorder', *TAILS[name], '.set reorder', '.if 0', '.endif']
    return math_entry(name, 'include/vector_length_mixed.h', pins, statements, instructions,
                      'Explicit square-root tail jump. ASPSX skips the unreachable compiler return.',
                      '-O2 -G 0 -fno-schedule-insns -fno-schedule-insns2')


def restoring_root_entry(wide):
    digits = 6 if wide else 5
    pins = [('value', 4), ('digits', digits), ('root', 2), ('remainder', 8),
            ('trial', 9), ('bits', 10), ('shift', 11)]
    statements = ['__asm__ volatile("mtc2 %0,$30" : : "r"(value));',
                  r'__asm__ volatile("addiu %0,$0,0\n\taddiu %1,$0,0" : "=r"(root), "=r"(remainder));',
                  '__asm__ volatile("mfc2 %0,$31" : "=r"(shift));',
                  '__asm__("sub %0,%0,%1" : "+r"(digits) : "r"(shift));',
                  '__asm__("sllv %0,%0,%1" : "+r"(value) : "r"(shift));']
    emitted = ['mtc2 $4,$30', 'addiu $2,$0,0', 'addiu $8,$0,0', 'mfc2 $11,$31',
               f'sub ${digits},${digits},$11', 'sllv $4,$4,$11']
    if wide:
        pins.append(('low', 5))
        statements += ['__asm__("sub %0,%0,%1" : "+r"(bits) : "r"(shift));',
                       '__asm__("srlv %0,%1,%0" : "+r"(bits) : "r"(low));',
                       '__asm__("sllv %0,%0,%1" : "+r"(low) : "r"(shift));']
        emitted += ['sub $10,$10,$11', 'srlv $10,$5,$10', 'sllv $5,$5,$11']
    return math_entry('sqrt64Fixed' if wide else 'sqrtQ12', 'include/restoring_sqrt.h',
                      pins, statements, emitted,
                      'Restoring square root in C with GTE leading-sign count, trapping subtraction and masked MIPS shifts.')


def gte_length_entry(q12):
    name = 'gteVecLengthQ12' if q12 else 'gteVecLength'
    jump, slot = TAILS[name]
    square = 'cop2 0x0a80428' if q12 else 'cop2 0x0a00428'
    tail = (rf'__asm__ volatile(".set noreorder\n\t{jump}\n\taddu %0,%0,%1\n\t.set reorder\n\t.if 0"'
            ' : : "r"(sum), "r"(z));')
    return math_entry(name, 'include/gte_length_tail.h', [('sum', 4), ('y', 9), ('z', 10)],
                      (r'__asm__ volatile("lwc2 $9, 0(%0)\n\tlwc2 $10, 4(%0)\n\tlwc2 $11, 8(%0)" : : "r"(vector));',
                       f'__asm__ volatile("{square}");',
                       '__asm__ volatile("mfc2 %0, $25" : "=r"(sum));',
                       '__asm__ volatile("mfc2 %0, $26" : "=r"(y));',
                       '__asm__ volatile("mfc2 %0, $27" : "=r"(z));', tail, '__asm__(".endif");'),
                      ('lwc2 $9, 0($4)', 'lwc2 $10, 4($4)', 'lwc2 $11, 8($4)', square,
                       'mfc2 $4, $25', 'mfc2 $9, $26', 'mfc2 $10, $27', '.set noreorder',
                       jump, slot, '.set reorder', '.if 0', '.endif'),
                      'GTE squares all components. The final sum is completed in the SDK tail jump.',
                      '-O2 -G 0 -fno-schedule-insns -fno-schedule-insns2')


def register_abi_entries():
    """Exact reviewed statements and emitted instructions for the private register ABIs."""
    entries = {}
    for stem, row in json.loads(Path('config/mixed_register_abi.json').read_text()).items():
        note = ('Private normalization register ABI. The US original and demo use SDK MSC02.'
                if stem.startswith('norm_') else
                'C constructs and adds the signed rounding term. MIPS shifts implement all 64 count residues.')
        entries[stem] = math_entry(row['function'], row['header'], (), row['statements'],
                                   row['instructions'], row.get('caveats', note),
                                   row.get('flags', '-O2 -G 0 -fno-schedule-insns -fno-schedule-insns2'))
    return entries


def vehicle_prototype_entries():
    sequence = json.loads(Path('config/mixed_vehicle_prototypes.json').read_text())
    entries = {}
    for budget in (40, 76, 36):
        def select(field):
            return [item if isinstance(item, str) else item['text'] for item in sequence[field]
                    if isinstance(item, str) or budget in item['budgets']]
        name = f'drawVehiclePrototype{budget}ByteBudget'
        entries[f'vehicle_prototype_{budget}'] = math_entry(
            name, 'include/vehicle_prototype_mixed.h', (), select('statements'), select('instructions'),
            f'{budget}-byte budget. C decodes faces and emits GPU packets. Assembly preserves the frame, matrix selection, COP2 hazards and cold tails.',
            '-O2 -G 0 -fno-schedule-insns -fno-schedule-insns2')
    return entries


def axis_entry(axis):
    neg = 9 if axis == 'X' else 10
    extra = [('positive', 9)] if axis == 'Y' else [('packed', neg), ('shiftedSine', 10 if axis == 'X' else 5)]
    pins = [('out', 2), ('cosine', 4), ('sine', 5), ('one', 8), ('negative', neg)] + extra
    pins += [('sign', 6), ('table', 3), ('pair', 4)]
    statements = [
        '__asm__ volatile("add %0,%0,%1" : "=r"(pair) : "r"(sign), "0"(pair));',
        '__asm__ volatile("add %0,%0,%1" : "=r"(pair) : "r"(table), "0"(pair));',
        r'__asm__ volatile("lw %0,0(%0)\n\tmove %1,%2" : "=&r"(pair), "=r"(out) : "r"(matrix), "0"(pair) : "memory");',
        '__asm__ volatile("add %0,%0,%1" : "=r"(sine) : "r"(sign), "0"(sine));',
    ]
    instructions = ['add $4,$4,$6', 'add $4,$4,$3', 'lw $4,0($4)', 'move $2,$5', 'add $5,$5,$6']
    if axis == 'Z':
        statements.append('__asm__("andi %0,%0,65535" : "=r"(cosine) : "0"(cosine));')
        instructions.append('andi $4,$4,65535')
    statements.append('__asm__ volatile("neg %0,%1" : "=r"(negative) : "r"(sine));')
    instructions.append(f'neg ${neg},$5')
    return math_entry('setRotationMatrix' + axis, 'include/axis_rotation_sample.h', pins,
                      statements, instructions, 'Signed trapping arithmetic and table load delay. C packs the matrix.',
                      '-O2 -G 8 -fno-schedule-insns')


# object stem -> approval. Adding an entry needs the project owner's decision.
APPROVED = {
    **vector_geometry_entries(),
    **rounded_vector_entries(),
    **register_abi_entries(),
    **vehicle_prototype_entries(),
    'sqrt_q12': restoring_root_entry(False),
    'sqrt64_fixed': restoring_root_entry(True),
    'gte_vec_length': gte_length_entry(False),
    'gte_vec_length_q12': gte_length_entry(True),
    'sum_t3_t4_t5': math_entry('sumT3T4T5', 'include/common.h',
                               [('partial', 11), ('second', 12), ('third', 13)], (), (),
                               'Register-entry ABI. US 1.0 copies the two C additions during startup.',
                               '-O2 -G 8 -fno-delayed-branch'),
    'vec32_length_q12': vector_length_entry(True),
    'vec32_length': vector_length_entry(False),
    'dot_vec32_by16': dot_q12_entry('dotVec32By16'),
    'dot_vec32_by32': dot_q12_entry('dotVec32By32'),
    'set_identity_rotation_matrix': math_entry(
        'setIdentityRotationMatrix', 'include/effect_matrix.h', [('one', 8)], (), (),
        'Five C matrix stores with the Q12 constant bound to $t0.'),
    **{f'set_rotation_matrix_{axis.lower()}': axis_entry(axis) for axis in 'XYZ'},
    'multiply_shift_rounded': math_entry(
        'multiplyShiftRounded', 'include/rounded_multiply.h',
        [('highShift', 4), ('lowShift', 5), ('low', 2), ('high', 3)], (
            '__asm__ volatile("mult %0,%1" : : "r"(value), "r"(scale) : "hi", "lo");',
            r'__asm__ volatile("mflo %0\n\tmfhi %1" : "=r"(low), "=r"(high));',
            '__asm__("srlv %0,%0,%1" : "=r"(low) : "r"(lowShift), "0"(low));',
            '__asm__("sllv %0,%0,%1" : "=r"(high) : "r"(highShift), "0"(high));',
        ), ('mult $4,$5', 'mflo $2', 'mfhi $3', 'srlv $2,$2,$5', 'sllv $3,$3,$4'),
        'Signed HI:LO product and five-bit variable shifts. C merges the words and applies rounding.'),
    'main': {
        'function': 'main',
        'compiler': '4.4',
        'flags': '-O2 -G 8',
        'assembler_flags': ['-G8'],
        'header': Path('include/scratchpad_stack.h'),
        'statements': SCRATCHPAD_STACK_MAIN,
        'emitted': (r'move \$(\d+),\$29', r'move \$29,\$(\d+)', r'move \$29,\$(\d+)'),
        'registers': saves_and_restores_one_register,
        'caveats': '',
    },
    'scratchpad_entity_update': {
        'function': 'stepEntityListsAndCollisions',
        'compiler': '4.4',
        'flags': '-O2 -G 8',
        'assembler_flags': ['-G8'],
        'header': Path('include/scratchpad_stack.h'),
        'statements': SCRATCHPAD_STACK_ENTITY_UPDATE,
        'emitted': (r'move \$(\d+),\$29', r'move \$29,\$(\d+)', r'move \$29,\$(\d+)'),
        'registers': saves_and_restores_stack_global,
        'caveats': '',
    },
    'gte_dot_vec16': dot_entry('gteDotVec16', '0x0406012'),
    'gte_dot_vec16_q12': dot_entry('gteDotVec16Q12', '0x0486012'),
    'gte_vec_length_sq': vector_entry('gteVecLengthSq', ('ySquared', 'zSquared'), (
        r'__asm__ volatile("lwc2 $9, 0(%0)\n\tlwc2 $10, 4(%0)\n\tlwc2 $11, 8(%0)" : : "r"(vector));',
        '__asm__ volatile("cop2 0x0a00428");',
        '__asm__ volatile("mfc2 %0, $25" : "=r"(xSquared));',
        '__asm__ volatile("mfc2 %0, $26" : "=r"(ySquared));',
        '__asm__ volatile("mfc2 %0, $27" : "=r"(zSquared));',
    ), ('lwc2 $9, 0($4)', 'lwc2 $10, 4($4)', 'lwc2 $11, 8($4)', 'cop2 0x0a00428',
        'mfc2 $2, $25', 'mfc2 $8, $26', 'mfc2 $9, $27'), 'include/gte_macros.h'),
    'collision_grid': {
        'function': 'checkEntityGridCollisions',
        'compiler': '4.4',
        'flags': '-O2 -G 8',
        'assembler_flags': ['-G8'],
        'header': Path('include/lo_multiply.h'),
        'statements': COLLISION_GRID_STATEMENTS,
        'emitted': COLLISION_GRID_EMITTED,
        'registers': validates_collision_grid_registers,
        'caveats': 'Asynchronous mult/mflo overlap across GTE sqr0 and radius guards.',
    },
    'particle_init': identity_entry('initializeParticleTriangles', '&effect->particles[i].matrix'),
    'ring_effect_init': identity_entry('initializeMovingRing', '&ring->matrix', ['-G8', '-0']),
    'billboard_quad_draw': identity_entry('drawBillboardQuad', 'matrix'),
    'billboard_quad_direct_draw': identity_entry('drawBillboardQuadInBucket', 'matrix'),
    'flat_billboard_draw': identity_entry('drawFlatBillboardQuad', '&matrix'),
    'pickup_init': identity_entry('initializePickup', '&item->matrix', ['-G8', '-0']),
    'ground_effect_init': identity_entry('initializeGroundEffect', 'matrix'),
    'ground_area_effect_init': identity_entry('initializeGroundVortex', 'matrix'),
    'rotating_quad_init': identity_entry('initializeRotatingQuad', '&quad->matrix'),
    'rotating_quad_draw': identity_entry('drawRotatingQuad', '&matrix'),
    'map_transition_init': identity_entry('initializeMapTransition', '&transition->current'),
    'grid_entity_init': identity_entry('initializeGridEntity', '&grid->matrix'),
    'textured_quad_effect_draw': identity_entry('drawTexturedQuadEffect', '&matrix'),
    'background_quads_draw': {
        'function': 'drawTerrainBackground',
        'compiler': '4.4',
        'flags': '-O2 -G 8',
        'assembler_flags': ['-G8'],
        'header': Path('include/gte_inline_c.h'),
        'statements': GTE_INLINE_C_BG_QUADS,
        'emitted': GTE_INLINE_C_BG_EMITTED,
        'registers': validates_background_quads_registers,
        'caveats': 'Stock INLINE_C.H and DMPSX match all three releases. gte_stszotz shifts and stores via $12.',
    },
}

TOOLS = {
    oracle.PSYQ / '4.4/cc1psx.exe': '26eb8259fa3e077d1980eb1e0c942006752135953dd03173200bf99ef6f5b6c9',
    oracle.ASPSX: '60a72cc29aa556cd45db1224669583e0e00ecb7b19ecc2efa5da63a6e1598bbb',
    oracle.CPP: 'e3e1e53a9c19a6c1defa76da40cb50b922d5c4711e41b637211fbaf3fae60df4',
}
ASM_TOKEN = re.compile(r'\b(?:asm|__asm|__asm__)\b')
LABELS = r'__asm__(".include \"include/labels.inc\"\n");'


def statement_pattern(statement):
    """Match one statement whatever whitespace the preprocessor left between its tokens."""
    tokens = re.findall(r'"(?:\\.|[^"\\])*"|\w+|[^\s\w]', statement)
    return re.compile(r'\s*'.join(re.escape(token) for token in tokens))


def screen_source(expanded, statements):
    """Reject any assembly in the preprocessed unit beyond the exact ordered approved statements."""
    remaining = expanded.replace(LABELS, '')
    out = []
    pos = 0
    for statement in statements:
        match = statement_pattern(statement).search(remaining, pos)
        if not match:
            raise ValueError('approved assembly statement missing or out of order')
        out.append(remaining[pos:match.start()])
        out.append(' ')
        pos = match.end()
    out.append(remaining[pos:])
    # Each approved statement is matched once in exact order, so any extra,
    # missing, reordered, or operand-changed assembly is caught here.
    if ASM_TOKEN.search(''.join(out)):
        raise ValueError('unapproved assembly in expanded source')


def screen_output(assembly, patterns, check_registers, return_slot_function=None, guarded_tail=None):
    """The compiler output may contain only the exact approved instructions in order as #APP text."""
    file_asm = None
    if guarded_tail:
        check_tail(assembly, guarded_tail)
        assembly, file_asm = match_integrity.trailing_file_asm(assembly)
    if return_slot_function:
        assembly, file_asm = match_integrity.trailing_file_asm(assembly)
        expected = ['.set', 'noreorder', '#NO_APP', 'j', '$31', '.end', return_slot_function]
        if file_asm is None or assembly.split()[-len(expected):] != expected:
            raise ValueError('missing explicit return delay slot')
    blocks = re.findall(r'^\s*#APP[ \t]*\r?\n(.*?)^\s*#NO_APP[ \t]*\r?$', assembly, re.M | re.S)
    if len(blocks) != len(re.findall(r'^\s*#APP\s*$', assembly, re.M)):
        raise ValueError('unterminated assembly block')
    lines = []
    for block in blocks:
        block_lines = [line.strip() for line in block.splitlines() if line.strip()]
        block_lines = [line for line in block_lines
                       if line not in ('.include "include/labels.inc"', '.include "include/macro.inc"')]
        lines.extend(block_lines)
    if file_asm is not None:
        lines.extend(line.strip() for line in file_asm.splitlines() if line.strip())
    if len(lines) != len(patterns):
        raise ValueError('unexpected number of inline instructions')
    registers = []
    for line, pattern in zip(lines, patterns):
        found = re.fullmatch(pattern, line)
        if not found:
            raise ValueError(f'unapproved inline instruction: {line}')
        registers.extend(found.groups())
    if check_registers is not None:
        check_registers(registers)
    return lines


def main():
    for path, digest in TOOLS.items():
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise SystemExit(f'unexpected reference tool: {path}')
    rom = audit.TARGET.read_bytes()
    if hashlib.sha1(rom).hexdigest() != '4678e922e50d5725fcf81b233b32ad13d43d3f80':
        raise SystemExit('unexpected original')
    if Path('build/scus_942.49').read_bytes() != rom:
        raise SystemExit('whole-image mismatch')
    load = int.from_bytes(rom[0x18:0x1c], 'little')
    symbols = audit.SYMBOLS.findall(subprocess.check_output(
        ['mipsel-linux-gnu-nm', '-g', '-S', audit.ELF], text=True))
    addresses = {name: int(addr, 16) for addr, _, _, name in symbols}
    sizes = {name: int(size, 16) for _, size, kind, name in symbols if size and kind == 'T'}
    link_map = audit.MAP.read_text()
    owned = {}
    for section, addr, size, stem in match_integrity.linked_text_sections(link_map):
        owned.setdefault(stem, []).append((section, addr, size))
    overrides = match_integrity.per_function_vars()

    out = csv.writer(sys.stdout, lineterminator='\n')
    out.writerow(['object', 'function', 'address', 'bytes', 'source_class', 'reference_compiler',
                  'reference_flags', 'reference_assembler_flags', 'result', 'source_sha256',
                  'macro_header_sha256', 'text_sha256', 'reference_size', 'different_words',
                  'first_difference_offset', 'inline_instructions', 'map_owner', 'caveats'])
    failed = False
    for stem, approval in APPROVED.items():
        name = approval['function']
        source = Path('src', stem + '.c')
        addr, size = addresses[name], sizes[name]
        start = addr - load + 0x800
        expected = rom[start:start + size]
        inline = ''
        digest = ''
        length = different = first = ''
        try:
            if match_integrity.classify(stem, overrides) != approval.get('tier', 'INLINE_ASM'):
                raise ValueError('unexpected mixed-source screening tier')
            if owned.get(stem) != [('text', addr, size)]:
                raise ValueError('linker map does not give the object the whole function')
            configured = overrides[stem]
            expected_aspsx = ' '.join(f for f in approval['assembler_flags'] if f != '-G8')
            if (configured.get('CC1') != '$(CC1PSX44)' or configured.get('CFLAGS') != approval['flags']
                    or configured.get('ASPSXFLAGS', '') != expected_aspsx
                    or set(configured) - {'CC1', 'CFLAGS', 'ASPSXFLAGS'}):
                raise ValueError('linked build does not use the approved stock options')
            expanded = subprocess.check_output(
                [oracle.CPP, '-nostdinc', '-undef', '-I', 'include', source]).decode()
            screened = audit._strip_allowed_cop2_asm(expanded) if approval.get('cop2_intrinsics') else expanded
            screen_source(screened, approval['statements'])
            oracle.CC1PSX = oracle.compiler_path(approval['compiler'])
            with tempfile.TemporaryDirectory() as tmp:
                work = Path(tmp)
                unit = work / 'input.i'
                unit.write_text(expanded.replace(LABELS, ''))
                assembly = oracle.run_cc1psx(unit, approval['flags'].split(), work)
                inline = ' ; '.join(screen_output(
                    assembly.read_text(), approval['emitted'], approval['registers'], approval.get('return_slot_function'),
                    name if name in TAILS or name in PROTOTYPES or name in ("gteNormalizeVec16To16", "drawVisibleTerrainTiles") else None))
                obj = oracle.assemble_object(assembly, approval['assembler_flags'], work)
                ref = audit.reference_bytes(obj, name, addresses, image=rom)
            offsets = [i for i in range(0, max(size, len(ref)), 4) if ref[i:i + 4] != expected[i:i + 4]]
            length, different = len(ref), len(offsets)
            first = hex(offsets[0]) if offsets else ''
            if offsets or len(ref) != size:
                result = 'reference bytes differ'
            else:
                result = 'exact'
                digest = hashlib.sha256(ref).hexdigest()
        except (ValueError, KeyError, subprocess.CalledProcessError) as exc:
            result = 'tool failed' if isinstance(exc, subprocess.CalledProcessError) else str(exc)
        failed |= result != 'exact'
        out.writerow([stem, name, hex(addr), size, 'mixed C and inline assembly',
                      approval['compiler'], approval['flags'], ' '.join(approval['assembler_flags']),
                      result, hashlib.sha256(source.read_bytes()).hexdigest(),
                      hashlib.sha256(approval['header'].read_bytes()).hexdigest(), digest,
                      length, different, first, inline,
                      f'build/src/{stem}.o' if owned.get(stem) == [('text', addr, size)] else '',
                      approval.get('caveats', '')])
    return 1 if failed else 0


if __name__ == '__main__':
    raise SystemExit(main())

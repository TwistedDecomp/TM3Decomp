"""Compare ordinary source alternatives with the mixed and held-out game functions.

Run after make check. The two reference ledgers verify the maintained versions.
These temporary compilations measure alternatives and never grant C credit.
"""
import argparse
import csv
from pathlib import Path
import struct
import subprocess
from tempfile import TemporaryDirectory

import audit_reference as audit
import held_frame_trials
from compare_tm3_versions import parse_psx_exe


def mixed_alternative(row, source):
    if row['object'] == 'draw_visible_terrain_tiles':
        seeds = Path('tools/seeds')
        return ((seeds / 'func_80010B1C.c').read_text().replace('func_80010B1C', row['function'])
                .replace('#include "quad_subdivision.h"', (seeds / 'quad_subdivision.h').read_text())
                .replace('#include "model_projection.h"', (seeds / 'model_projection.h').read_text()))
    if row['object'].startswith('vehicle_prototype_'):
        alias = f"func_{int(row['address'], 16):08X}"
        seeds = Path('tools/seeds')
        return ((seeds / (alias + '.c')).read_text().replace(alias, row['function'])
                .replace('#include "vehicle_prototype_draw.h"', (seeds / 'vehicle_prototype_draw.h').read_text()))
    if row['object'].startswith('norm_'):
        alias = f"func_{int(row['address'], 16):08X}"
        seed_dir = Path('tools/seeds')
        return ((seed_dir / (alias + '.c')).read_text().replace(alias, row['function'])
                .replace('#include "vector_normalize.h"', (seed_dir / 'vector_normalize.h').read_text())
                .replace('D_8007DD58', 'vectorNormInvSqrtTable'))
    if row['object'] == 'multiply_shift_rounded64':
        return Path('tools/seeds/mulshift64_800156b8.c').read_text().replace('func_800156B8', row['function'])
    if row['object'] == 'sum_t3_t4_t5':
        return '#include "common.h"\nu32 sumT3T4T5(u32 x, u32 y, u32 z) { return x + y + z; }'
    if row['object'] in ('intersect_segment_with_face', 'gte_vec_length', 'gte_vec_length_q12', 'sqrt_q12', 'sqrt64_fixed'):
        alias = f"func_{int(row['address'], 16):08X}"
        seed_dir = Path('tools/seeds')
        return ((seed_dir / (alias + '.c')).read_text().replace(alias, row['function'])
                .replace('#include "vector_length.h"', (seed_dir / 'vector_length.h').read_text()))
    if row['object'] == 'set_identity_rotation_matrix':
        return source.replace('register u32 one __asm__("$8")', 'u32 one')
    if row['object'].startswith(('build_three_angle_rotation', 'set_rotation_matrix_', 'scale_vec', 'add_scaled_vec', 'dot_vec32_by', 'vec32_length')) or row['object'] == 'multiply_shift_rounded':
        alias = f"func_{int(row['address'], 16):08X}"
        seed_dir = Path('tools/seeds')
        if row['object'] == 'multiply_shift_rounded':
            seed, header = 'mulshift_80015684.c', 'rounded_scale.h'
        elif row['object'].startswith(('dot_vec32_by', 'vec32_length')):
            seed, header = alias + '.c', 'vector_length.h'
        elif row['object'].startswith(('scale_vec', 'add_scaled_vec')):
            seed, header = alias + '.c', 'rounded_scale.h'
        else:
            seed, header = alias + '.c', 'axis_rotation.h'
        trial = (seed_dir / seed).read_text().replace(alias, row['function'])
        trial = trial.replace(f'#include "{header}"', (seed_dir / header).read_text())
        if row['object'].startswith('vec32_length'):
            trial = trial.replace('func_80013BA0', 'sqrtQ12').replace('func_80013C00', 'sqrt64Fixed')
        return trial
    if 'li $8,4096' in row['inline_instructions']:
        return ('#define TM3_IDENTITY_ROTATION_H\n#include "effect_matrix.h"\n'
                '#define SET_IDENTITY_ROTATION(p) setIdentityRotation((EffectMatrix *)(p))\n'
                + source)
    if row['object'] == 'background_quads_draw':
        # Use the project's COP2-only interface for the ordinary C depth trial.
        return (source.replace('"gte_inline_c.h"', '"gte_macros.h"')
                .replace('gte_stszotz(&otz);', 'gte_stsz3(otz); otz >>= 2;')
                .replace('gte_ldv3c', 'gte_ldv3_contiguous').replace('gte_stopz(', 'gte_stopz_p(')
                .replace('gte_stsxy3_ft4', 'gte_stsxy3_ft').replace('gte_stsxy3_g4', 'gte_stsxy3_ft')
                .replace('gte_stsxy3_f4', 'gte_stsxy3_f'))
    if row['object'].startswith(('gte_rotate_', 'gte_cross_', 'gte_scale_', 'gte_add_scaled_')):
        alias = f"func_{int(row['address'], 16):08X}"
        return Path(f"tools/seeds/{alias}.c").read_text().replace(alias, row['function'])
    if row['object'] == 'gte_vec_length_sq':
        return Path('tools/seeds/func_80013E98.c').read_text()
    if row['object'] in ('gte_dot_vec16', 'gte_dot_vec16_q12'):
        return (source.replace('register u32 xy __asm__("$8");', 'u32 xy;')
                .replace('register u32 zPad __asm__("$9");', 'u32 zPad;'))
    if row['object'] == 'collision_grid':
        return (source.replace('#include "lo_multiply.h"\n', '')
                .replace('START_SQUARE_LO(sum);', 'radiusSq = (s32)((u32)sum * (u32)sum);')
                .replace('                        READ_LO(radiusSq);\n', ''))
    stack = {'main': ('savedStackPointer', 'u32'),
             'scratchpad_entity_update': ('savedEntityStackPointer', 'void *')}
    variable, value_type = stack[row['object']]
    return ('extern unsigned long SetSp(unsigned long);\n' + source
            .replace(f'SWITCH_TO_SCRATCHPAD_STACK({variable});',
                     f'{variable} = ({value_type})SetSp(SCRATCHPAD_STACK_TOP);')
            .replace(f'RESTORE_SAVED_STACK({variable});', f'SetSp((unsigned long){variable});'))


def without_held_construct(stem, source, statement):
    if stem == 'traveling_quad':
        lines = ['    EffectPosition center;', '    copyPosition(&center, entity);']
    elif stem == 'ring_effect_draw':
        lines = ['    EffectPosition center;', '    EffectPosition *origin;',
                 '    origin = &center;',
                 '    setEffectPosition(origin, position[0], position[1], position[2]);']
    else:
        lines = ['    ' + statement]
    for line in lines:
        if source.splitlines().count(line) != 1:
            raise ValueError(f'{stem}: expected one {line.strip()!r}')
        source = source.replace(line + '\n', '\n')
    return source


def identity_trials(row, source):
    # WALK/ONPOL.C in the 4.4 SDK assigns all nine halfwords in row order.
    # EffectMatrix exposes the same fields as a flat array.
    stores = '\n'.join(f'    matrix->transform.m[{i}] = {value};'
                       for i, value in enumerate((4096, 0, 0, 0, 4096, 0, 0, 0, 4096)))
    helper = ('#define TM3_IDENTITY_ROTATION_H\n#include "effect_matrix.h"\n'
              'static inline void sdkIdentity(EffectMatrix *matrix) {\n' + stores +
              '\n}\n#define SET_IDENTITY_ROTATION(p) sdkIdentity((EffectMatrix *)(p))\n')
    yield dict(row, trial=f'{row["function"]} SDK row stores'), helper + source
    # Little-endian MR_INIT_MAT in Frogger's MR_SYS.H uses one comma
    # expression, pointer casts, and increasing addresses. See the audit
    # for the pinned header. Only substitute the initializer in each caller.
    frogger = """#define TM3_IDENTITY_ROTATION_H
#define SET_IDENTITY_ROTATION(p) ( \\
    ((long *)(p))[0] = 4096, ((long *)(p))[1] = 0, \\
    ((long *)(p))[2] = 4096, ((long *)(p))[3] = 0, \\
    ((short *)(p))[8] = 4096)
"""
    yield dict(row, trial=f'{row["function"]} Frogger packed stores'), frogger + source
    # Frogger 2's MapDraw_SetWaterMatrix chains the diagonal halfword
    # assignments, then the off-diagonal ones, before its SDK rotation call.
    # The TM3 matrix exposes those same nine entries in a flat array.
    water = """#define TM3_IDENTITY_ROTATION_H
#include "effect_matrix.h"
static inline void setWaterIdentity(EffectMatrix *matrix) {
    s16 *m = matrix->transform.m;
    m[0] = m[4] = m[8] = 4096;
    m[1] = m[2] = m[3] = m[5] = m[6] = m[7] = 0;
}
#define SET_IDENTITY_ROTATION(p) setWaterIdentity((EffectMatrix *)(p))
"""
    yield dict(row, trial=f'{row["function"]} Frogger 2 chained stores'), water + source
    # The only initialized copy of these nine halfwords in Rev 1 is the debris
    # matrix. Test copying its rotation alone so the translation survives.
    template = ('#define TM3_IDENTITY_ROTATION_H\n#include "effect_matrix.h"\n'
                'extern Matrix debrisPartTransform;\n'
                '#define SET_IDENTITY_ROTATION(p) __builtin_memcpy('
                '((EffectMatrix *)(p))->transform.m, debrisPartTransform.m, '
                'sizeof(debrisPartTransform.m))\n')
    yield dict(row, trial=f'{row["function"]} copy rotation'), template + source
    packed = mixed_alternative(row, source)
    flags = row['reference_flags'] + ' -ftest-coverage'
    yield dict(row, trial=f'{row["function"]} packed, 4.4 {flags}', reference_flags=flags), packed
    for version in ('4.1', '4.3', '4.4', '4.5', '4.6'):
        for scheduler in ('', ' -fno-schedule-insns', ' -fno-schedule-insns2'):
            flags = row['reference_flags'] + scheduler
            label = f'{row["function"]} packed, {version} {flags}'
            yield dict(row, reference_compiler=version, reference_flags=flags, trial=label), packed


def draw_center_trials(row, source):
    # Use the actual copy from the renderer that passes its center to RotTrans.
    sibling = Path('src/textured_quad_effect_draw.c').read_text()
    copy = held_frame_trials.between(sibling, '    centerPosition = &center;', '    RotTrans(')
    copy = held_frame_trials.replace_once(copy, 'entityHeaderFromPayload(quad)',
                                          'entityHeaderFromPayload(entity)')
    if row['object'] == 'traveling_quad':
        original = '    copyPosition(&center, entity);\n'
    else:
        source = held_frame_trials.replace_once(
            source, '    s16 *position = entityHeaderFromPayload(entity)->position;\n', '')
        source = held_frame_trials.replace_once(source, '    EffectPosition *origin;\n', '')
        original = ('    origin = &center;\n'
                    '    setEffectPosition(origin, position[0], position[1], position[2]);\n')
    source = held_frame_trials.replace_once(source, original, copy)
    for center_type in ('EffectPosition', 'MapVertex'):
        declarations = (f'    {center_type} center;\n    {center_type} *centerPosition;\n'
                        '    const s16 *world;')
        candidate = held_frame_trials.replace_once(source, '    EffectPosition center;', declarations)
        yield dict(row, trial=f'{row["function"]} sibling copy ({center_type})'), candidate


def experiments(identity_family=False, held_frames=False):
    if held_frames:
        with Path('docs/held_out_credits.csv').open() as ledger:
            statements = {r['object']: r['statement'] for r in csv.DictReader(ledger)}
        with Path('docs/reference_audit.csv').open() as ledger:
            yield from held_frame_trials.experiments(csv.DictReader(ledger), statements, without_held_construct)
        return
    with Path('docs/mixed_source_audit.csv').open() as ledger:
        for row in csv.DictReader(ledger):
            source = Path('src', row['object'] + '.c').read_text()
            if identity_family:
                if 'li $8,4096' in row['inline_instructions']:
                    yield from identity_trials(row, source)
            else:
                yield row, mixed_alternative(row, source)
    if identity_family:
        return
    with Path('docs/held_out_credits.csv').open() as ledger:
        statements = {r['object']: r['statement'] for r in csv.DictReader(ledger)}
    with Path('docs/reference_audit.csv').open() as ledger:
        for row in csv.DictReader(ledger):
            if (row['result'] == audit.HELD_OUT
                    and int(row['address'], 16) < audit.GAME_END_VRAM):
                stem = row['object']
                source = Path('src', stem + '.c').read_text()
                stripped = without_held_construct(stem, source, statements[stem])
                yield row, stripped
                label, candidate = held_frame_trials.local_trial(stem, stripped)
                yield dict(row, trial=f'{row["function"]} {label}'), candidate
                if stem in ('ring_effect_draw', 'traveling_quad'):
                    yield from draw_center_trials(row, source)
            elif row['object'] == 'map_strip_update':
                source = Path('src/map_strip_update.c').read_text()
                for flags in ('-O2 -G 8', '-O2 -G 8 -fno-cse-follow-jumps', row['reference_flags']):
                    yield dict(row, trial=f'updateMapStrip {flags}', reference_flags=flags), source
                seed = Path('tools/seeds/func_80037D18.c')
                yield dict(row, trial=seed.name, reference_flags='-O2 -G 8'), seed.read_text()
            elif row['object'] in ('map_strip_init', 'rotating_quad_update', 'map_transition_update',
                                   'wheel_friction_update', 'vehicle_wheel_update'):
                flags = row['reference_flags'] + ' -ftest-coverage'
                yield (dict(row, trial=f'{row["function"]} {flags}', reference_flags=flags),
                       Path('src', row['object'] + '.c').read_text())


def identity_sites(exe):
    # Five packed stores in any order, including a leaf's return delay slot.
    words = struct.unpack_from(f'<{(exe.loaded_end - exe.t_addr) // 4}I', exe.data, 0x800)
    for i, word in enumerate(words[:-5]):
        if word & 0xffe0ffff not in (0x24001000, 0x34001000):  # addiu/ori from zero
            continue
        reg = (word >> 16) & 31
        if reg == 0:
            continue
        base = words[i+1] & 0x03e00000
        if base >> 21 in (0, reg):
            continue
        stores = (0xac000004, 0xac00000c, 0xac000000 | reg << 16,
                  0xac000008 | reg << 16, 0xa4000010 | reg << 16)
        sequence = words[i+1:i+6]
        returns = sequence[-1] == 0x03e00008  # jr ra
        if returns:
            sequence = sequence[:-1] + words[i+6:i+7]
        if set(sequence) == {store | base for store in stores}:
            yield exe.t_addr + i*4, reg, base >> 21, tuple(w & 0xffff for w in sequence), returns


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('images', nargs='*', type=Path, help='additional PS-X EXEs to scan')
    family = parser.add_mutually_exclusive_group()
    family.add_argument('--held-frames', action='store_true',
                        help='compare untouched stack slots and the three map sprite draws')
    family.add_argument('--identity-family', action='store_true',
                       help='compile SDK row stores and packed stores across five PsyQ versions')
    args = parser.parse_args()
    for path in (args.images if args.held_frames else [audit.TARGET, *args.images]):
        exe = parse_psx_exe(path)
        sites = list(identity_sites(exe))
        print(f'{path.name} ({exe.sha256[:12]}): {len(sites)} packed identities')
        for addr, reg, base, offsets, returns in sites:
            print(f'  {addr:#010x}  constant=${reg}  base=${base}  offsets={offsets}'
                  + ('  return delay slot' if returns else ''))
    rom = audit.TARGET.read_bytes()
    if Path('build/scus_942.49').read_bytes() != rom:
        raise ValueError('build differs from the retail image')
    load = int.from_bytes(rom[0x18:0x1c], 'little')
    nm = subprocess.check_output(['mipsel-linux-gnu-nm', '-g', '-S', audit.ELF], text=True)
    addresses = {name: int(addr, 16) for addr, _, _, name in audit.SYMBOLS.findall(nm)}
    for row, candidate in experiments(args.identity_family, args.held_frames):
        name = row['function']
        audit.oracle.CC1PSX = audit.oracle.compiler_path(row['reference_compiler'])
        with TemporaryDirectory() as directory:
            work = Path(directory)
            source = work / 'trial.c'
            source.write_text(candidate)
            asm = audit.compile_to_asm(source, row['reference_flags'], work)
            obj = audit.oracle.assemble_object(asm, row['reference_assembler_flags'].split(), work)
            if row['object'] in ('main', 'scratchpad_entity_update'):
                # SetSp has no retail address. Report the assembled section
                # size and external calls without inventing a link address.
                sections, names, *_ = audit.parse_lnk(obj.read_bytes(), 0)
                size = next(len(sections[k]) for k in names if names[k] == '.text')
                calls = asm.read_text().count('jal\tSetSp')
                print(f'{name}: {size} bytes, {calls} external SetSp calls')
                continue
            got = audit.reference_bytes(obj, name, addresses, image=rom)
            start = 0x800 + addresses[name] - load
            want = rom[start:start + int(row['bytes'])]
            diffs = [i for i in range(0, max(len(got), len(want)), 4)
                     if got[i:i+4] != want[i:i+4]]
            first = f'+{diffs[0]:#x}' if diffs else 'exact'
            note = ''
            if diffs and len(got) == len(want):
                pairs = [(struct.unpack_from('<I', want, i)[0], struct.unpack_from('<I', got, i)[0])
                         for i in diffs]
                if all(before >> 16 == after >> 16 and (before >> 21) & 31 == 29
                       for before, after in pairs):
                    changes = sorted({(after & 65535) - (before & 65535) for before, after in pairs})
                    note = f', only $sp immediates {changes}'
            label = row.get('trial', name)
            print(f'{label}: {len(got)} bytes, {len(diffs)} different words, {first}{note}')


if __name__ == '__main__':
    main()

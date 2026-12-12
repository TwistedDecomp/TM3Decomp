"""Source alternatives for Rev 1 functions with untouched stack slots."""

from pathlib import Path


ROUTES = ('actor_steering_state', 'actor_path_to_node', 'actor_roaming_path', 'actor_pickup_path')
SPRITES = ('map_sprite_draw', 'moving_map_sprite_draw', 'falling_map_sprite_draw')


def replace_once(source, old, new):
    if source.count(old) != 1:
        raise ValueError(f'expected one occurrence of {old!r}')
    return source.replace(old, new)


def between(source, start, end):
    first = source.index(start)
    return source[first:source.index(end, first)]


def shared_sprite_setup(stem, source, previous):
    """Specialize the two observed corner preparations at each draw call site."""
    world = previous['map_sprite_draw']
    billboard = previous['moving_map_sprite_draw']
    world_corners = between(world, '    {\n        EffectPosition', '    packet =')
    local_corners = between(billboard, '    PushMatrix();', '    packet =')
    if stem == 'falling_map_sprite_draw':
        falling = previous['falling_map_sprite_draw']
        local_corners = between(falling, '    PushMatrix();', '    packet =')

    stationary = stem == 'map_sprite_draw'
    if stationary:
        declarations = '#include "effect_matrix.h"\n#include "psyq_matrix.h"\n'
        source = replace_once(source, '    s32 dx, dz;\n', '')
        source = replace_once(source, '    TransformAxis axis;\n', '')
    else:
        declarations = '#include "map_sprite.h"\n#include "gte_vector.h"\n'
        source = replace_once(source, '    Matrix matrix;\n', '')
        source = replace_once(source, 's32 flags, depth;', 's32 depth;')

    setup = between(source, '        return;\n', '    packet =')
    view = '' if stationary else '        const Matrix *view = 0;\n'
    # Put the billboard branch first. PsyQ assigns stack slots before eliminating
    # the inactive path, so declaration order is part of the hypothesis.
    branches = ('        return;\n    if (' + ('0' if stationary else '1') + ') {\n' +
                '        Matrix matrix;\n        s32 flags;\n' + local_corners +
                '    } else {\n' + view + '        TransformAxis axis;\n        s32 dx, dz;\n' +
                world_corners + '    }\n')
    end_includes = source.index('\n\n')
    source = source[:end_includes] + '\n' + declarations + source[end_includes:]
    return replace_once(source, setup, branches)


def local_trial(stem, source):
    """Test a replacement local after the disputed construct has been removed."""
    if stem in ('ring_effect_draw', 'traveling_quad'):
        helper = '''static inline EffectPosition entityCenter(struct Entity *entity) {
    const s16 *world = entityHeaderFromPayload(entity)->position;
    EffectPosition center;
    setEffectPosition(&center, world[0], world[1], world[2]);
    return center;
}

'''
        if stem == 'ring_effect_draw':
            source = replace_once(source, '    s16 *position = entityHeaderFromPayload(entity)->position;\n', '')
            declaration, use = '    u32 colors[4];', '    outer = effect->extent;'
        else:
            declaration, use = '    Matrix transform;', '    PushMatrix();'
        source = source.replace('\n\n', '\n\n' + helper, 1)
        source = replace_once(source, declaration, '    EffectPosition center;\n' + declaration)
        return 'return center by value', replace_once(source, use, '    center = entityCenter(entity);\n' + use)

    if stem == 'scattered_effect_spawn':
        source = replace_once(source, ', verticalOffset;', ';\n    EffectPosition delta;')
        source = replace_once(source, '    verticalOffset = offset / 4;\n', '')
        source = replace_once(source, '    point = &position;',
                              '    setEffectPosition(&delta, offset, offset / 4, offset);\n    point = &position;')
        for axis, value in zip('xyz', ('offset', 'verticalOffset', 'offset')):
            source = replace_once(source, f'{axis} + {value};', f'{axis} + delta.{axis};')
        return 'particle displacement vector', source

    if stem == 'polygon_debris_update':
        source = replace_once(source, 'EffectPosition endpoint, impact;', 'EffectPosition endpoint, impact, point;')
        source = replace_once(source, '    setEffectPosition(&debris->motion.position, endpoint.x, next->y, next->z);',
                              '    setEffectPosition(&point, endpoint.x, next->y, next->z);\n'
                              '    setEffectPosition(&debris->motion.position, point.x, point.y, point.z);')
        return 'snapshot final position', replace_once(source, 'endpoint.x, endpoint.y, endpoint.z);',
                                                      'point.x, point.y, point.z);')

    if stem == 'card_save_step':
        source = replace_once(source, 'u8 *dst;', 'struct { u8 *base, *next; } output;')
        source = replace_once(source, 'dst = allocateHeapBlock(', 'output.base = allocateHeapBlock(')
        source = replace_once(source, 'saveSettingsBuffer = dst;',
                              'saveSettingsBuffer = output.base;\n            output.next = output.base;')
        source = source.replace('memcpy(dst,', 'memcpy(output.next,')
        return 'buffer and cursor pair', source.replace('dst +=', 'output.next +=')
    raise ValueError(f'no local trial for {stem}')


def live_trial(stem, source):
    if stem == 'actor_steering_state':
        # beginActorPath computes and normalizes a pair of signed halfword deltas.
        source = replace_once(source, '    NavigationPoint direction;',
                              '    NavigationPoint direction;\n    s16 delta[2];')
        original = between(source, '    actor->targetDelta[0] =\n', '    if (distance >')
        assign, normalize = original.split('    {\n', 1)
        live = (assign.replace('actor->targetDelta', 'delta') +
                '    actor->targetDelta[0] = delta[0];\n    actor->targetDelta[1] = delta[1];\n' +
                '    {\n' + normalize.replace('actor->targetDelta', 'delta'))
        return 'path-start planar delta', replace_once(source, original, live)

    if stem == 'polygon_debris_update':
        source = replace_once(source, '    s32 size;', '    EffectPosition point;\n    s32 size;')
        for axis in 'xyz':
            source = replace_once(source, f'{axis} = roundDebrisCoordinate(hit', f'point.{axis} = roundDebrisCoordinate(hit')
            source = replace_once(source, f'contact->{axis} = {axis};', f'contact->{axis} = point.{axis};')
        return 'round hit into a position', source

    if stem == 'scattered_effect_spawn':
        source = replace_once(source, '    s32 x, y, z, spawnX;', '    s16 xyz[3];\n    s32 spawnX;')
        for i, axis in enumerate('xyz'):
            source = replace_once(source, f'    {axis} = origin->', f'    xyz[{i}] = origin->')
            source = replace_once(source, f'= {axis} + ', f'= xyz[{i}] + ')
        return 'snapshot origin coordinates', source

    if stem == 'card_save_step':
        records = [('Options', 'BattleOptions', 'options'),
                   ('Participant', 'BattleParticipantSettings', 'participants[i].settings')]
        for name, record, field in records:
            statement = f'memcpy(dst, &menuBattleSettings.{field}, sizeof({record}));'
            step = f'dst += sizeof({record});'
            helper = (f'static inline void append{name}(u8 **dst, const {record} *src) {{\n'
                      '    memcpy(*dst, src, sizeof(*src));\n'
                      '    *dst += sizeof(*src);\n}\n\n')
            source = replace_once(source, 's32 stepCardSave(', helper + 's32 stepCardSave(')
            source = replace_once(source, statement, f'append{name}(&dst, &menuBattleSettings.{field});')
            source = replace_once(source, step, '')
        return 'fixed-size settings writers', source


def returned_impact(source):
    """Use the trace position as a returned vector in both debris callbacks."""
    constructor = '''static inline EffectPosition impactPoint(const MapCollisionHit *hit) {
    EffectPosition point;
    setEffectPosition(&point, roundDebrisCoordinate(hit->position[0]),
                      roundDebrisCoordinate(hit->position[1]), roundDebrisCoordinate(hit->position[2]));
    return point;
}

'''
    start = source.index('void update')
    source = source[:start] + constructor + source[start:]
    last = '        contact->z = z;'
    block = between(source, '        x = roundDebrisCoordinate(hit.position', last) + last
    return replace_once(source, block, '        impact = impactPoint(&hit);')


def experiments(rows, statements, without_construct):
    # Preserve the earlier corner-setup experiment against the source it tested.
    fixtures = Path(__file__).with_name('fixtures')
    previous = {stem: (fixtures / (stem + '.c')).read_text() for stem in SPRITES}
    projection = Path('include/map_sprite_projection.h').read_text()
    branch_local = replace_once(projection, '    Matrix matrix; \\\n', '')
    branch_local = replace_once(branch_local, '        s32 flags;', '        Matrix matrix; s32 flags;')
    for row in rows:
        stem = row['object']
        if stem in ('radial_burst', 'vehicle_effect'):
            yield dict(row, trial=f'{stem} position construction control'), Path('src', stem + '.c').read_text()
        if stem in ('polygon_debris_update', 'model_debris'):
            source = Path('src', stem + '.c').read_text()
            if stem in statements:
                source = without_construct(stem, source, statements[stem])
            yield dict(row, trial=f'{stem} returned impact position'), returned_impact(source)
        if stem not in (*SPRITES, *ROUTES, 'polygon_debris_update',
                        'scattered_effect_spawn', 'card_save_step'):
            continue
        source = Path('src', stem + '.c').read_text()
        yield dict(row, trial=f'{stem} maintained'), source
        if stem in ROUTES:
            if stem != 'actor_steering_state':
                continue
            direct = replace_once(
                source, 'TRACE_ACTOR_ROUTE(actor, FOLLOW_ACTOR_ROUTE, direction, distance, pathHit);',
                'TRACE_ROUTE_DELTA(actor, navigationNodeAt(actor->nextNode, &navigationMap), '
                'actor->targetDelta, direction, distance, pathHit);')
            yield dict(row, trial='steering follow-only expansion'), direct
            previous_steering = (fixtures / 'actor_steering_state.c').read_text()
            source = without_construct(stem, previous_steering, 'NavigationPoint unused;')
            label, candidate = live_trial(stem, source)
            yield dict(row, trial=f'{stem} former {label}'), candidate
        elif stem in SPRITES:
            yield dict(row, trial=f'{stem} branch-local matrix'), replace_once(
                source, '#include "map_sprite_projection.h"', branch_local)
            source = previous[stem]
            if stem == 'map_sprite_draw':
                source = without_construct(stem, source, 'Matrix matrix;')
                yield dict(row, trial=f'{stem} former draw without matrix'), source
            yield dict(row, trial=f'{stem} former shared corner setup'), shared_sprite_setup(stem, source, previous)
        else:
            source = without_construct(stem, source, statements[stem])
            yield dict(row, trial=f'{stem} remove declaration'), source
            label, candidate = live_trial(stem, source)
            yield dict(row, trial=f'{stem} {label}'), candidate
            if stem == 'scattered_effect_spawn':
                stores = between(source, '    position.x = spawnX;', '    spawnEntity')
                direct = replace_once(source, stores,
                                      '    setEffectPosition(point, spawnX, y + verticalOffset, z + offset);\n')
                yield dict(row, trial='scattered particle with radial burst position setter'), direct
                # refreshVehicleEffect takes a local snapshot before constructing its spawn argument.
                snapshot = replace_once(source, '    s32 x, y, z, spawnX;',
                                        '    EffectPosition coords;\n    s32 x, y, z;')
                snapshot = replace_once(snapshot, '    spawnX = x + offset;\n', '')
                snapshot = replace_once(snapshot, stores,
                                        '    setEffectPosition(&coords, x, y, z);\n'
                                        '    setEffectPosition(point, coords.x + offset, coords.y + verticalOffset, '
                                        'coords.z + offset);\n')
                yield dict(row, trial='scattered particle with vehicle effect position snapshot'), snapshot
                constructor = (
                    'static inline EffectPosition makePosition(s32 x, s32 y, s32 z) {\n'
                    '    EffectPosition result;\n'
                    '    setEffectPosition(&result, x, y, z);\n'
                    '    return result;\n'
                    '}\n\n')
                candidate = replace_once(source, 'static inline s32 atLeast',
                                         constructor + 'static inline s32 atLeast')
                candidate = replace_once(candidate, stores,
                                         '    position = makePosition(spawnX, y + verticalOffset, z + offset);\n')
                yield dict(row, trial='scattered particle with returned position'), candidate
            if stem == 'card_save_step':
                # Mirror the reader in battle_settings.c: typed options and a
                # cursor over the four packed participant records.
                candidate = replace_once(source, 'u8 *dst;', 'CardSettings *record; CardParticipantRecord *dst;')
                candidate = replace_once(candidate, 'dst = allocateHeapBlock', 'record = allocateHeapBlock')
                candidate = replace_once(candidate, 'saveSettingsBuffer = dst;', 'saveSettingsBuffer = (u8 *)record;')
                candidate = replace_once(candidate, 'memcpy(dst, &menuBattleSettings.options, sizeof(BattleOptions));',
                                         'record->options = menuBattleSettings.options;')
                candidate = replace_once(candidate, 'dst += sizeof(BattleOptions);', 'dst = record->participants;')
                candidate = replace_once(candidate, 'memcpy(dst, &menuBattleSettings.participants[i].settings, sizeof(BattleParticipantSettings));',
                                         'memcpy(*dst, &menuBattleSettings.participants[i].settings, sizeof(*dst));')
                candidate = replace_once(candidate, 'dst += sizeof(BattleParticipantSettings);', '++dst;')
                yield dict(row, trial='card save with typed load layout'), candidate

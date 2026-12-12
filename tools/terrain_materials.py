"""Inventory the collision-face material references and wheel responses in tournament TER files."""
import argparse
import csv
import struct
import sys
from collections import Counter
from contextlib import nullcontext

from opponent_tuning import TOURNAMENT, retail_asset


def materials(world, track=None):
    data = retail_asset(f"WORLDS/{world}.TER", track)
    tile, tile_end = struct.unpack_from("<II", data)
    (tiles, packets, vertices, indices, faces, objects, count, _, spawn_bytes, entries,
     offsets, _, animations, pixels, gouraud) = struct.unpack_from("<HHIHHHHIIIIHHII", data, tile + 0x2810)
    face_base = tile + 0x283c + tiles*56 + objects*24 + spawn_bytes + offsets*4 + entries*316 + indices*2
    base = face_base + faces*76 + animations + pixels
    used = Counter(struct.unpack_from("<h", data, face_base + i*76 + 26)[0] for i in range(faces))
    if any(index not in range(count) for index in used):
        raise ValueError(f"{world}: collision face outside material table")
    cursor = base + count*32
    for _ in range(packets):
        command = data[cursor + 3]
        if command not in (0x24, 0x2c, 0x34, 0x3c):
            raise ValueError(f"{world}: invalid packet following material table")
        cursor += 24 if command & 0x10 else 16
    if data[cursor + vertices*8 + gouraud*52:tile_end] != bytes(4):
        raise ValueError(f"{world}: tile section extent")
    for index in range(count):
        offset = base + index*32
        row = struct.unpack_from("<32b", data, offset)
        yield dict(world=world, index=index, file_offset=f"0x{offset:X}", faces=used[index],
                   fallback=int(index == count-1), kind=row[0], trail=row[4], trail_frame=row[6],
                   first_trail_sound=row[9], trail_sounds=row[10], moving=row[11], moving_mode=row[12],
                   moving_frame=row[13], moving_count=row[14], moving_delay=row[15],
                   stationary=row[18], stationary_frame=row[20], stationary_count=row[21],
                   stationary_delay=row[22], first_stationary_sound=row[23], stationary_sounds=row[24],
                   falling=row[25], falling_frame=row[27], falling_count=row[28], falling_delay=row[29])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--track", type=argparse.FileType("rb"), help="also compare every TER with its CD sectors")
    with parser.parse_args().track or nullcontext() as track:
        rows = [row for world in TOURNAMENT for row in materials(world, track)]
    writer = csv.DictWriter(sys.stdout, rows[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)

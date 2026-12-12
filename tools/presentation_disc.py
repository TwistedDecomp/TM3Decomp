"""Prepare a private Rev 1 disc with the matching build at the original sector addresses."""

import argparse
import hashlib
import re
import shutil
import struct
from pathlib import Path

EXE_SHA256 = "c3318fde2878ff86f91030f99a2c89119f35c538c90e2e0694460380fd04a29f"
RAW_SIZE = 2352
USER_SIZE = 2048


def read_payload(track, sector):
    track.seek(sector * RAW_SIZE)
    raw = track.read(RAW_SIZE)
    if len(raw) != RAW_SIZE or raw[15] != 2 or raw[16:20] != raw[20:24] or raw[18] & 0x20:
        raise ValueError(f"expected Mode 2 Form 1 sector at LBA {sector}")
    return raw[24:24 + USER_SIZE]


def disc_asset(track, row):
    minute, second, frame = (int(row["msf_bcd"][n:n+2]) for n in (0, 2, 4))
    lba = (minute * 60 + second) * 75 + frame - 150
    size = int(row["bytes"])
    data = b"".join(read_payload(track, lba + pos // USER_SIZE) for pos in range(0, size, USER_SIZE))[:size]
    if hashlib.sha256(data).hexdigest() != row["sha256"]:
        raise ValueError(f"disc asset differs for {row['path']}")
    return data


def executable_extent(track):
    pvd = read_payload(track, 16)
    if pvd[:7] != b"\x01CD001\x01":
        raise ValueError("missing primary volume descriptor")
    root, = struct.unpack_from("<I", pvd, 158)
    size, = struct.unpack_from("<I", pvd, 166)
    for offset in range(0, size, USER_SIZE):
        directory = read_payload(track, root + offset // USER_SIZE)
        pos = 0
        while pos < USER_SIZE and directory[pos]:
            record = directory[pos:pos + directory[pos]]
            if len(record) < 34:
                raise ValueError("truncated root directory record")
            if record[33:33 + record[32]] == b"SCUS_942.49;1":
                return struct.unpack_from("<I", record, 2)[0], struct.unpack_from("<I", record, 10)[0]
            pos += len(record)
    raise ValueError("missing SCUS_942.49;1 in the disc root")


def prepare_disc(cue, rebuilt, destination):
    cue = Path(cue).resolve()
    names = re.findall(r'^\s*FILE "([^"]+)" BINARY\s*$', cue.read_text(), re.MULTILINE)
    if len(names) != 37 or len(set(names)) != 37 or any(Path(n).name != n for n in names):
        raise ValueError("expected the Rev 1 cue with 37 separately named tracks")
    image = Path(rebuilt).read_bytes()
    if hashlib.sha256(image).hexdigest() != EXE_SHA256:
        raise ValueError("build differs from the Rev 1 executable")
    with (cue.parent / names[0]).open("rb") as track:
        lba, size = executable_extent(track)
        if (lba, size) != (23, len(image)):
            raise ValueError(f"unexpected executable extent at {lba} with {size} bytes")
        for offset in range(0, size, USER_SIZE):
            if read_payload(track, lba + offset // USER_SIZE) != image[offset:offset + USER_SIZE]:
                raise ValueError(f"build and disc differ at executable sector {offset // USER_SIZE}")
    destination = Path(destination)
    destination.mkdir()
    data_track = destination / names[0]
    shutil.copyfile(cue.parent / names[0], data_track)
    with data_track.open("r+b") as out:
        for offset in range(0, size, USER_SIZE):
            out.seek((lba + offset // USER_SIZE) * RAW_SIZE + 24)
            out.write(image[offset:offset + USER_SIZE])
    for name in names[1:]:
        (destination / name).symlink_to((cue.parent / name).resolve(strict=True))
    shutil.copyfile(cue, destination / cue.name)
    return destination / cue.name


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cue", type=Path)
    parser.add_argument("rebuilt", type=Path)
    parser.add_argument("destination", type=Path, help="new directory for the private image")
    args = parser.parse_args()
    print(prepare_disc(args.cue, args.rebuilt, args.destination))

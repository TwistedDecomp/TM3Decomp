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


def read_payload(track, sector, *, cooked=False):
    if cooked:
        track.seek(sector * USER_SIZE)
        data = track.read(USER_SIZE)
        if len(data) != USER_SIZE:
            raise ValueError(f"truncated ISO at LBA {sector}")
        return data
    track.seek(sector * RAW_SIZE)
    raw = track.read(RAW_SIZE)
    if len(raw) != RAW_SIZE or raw[15] != 2 or raw[16:20] != raw[20:24] or raw[18] & 0x20:
        raise ValueError(f"expected Mode 2 Form 1 sector at LBA {sector}")
    return raw[24:24 + USER_SIZE]


def disc_asset(track, row, *, cooked=False):
    minute, second, frame = (int(row["msf_bcd"][n:n+2]) for n in (0, 2, 4))
    lba = (minute * 60 + second) * 75 + frame - 150
    size = int(row["bytes"])
    data = b"".join(read_payload(track, lba + i, cooked=cooked)
                    for i in range((size + USER_SIZE - 1) // USER_SIZE))[:size]
    if hashlib.sha256(data).hexdigest() != row["sha256"]:
        raise ValueError(f"disc asset differs for {row['path']}")
    return data


def executable_extent(track, *, cooked=False):
    pvd = read_payload(track, 16, cooked=cooked)
    if pvd[:7] != b"\x01CD001\x01":
        raise ValueError("missing primary volume descriptor")
    root, = struct.unpack_from("<I", pvd, 158)
    size, = struct.unpack_from("<I", pvd, 166)
    if not 0 < size <= 1024 * 1024:
        raise ValueError("invalid root directory size")
    for offset in range(0, size, USER_SIZE):
        directory = read_payload(track, root + offset // USER_SIZE, cooked=cooked)
        pos = 0
        while pos < USER_SIZE and directory[pos]:
            record = directory[pos:pos + directory[pos]]
            if len(record) < 34:
                raise ValueError("truncated root directory record")
            if record[33:33 + record[32]] == b"SCUS_942.49;1":
                return struct.unpack_from("<I", record, 2)[0], struct.unpack_from("<I", record, 10)[0]
            pos += len(record)
    raise ValueError("missing SCUS_942.49;1 in the disc root")


def cue_files(cue, *, complete=False):
    """Read a single or split BIN set with Track 01 starting at byte zero."""
    files = []
    tracks = []
    indexed = False
    for line in cue.read_text(encoding="utf-8-sig").splitlines():
        fields = line.strip().split()
        if not fields:
            continue
        command = fields[0].upper()
        if command == "FILE":
            match = re.fullmatch(r'FILE\s+(?:"([^"]+)"|(\S+))\s+BINARY', line.strip(), re.I)
            if not match:
                raise ValueError("expected FILE with a BINARY track in the CUE")
            name = match[1] or match[2]
            if Path(name).name != name or "\\" in name or not name.lower().endswith(".bin"):
                raise ValueError("CUE must reference BIN files beside it by filename only")
            if files and not indexed:
                raise ValueError("missing track index in CUE")
            files.append(cue.parent / name)
            indexed = False
        elif command == "TRACK":
            number = len(tracks) + 1
            mode = "MODE2/2352" if number == 1 else "AUDIO"
            if (not files or len(fields) != 3 or fields[1:] != [f"{number:02}", mode]
                    or (tracks and tracks[-1] == files[-1] and not indexed)):
                raise ValueError(f"expected TRACK {number:02} {mode} in the CUE")
            tracks.append(files[-1])
            indexed = False
        elif command == "INDEX" and len(fields) == 3 and fields[1] == "01":
            if not tracks or tracks[-1] != files[-1] or indexed:
                raise ValueError("unexpected INDEX 01 in CUE")
            if len(tracks) == 1 and fields[2] != "00:00:00":
                raise ValueError("Track 01 must start at 00:00:00")
            indexed = True
            if not complete:
                return files
    if (not indexed or len(tracks) != 37 or len(files) != len(set(files))):
        raise ValueError("expected a CUE with Track 01 and 36 audio tracks")
    for path in files:
        if not path.is_file() or not path.stat().st_size or path.stat().st_size % RAW_SIZE:
            raise ValueError(f"missing or incomplete BIN file: {path.name}")
    return files


def prepare_disc(cue, rebuilt, destination):
    cue = Path(cue).resolve()
    files = cue_files(cue, complete=True)
    image = Path(rebuilt).read_bytes()
    if hashlib.sha256(image).hexdigest() != EXE_SHA256:
        raise ValueError("build differs from the Rev 1 executable")
    with files[0].open("rb") as track:
        lba, size = executable_extent(track)
        if (lba, size) != (23, len(image)):
            raise ValueError(f"unexpected executable extent at {lba} with {size} bytes")
        for offset in range(0, size, USER_SIZE):
            if read_payload(track, lba + offset // USER_SIZE) != image[offset:offset + USER_SIZE]:
                raise ValueError(f"build and disc differ at executable sector {offset // USER_SIZE}")
    destination = Path(destination)
    if destination.exists():
        raise ValueError(f"{destination} already exists. Move it aside before creating a new copy")
    destination.mkdir()
    try:
        for path in files:
            shutil.copyfile(path, destination / path.name)
        # Identical payloads preserve the existing sector checksums and ECC.
        with (destination / files[0].name).open("r+b") as out:
            for offset in range(0, size, USER_SIZE):
                out.seek((lba + offset // USER_SIZE) * RAW_SIZE + 24)
                out.write(image[offset:offset + USER_SIZE])
        shutil.copyfile(cue, destination / cue.name)
    except BaseException:
        shutil.rmtree(destination)
        raise
    return destination / cue.name


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cue", type=Path)
    parser.add_argument("rebuilt", type=Path)
    parser.add_argument("destination", type=Path, help="new directory for the private image")
    args = parser.parse_args()
    print(prepare_disc(args.cue, args.rebuilt, args.destination))

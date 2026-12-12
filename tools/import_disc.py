"""Import only the verified inputs needed by the US Rev 1 build and tests."""
import argparse
import csv
import hashlib
from pathlib import Path

from presentation_disc import (EXE_SHA256, USER_SIZE, cue_files, disc_asset,
                               executable_extent, prepare_disc, read_payload)

ROOT = Path(__file__).resolve().parents[1]
EXE = "SCUS_942.49"
US10 = "6272d8922853cecf2d163089a0869f3a22bb4161af3c9bc8016d935a7a3bbcec"


def find_image(source, directory):
    if source:
        return Path(source).expanduser().resolve(strict=True)
    files = [p for p in directory.glob("*") if p.is_file()]
    cues = [p for p in files if p.suffix.lower() == ".cue"]
    candidates = cues or [p for p in files if p.suffix.lower() in (".bin", ".iso")]
    if len(candidates) != 1:
        raise ValueError('put one disc in disc/ or specify DISC="/path/to/game.cue"')
    return candidates[0].resolve()


def inputs(image, manifest):
    if image.suffix.lower() == ".cue":
        image = cue_files(image)[0]
    with image.open("rb") as track:
        # A 2048-byte image can supply the original data sectors but lacks CD audio.
        track.seek(16 * USER_SIZE)
        cooked = track.read(7) == b"\x01CD001\x01"
        lba, size = executable_extent(track, cooked=cooked)
        if size != 655360:
            raise ValueError(f"unexpected {EXE} size ({size} bytes), expected US Rev 1")
        exe = b"".join(read_payload(track, lba + i, cooked=cooked)
                       for i in range(size // USER_SIZE))
        digest = hashlib.sha256(exe).hexdigest()
        if digest == US10:
            raise ValueError("original US release detected. Use US Rev 1 for the split, "
                             "then make check-us10 for the original release")
        if digest != EXE_SHA256:
            raise ValueError(f"{EXE} is not US Rev 1 (SHA-256 {digest})")
        result = {EXE: exe}
        with manifest.open(newline="") as f:
            for row in csv.DictReader(f):
                name = row["path"]
                # Never use paths from the image for writes.
                parts = Path(name).parts
                if not (name in {"MOVIE_R.MOD", "TITLE.TIM", "LEGAL.TIM", "TM3.VAB", "TM3LIGHT.VAB"}
                        or (len(parts) == 2 and parts[0] in {"CARS", "MENU", "WORLDS"}
                            and parts[1] != "..")):
                    raise ValueError(f"invalid manifest path: {name}")
                result[name] = disc_asset(track, row, cooked=cooked)
    return result


def install(root, files):
    # Preflight the complete set before creating anything. A second import of
    # the same dump must leave timestamps alone for incremental builds.
    pending = []
    for name, contents in files.items():
        path = root / name
        if path.is_file() and path.stat().st_size == len(contents) and path.read_bytes() == contents:
            continue
        if path.exists() or path.is_symlink():
            raise ValueError(f"{name} already exists and differs. Move it aside before importing")
        if path.parent != root and (path.parent.is_symlink() or
                                    (path.parent.exists() and not path.parent.is_dir())):
            raise ValueError(f"cannot write through {path.parent}")
        pending.append((path, contents))
    for path, contents in pending:
        path.parent.mkdir(exist_ok=True)
        with path.open("xb") as out:
            out.write(contents)
    return len(pending)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("extract", "disc"))
    parser.add_argument("source", nargs="?", help="CUE, Track 01 BIN or 2048-byte-sector ISO")
    args = parser.parse_args()
    try:
        image = find_image(args.source, ROOT / "disc")
        if args.action == "disc":
            if image.suffix.lower() != ".cue":
                raise ValueError("make disc requires the complete BIN/CUE set with 36 audio tracks")
            cue = prepare_disc(image, ROOT / "build/scus_942.49", ROOT / "build/disc")
            print(f"Open this cue sheet in your emulator: {cue}")
        else:
            files = inputs(image, ROOT / "docs/campaign_assets.csv")
            count = install(ROOT, files)
            print(f"Verified US Rev 1 {EXE} and {len(files)-1} assets. "
                  f"Imported {count} files, {len(files)-count} already matched.")
    except (OSError, ValueError) as exc:
        parser.exit(1, f"Disc {args.action} failed: {exc}\n")


if __name__ == "__main__":
    main()

"""Decode retail opponent action weights and timing from CAR and TER settings."""
import argparse
import csv
import hashlib
from pathlib import Path
import struct

from presentation_disc import disc_asset

ROOT = Path(__file__).resolve().parents[1]
TOURNAMENT = ("HOLLYWD", "WASH", "HANGAR18", "NPOLE", "LONDON", "TOKYO", "EGYPT", "BLIMP")
ROW = struct.Struct("<i16B")


def retail_asset(path, track=None):
    with (ROOT / "docs/campaign_assets.csv").open() as f:
        row = next(r for r in csv.DictReader(f) if r["path"] == path)
    data = (ROOT / path).read_bytes()
    if hashlib.sha256(data).hexdigest() != row["sha256"]:
        raise ValueError(f"{path} differs from its catalogued retail hash")
    if track is not None and disc_asset(track, row) != data:
        raise ValueError(f"{path} differs from its disc sectors")
    return data


def settings(path, track=None):
    data = retail_asset(path, track)
    header = 0 if path.endswith(".CAR") else 8
    start, end = struct.unpack_from("<II", data, header)
    if end <= start:
        raise ValueError(f"{path} lacks its own settings")
    return data[start:end]


def normalize(car, terrain):
    # Both files use 12 rows with a group weight and 16 individual action weights.
    groups = []
    for pos in range(0, 12 * ROW.size, ROW.size):
        a = ROW.unpack_from(car, 0x8C + pos)
        b = ROW.unpack_from(terrain, 0x18 + pos)
        products = [x * y // 100 for x, y in zip(a, b)]
        actions = products[1:]
        total = sum(actions)
        groups.append((products[0], [100 * w // total for w in actions]))
    group_total = sum(weight for weight, _ in groups)
    return b"".join(ROW.pack(100 * w // group_total, *actions) for w, actions in groups)


def intervals(car, terrain):
    scale, divisor = struct.unpack_from("<hh", terrain, 0x108)
    base = struct.unpack_from("<3h", car, 0x70)
    primary = [v * scale // 4096 for v in base]
    return [(v, (v * 4096) // divisor) for v in primary]


def navigation_nodes(terrain):
    # The fourth section starts with a map header, region headers, then their points and slots.
    base, = struct.unpack_from("<I", terrain, 12)
    region_count, node_count = struct.unpack_from("<HH", terrain, base + 8)
    start = base + 28 + region_count * 40
    for i in range(region_count):
        points, slots = struct.unpack_from("<HH", terrain, base + 28 + i * 40 + 22)
        start += points * 4 + slots * 8
    return region_count, [(start + i * 28, terrain[start + i * 28 + 9]) for i in range(node_count)]


def audit(track):
    with (ROOT / "docs/campaign_assets.csv").open() as f:
        car_paths = [r["path"] for r in csv.DictReader(f) if r["path"].endswith(".CAR")]
    cars = {Path(path).stem: settings(path, track) for path in car_paths}
    worlds = {name: settings(f"WORLDS/{name}.TER", track) for name in TOURNAMENT}
    if len(cars) != 16:
        raise ValueError("expected all sixteen retail cars")
    for name, world in worlds.items():
        regions, nodes = navigation_nodes(retail_asset(f"WORLDS/{name}.TER", track))
        triggers = [(i, kind, hex(offset)) for i, (offset, kind) in enumerate(nodes) if kind in (3, 4, 5)]
        print(name, "regions", regions, "nodes", len(nodes), "trigger/direction records", triggers)
        tables = [normalize(car, world) for car in cars.values()]
        group_sums = [sum(row[0] for row in ROW.iter_unpack(t)) for t in tables]
        action_sums = [sum(row[1:]) for t in tables for row in ROW.iter_unpack(t)]
        print(name, "group sums", min(group_sums), max(group_sums),
              "action sums", min(action_sums), max(action_sums),
              "Thumper intervals", intervals(cars["THUMPER"], world))
    for name in ("AUGER", "THUMPER", "WARTHOG"):
        row = ROW.unpack_from(normalize(cars[name], worlds["HOLLYWD"]), ROW.size * 4)
        print(name, "Hollywood group 4", row, "intervals", intervals(cars[name], worlds["HOLLYWD"]))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--track", type=Path, help="verify each local asset against Rev 1 Track 01")
    args = parser.parse_args()
    if args.track:
        with args.track.open("rb") as stream:
            audit(stream)
    else:
        audit(None)

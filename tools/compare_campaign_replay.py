"""Compare complete controller recordings at the game's frame boundary on two Rev 1 images."""

import argparse
import csv
import gzip
import json
import struct
import multiprocessing
from dataclasses import asdict
from hashlib import sha256
from pathlib import Path

from retail_campaign_replay import AXEL_MENU_INPUTS, CampaignVM
from retail_combat_replay import BATTLE_STATE, FRAME_LOOP, FRAME_NUMBER, PLAYER_VIEWS, ROOT, _read
from test_gte_scale_boundaries import VEH_HEALTH

STAGES = ("Hollywood", "Washington", "Hangar 18", "North Pole", "London", "Tokyo", "Egypt", "Blimp")
SHORT_REPLAY_SHA256 = "180e973864b23473adf7231b814f6db09c47ca1301f9fc21b6519f2f809a851c"
STATE_FIELDS = {"roundSeed": 0x84, "difficulty": 0x88, "playback": 0x90, "exit": 0x94,
                "reload": 0x9C, "lives": 0x184, "eliminated": 0x190, "reinforcements": 0xC8,
                "upcomingBattle": 0xCC, "opponentSeenAfterFinalRequest": 0xD0, "nextLevel": 0xBC,
                "won": 0xB8, "ending": 0xD4}


def play(vm, buttons, observe):
    """Sample each frame before the new buttons arrive, including the boundary after the last input."""
    index = 0
    last_read = last_prepare = last_movie = last_submit = 0
    spawns = []

    class Finished(Exception):
        pass

    def spawn(m):
        if m.regs[4] == 0:
            position = m.r32(m.regs[29] + 20)
            spawns.append([m.regs[5], m.regs[6], *_read(m, position, "<3h")])

    def frame(m):
        nonlocal index, last_read, last_prepare, last_movie, last_submit
        mode = m.r32(BATTLE_STATE + 0x98)
        level = m.r32(BATTLE_STATE + 0x14)
        stage = "Menu" if mode == 2 else STAGES[level]
        roster_count = m.r32(BATTLE_STATE + 0x10)
        state = dict(sample=index, stage=stage, frame=m.r32(FRAME_NUMBER), mode=mode,
                     menu=m.r32(0x80089A0C), selectedDriver=m.r32(0x800D26F8))
        state.update((name, m.r32(BATTLE_STATE + offset)) for name, offset in STATE_FIELDS.items())
        state["rng"] = m.r32(0x80089BC8)
        state["roster"] = list(_read(m, BATTLE_STATE + 0x18, f"<{roster_count}I"))
        state["finalSlot"] = m.r32(BATTLE_STATE + 0x18 + 4*roster_count) if roster_count < 16 else None
        if stage == "Blimp":
            entries = m.r32(0x80089ACC)
            state["blimpEntries"] = [[m.r8(entries + 316*i + 1), m.r16(entries + 316*i + 4)]
                                     for i in range(9, 18)]
        state["heap"] = m.r32(0x80089C60)
        state["cars"] = []
        for slot in range(m.r32(BATTLE_STATE + 0x584)):
            car = m.r32(BATTLE_STATE + 0x590 + slot*4)
            state["cars"].append(dict(player=m.r32(car + 0xF50), driver=m.r32(car + 0xF58),
                                      position=list(_read(m, car + 0x62C, "<iii")), health=m.r32(car + VEH_HEALTH)))
        state["cameras"] = []
        for view in range(m.r32(BATTLE_STATE)):
            base = PLAYER_VIEWS + view*0x6C
            state["cameras"].append([*_read(m, base+0x30, "<iii"), *_read(m, base+0x10, "<hhh")])
        state["spawns"] = spawns.copy()
        state["reads"] = [asdict(r) for r in m.reads[last_read:]]
        state["prepared"] = [list(r) for r in m.prepared[last_prepare:]]
        state["movies"] = [list(r) for r in m.movie_calls[last_movie:]]
        state["submissions"] = [s.digest for s in m.submissions[last_submit:]]
        observe(state)
        spawns.clear()
        last_read, last_prepare = len(m.reads), len(m.prepared)
        last_movie, last_submit = len(m.movie_calls), len(m.submissions)
        if index == len(buttons):
            raise Finished
        sample = buttons[index]
        if isinstance(sample, tuple):
            if len(sample) != m.pads:
                raise ValueError("recording and connected controller counts differ")
            for port, mask in enumerate(sample):
                m.set_buttons(mask, port)
        else:
            m.set_buttons(sample)
        index += 1

    vm.observers[0x8004A38C] = spawn
    vm.observers[FRAME_LOOP] = frame
    try:
        vm.call(0x8003A18C, max_steps=20_000_000 + 2_000_000*len(buttons))
    except Finished:
        return
    raise RuntimeError("main returned before the recording finished")


def first_difference(left, right, path=""):
    if isinstance(left, dict) and isinstance(right, dict):
        for key in dict.fromkeys([*left, *right]):
            if key not in left or key not in right:
                return path + key, left.get(key), right.get(key)
            diff = first_difference(left[key], right[key], path + key + ".")
            if diff:
                return diff
    elif isinstance(left, list) and isinstance(right, list):
        if len(left) != len(right):
            return path + "length", len(left), len(right)
        for i, (a, b) in enumerate(zip(left, right)):
            diff = first_difference(a, b, f"{path}{i}.")
            if diff:
                return diff
    elif left != right:
        return path.rstrip("."), left, right


def stream_retail(image, buttons, output):
    with output:
        try:
            play(CampaignVM((ROOT / image).read_bytes()), buttons, output.send)
        except Exception as error:
            output.send(f"{type(error).__name__}: {error}")
        else:
            output.send(None)


def compare(buttons, other=None, images=("SCUS_942.49", "build/scus_942.49")):
    if other is not None and len(buttons) != len(other):
        raise ValueError("recordings contain different numbers of samples")
    events, boss_arrivals, movies, map_changes = [], [], [], []
    previous_entries = ()
    last = None
    digest = sha256()
    # Each executable runs independently. The pipe bounds how far retail can run ahead.
    context = multiprocessing.get_context("spawn")
    reader, writer = context.Pipe(duplex=False)
    worker = context.Process(target=stream_retail, args=(images[0], buttons, writer))

    def receive():
        try:
            message = reader.recv()
        except EOFError as error:
            raise ValueError("retail replay stopped before its final boundary") from error
        if isinstance(message, str):
            raise ValueError(f"retail replay failed: {message}")
        return message

    def check(row):
        nonlocal last, previous_entries
        reference = receive()
        if reference is None:
            raise ValueError("rebuilt replay continued beyond the reference")
        if row != reference:
            field, expected, actual = first_difference(reference, row)
            raise ValueError(f"sample {row['sample']}, {reference['stage']} frame {reference['frame']}, "
                             f"{field}: {expected!r} -> {actual!r}")
        digest.update(json.dumps(row, separators=(",", ":")).encode() + b"\n")
        movies.extend(row["movies"])
        entries = tuple(state for state, elapsed in row.get("blimpEntries", ()))
        if previous_entries and entries:
            for index, (before, after) in enumerate(zip(previous_entries, entries), start=9):
                if before != after:
                    map_changes.append([row["sample"], row["frame"], index, after])
        previous_entries = entries
        final_car = next((c for c in row["cars"] if row["mode"] == 0 and c["player"] == len(row["roster"])
                          and c["driver"] == row["finalSlot"]), None)
        marker = tuple(row[k] for k in ("stage", "mode", "lives", "eliminated", "nextLevel",
                                          "reinforcements", "upcomingBattle", "opponentSeenAfterFinalRequest", "won")) + (final_car is not None,)
        if marker != last:
            fields = ("sample", "stage", "frame", "lives", "eliminated", "nextLevel", "reinforcements",
                      "upcomingBattle", "opponentSeenAfterFinalRequest", "won", "roster", "roundSeed", "rng", "heap",
                      "difficulty", "ending")
            event = {k: row[k] for k in fields}
            event["finalDriverPresent"] = final_car["driver"] if final_car else None
            events.append(event)
            if final_car and (last is None or not last[-1]):
                boss_arrivals.append([row["stage"], row["sample"], row["frame"], final_car["driver"]])
            last = marker

    with reader, writer:
        worker.start()
        writer.close()
        try:
            play(CampaignVM((ROOT / images[1]).read_bytes()), buttons if other is None else other, check)
            if receive() is not None:
                raise ValueError("comparison ended before the reference")
            worker.join()
            if worker.exitcode:
                raise ValueError(f"retail worker exited with status {worker.exitcode}")
        finally:
            if worker.is_alive():
                worker.terminate()
            worker.join()
    return dict(samples=len(buttons), boundaries=len(buttons)+1, sha256=digest.hexdigest(), events=events,
                bossArrivals=boss_arrivals, movies=movies, blimpMapChanges=map_changes)


def load_recording(path):
    if path.suffix == ".csv":
        with path.open(newline="") as file:
            return [int(row["button_mask"], 16) for row in csv.DictReader(file)
                    for _ in range(int(row["samples"]))]
    with gzip.open(path, "rb") as file:
        return [mask for mask, in struct.iter_unpack("<H", file.read())]


def validate_campaign(result):
    """Require seven direct advancements, same-attempt boss clearance, and the final return."""
    bosses = {"Washington": 14, "London": 7, "Blimp": 15}
    reached, cleared = [], []
    last_stage, saw_boss = None, False
    previous = None
    for event in result["events"]:
        stage = event["stage"]
        if stage != last_stage:
            saw_boss = False
            last_stage = stage
            if stage != "Menu" and stage not in reached:
                if reached and (not previous or previous["stage"] != reached[-1] or not previous["nextLevel"]):
                    raise ValueError(f"{stage} entered without advancing directly from {reached[-1]}")
                reached.append(stage)
        previous = event
        if stage == "Menu":
            continue
        present = event["finalDriverPresent"]
        if stage in bosses and present == bosses[stage]:
            saw_boss = True
        result_field = "won" if stage == "Blimp" else "nextLevel"
        if not event[result_field]:
            continue
        if stage in bosses and (not saw_boss or present is not None):
            raise ValueError(f"{stage} result before final opponent was cleared on this attempt")
        if stage not in cleared:
            cleared.append(stage)
        if stage == "Blimp" and event["ending"] != 0xFFFFFFFF and [event["ending"], 0] not in result["movies"]:
            raise ValueError(f"missing final movie {event['ending']}")
    if reached != list(STAGES) or cleared != list(STAGES) or last_stage != "Menu":
        raise ValueError(f"incomplete campaign: reached={reached}, cleared={cleared}, last stage={last_stage}")
    last_battle = next(event for event in reversed(result["events"]) if event["stage"] != "Menu")
    if last_battle["stage"] != "Blimp" or not last_battle["won"]:
        raise ValueError("final menu return did not follow the Blimp victory")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("recording", nargs="?", type=Path, help="CSV button masks and sample counts, or gzip-compressed little-endian 16-bit pad samples")
    parser.add_argument("--samples", type=int, help="compare a prefix of this many inputs")
    parser.add_argument("--change", nargs=2, metavar=("SAMPLE", "MASK"), help="change one input in the rebuilt run")
    parser.add_argument("--campaign", action="store_true", help="require all eight stage entries and the final result")
    args = parser.parse_args()
    if args.campaign and args.recording is None:
        args.recording = ROOT / "tools/fixtures/warthog-campaign.pad.csv"
    buttons = load_recording(args.recording) if args.recording else list(AXEL_MENU_INPUTS) + [0]
    partial = args.samples is not None and args.samples != len(buttons)
    if args.samples is not None:
        if not 0 <= args.samples <= len(buttons):
            parser.error("prefix length outside recording")
        buttons = buttons[:args.samples]
    other = buttons.copy()
    if args.change:
        sample, mask = (int(x, 0) for x in args.change)
        if not (0 <= sample < len(other) and 0 <= mask <= 0xFFFF):
            parser.error("sample or pad mask outside recording")
        other[sample] = mask
    try:
        result = compare(buttons, other)
        if args.recording is None and not partial and result["sha256"] != SHORT_REPLAY_SHA256:
            raise ValueError("short menu-to-Hollywood replay differs from its recorded expectation")
        if args.recording and not partial:
            manifest = args.recording.with_suffix("").with_suffix(".json")
            if manifest.exists():
                expected = json.loads(manifest.read_text())
                for field, value in expected.items():
                    if result[field] != value:
                        raise ValueError(f"{manifest.name}: {field} differs from the recorded expectation")
        if args.campaign:
            validate_campaign(result)
        print(json.dumps(result, indent=2))
    except ValueError as error:
        parser.exit(1, str(error) + "\n")

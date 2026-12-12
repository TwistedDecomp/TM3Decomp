#!/usr/bin/env python3
"""Generate a static single-file progress dashboard -> docs/dashboard/index.html.

Classify indexed symbols by the screening result of their owning object.

Usage: python3 tools/gen_dashboard.py            # writes docs/dashboard/index.html
"""
import csv
from collections import Counter
import os, re, sys, json, datetime, html

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import data_byte_audit
import func_index
import match_integrity

NAMES = os.path.join(ROOT, "tools", "func_names.json")

OUT = os.path.join(ROOT, "docs", "dashboard", "index.html")
GAME_END_VRAM = 0x8005650C

# category -> (label, color)  (drawing/legend order)
CATS = {
    "candidate": ("C candidate",                 "#4ade80"),
    "inline": ("Inline assembly", "#ef8eaa"),
    "constraint": ("Assembly constraints", "#dfa956"),
    "alias": ("Symbol alias", "#71aabb"),
    "review": ("Needs review", "#aaaaaa"),
    "recipe": ("Build recipe", "#bb6688"),
    "wrap_int":("asm wrapper (integer)",  "#eab308"),
    "wrap_gte":("asm wrapper (GTE/cop2)", "#f97316"),
    "bios":    ("BIOS/kernel hand-asm",   "#22d3ee"),
    "game_asm":("Project-authored game asm", "#14b8a6"),
    "hasm":    ("Source-backed SDK asm",  "#06b6d4"),
    "sdkobj":  ("Verified SDK object reuse", "#38bdf8"),
    "sdkfunc": ("Verified SDK function reuse", "#60a5fa"),
    "stub":    ("INCLUDE_ASM stub",       "#fb7185"),
    "game":    ("Generated game disassembly", "#dc2626"),
    "psyq":    ("PsyQ library",           "#818cf8"),
    "libgcc":  ("libgcc",                 "#c084fc"),
    "padding": ("nop padding",            "#475569"),
}
CARVED = ("candidate", "inline", "constraint", "alias", "review", "recipe", "wrap_int", "wrap_gte", "bios")  # byte-matched via the C pipeline


def gather():
    idx = func_index.index()
    funcs = sorted((f.copy() for f in idx.values()), key=lambda f: f["vram"])

    # Fill missing nm sizes from the gap to the next symbol (map/mass only).
    for i, f in enumerate(funcs):
        if f["size"] is None:
            nxt = funcs[i + 1]["vram"] if i + 1 < len(funcs) else f["vram"] + 8
            f["size"] = max(8, min(nxt - f["vram"], 0x800))

    os.chdir(ROOT)
    overrides = match_integrity.per_function_vars()
    categories = {}
    for name, _ in match_integrity.linked_functions():
        tier = match_integrity.classify(name, overrides)
        if tier.startswith('CANDIDATE_'):
            category = 'candidate'
        elif tier.startswith('RECON_'):
            category = 'recipe'
        elif tier == 'ASM_WRAPPER':
            category = 'wrap_gte' if match_integrity.wrapper_kind(name) == 'gte' else 'wrap_int'
        else:
            category = {'ASM_IMPORT': 'stub', 'ASM_CONSTRAINT': 'constraint',
                        'LIBAPI_ASM': 'bios', 'INLINE_ASM': 'inline',
                        'SYMBOL_ALIAS': 'alias', 'REVIEW': 'review'}[tier]
        categories[name] = category

    for f in funcs:
        f["src"] = None
        if f["status"] == "carved":
            name = os.path.basename(f["obj"])[:-2]
            f["src"] = f"src/{name}.c"
            f["cat"] = categories.get(name, 'review')
        elif f["status"] == "game_asm":
            f["src"] = f["asm_path"]
            f["cat"] = "game_asm"
        elif f["status"] == "hasm":
            f["src"] = f["asm_path"]
            f["cat"] = "hasm"
        elif f["status"] == "sdkobj":
            f["src"] = f["obj"]
            f["cat"] = "sdkobj"
        elif f["status"] == "sdkfunc":
            f["src"] = f["obj"]
            f["cat"] = "sdkfunc"
        elif f["status"] == "stub":
            f["cat"] = "stub"
        elif f["padding"]:
            f["cat"] = "padding"
        elif f.get("libgcc"):
            f["cat"] = "libgcc"
        elif f["vram"] >= GAME_END_VRAM:
            f["cat"] = "psyq"
        else:
            f["cat"] = "game"

    led = json.load(open(NAMES)) if os.path.exists(NAMES) else {}
    for f in funcs:
        e = led.get(f["name"])
        f["dname"] = e["name"] if e else None
        f["ntier"] = e["confidence"] if e else None
    return funcs


def esc(s):
    return html.escape(str(s))


def svg_memory_map(funcs):
    ROW_BYTES, W, RH, GAP = 0x2000, 1000, 12, 3
    base = min(f["vram"] for f in funcs)
    top = max(f["vram"] + f["size"] for f in funcs)
    rows = (top - base + ROW_BYTES - 1) // ROW_BYTES
    scale = W / ROW_BYTES
    H = rows * (RH + GAP)
    parts = [f'<svg viewBox="0 0 {W + 78} {H}" xmlns="http://www.w3.org/2000/svg" '
             f'font-family="monospace" font-size="10">']
    for r in range(rows):
        y = r * (RH + GAP)
        parts.append(f'<text x="0" y="{y + RH - 2}" fill="#64748b">'
                     f'{base + r * ROW_BYTES:08X}</text>')
        parts.append(f'<rect x="72" y="{y}" width="{W}" height="{RH}" fill="#141c2b"/>')
    for f in funcs:
        s, e = f["vram"] - base, f["vram"] - base + f["size"]
        color = CATS[f["cat"]][1]
        nm = f["name"] + (f' "{f["dname"]}"' if f["dname"] else "")
        tip = (f'{nm}  {f["size"]}B  {CATS[f["cat"]][0]}'
               + (f'  [{f["asm_path"]}]' if f["asm_path"] else
                  f'  [{f["src"]}]' if f["src"] else ""))
        while s < e:  # a function may span row breaks; emit one rect per row
            r = s // ROW_BYTES
            seg = min(e, (r + 1) * ROW_BYTES)
            x = 72 + (s - r * ROW_BYTES) * scale
            w = max((seg - s) * scale, 0.8)
            parts.append(f'<rect x="{x:.1f}" y="{r * (RH + GAP)}" width="{w:.1f}" '
                         f'height="{RH}" fill="{color}"><title>{esc(tip)}</title></rect>')
            s = seg
    parts.append("</svg>")
    return "".join(parts)


def svg_stacked_bar(funcs):
    total = sum(f["size"] for f in funcs)
    p = ['<svg viewBox="0 0 1000 46" xmlns="http://www.w3.org/2000/svg">']
    x = 0.0
    for cat, (label, color) in CATS.items():
        b = sum(f["size"] for f in funcs if f["cat"] == cat)
        n = sum(1 for f in funcs if f["cat"] == cat)
        if not b:
            continue
        w = 1000 * b / total
        p.append(f'<rect x="{x:.1f}" y="0" width="{w:.1f}" height="46" fill="{color}">'
                 f'<title>{label}: {n} funcs, {b:,} B ({100 * b / total:.1f}%)</title></rect>')
        x += w
    p.append("</svg>")
    return "".join(p)


CSS = """
body{background:#0b1120;color:#cbd5e1;font-family:system-ui,sans-serif;
     max-width:1120px;margin:0 auto;padding:24px}
h1{color:#f1f5f9;font-size:26px;margin-bottom:2px}
h2{color:#e2e8f0;font-size:18px;margin:34px 0 10px;border-bottom:1px solid #1e293b;
   padding-bottom:6px}
.sub{color:#64748b;font-size:13px;margin-bottom:22px}
.cards{display:grid;grid-template-columns:repeat(auto-fit,minmax(230px,1fr));gap:12px}
.card{background:#111a2e;border:1px solid #1e293b;border-radius:10px;padding:14px 16px}
.card .big{font-size:30px;font-weight:700;color:#f1f5f9}
.card .lbl{font-size:12px;color:#94a3b8;text-transform:uppercase;letter-spacing:.06em}
.card .det{font-size:12px;color:#64748b;margin-top:4px}
.legend{display:flex;flex-wrap:wrap;gap:14px;font-size:12px;color:#94a3b8;margin:10px 0}
.legend span{display:inline-flex;align-items:center;gap:5px}
.legend i{width:11px;height:11px;border-radius:2px;display:inline-block}
table{border-collapse:collapse;font-size:13px;width:100%;font-family:monospace}
th{text-align:left;color:#94a3b8;border-bottom:1px solid #334155;padding:5px 10px 5px 0}
td{border-bottom:1px solid #1e293b;padding:4px 10px 4px 0}
.note{background:#111a2e;border-left:3px solid #eab308;padding:10px 14px;font-size:13px;
      color:#94a3b8;border-radius:0 8px 8px 0}
.progress-panel{background:#111a2e;border:1px solid #334155;border-radius:10px;padding:18px}
.progress-panel h2{margin:0;border:0}
.progress-panel strong{font-size:32px;color:#f1f5f9}
.progress-panel progress{display:block;width:100%;height:12px;accent-color:#4ade80;margin:8px 0}
summary{cursor:pointer;color:#cbd5e1;font-weight:600;padding:12px 0}
details{margin:16px 0}
footer{margin:40px 0 10px;color:#475569;font-size:12px}
svg{width:100%;height:auto}
"""


def main():
    funcs = gather()
    indexed = [f for f in func_index.index().values() if not f["padding"]]
    indexed_addresses = {f["vram"] for f in indexed}
    game_funcs = [f for f in indexed if f["vram"] < GAME_END_VRAM]
    game_addresses = {f["vram"] for f in game_funcs}
    verified = {}
    verified_gte = {}
    verified_secondary = {}
    held_out_game = {}
    held_out_sdk = {}
    secondary_assemblers = Counter()
    # An assembly range can have multiple linker labels but one inventory entry.
    with open(os.path.join(ROOT, "docs", "open_function_inventory.csv"), newline="") as inventory:
        open_entries = list(csv.DictReader(inventory))
        inventory_addresses = {int(row["address"], 16) for row in open_entries}
        disassembly = Counter(row["region"] for row in open_entries if row["linked_as"] == "asm")
        game_asm_rows = [row for row in open_entries if row["linked_as"] == "game_asm"]
        open_game_c_targets = [
            row for row in open_entries
            if row["region"] == "game" and "open C target" in row.get("classification", "")
        ]
        sdkobj_rows = [row for row in open_entries if row["linked_as"] == "sdkobj"]
        sdkfunc_rows = [row for row in open_entries if row["linked_as"] == "sdkfunc"]
        hasm_rows = [row for row in open_entries if row["linked_as"] == "hasm"]
    verified_game_asm = match_integrity.verify_game_asm_entries(root=ROOT)
    if len(verified_game_asm) != len(game_asm_rows):
        raise ValueError("Project-authored game_asm count disagrees with verified integrity entries")
    for row in game_asm_rows:
        address = int(row["address"], 16)
        size = int(row["bytes"])
        symbol = func_index.get(row["function"])
        if (address not in verified_game_asm or address not in indexed_addresses or not symbol
                or symbol["status"] != "game_asm"
                or not symbol["obj"].startswith("build/asm/game/")
                or (symbol["vram"], symbol["size"]) != (address, size)):
            raise ValueError(f'Project-authored game_asm row disagrees with linked index: {row["function"]}')
    verified_sdkobj = {}
    for row in sdkobj_rows:
        address = int(row["address"], 16)
        size = int(row["bytes"])
        symbol = func_index.get(row["function"])
        if (address in verified_sdkobj or address not in indexed_addresses or not symbol
                or symbol["status"] != "sdkobj"
                or not symbol["obj"].startswith("build/sdkobj/")
                or (symbol["vram"], symbol["size"]) != (address, size)):
            raise ValueError(f'SDK object reuse inventory row disagrees with linked index: {row["function"]}')
        verified_sdkobj[address] = size
    verified_sdkfunc = match_integrity.verify_sdkfunc_entries(root=ROOT)
    if len(verified_sdkfunc) != len(sdkfunc_rows):
        raise ValueError("Verified sdkfunc count disagrees with inventory entries")
    for row in sdkfunc_rows:
        address = int(row["address"], 16)
        size = int(row["bytes"])
        symbol = func_index.get(row["function"])
        if (address not in verified_sdkfunc or address not in indexed_addresses or not symbol
                or symbol["status"] != "sdkfunc"
                or not symbol["obj"].startswith("build/sdkfunc/")
                or (symbol["vram"], symbol["size"]) != (address, size)):
            raise ValueError(f'SDK function reuse inventory row disagrees with linked index: {row["function"]}')
    with open(os.path.join(ROOT, "docs", "reference_audit.csv"), newline="") as ledger:
        for row in csv.DictReader(ledger):
            address = int(row["address"], 16)
            if address in inventory_addresses:
                raise ValueError(f'Duplicate inventory address: {address:#x}')
            inventory_addresses.add(address)
            res = row["result"]
            if res.startswith("exact; held out"):
                if address in game_addresses:
                    held_out_game[address] = int(row["bytes"])
                else:
                    held_out_sdk[address] = int(row["bytes"])
            if res not in (
                "exact",
                "exact; C + GTE intrinsics (not assembly-free)",
                "exact; secondary assembler (not stock ASPSX)",
            ):
                continue
            size = int(row["bytes"])
            symbol = func_index.get(row["function"])
            if (address in verified or address in verified_gte or address in verified_secondary
                    or address not in indexed_addresses or not symbol
                    or (symbol["vram"], symbol["size"], symbol["obj"]) !=
                    (address, size, f'build/src/{row["object"]}.o')):
                raise ValueError(f'Audit row disagrees with the linked index: {row["function"]}')
            if res == "exact":
                verified[address] = size
            elif res.startswith("exact; C + GTE"):
                verified_gte[address] = size
            else:
                verified_secondary[address] = size
                secondary_assemblers[row["reference_assembler_flags"]] += 1
    if inventory_addresses - indexed_addresses:
        raise ValueError("Function inventory contains addresses missing from the linked index")
    total_functions = len(inventory_addresses)
    verified_game = {a: s for a, s in verified.items() if a in game_addresses}
    verified_sdk = {a: s for a, s in verified.items() if a not in game_addresses}
    game_gte = {a: s for a, s in verified_gte.items() if a in game_addresses}
    matched_game_count = len(verified_game) + len(game_gte)
    matched_game_bytes = sum(verified_game.values()) + sum(game_gte.values())
    mixed_game = {}
    with open(os.path.join(ROOT, "docs", "mixed_source_audit.csv"), newline="") as ledger:
        for row in csv.DictReader(ledger):
            address = int(row["address"], 16)
            if address in game_addresses and row["result"] == "exact":
                mixed_game[address] = int(row["bytes"])
    mixed_game_count = len(mixed_game)
    covered_game = verified_game.keys() | game_gte.keys() | mixed_game.keys() | held_out_game.keys()
    if len(covered_game) != matched_game_count + mixed_game_count + len(held_out_game):
        raise ValueError("Overlapping game source categories")
    if len(covered_game) + len(verified_game_asm) + disassembly["game"] != len(game_addresses):
        raise ValueError("Game function partition disagrees with linked game total")
    coverage = "100%" if covered_game == game_addresses else f"{len(covered_game) / len(game_addresses):.1%}"
    sdk_total = total_functions - len(game_addresses)
    if (len(verified_sdk) + len(verified_secondary) + len(held_out_sdk)
            + len(hasm_rows) + len(verified_sdkobj) + len(verified_sdkfunc)
            + disassembly["library"] != sdk_total):
        raise ValueError("SDK function partition disagrees with executable SDK total")
    data_audit = data_byte_audit.reconcile()
    init_data = data_audit["init_data"]
    runtime_bss_bytes = data_audit["meta"]["total_runtime_bss"]
    assembly_free_count = len(verified) + len(verified_secondary)
    stock_bytes = sum(verified.values())
    assembler_breakdown = ", ".join(
        f"{count} {esc(name)}" for name, count in secondary_assemblers.most_common()
    )
    now = datetime.date.today().isoformat()

    total_n = len(funcs)
    total_b = sum(f["size"] for f in funcs)
    n = {c: sum(1 for f in funcs if f["cat"] == c) for c in CATS}
    b = {c: sum(f["size"] for f in funcs if f["cat"] == c) for c in CATS}
    game_left = [f for f in funcs if f["cat"] == "game"]
    legend = "".join(f'<span><i style="background:{col}"></i>{lbl}</span>'
                     for lbl, col in CATS.values())
    body = f"""<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Twisted Metal 3 decompilation progress</title><style>{CSS}</style></head><body>
<h1>Twisted Metal 3 (SCUS-942.49) — decompilation progress</h1>
<p class="sub">Updated {now}</p>
<section class="progress-panel">
<h2>US Rev 1 game functions with C source</h2>
<strong>{coverage}</strong> &middot; {len(covered_game):,} of {len(game_addresses):,} functions, including C with inline assembly
<progress aria-label="Game functions with C source" value="{len(covered_game)}" max="{len(game_addresses)}"></progress>
</section>
<h2>Retail rebuild</h2>
<p><strong>100% byte match.</strong> All {data_byte_audit.EXPECTED_FILE_SIZE:,} bytes match US Rev 1. The executable contains {len(game_addresses):,} game functions
and {sdk_total:,} SDK and runtime functions, for {total_functions:,} in total.
{total_functions - sum(disassembly.values()):,} / {total_functions:,} build without generated function disassembly.</p>
<details><summary>Build details, SDK libraries and data</summary>
<h2>Game source breakdown</h2>
<p>{matched_game_count:,} of {len(game_addresses):,} game functions ({matched_game_count / len(game_addresses):.1%} &middot; {matched_game_bytes:,} B) meet the strict C or C+GTE criteria.
Of those, {len(verified_game)} compile from plain C and {len(game_gte)} use PlayStation geometry instructions.</p>
<p>{mixed_game_count} mix C and assembly. Another {len(held_out_game)} match in C and await source review.
{len(verified_game_asm)} use project-authored assembly alone ({len(open_game_c_targets)} open C targets)
and {disassembly["game"]} use generated disassembly.</p>
<p>The mixed-source collision grid matches all 80 retail words. See the
<a href="../mixed_source_audit.csv">{mixed_game_count} mixed functions</a> and the
<a href="../held_out_credits.csv">held-out decisions</a>.</p>
<h2>Initialized data</h2>
<p>{init_data["total"]:,} B in the executable &middot; {init_data["maintained_c"]:,} B defined in C &middot;
{init_data["maintained_sdkobj"]:,} B from SDK archives &middot; {init_data["linker_fill"]:,} B linker fill &middot;
{init_data["retail_derived_split"]:,} B extracted from retail (runtime-only BSS/SBSS tracked separately: {runtime_bss_bytes:,} B, 0 extra on-disk bytes). <a href="../data_byte_baseline.csv">Byte ledger</a></p>
<div class="cards">
<div class="card"><div class="lbl">Strict Plain C &middot; Game</div>
<div class="big">{len(verified_game):,} / {len(game_addresses):,}</div>
<div class="det">{len(verified_game) / len(game_addresses):.2%} &middot; {sum(verified_game.values()):,} B &middot; stock PsyQ + ASPSX 2.77 (+{len(game_gte)} C+GTE = {matched_game_count:,}/{len(game_addresses):,})</div></div>
<div class="card"><div class="lbl">Mixed C and Inline Assembly</div>
<div class="big">{mixed_game_count:,}</div>
<div class="det">{sum(mixed_game.values()):,} B (all game) &middot; 0 C/C+GTE credit &middot; <a href="../mixed_source_audit.csv">Mixed ledger</a></div></div>
<div class="card"><div class="lbl">Held-Out Byte-Exact C</div>
<div class="big">{len(held_out_game) + len(held_out_sdk):,}</div>
<div class="det">{len(held_out_game)} game ({sum(held_out_game.values()):,} B) + {len(held_out_sdk)} SDK ({sum(held_out_sdk.values()):,} B) &middot; 0 C credit &middot; <a href="../held_out_credits.csv">Held-out ledger</a></div></div>
<div class="card"><div class="lbl">SDK &amp; Runtime Functions</div>
<div class="big">{sdk_total:,} / {total_functions:,}</div>
<div class="det">{len(verified_sdk)} stock C + {len(verified_secondary)} secondary-assembler C + {len(held_out_sdk)} held-out C + {len(hasm_rows)} <code>hasm</code> + {len(verified_sdkobj)} <code>sdkobj</code> + {len(verified_sdkfunc)} <code>sdkfunc</code></div></div>
<div class="card"><div class="lbl">Verified Assembly-Free C</div>
<div class="big">{assembly_free_count:,} / {total_functions:,}</div>
<div class="det">{assembly_free_count / total_functions:.1%} &middot; {stock_bytes + sum(verified_secondary.values()):,} B<br>
{len(verified)} stock PsyQ + {len(verified_secondary)} secondary-assembler SDK ({assembler_breakdown})</div></div>
<div class="card"><div class="lbl">Strict Assembly-Free C &middot; Stock PsyQ</div>
<div class="big">{len(verified):,} / {total_functions:,}</div>
<div class="det">{len(verified) / total_functions:.2%} &middot; {stock_bytes:,} B &middot; ASPSX 2.77<br>
<a href="../reference_audit.csv">Audit results</a></div></div>
<div class="card"><div class="lbl">Source-backed SDK assembly</div>
<div class="big">{len(hasm_rows):,}</div>
<div class="det">{sum(int(r["bytes"]) for r in hasm_rows):,} B in SDK assembly sources</div></div>
<div class="card"><div class="lbl">Verified SDK Object Reuse</div>
<div class="big">{len(verified_sdkobj):,}</div>
<div class="det">{sum(verified_sdkobj.values()):,} B from verified SDK objects &middot; 0 strict C credit</div></div>
<div class="card"><div class="lbl">Verified SDK Function Reuse</div>
<div class="big">{len(verified_sdkfunc):,}</div>
<div class="det">{sum(v["bytes"] for v in verified_sdkfunc.values()):,} B function-level from hash-verified Sony archives &middot; 0 strict C credit</div></div>
<div class="card"><div class="lbl">Symbols in candidate objects</div>
<div class="big">{n["candidate"]}</div>
<div class="det">Candidate symbol sizes total {b["candidate"]:,} B</div></div>
<div class="card"><div class="lbl">Generated game disasm remaining</div>
<div class="big">{len(game_left)}</div>
<div class="det">{b["game"]:,} B of generated game disassembly</div></div>
</div>
</details>
<h2>Byte mass by status</h2>
{svg_stacked_bar(funcs)}
<div class="legend">{legend}</div>
<p class="note">Each symbol inherits the source and build screening result of its object.
Unknown symbol sizes are estimated for the charts. A candidate still needs toolchain
review and linked byte verification.</p>

<h2>Address-space map (0x{min(f["vram"] for f in funcs):08X} — one row = 8 KB)</h2>
{svg_memory_map(funcs)}
<div class="legend">{legend}</div>

</body></html>"""

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w") as fh:
        fh.write(body)
    print(f"wrote {os.path.relpath(OUT, ROOT)}")


if __name__ == "__main__":
    main()

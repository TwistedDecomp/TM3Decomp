#!/usr/bin/env python3
"""Separate candidate discovery and verified comparison across TM3 PS-X EXEs.

Discovery uses opcode-pattern anchoring to propose candidate locations in a
second executable. Verification compares the candidate against retail without
relying on permissive immediate masking, classifying every instruction into:

  - raw_identical       : exact 32-bit instruction match
  - verified_relocation : independently verified address relocation (callee
                          homologue, corresponding basic-block branch/jump,
                          verified code pointer, or verified non-trivial
                          initialized data/string/table, or traced mutable data)
  - div_check           : exact ASPSX default div/divu break 0x7 / break 0x6
                          trap block immediately following div/divu
  - real_change         : changed opcode/register, changed callee, changed
                          branch/jump target, changed scalar constant, changed
                          struct/stack field offset, or length/CFG mismatch
  - unresolved          : address-bearing operand (lui/lo16, $gp, jal) whose
                          target correspondence cannot be independently proven
                          (for example, zero-initialized .bss/.sbss globals)

Usage:
    python3 tools/compare_tm3_versions.py /path/to/other.exe [--retail SCUS_942.49] [--verbose]
"""
from __future__ import annotations

from collision_cell_layout import FRAME_ENTRIES, collision_cell_layout

import argparse
from collections import Counter
from dataclasses import dataclass, field
import hashlib
from pathlib import Path
import re
import struct
import subprocess
from typing import Callable, Dict, List, Optional, Sequence, Set, Tuple

TARGETS: List[Tuple[str, int, int]] = [
    ("setActorPathToNode",        0x8001BD70,  416),
    ("setActorRoamingPath",       0x8001BF10,  412),
    ("setActorPickupPath",        0x8001C0AC,  400),
    ("func_8001CA04",             0x8001CA04, 2444),
    ("drawRingEffect",            0x800285EC,  924),
    ("func_80028C7C",             0x80028C7C,  276),
    ("drawTravelingQuad",         0x800302A0,  320),
    ("updatePolygonDebris",       0x80037460,  616),
    ("updateMapStrip",            0x80037D18,  820),
    ("func_80039040",             0x80039040,  560),
    ("drawMovingMapSprite",       0x80039750,  520),
    ("drawFallingMapSprite",      0x80039DE8,  500),
    ("stepCardSave",              0x800509F4, 1352),
    ("checkEntityGridCollisions", 0x8004A82C,  320),
    ("func_800156B8",             0x800156B8,  108),
]

CATEGORIES = (
    "raw_identical",
    "verified_relocation",
    "div_check",
    "real_change",
    "unresolved",
)

# Load/store opcodes with signed 16-bit offset: lb, lh, lwl, lw, lbu, lhu, lwr, sb, sh, swl, sw, swr, lwc2, swc2
MEM_OPS = {32, 33, 34, 35, 36, 37, 38, 40, 41, 42, 43, 46, 50, 58}
# Branch opcodes with PC-relative signed 16-bit offset: regimm (bltz/bgez/...), beq, bne, blez, bgtz
BRANCH_OPS = {1, 4, 5, 6, 7}
# Scalar ALU immediate opcodes (non-address unless paired addiu with lui/$gp)
SCALAR_IMM_OPS = {8, 9, 10, 11, 12, 13, 14}  # addi, addiu, slti, sltiu, andi, ori, xori


def s16(val: int) -> int:
    val &= 0xFFFF
    return val - 0x10000 if val >= 0x8000 else val


def u32(val: int) -> int:
    return val & 0xFFFFFFFF


def op_only(word: int) -> Tuple[int, int]:
    """Opcode-only fingerprint used strictly for candidate discovery."""
    op = word >> 26
    if op == 0:
        return (0, word & 0x3F)
    if op == 1:
        return (1, (word >> 16) & 0x1F)
    if op == 18:
        return (18, word & 0x3F) if (word & (1 << 25)) else (18, (word >> 21) & 0x1F)
    return (op, 0)


def dest_gpr(word: int) -> Optional[int]:
    """Return the GPR modified by a MIPS-I instruction, or None."""
    op = word >> 26
    if op == 0:
        fn = word & 0x3F
        # jr, jalr (rd), mult/multu/div/divu/mthi/mtlo/syscall/break do not write rd unless rd!=0 for jalr/R-type
        if fn in (8, 12, 13, 17, 19, 24, 25, 26, 27):
            return None
        rd = (word >> 11) & 31
        return rd if rd != 0 else None
    if op in (8, 9, 10, 11, 12, 13, 14, 15, 32, 33, 34, 35, 36, 37, 38):
        rt = (word >> 16) & 31
        return rt if rt != 0 else None
    if op == 18 and not (word & (1 << 25)):
        rs = (word >> 21) & 31
        if rs in (0, 2):  # mfc2, cfc2
            rt = (word >> 16) & 31
            return rt if rt != 0 else None
    if op == 3:  # jal writes $ra
        return 31
    if op == 1 and ((word >> 16) & 31) in (16, 17):  # bltzal, bgezal
        return 31
    return None


@dataclass
class ExeImage:
    path: Path
    data: bytes
    pc0: int
    gp: Optional[int]
    t_addr: int
    t_size: int
    bss_start: Optional[int]
    bss_end: Optional[int]
    sha256: str
    sha1: str
    symbols: Dict[int, Tuple[str, Optional[int]]] = field(default_factory=dict)

    @property
    def loaded_end(self) -> int:
        return self.t_addr + min(self.t_size, len(self.data) - 0x800)

    def has_vram(self, vram: int, size: int = 4) -> bool:
        off = 0x800 + (vram - self.t_addr)
        return vram >= self.t_addr and off >= 0x800 and off + size <= len(self.data)

    def read_bytes(self, vram: int, size: int) -> Optional[bytes]:
        if not self.has_vram(vram, size):
            return None
        off = 0x800 + (vram - self.t_addr)
        return self.data[off:off + size]

    def read_words(self, vram: int, count: int) -> Optional[Tuple[int, ...]]:
        raw = self.read_bytes(vram, count * 4)
        if raw is None or (vram & 3) != 0:
            return None
        return struct.unpack(f"<{count}I", raw)

    def is_bss_addr(self, vram: int) -> bool:
        if self.bss_start is not None and self.bss_end is not None:
            return self.bss_start <= vram < self.bss_end
        return vram >= self.loaded_end

    def is_initialized_data_addr(self, vram: int) -> bool:
        if self.bss_start is not None:
            return self.t_addr <= vram < self.bss_start and self.has_vram(vram, 1)
        return self.has_vram(vram, 1)


def _extract_startup_layout(data: bytes, pc0: int, t_addr: int) -> Tuple[Optional[int], Optional[int], Optional[int]]:
    """Extract ($gp, bss_start, bss_end) from __SN_ENTRY_POINT if recognizable."""
    off = 0x800 + (pc0 - t_addr)
    if off < 0x800 or off + 192 > len(data):
        return None, None, None
    words = struct.unpack("<48I", data[off:off + 192])

    # Typical __SN_ENTRY_POINT starts by zeroing [bss_start, bss_end) using two lui+addiu pairs
    hi_vals: Dict[int, int] = {}
    addr_vals: Dict[int, int] = {}
    gp_val: Optional[int] = None
    bss_start: Optional[int] = None
    bss_end: Optional[int] = None

    for i, w in enumerate(words):
        op = w >> 26
        rs = (w >> 21) & 31
        rt = (w >> 16) & 31
        imm = w & 0xFFFF
        if op == 15:  # lui
            hi_vals[rt] = imm << 16
        elif op == 9 and rs in hi_vals and rt == rs:  # addiu r, r, lo
            val = u32(hi_vals[rs] + s16(imm))
            addr_vals[rt] = val
            if rt == 28 and gp_val is None:
                gp_val = val
            elif i < 8 and bss_start is None and 0x80010000 <= val < 0x80200000:
                bss_start = val
            elif i < 8 and bss_end is None and bss_start is not None and bss_start < val <= 0x80200000:
                bss_end = val
        elif op == 13 and rs in hi_vals and rt == rs:  # ori r, r, lo
            val = u32(hi_vals[rs] | imm)
            addr_vals[rt] = val
            if rt == 28 and gp_val is None:
                gp_val = val
    return gp_val, bss_start, bss_end


def load_elf_symbols(elf_path: Path, text_end: int = 0x80067514) -> Dict[int, Tuple[str, Optional[int]]]:
    """Load function symbol names and sizes from the built retail ELF .text range."""
    if not elf_path.exists():
        return {}
    try:
        out = subprocess.check_output(
            ["mipsel-linux-gnu-nm", "-S", "--numeric-sort", str(elf_path)],
            text=True,
            stderr=subprocess.DEVNULL,
        )
    except (OSError, subprocess.CalledProcessError):
        return {}
    syms: Dict[int, Tuple[str, Optional[int]]] = {}
    for line in out.splitlines():
        m = re.match(r"^([0-9a-f]+)\s+(?:([0-9a-f]+)\s+)?([Tt])\s+(\S+)$", line)
        if not m:
            continue
        addr = int(m.group(1), 16)
        if not (0x80010000 <= addr < text_end):
            continue
        size = int(m.group(2), 16) if m.group(2) else None
        name = m.group(4)
        if name in ("gcc2_compiled.", "__gnu_compiled_c") or name.endswith(".NON_MATCHING"):
            continue
        prev = syms.get(addr)
        if prev is None or (prev[0].startswith("func_") and not name.startswith("func_")) or (prev[1] is None and size is not None):
            syms[addr] = (name, size)
    return syms


def parse_psx_exe(path: Path, elf_symbols: Optional[Dict[int, Tuple[str, Optional[int]]]] = None) -> ExeImage:
    data = path.read_bytes()
    if data[:8] != b"PS-X EXE":
        raise ValueError(f"{path} is not a PS-X EXE")
    pc0, gp0, t_addr, t_size = struct.unpack("<IIII", data[16:32])
    gp, bss_start, bss_end = _extract_startup_layout(data, pc0, t_addr)
    if gp is None and gp0 != 0:
        gp = gp0
    return ExeImage(
        path=path,
        data=data,
        pc0=pc0,
        gp=gp,
        t_addr=t_addr,
        t_size=t_size,
        bss_start=bss_start,
        bss_end=bss_end,
        sha256=hashlib.sha256(data).hexdigest(),
        sha1=hashlib.sha1(data).hexdigest(),
        symbols=dict(elf_symbols or {}),
    )


def make_synthetic_exe(
    words_by_addr: Dict[int, Sequence[int]],
    data_by_addr: Optional[Dict[int, bytes]] = None,
    t_addr: int = 0x80010000,
    gp: Optional[int] = None,
    bss_start: Optional[int] = None,
    bss_end: Optional[int] = None,
    symbols: Optional[Dict[int, Tuple[str, Optional[int]]]] = None,
    name: str = "synthetic.exe",
) -> ExeImage:
    """Build an in-memory PS-X EXE image for unit tests."""
    max_end = t_addr + 0x100
    for addr, ws in words_by_addr.items():
        max_end = max(max_end, addr + len(ws) * 4)
    for addr, raw in (data_by_addr or {}).items():
        max_end = max(max_end, addr + len(raw))
    t_size = ((max_end - t_addr) + 0x7FF) & ~0x7FF
    buf = bytearray(0x800 + t_size)
    buf[0:8] = b"PS-X EXE"
    struct.pack_into("<IIII", buf, 16, t_addr, gp or 0, t_addr, t_size)
    for addr, ws in words_by_addr.items():
        off = 0x800 + (addr - t_addr)
        struct.pack_into(f"<{len(ws)}I", buf, off, *ws)
    for addr, raw in (data_by_addr or {}).items():
        off = 0x800 + (addr - t_addr)
        buf[off:off + len(raw)] = raw
    raw_bytes = bytes(buf)
    return ExeImage(
        path=Path(name),
        data=raw_bytes,
        pc0=t_addr,
        gp=gp,
        t_addr=t_addr,
        t_size=t_size,
        bss_start=bss_start if bss_start is not None else (t_addr + t_size),
        bss_end=bss_end if bss_end is not None else (t_addr + t_size + 0x1000),
        sha256=hashlib.sha256(raw_bytes).hexdigest(),
        sha1=hashlib.sha1(raw_bytes).hexdigest(),
        symbols=dict(symbols or {}),
    )


def match_aspsx_div_check(words: Sequence[int], idx: int) -> Tuple[int, Optional[str]]:
    """Return (length, kind) if words[idx:] is an exact ASPSX div/divu check block."""
    if idx <= 0:
        return 0, None
    prev = words[idx - 1]
    if (prev >> 26) != 0:
        return 0, None
    fn = prev & 0x3F
    rs = (prev >> 21) & 31
    rt = (prev >> 16) & 31
    n = len(words)

    if fn == 26 and idx + 9 <= n:  # signed div rs, rt
        expected = (
            (5 << 26) | (rt << 21) | (0 << 16) | 2,   # bnez rt, +2
            0x00000000,                               # nop
            0x0007000D,                               # break 0x7
            0x2401FFFF,                               # li $at, -1
            (5 << 26) | (rt << 21) | (1 << 16) | 4,   # bne rt, $at, +4
            0x3C018000,                               # lui $at, 0x8000
            (5 << 26) | (rs << 21) | (1 << 16) | 2,   # bne rs, $at, +2
            0x00000000,                               # nop
            0x0006000D,                               # break 0x6
        )
        if tuple(words[idx:idx + 9]) == expected:
            return 9, "aspsx_signed_div_check"

    if fn == 27 and idx + 3 <= n:  # unsigned divu rs, rt
        expected = (
            (5 << 26) | (rt << 21) | (0 << 16) | 2,   # bnez rt, +2
            0x00000000,                               # nop
            0x0007000D,                               # break 0x7
        )
        if tuple(words[idx:idx + 3]) == expected:
            return 3, "aspsx_unsigned_div_check"

    return 0, None


def strip_verified_div_checks(words: Sequence[int]) -> Tuple[List[int], List[int], List[Tuple[int, str]]]:
    """Strip exact ASPSX div/divu check blocks, returning (kept_words, orig_indices, div_blocks)."""
    kept: List[int] = []
    orig_indices: List[int] = []
    div_blocks: List[Tuple[int, str]] = []
    i = 0
    n = len(words)
    while i < n:
        dlen, dkind = match_aspsx_div_check(words, i)
        if dlen > 0 and dkind is not None:
            for k in range(dlen):
                div_blocks.append((i + k, dkind))
            i += dlen
            continue
        kept.append(words[i])
        orig_indices.append(i)
        i += 1
    return kept, orig_indices, div_blocks


def sp_frame_and_refs(words: Sequence[int]) -> Tuple[int, List[Tuple[int, int]]]:
    """Return (stack_frame_adjustment, sorted list of (sp_offset, opcode))."""
    frame = 0
    for w in words[:16]:
        if (w >> 16) == 0x27BD:
            imm = s16(w)
            if imm < 0:
                frame = imm
                break
    refs: Set[Tuple[int, int]] = set()
    for w in words:
        rs = (w >> 21) & 31
        op = w >> 26
        if rs == 29 and (op in MEM_OPS or op == 9):
            if not (op == 9 and ((w >> 16) & 31) == 29):
                refs.add((s16(w), op))
    return frame, sorted(refs)


# ---------------------------------------------------------------------------
# Stage 1: Candidate discovery (opcode-pattern anchoring ONLY; no verification)
# ---------------------------------------------------------------------------

def discover_candidate(
    other_exe: ExeImage,
    retail_words: Sequence[int],
    other_words_cache: Optional[Tuple[int, ...]] = None,
    other_ops_cache: Optional[List[Tuple[int, int]]] = None,
) -> Optional[Tuple[int, Tuple[int, ...]]]:
    """Locate a candidate function in other_exe via opcode-pattern anchors."""
    if other_words_cache is None:
        text_len = min(other_exe.t_size, len(other_exe.data) - 0x800) & ~3
        other_words_cache = struct.unpack(f"<{text_len // 4}I", other_exe.data[0x800:0x800 + text_len])
    if other_ops_cache is None:
        other_ops_cache = [op_only(w) for w in other_words_cache]

    n = len(retail_words)
    r_ops = [op_only(w) for w in retail_words]
    win_len = min(10, n)
    if win_len == 0:
        return None

    anchors = [0]
    if n > 24:
        anchors.extend([n // 4, n // 2, max(0, n - win_len)])

    starts: Set[int] = set()
    for anc in anchors:
        win = tuple(r_ops[anc:anc + win_len])
        if len(win) < win_len:
            continue
        for i in range(len(other_ops_cache) - win_len + 1):
            if tuple(other_ops_cache[i:i + win_len]) == win:
                s = i - anc
                if 0 <= s < len(other_words_cache):
                    starts.add(s)
    if not starts:
        return None

    best: Optional[Tuple[Tuple[bool, int], int, Tuple[int, ...]]] = None
    for s in sorted(starts):
        # Walk forward past at most n + 120 words to find function epilogue jr $ra + delay slot
        max_end = min(len(other_words_cache), s + n + 120)
        end = min(len(other_words_cache), s + n)
        for k in range(s + max(1, n - 16), max_end):
            if other_words_cache[k] == 0x03E00008:
                end = min(len(other_words_cache), k + 2)
                break
        cand = other_words_cache[s:end]
        stripped, _, _ = strip_verified_div_checks(cand)
        op_score = sum(1 for a, b in zip(stripped, retail_words) if op_only(a) == op_only(b))
        key = (len(stripped) == n, op_score)
        if best is None or key > best[0]:
            best = (key, other_exe.t_addr + s * 4, cand)

    if best is None:
        return None
    return best[1], best[2]


# ---------------------------------------------------------------------------
# Stage 2: Intraprocedural LUI tracking & verified comparison
# ---------------------------------------------------------------------------

@dataclass(frozen=True)
class LuiOrigin:
    hi: int
    lui_indices: Tuple[int, ...]
    indexed: bool = False


def _compute_lui_origins(words: Sequence[int], base_vram: int) -> List[Dict[int, LuiOrigin]]:
    """Conservative intraprocedural fixed-point dataflow tracking RAM lui high-halves."""
    n = len(words)
    if n == 0:
        return []

    # Build CFG predecessors over instruction indices (handling MIPS delay slots)
    preds: List[Set[int]] = [set() for _ in range(n)]
    for i, w in enumerate(words):
        op = w >> 26
        # Sequential fallthrough unless previous instruction was unconditional j/jr
        prev_uncond = False
        if i > 0:
            pw = words[i - 1]
            pop = pw >> 26
            if pop == 2 or (pop == 0 and (pw & 0x3F) == 8):
                prev_uncond = True
        if i + 1 < n and not prev_uncond:
            preds[i + 1].add(i)

        if op in BRANCH_OPS:
            target = i + 1 + s16(w)
            if 0 <= target < n and i + 1 < n:
                preds[target].add(i + 1)  # branch takes effect after delay slot i+1
        elif op == 2:  # j
            pc_next = base_vram + (i + 1) * 4
            tvram = (pc_next & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
            tidx = (tvram - base_vram) // 4
            if 0 <= tidx < n and i + 1 < n:
                preds[tidx].add(i + 1)

    def meet(states: Sequence[Dict[int, LuiOrigin]]) -> Dict[int, LuiOrigin]:
        if not states:
            return {}
        common = set(states[0].keys())
        for st in states[1:]:
            common &= set(st.keys())
        out: Dict[int, LuiOrigin] = {}
        for r in common:
            hi = states[0][r].hi
            if all(st[r].hi == hi for st in states[1:]):
                merged_idx = tuple(sorted({idx for st in states for idx in st[r].lui_indices}))
                indexed = any(st[r].indexed for st in states)
                out[r] = LuiOrigin(hi=hi, lui_indices=merged_idx, indexed=indexed)
        return out

    def transfer(i: int, w: int, in_st: Dict[int, LuiOrigin]) -> Dict[int, LuiOrigin]:
        st = dict(in_st)
        op = w >> 26
        if op == 15:  # lui rt, imm
            rt = (w >> 16) & 31
            imm = w & 0xFFFF
            if rt != 0:
                if 0x8000 <= imm <= 0x8020:
                    st[rt] = LuiOrigin(hi=imm, lui_indices=(i,), indexed=False)
                else:
                    st.pop(rt, None)
            return st

        # Indexed address base: addu/add rd, rs, rt where exactly one operand is an unindexed LUI
        if op == 0 and (w & 0x3F) in (32, 33):
            rs = (w >> 21) & 31
            rt = (w >> 16) & 31
            rd = (w >> 11) & 31
            if rd != 0:
                rs_l = st.get(rs)
                rt_l = st.get(rt)
                if rs_l is not None and rt_l is None and not rs_l.indexed:
                    st[rd] = LuiOrigin(hi=rs_l.hi, lui_indices=rs_l.lui_indices, indexed=True)
                    return st
                if rt_l is not None and rs_l is None and not rt_l.indexed:
                    st[rd] = LuiOrigin(hi=rt_l.hi, lui_indices=rt_l.lui_indices, indexed=True)
                    return st
                st.pop(rd, None)
            return st

        # Do not clobber at jal/jalr itself; MIPS delay slot (i+1) runs before callee.
        if op == 3 or (op == 0 and (w & 0x3F) == 9):
            st.pop(31, None)
            return st

        dst = dest_gpr(w)
        if dst is not None:
            st.pop(dst, None)

        # If this instruction is a call's delay slot, clobber caller-saved regs AFTER executing it.
        if i > 0:
            pw = words[i - 1]
            pop = pw >> 26
            if pop == 3 or (pop == 0 and (pw & 0x3F) == 9):
                for r in (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 24, 25, 31):
                    st.pop(r, None)
        return st

    in_states: List[Optional[Dict[int, LuiOrigin]]] = [None] * n
    out_states: List[Optional[Dict[int, LuiOrigin]]] = [None] * n
    in_states[0] = {}

    changed = True
    iters = 0
    while changed and iters < 32:
        changed = False
        iters += 1
        for i in range(n):
            if i == 0:
                new_in: Dict[int, LuiOrigin] = {}
            else:
                avail = [out_states[p] for p in preds[i] if out_states[p] is not None]
                if not avail:
                    continue
                new_in = meet(avail)
            if in_states[i] != new_in:
                in_states[i] = new_in
                changed = True
            new_out = transfer(i, words[i], new_in)
            if out_states[i] != new_out:
                out_states[i] = new_out
                changed = True

    return [st if st is not None else {} for st in in_states]


@dataclass
class WordFinding:
    category: str
    kind: str
    retail_offset: Optional[int]
    other_offset: Optional[int]
    retail_word: Optional[int]
    other_word: Optional[int]
    detail: str


@dataclass
class ComparisonResult:
    name: str
    retail_addr: int
    retail_size: int
    other_addr: Optional[int]
    other_size: Optional[int]
    retail_frame: int
    other_frame: Optional[int]
    retail_sp_refs: List[Tuple[int, int]]
    other_sp_refs: List[Tuple[int, int]]
    counts: Dict[str, int]
    findings: List[WordFinding]


def _ends_with_control_transfer(words: Sequence[int]) -> bool:
    """Return True if the penultimate word is jr/j (i.e. not a fallthrough prefix)."""
    if len(words) < 2:
        return False
    w = words[-2]
    op = w >> 26
    return op == 2 or (op == 0 and (w & 0x3F) == 8)


def _extract_callee_words(exe: ExeImage, vram: int, hint_words: Optional[int] = None) -> Optional[Tuple[int, ...]]:
    """Read a callee's words from vram, following fallthroughs until an actual return/tail jump."""
    if not exe.has_vram(vram, 4) or (vram & 3) != 0:
        return None
    sym = exe.symbols.get(vram)
    if sym is not None and sym[1] is not None and sym[1] >= 4:
        ws = exe.read_words(vram, sym[1] // 4)
        if ws is not None and _ends_with_control_transfer(ws):
            return ws
    limit = min(600, (exe.loaded_end - vram) // 4)
    if limit <= 0:
        return None
    buf = exe.read_words(vram, limit)
    if buf is None:
        return None
    if hint_words is not None:
        kept = 0
        i = 0
        while i < len(buf) and kept < hint_words:
            dlen, _ = match_aspsx_div_check(buf, i)
            if dlen > 0:
                i += dlen
                continue
            kept += 1
            i += 1
        if kept == hint_words and _ends_with_control_transfer(buf[:i]):
            return buf[:i]
    for i in range(len(buf)):
        if buf[i] in (0x03E00008, 0x00E00008):  # jr $ra or jr $a3
            return buf[:min(len(buf), i + 2)]
    return buf[:min(len(buf), 64)]


def default_callee_verifier(
    retail_exe: ExeImage,
    other_exe: ExeImage,
    r_target: int,
    o_target: int,
    _cache: Optional[Dict[Tuple[int, int], Tuple[str, str]]] = None,
) -> Tuple[str, str]:
    """Independently verify whether other_exe@o_target is the homologue of retail_exe@r_target."""
    if _cache is not None and (r_target, o_target) in _cache:
        return _cache[(r_target, o_target)]

    r_sym = retail_exe.symbols.get(r_target, (f"0x{r_target:08x}", None))[0]
    r_words = _extract_callee_words(retail_exe, r_target)
    if r_words is None:
        res = ("unresolved", f"callee {r_sym} 0x{r_target:08x} -> 0x{o_target:08x} (outside loaded retail image)")
        if _cache is not None:
            _cache[(r_target, o_target)] = res
        return res

    o_words = _extract_callee_words(other_exe, o_target, hint_words=len(r_words))
    if o_words is None:
        res = ("unresolved", f"callee {r_sym} 0x{r_target:08x} -> 0x{o_target:08x} (outside loaded other image)")
        if _cache is not None:
            _cache[(r_target, o_target)] = res
        return res

    r_kept, r_orig_idx, _ = strip_verified_div_checks(r_words)
    o_kept, o_orig_idx, _ = strip_verified_div_checks(o_words)

    if len(r_kept) != len(o_kept):
        res = (
            "real_change",
            f"changed_callee {r_sym} 0x{r_target:08x} ({len(r_kept)*4}B) -> 0x{o_target:08x} ({len(o_kept)*4}B)",
        )
        if _cache is not None:
            _cache[(r_target, o_target)] = res
        return res

    # Compare instruction-level skeleton using full-function LUI origins (so branches across
    # stripped div_check blocks stay aligned): opcode, registers, and scalar/field/stack offsets
    # must match; only address-bearing slots (j/jal/branch/lui/paired lo16/$gp) may differ.
    r_lui = _compute_lui_origins(r_words, r_target)
    o_lui = _compute_lui_origins(o_words, o_target)
    mismatches = 0
    for k in range(len(r_kept)):
        ri = r_orig_idx[k]
        oi = o_orig_idx[k]
        rw = r_words[ri]
        ow = o_words[oi]
        if rw == ow:
            continue
        rop, oop = rw >> 26, ow >> 26
        if rop != oop:
            mismatches += 1
            continue
        if rop in (2, 3):  # j, jal
            continue
        if rop in BRANCH_OPS and (rw & 0xFFFF0000) == (ow & 0xFFFF0000):
            continue
        if rop == 15 and (rw & 0xFFFF0000) == (ow & 0xFFFF0000):
            continue
        if (rop in MEM_OPS or rop in (9, 13)) and (rw & 0xFFFF0000) == (ow & 0xFFFF0000):
            rs = (rw >> 21) & 31
            if rs == 28 or (rs in r_lui[ri] and rs in o_lui[oi]):
                continue
        mismatches += 1

    if mismatches == 0:
        res = ("verified_relocation", f"verified_callee {r_sym} 0x{r_target:08x} -> 0x{o_target:08x} ({len(r_kept)*4}B)")
    else:
        res = (
            "real_change",
            f"changed_callee {r_sym} 0x{r_target:08x} -> 0x{o_target:08x} ({mismatches}/{len(r_kept)} non-reloc insn diffs)",
        )
    if _cache is not None:
        _cache[(r_target, o_target)] = res
    return res


REV1 = "c3318fde2878ff86f91030f99a2c89119f35c538c90e2e0694460380fd04a29f"
US10 = "6272d8922853cecf2d163089a0869f3a22bb4161af3c9bc8016d935a7a3bbcec"
OPM17 = "85eed4afbc87bbddbfc27a93fa4b942f52a40199c1bcc4f3abe46c65e7abd8e6"

# loadNavigationMap entries in the three byte-verified resident images.
NAVIGATION_LOADERS = {REV1: 0x8001590C, US10: 0x8001590C, OPM17: 0x8001E4EC}


# Only the addresses exercised by the sector, flag and settings trace in
# test_card_save_menu.py. A neighboring word needs its own identification.
def card_save_addresses(flags, header_mask, options, directory, headers):
    return {
        "saveHeaderBuilt": flags,
        "saveHeaderWritten": flags + 4,
        "saveSettingsWritten": flags + 8,
        "saveDirectoryWritten": flags + 12,
        "saveSettingsBuffer": flags + 16,
        "cardFileHeaderReadMask": header_mask,
        "menuBattleSettings.options": options,
        "menuBattleSettings.participants[0].settings": options + 0xAC,
        "cardDirectoryEntries": directory,
        "cardFileHeaders": headers,
        "cardFileHeaders[0].icons": headers + 128,
    }


CARD_SAVE_ADDRESSES = {
    REV1: card_save_addresses(0x80089A80, 0x80089CE4, 0x800D2738, 0x800D42B8, 0x800D4A38),
    US10: card_save_addresses(0x80089C58, 0x80089EBC, 0x800D2910, 0x800D4490, 0x800D4C10),
    OPM17: card_save_addresses(0x800A64FC, 0x800A676C, 0x800EF1E8, 0x800F0D68, 0x800F14E8),
}
REV1_CARD_NAMES = {addr: name for name, addr in CARD_SAVE_ADDRESSES[REV1].items()}


def effect_addresses(materials, render, tint, buckets):
    return {
        "mapMaterials": materials,
        "terrainRenderData": render,
        "overlayTintRed": tint,
        "overlayTintGreen": tint + 1,
        "overlayTintBlue": tint + 2,
        "orderingTableBucketCount": buckets,
    }


# Each address has a producer and consumer in the native terrain and sprite tests.
EFFECT_ADDRESSES = {
    REV1: effect_addresses(0x80089ABC, 0x80089B3C, 0x80089B48, 0x80089BF8),
    US10: effect_addresses(0x80089C94, 0x80089D14, 0x80089D20, 0x80089DD0),
    OPM17: effect_addresses(0x800A654C, 0x800A65CC, 0x800A65D8, 0x800A6688),
}
REV1_EFFECT_NAMES = {addr: name for name, addr in EFFECT_ADDRESSES[REV1].items()}


def navigation_header(exe: ExeImage) -> int:
    """Decode the loader's map address at the installation of its node array."""
    entry = NAVIGATION_LOADERS[exe.sha256]
    high, low, count, _, store = exe.read_words(entry + 0x218, 5)
    if (high >> 16, low >> 16, count, store) != (0x3C02, 0x2444, 0x9483000A, 0xAC900010):
        raise ValueError("unexpected navigation node count load or node pointer store")
    return ((high & 0xFFFF) << 16) + s16(low)


def default_data_verifier(
    retail_exe: ExeImage,
    other_exe: ExeImage,
    r_addr: int,
    o_addr: int,
    callee_cache: Optional[Dict[Tuple[int, int], Tuple[str, str]]] = None,
) -> Tuple[str, str]:
    """Verify whether (r_addr, o_addr) refers to the same code pointer or non-trivial initialized data."""
    # This mutable word has an independently executable use/definition trace.
    # Validate both builds' actual loads and stores before accepting the pair.
    if (r_addr == 0x800896C4 and retail_exe.sha256 in FRAME_ENTRIES
            and other_exe.sha256 in FRAME_ENTRIES):
        if (collision_cell_layout(retail_exe).head == r_addr
                and collision_cell_layout(other_exe).head == o_addr):
            return "verified_relocation", f"activeCollisionCells {r_addr:#x} -> {o_addr:#x}"

    if (r_addr in (0x80089D18, 0x80089D28) and retail_exe.sha256 in NAVIGATION_LOADERS
            and other_exe.sha256 in NAVIGATION_LOADERS):
        offset = r_addr - navigation_header(retail_exe)
        if offset in (0, 16) and o_addr == navigation_header(other_exe) + offset:
            name = "navigationMap.nodes" if offset else "navigationMap"
            return "verified_relocation", f"{name} {r_addr:#x} -> {o_addr:#x}"

    if retail_exe.sha256 == REV1:
        for names, releases in ((REV1_CARD_NAMES, CARD_SAVE_ADDRESSES), (REV1_EFFECT_NAMES, EFFECT_ADDRESSES)):
            name = names.get(r_addr)
            if name and other_exe.sha256 in releases and releases[other_exe.sha256][name] == o_addr:
                return "verified_relocation", f"{name} {r_addr:#x} -> {o_addr:#x}"

    # Case 1: Code pointer inside retail .text (e.g. function pointer loaded via lui+addiu)
    if r_addr in retail_exe.symbols and not retail_exe.is_bss_addr(r_addr):
        status, detail = default_callee_verifier(retail_exe, other_exe, r_addr, o_addr, callee_cache)
        if status == "verified_relocation":
            return "verified_relocation", f"verified_code_ptr {detail}"
        if status == "real_change":
            return "real_change", f"changed_code_ptr {detail}"
        return "unresolved", f"unresolved_code_ptr {detail}"

    # Case 2: BSS / SBSS — zero-initialized RAM cannot be verified from file bytes alone
    if retail_exe.is_bss_addr(r_addr) or other_exe.is_bss_addr(o_addr):
        return "unresolved", f"unverified_bss_addr 0x{r_addr:08x} -> 0x{o_addr:08x} (delta={o_addr - r_addr:+#x})"

    # Case 3: File-backed initialized data — verify non-trivial ASCII string or >=16-byte initialized block
    r_raw = retail_exe.read_bytes(r_addr, 64)
    o_raw = other_exe.read_bytes(o_addr, 64)
    if r_raw is None or o_raw is None:
        return "unresolved", f"unverified_out_of_range_addr 0x{r_addr:08x} -> 0x{o_addr:08x}"

    # Subcase 3a: NUL-terminated printable ASCII string (>= 4 chars)
    r_nul = r_raw.find(0)
    o_nul = o_raw.find(0)
    if 4 <= r_nul < 64 and r_nul == o_nul:
        r_str = r_raw[:r_nul]
        o_str = o_raw[:o_nul]
        if all(32 <= b < 127 or b in (9, 10, 13) for b in r_str):
            if r_str == o_str:
                return "verified_relocation", f"verified_string 0x{r_addr:08x} -> 0x{o_addr:08x} {r_str.decode('ascii')!r}"
            return "real_change", f"changed_string 0x{r_addr:08x} {r_str!r} -> 0x{o_addr:08x} {o_str!r}"

    # Subcase 3b: Non-trivial initialized constant/table (>= 32 identical bytes with >= 4 distinct byte values)
    r32 = r_raw[:32]
    o32 = o_raw[:32]
    if len(r32) == 32 and r32 == o32 and len(set(r32)) >= 4:
        return "verified_relocation", f"verified_init_data 0x{r_addr:08x} -> 0x{o_addr:08x} (32B match)"

    # Otherwise (all-zero initialized variable, mutable 4-byte scalar, pointer table, etc.) leave unresolved
    return "unresolved", f"unverified_data_addr 0x{r_addr:08x} -> 0x{o_addr:08x} (delta={o_addr - r_addr:+#x})"


def verify_function_match(
    name: str,
    retail_exe: ExeImage,
    other_exe: ExeImage,
    retail_addr: int,
    retail_words: Sequence[int],
    other_addr: int,
    other_words: Sequence[int],
    callee_verifier: Optional[Callable[[ExeImage, ExeImage, int, int], Tuple[str, str]]] = None,
    data_verifier: Optional[Callable[[ExeImage, ExeImage, int, int], Tuple[str, str]]] = None,
) -> ComparisonResult:
    """Strictly verify every instruction of a discovered candidate against retail."""
    callee_cache: Dict[Tuple[int, int], Tuple[str, str]] = {}
    if callee_verifier is None:
        callee_verifier = lambda rexe, oexe, ra, oa: default_callee_verifier(rexe, oexe, ra, oa, callee_cache)
    if data_verifier is None:
        data_verifier = lambda rexe, oexe, ra, oa: default_data_verifier(rexe, oexe, ra, oa, callee_cache)

    r_frame, r_sp_refs = sp_frame_and_refs(retail_words)
    o_frame, o_sp_refs = sp_frame_and_refs(other_words)

    r_kept, r_orig_idx, r_divs = strip_verified_div_checks(retail_words)
    o_kept, o_orig_idx, o_divs = strip_verified_div_checks(other_words)

    counts = {c: 0 for c in CATEGORIES}
    findings: List[WordFinding] = []

    for r_i, kind in r_divs:
        counts["div_check"] += 1
        findings.append(WordFinding("div_check", kind, r_i * 4, None, retail_words[r_i], None, f"retail {kind}"))
    for o_i, kind in o_divs:
        counts["div_check"] += 1
        findings.append(WordFinding("div_check", kind, None, o_i * 4, None, other_words[o_i], f"other {kind}"))

    if len(r_kept) != len(o_kept):
        counts["real_change"] += max(len(r_kept), len(o_kept))
        findings.append(
            WordFinding(
                "real_change",
                "length_mismatch",
                0,
                0,
                retail_words[0] if retail_words else None,
                other_words[0] if other_words else None,
                f"stripped length mismatch: retail={len(r_kept)*4}B vs other={len(o_kept)*4}B",
            )
        )
        return ComparisonResult(
            name=name,
            retail_addr=retail_addr,
            retail_size=len(retail_words) * 4,
            other_addr=other_addr,
            other_size=len(other_words) * 4,
            retail_frame=r_frame,
            other_frame=o_frame,
            retail_sp_refs=r_sp_refs,
            other_sp_refs=o_sp_refs,
            counts=counts,
            findings=findings,
        )

    # Exact correspondence maps between full retail and other instruction indices
    r_full_to_k = {orig: k for k, orig in enumerate(r_orig_idx)}
    o_full_to_k = {orig: k for k, orig in enumerate(o_orig_idx)}

    # Intraprocedural LUI tracking on full functions (so div_checks do not distort block edges)
    r_lui_full = _compute_lui_origins(retail_words, retail_addr)
    o_lui_full = _compute_lui_origins(other_words, other_addr)

    # First classify every non-LUI aligned instruction pair, while recording LUI pairings
    # Keyed by aligned index k
    per_k: List[Optional[WordFinding]] = [None] * len(r_kept)
    lui_pair_statuses: Dict[int, List[Tuple[str, str]]] = {}  # r_k_idx -> [(category, detail)]

    for k in range(len(r_kept)):
        ri = r_orig_idx[k]
        oi = o_orig_idx[k]
        rw = retail_words[ri]
        ow = other_words[oi]
        rop = rw >> 26
        oop = ow >> 26

        if rw == ow:
            # Even if raw bits match on a relative branch across div_check blocks, verify target still matches!
            if rop in BRANCH_OPS:
                r_t = ri + 1 + s16(rw)
                o_t = oi + 1 + s16(ow)
                if r_full_to_k.get(r_t) != o_full_to_k.get(o_t):
                    per_k[k] = WordFinding(
                        "real_change", "changed_branch_target", ri * 4, oi * 4, rw, ow,
                        f"branch target mismatch: retail idx {r_t} vs other idx {o_t}",
                    )
                    continue
            per_k[k] = WordFinding("raw_identical", "raw_identical", ri * 4, oi * 4, rw, ow, "")
            continue

        # Opcode mismatch -> real_change
        if rop != oop:
            per_k[k] = WordFinding(
                "real_change", "changed_opcode", ri * 4, oi * 4, rw, ow,
                f"opcode {rop} vs {oop}",
            )
            continue

        # Branch instruction: check exact corresponding basic-block target
        if rop in BRANCH_OPS:
            if (rw & 0xFFFF0000) != (ow & 0xFFFF0000):
                per_k[k] = WordFinding(
                    "real_change", "changed_register", ri * 4, oi * 4, rw, ow,
                    "branch register/condition differs",
                )
            else:
                r_t = ri + 1 + s16(rw)
                o_t = oi + 1 + s16(ow)
                rk_t = r_full_to_k.get(r_t)
                ok_t = o_full_to_k.get(o_t)
                if rk_t is not None and rk_t == ok_t:
                    per_k[k] = WordFinding(
                        "verified_relocation", "verified_branch", ri * 4, oi * 4, rw, ow,
                        f"branch target -> aligned block k={rk_t} (r+0x{r_t*4:03x} / o+0x{o_t*4:03x})",
                    )
                else:
                    per_k[k] = WordFinding(
                        "real_change", "changed_branch_target", ri * 4, oi * 4, rw, ow,
                        f"branch target mismatch: retail +0x{r_t*4:03x} (k={rk_t}) vs other +0x{o_t*4:03x} (k={ok_t})",
                    )
            continue

        # Jump (j): intra-function block jump or external tail call
        if rop == 2:
            r_t = ((retail_addr + (ri + 1) * 4) & 0xF0000000) | ((rw & 0x03FFFFFF) << 2)
            o_t = ((other_addr + (oi + 1) * 4) & 0xF0000000) | ((ow & 0x03FFFFFF) << 2)
            r_in = retail_addr <= r_t < retail_addr + len(retail_words) * 4
            o_in = other_addr <= o_t < other_addr + len(other_words) * 4
            if r_in and o_in:
                rk_t = r_full_to_k.get((r_t - retail_addr) // 4)
                ok_t = o_full_to_k.get((o_t - other_addr) // 4)
                if rk_t is not None and rk_t == ok_t:
                    per_k[k] = WordFinding(
                        "verified_relocation", "verified_intra_jump", ri * 4, oi * 4, rw, ow,
                        f"j -> aligned block k={rk_t} (0x{r_t:08x} / 0x{o_t:08x})",
                    )
                else:
                    per_k[k] = WordFinding(
                        "real_change", "changed_jump_target", ri * 4, oi * 4, rw, ow,
                        f"j target mismatch: 0x{r_t:08x} (k={rk_t}) vs 0x{o_t:08x} (k={ok_t})",
                    )
            elif (not r_in) and (not o_in):
                st, det = callee_verifier(retail_exe, other_exe, r_t, o_t)
                kind = "verified_tail_call" if st == "verified_relocation" else ("changed_callee" if st == "real_change" else "unresolved_call")
                per_k[k] = WordFinding(st, kind, ri * 4, oi * 4, rw, ow, det)
            else:
                per_k[k] = WordFinding(
                    "real_change", "changed_jump_target", ri * 4, oi * 4, rw, ow,
                    f"j intra/external mismatch: 0x{r_t:08x} vs 0x{o_t:08x}",
                )
            continue

        # Call (jal): verify target against identified function
        if rop == 3:
            r_t = ((retail_addr + (ri + 1) * 4) & 0xF0000000) | ((rw & 0x03FFFFFF) << 2)
            o_t = ((other_addr + (oi + 1) * 4) & 0xF0000000) | ((ow & 0x03FFFFFF) << 2)
            st, det = callee_verifier(retail_exe, other_exe, r_t, o_t)
            kind = "verified_call" if st == "verified_relocation" else ("changed_callee" if st == "real_change" else "unresolved_call")
            per_k[k] = WordFinding(st, kind, ri * 4, oi * 4, rw, ow, det)
            continue

        # Defer LUI classification until all lo16 consumers are resolved
        if rop == 15:
            if (rw & 0xFFFF0000) != (ow & 0xFFFF0000):
                per_k[k] = WordFinding(
                    "real_change", "changed_register", ri * 4, oi * 4, rw, ow,
                    "lui destination register differs",
                )
            continue

        # Memory access or addiu: distinguish paired lui/$gp relocations from struct/stack offsets & scalar constants
        if rop in MEM_OPS or rop in SCALAR_IMM_OPS:
            if (rw & 0xFFFF0000) != (ow & 0xFFFF0000):
                per_k[k] = WordFinding(
                    "real_change", "changed_register", ri * 4, oi * 4, rw, ow,
                    f"registers differ on op={rop}",
                )
                continue
            rs = (rw >> 21) & 31
            r_imm = s16(rw) if (rop in MEM_OPS or rop in (8, 9, 10, 11)) else (rw & 0xFFFF)
            o_imm = s16(ow) if (rop in MEM_OPS or rop in (8, 9, 10, 11)) else (ow & 0xFFFF)

            # Check $gp-relative access
            if rs == 28 and (rop in MEM_OPS or rop == 9):
                if retail_exe.gp is not None and other_exe.gp is not None:
                    r_addr = u32(retail_exe.gp + r_imm)
                    o_addr = u32(other_exe.gp + o_imm)
                    st, det = data_verifier(retail_exe, other_exe, r_addr, o_addr)
                    kind = "verified_gp_data" if st == "verified_relocation" else ("changed_data_target" if st == "real_change" else "unresolved_gp_addr")
                    per_k[k] = WordFinding(st, kind, ri * 4, oi * 4, rw, ow, f"$gp{r_imm:+d}->0x{r_addr:08x} vs $gp{o_imm:+d}->0x{o_addr:08x} ({det})")
                else:
                    per_k[k] = WordFinding(
                        "unresolved", "unresolved_gp_addr", ri * 4, oi * 4, rw, ow,
                        f"$gp offset {r_imm} -> {o_imm} ($gp base unknown)",
                    )
                continue

            # Check paired LUI + lo16 (only valid for MEM_OPS and addiu/ori)
            r_org = r_lui_full[ri].get(rs)
            o_org = o_lui_full[oi].get(rs)
            if (rop in MEM_OPS or rop in (9, 13)) and r_org is not None and o_org is not None:
                if rop == 13:  # ori
                    r_addr = u32((r_org.hi << 16) | (rw & 0xFFFF))
                    o_addr = u32((o_org.hi << 16) | (ow & 0xFFFF))
                else:
                    r_addr = u32((r_org.hi << 16) + r_imm)
                    o_addr = u32((o_org.hi << 16) + o_imm)
                if rop in (9, 13) and (r_addr, o_addr) == (retail_addr, other_addr):
                    st, det = "verified_relocation", "materializes this function's entry on both sides"
                else:
                    st, det = data_verifier(retail_exe, other_exe, r_addr, o_addr)
                kind = "verified_lo16" if st == "verified_relocation" else ("changed_data_target" if st == "real_change" else "unresolved_lo16")
                per_k[k] = WordFinding(st, kind, ri * 4, oi * 4, rw, ow, f"hi/lo 0x{r_addr:08x} -> 0x{o_addr:08x} ({det})")
                for l_ri in r_org.lui_indices:
                    lk = r_full_to_k.get(l_ri)
                    if lk is not None:
                        lui_pair_statuses.setdefault(lk, []).append((st, det))
                continue

            # Ordinary constant or struct/stack field offset — NEVER masked!
            if rop in MEM_OPS:
                kind = "changed_stack_offset" if rs == 29 else "changed_field_offset"
                reg_label = "$sp" if rs == 29 else f"${rs}"
                per_k[k] = WordFinding(
                    "real_change", kind, ri * 4, oi * 4, rw, ow,
                    f"{kind} on {reg_label}: {r_imm} -> {o_imm}",
                )
            else:
                per_k[k] = WordFinding(
                    "real_change", "changed_scalar_constant", ri * 4, oi * 4, rw, ow,
                    f"scalar immediate on op={rop} rs=${rs}: {r_imm} -> {o_imm}",
                )
            continue

        # Any other instruction difference (R-type funct/shift/reg, COP2 command, etc.) -> real_change
        per_k[k] = WordFinding(
            "real_change", "changed_instruction", ri * 4, oi * 4, rw, ow,
            f"instruction differs: 0x{rw:08x} vs 0x{ow:08x}",
        )

    # Also propagate LUI pairings for raw_identical lo16s whose LUI differed (e.g., hi changed by +0x10000 while lo happened to match!)
    for k in range(len(r_kept)):
        ri = r_orig_idx[k]
        oi = o_orig_idx[k]
        rw = retail_words[ri]
        ow = other_words[oi]
        rop = rw >> 26
        if rw == ow and (rop in MEM_OPS or rop in (9, 13)):
            rs = (rw >> 21) & 31
            r_org = r_lui_full[ri].get(rs)
            o_org = o_lui_full[oi].get(rs)
            if r_org is not None and o_org is not None and r_org.hi != o_org.hi:
                r_imm = s16(rw) if rop != 13 else (rw & 0xFFFF)
                r_addr = u32((r_org.hi << 16) + r_imm) if rop != 13 else u32((r_org.hi << 16) | r_imm)
                o_addr = u32((o_org.hi << 16) + r_imm) if rop != 13 else u32((o_org.hi << 16) | r_imm)
                st, det = data_verifier(retail_exe, other_exe, r_addr, o_addr)
                for l_ri in r_org.lui_indices:
                    lk = r_full_to_k.get(l_ri)
                    if lk is not None:
                        lui_pair_statuses.setdefault(lk, []).append((st, det))

    # Resolve deferred LUI instructions
    for k in range(len(r_kept)):
        if per_k[k] is not None:
            continue
        ri = r_orig_idx[k]
        oi = o_orig_idx[k]
        rw = retail_words[ri]
        ow = other_words[oi]
        paired = lui_pair_statuses.get(k)
        if not paired:
            # Unpaired LUI immediate change -> ordinary 32-bit constant change
            per_k[k] = WordFinding(
                "real_change", "changed_scalar_constant", ri * 4, oi * 4, rw, ow,
                f"unpaired lui immediate: 0x{rw & 0xFFFF:04x} -> 0x{ow & 0xFFFF:04x}",
            )
        else:
            statuses = {st for st, _ in paired}
            dets = "; ".join(d for _, d in paired[:2])
            if "real_change" in statuses:
                per_k[k] = WordFinding("real_change", "changed_hi16", ri * 4, oi * 4, rw, ow, dets)
            elif "unresolved" in statuses:
                per_k[k] = WordFinding("unresolved", "unresolved_hi16", ri * 4, oi * 4, rw, ow, dets)
            else:
                per_k[k] = WordFinding("verified_relocation", "verified_hi16", ri * 4, oi * 4, rw, ow, dets)

    for wf in per_k:
        assert wf is not None
        counts[wf.category] += 1
        if wf.category != "raw_identical":
            findings.append(wf)

    findings.sort(key=lambda f: (f.retail_offset if f.retail_offset is not None else 10**9, f.other_offset if f.other_offset is not None else 10**9))
    return ComparisonResult(
        name=name,
        retail_addr=retail_addr,
        retail_size=len(retail_words) * 4,
        other_addr=other_addr,
        other_size=len(other_words) * 4,
        retail_frame=r_frame,
        other_frame=o_frame,
        retail_sp_refs=r_sp_refs,
        other_sp_refs=o_sp_refs,
        counts=counts,
        findings=findings,
    )


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("other", type=Path, help="Path to second TM3 PS-X EXE")
    ap.add_argument("--retail", type=Path, default=Path("SCUS_942.49"), help="Path to retail target SCUS_942.49")
    ap.add_argument("--elf", type=Path, default=Path("build/scus_942.49.elf"), help="Optional retail ELF for symbol names/sizes")
    ap.add_argument("--verbose", action="store_true", help="Print every non-raw-identical finding")
    args = ap.parse_args()

    syms = load_elf_symbols(args.elf)
    retail = parse_psx_exe(args.retail, elf_symbols=syms)
    other = parse_psx_exe(args.other)

    print(f"Retail: {retail.path}  t_addr=0x{retail.t_addr:08x} t_size=0x{retail.t_size:06x} pc0=0x{retail.pc0:08x} gp={hex(retail.gp) if retail.gp else None} sha256={retail.sha256}")
    print(f"Other : {other.path}  t_addr=0x{other.t_addr:08x} t_size=0x{other.t_size:06x} pc0=0x{other.pc0:08x} gp={hex(other.gp) if other.gp else None} sha256={other.sha256}")
    print()

    text_len = min(other.t_size, len(other.data) - 0x800) & ~3
    other_words_cache = struct.unpack(f"<{text_len // 4}I", other.data[0x800:0x800 + text_len])
    other_ops_cache = [op_only(w) for w in other_words_cache]

    hdr = f"{'Function':26s} {'Retail':10s} {'Other':10s} | {'Raw':>4s} {'VRel':>4s} {'DivC':>4s} {'Real':>4s} {'Unrs':>4s} | Frame"
    print(hdr)
    print("-" * len(hdr))

    for name, r_addr, r_sz in TARGETS:
        r_words = retail.read_words(r_addr, r_sz // 4)
        assert r_words is not None
        cand = discover_candidate(other, r_words, other_words_cache, other_ops_cache)
        if cand is None:
            print(f"{name:26s} 0x{r_addr:08x} {'NOT FOUND':>10s} | {'-':>4s} {'-':>4s} {'-':>4s} {'-':>4s} {'-':>4s} |")
            continue
        o_addr, o_words = cand
        res = verify_function_match(name, retail, other, r_addr, r_words, o_addr, o_words)
        c = res.counts
        sp_same = "sp=SAME" if res.retail_sp_refs == res.other_sp_refs else "sp=DIFF"
        print(
            f"{name:26s} 0x{r_addr:08x} 0x{o_addr:08x} | "
            f"{c['raw_identical']:4d} {c['verified_relocation']:4d} {c['div_check']:4d} "
            f"{c['real_change']:4d} {c['unresolved']:4d} | {res.retail_frame}/{res.other_frame} {sp_same}"
        )
        if args.verbose:
            for f in res.findings:
                if f.category in ("real_change", "unresolved") or (args.verbose and f.category != "div_check"):
                    ro = f"+0x{f.retail_offset:03x}" if f.retail_offset is not None else "   -  "
                    oo = f"+0x{f.other_offset:03x}" if f.other_offset is not None else "   -  "
                    print(f"    [{f.category:19s}] {ro} / {oo} {f.kind:24s} {f.detail}")


if __name__ == "__main__":
    main()

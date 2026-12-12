#!/usr/bin/env python3
"""Find TM3 assembly functions with relocation-masked PsyQ library matches.

Parses PSY-Q .lib (LIB\\x01 archive of LNK\\x02 objects), extracts each library
function's .text bytes + relocations, reloc-masks them, and compares against the
reloc-masked bytes of TM3's still-asm functions (from build/asm/*.o). Use
verify_sdk_text.py to resolve relocations and verify a complete candidate member.

Usage: python3 tools/psyq_libmatch.py tools/psyq_lib/*.lib   (validate-parse only: --dump)
"""
import sys, struct, glob, subprocess, re, os

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import func_index

def rd_pstr(b, o):
    if o >= len(b) or o + 1 + b[o] > len(b):
        raise ValueError("truncated LNK string")
    end = o + 1 + b[o]
    return b[o+1:end].decode('latin1'), end

def skip_expr(b, o):
    op = b[o]; o += 1
    if op == 0:  return o+4          # VALUE u32
    if op in (2,4,12,22): return o+2 # SYMBOL/SECTION_* u16
    if op in (44,46,50):             # ADD/SUB/DIV: two subexprs
        o = skip_expr(b, o); o = skip_expr(b, o); return o
    raise ValueError("expr op %d @ %d" % (op, o-1))

def parse_lnk(b, start, *, imports=None, patches=None, commons=None):
    """Parse one LNK object starting at `start` (at 'LNK'). Returns
    (sections{id:bytearray}, secname{id:name}, exports[(sec,off,name)],
     relocs{sec:[(off,type)]}, end_offset)."""
    assert b[start:start+3] == b'LNK', "no LNK at %d" % start
    o = start + 4  # 'LNK' + version
    sections, secname, exports, relocs = {}, {}, [], {}
    cur = None
    chunk = 0
    while o < len(b):
        op = b[o]; o += 1
        if op == 0:                              # END
            return sections, secname, exports, relocs, o
        elif op == 16:                           # SECTION
            sid = struct.unpack_from('<H', b, o)[0]; o += 2
            grp = struct.unpack_from('<H', b, o)[0]; o += 2
            align = b[o]; o += 1
            name, o = rd_pstr(b, o)
            secname[sid] = name; sections.setdefault(sid, bytearray()); relocs.setdefault(sid, [])
        elif op == 6:                            # SWITCH
            cur = struct.unpack_from('<H', b, o)[0]; o += 2
            sections.setdefault(cur, bytearray()); relocs.setdefault(cur, [])
        elif op == 2:                            # BYTES
            sz = struct.unpack_from('<H', b, o)[0]; o += 2
            chunk = len(sections[cur])
            sections[cur].extend(b[o:o+sz]); o += sz
        elif op == 8:                            # ZEROES (uninit run)
            sz = struct.unpack_from('<I', b, o)[0]; o += 4
            sections[cur].extend(b'\x00'*sz)
        elif op == 10:                           # RELOCATION
            rtype = b[o]; o += 1
            roff = struct.unpack_from('<H', b, o)[0]; o += 2
            end = skip_expr(b, o)
            relocs[cur].append((chunk + roff, rtype))
            if patches is not None:
                patches.append((cur, chunk + roff, rtype, b[o:end]))
            o = end
        elif op == 12:                           # EXPORTED_SYMBOL
            symid = struct.unpack_from('<H', b, o)[0]; o += 2
            sec = struct.unpack_from('<H', b, o)[0]; o += 2
            off = struct.unpack_from('<I', b, o)[0]; o += 4
            name, o = rd_pstr(b, o); exports.append((sec, off, name))
        elif op == 14:                           # IMPORTED_SYMBOL
            symid = struct.unpack_from('<H', b, o)[0]; o += 2
            name, o = rd_pstr(b, o)
            if imports is not None:
                imports[symid] = name
        elif op == 18:                           # LOCAL_SYMBOL
            sec = struct.unpack_from('<H', b, o)[0]; o += 2
            off = struct.unpack_from('<I', b, o)[0]; o += 4
            name, o = rd_pstr(b, o); exports.append((sec, off, name))
        elif op == 48:                           # Uninitialized external symbol
            symid = struct.unpack_from('<H', b, o)[0]; o += 2
            sec = struct.unpack_from('<H', b, o)[0]; o += 2
            size = struct.unpack_from('<I', b, o)[0]; o += 4
            name, o = rd_pstr(b, o)
            if commons is not None:
                commons[symid] = (name, sec, size)
        elif op == 46:                           # PROCESSOR type (1 byte)
            o += 1
        elif op == 28:                           # opt: source-file / mod name
            o += 2
            _, o = rd_pstr(b, o)
        elif op in (50, 52, 54, 56, 58):         # source-line offset, increment/line, optional file
            o += {50: 2, 52: 3, 54: 4, 56: 6, 58: 8}[op]
        elif op == 60:                           # END_SLD: end of source-line data
            if b[o:o+2] != b'\0\0':
                raise ValueError("invalid END_SLD record")
            o += 2
        elif op == 74:                           # FUNCTION debug record
            o += struct.calcsize('<HIHIHIHII')
            _, o = rd_pstr(b, o)
        elif op in (76, 78, 80):                 # function end / lexical block start or end
            o += struct.calcsize('<HII')
        elif op in (82, 84):                     # debug symbol/type definition
            o += struct.calcsize('<HIHHI')       # section, value, class, type, size
            if op == 84:
                if o + 2 > len(b):
                    raise ValueError("truncated LNK dimension count")
                dimensions, = struct.unpack_from('<H', b, o)
                o += 2 + 4 * dimensions
                _, o = rd_pstr(b, o)             # type tag
            _, o = rd_pstr(b, o)                 # symbol name
        else:
            raise ValueError("LNK op %d @ %d" % (op, o-1))
    raise ValueError("missing LNK end record")

def mask_text(buf, relocs):
    """Zero the reloc-patched fields so unrelocated lib bytes can match the
    relocated ROM bytes (same scheme as cdiff)."""
    out = bytearray(buf)
    for off, rtype in relocs:
        if off+4 > len(out): continue
        w = struct.unpack_from('<I', out, off)[0]
        if rtype in (82,84,100,30,12):   w &= ~0xFFFF        # HI16/LO16/GPREL16
        elif rtype in (74,):             w &= ~0x03FFFFFF    # REL26 (jal)
        elif rtype in (16,):             w = 0               # REL32 (data ptr)
        struct.pack_into('<I', out, off, w)
    return bytes(out)

def lib_functions(libpath):
    """Yield (objname, funcname, masked_text_bytes) for every .text function."""
    b = open(libpath, 'rb').read()
    # scan for LNK objects
    i = 0
    while True:
        j = b.find(b'LNK\x02', i)
        if j < 0: break
        try:
            secs, names, exps, rels, end = parse_lnk(b, j)
        except Exception as e:
            i = j+4; continue
        # find the .text section id
        tid = next((sid for sid,nm in names.items() if nm == '.text'), None)
        if tid is not None and tid in secs:
            text = secs[tid]; trel = rels.get(tid, [])
            masked = mask_text(text, trel)
            # function boundaries = exported/local symbols in .text, sorted
            offs = sorted(set(o for (s,o,n) in exps if s == tid and o < len(text)))
            named = {o:n for (s,o,n) in exps if s == tid}
            bounds = offs + [len(text)]
            for k in range(len(offs)):
                a, z = bounds[k], bounds[k+1]
                if z > a:
                    yield (libpath, named.get(a, '?'), masked[a:z])
        i = end if end > j else j+4

def tm3_functions():
    """Yield (func_name, reloc-masked .text bytes) for every function the build
    still assembles from asm (build/asm/*.o)."""
    NM='mipsel-linux-gnu-nm'; OC='mipsel-linux-gnu-objcopy'; OD='mipsel-linux-gnu-objdump'
    for o in glob.glob('build/asm/**/*.o', recursive=True):
        nm = subprocess.run([NM,'-n',o],capture_output=True,text=True).stdout
        funcs=[]
        for line in nm.splitlines():
            m=re.match(r'([0-9a-f]+)\s+T\s+(func_[0-9A-Fa-f]{8})',line)
            if m:
                # build/asm is not cleaned when a function is carved, so orphan
                # objects can retain old asm symbols indefinitely.  Only index
                # functions that the current linked-object index still classifies
                # as asm; otherwise the SDK inventory can silently rediscover a
                # carved function from stale build output.
                fi = func_index.get(m.group(2))
                if fi and fi["status"] == "asm":
                    funcs.append((int(m.group(1),16),m.group(2)))
        if not funcs: continue
        tmp=f'/tmp/lm_{os.path.basename(o)}.bin'
        subprocess.run([OC,'-O','binary','--only-section=.text',o,tmp])
        try: text=open(tmp,'rb').read()
        except FileNotFoundError: continue
        os.remove(tmp)
        # .text relocs only
        rel=subprocess.run([OD,'-r',o],capture_output=True,text=True).stdout
        relocs=[]; in_text=False
        for line in rel.splitlines():
            if line.startswith('RELOCATION RECORDS FOR'):
                in_text = '[.text]' in line; continue
            if in_text:
                m=re.match(r'([0-9a-f]+)\s+(R_MIPS_\w+)',line.strip())
                if m: relocs.append((int(m.group(1),16),m.group(2)))
        funcs.sort(); offs=[f[0] for f in funcs]+[len(text)]
        for i,(off,name) in enumerate(funcs):
            z=offs[i+1]; fb=bytearray(text[off:z])
            for (ro,rt) in relocs:
                if off<=ro<z and ro-off+4<=len(fb):
                    w=struct.unpack_from('<I',fb,ro-off)[0]
                    if rt in('R_MIPS_HI16','R_MIPS_LO16','R_MIPS_GPREL16','R_MIPS_GOT16','R_MIPS_CALL16'): w&=~0xFFFF
                    elif rt=='R_MIPS_26': w&=~0x03FFFFFF
                    elif rt=='R_MIPS_32': w=0
                    struct.pack_into('<I',fb,ro-off,w)
            yield (name, bytes(fb))

if __name__ == '__main__':
    args=[a for a in sys.argv[1:] if not a.startswith('--')]
    if '--dump' in sys.argv:
        total=0
        for lib in args:
            n=sum(1 for _ in lib_functions(lib)); print(f"{os.path.basename(lib)}: {n} funcs"); total+=n
        print(f"TOTAL: {total}"); sys.exit(0)
    # build library index: masked bytes -> ALL (lib, func) candidates. Several tiny
    # SDK stubs (e.g. CD/DS status accessors that just `return (u8)<global>`) share
    # identical reloc-masked bytes, so a single setdefault answer is glob-order-
    # dependent and can be WRONG. Keep every candidate and flag ambiguity.
    from collections import defaultdict as _dd
    fullidx=_dd(list)
    for lib in sorted(args):
        for (lp,fn,mb) in lib_functions(lib):
            fullidx[mb].append((os.path.basename(lp),fn))
    print(f"indexed {sum(len(v) for v in fullidx.values())} library functions "
          f"({len(fullidx)} unique reloc-masked) from {len(args)} libs")
    # match TM3 asm functions
    hits=[]   # (tm_name, [ (lib,fn), ... ])
    for (name,mb) in tm3_functions():
        if mb in fullidx and len(mb)>=8:
            hits.append((name, fullidx[mb]))
    report = '--report' in sys.argv
    n_ambig=sum(1 for _,c in hits if len(set(f for _,f in c))>1)
    print(f"\n=== {len(hits)} TM3 asm functions with relocation-masked SDK candidates "
          f"({n_ambig} byte-ambiguous) ===")
    for (tm,cands) in sorted(hits):
        syms=sorted(set(f for _,f in cands))
        first=cands[0]
        if len(syms)>1:
            extra=', '.join(sorted(set(f"{l}:{f}" for l,f in cands)))
            print(f"  {tm}  ==  {first[1]}  ({first[0]})   [AMBIGUOUS — disambiguate by the "
                  f"unmasked global it loads; candidates: {extra}]")
        else:
            libs='/'.join(sorted(set(l for l,_ in cands)))
            print(f"  {tm}  ==  {first[1]}  ({libs})" + (f"  [--report]" if report and len(cands)>1 else ""))

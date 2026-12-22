"""Strict NB11 (CodeView 5, 32-bit type indices) + COFF symbol/line/FPO reader for pmd.dll, the only module with debug info.

  python -I tools/codeview.py            write db/pmd_codeview.json, db/pmd_symbols.json, db/pmd_types.h
  python -I tools/codeview.py --check    validation report (extents, coverage, names, struct layout, byte accounting, negatives)
  python -I tools/codeview.py --dump     human readable symbol/scope dump on stdout (redirect below build/)
  python -I tools/codeview.py --roundtrip  compile db/pmd_types.h with the pinned compiler and compare all type records (+ negative controls)
  python -I tools/codeview.py --glue     copies of pmd procedures in the other modules, GetProcAddress interface loaders
  python -I tools/codeview.py --loaders  generate the *_if.cpp interface loaders of all modules, compile, compare
  python -I tools/codeview.py --bss MODULE name...  test guessed global names against the VC6 .bss hash order
  python -I tools/codeview.py --lines    source file / function / line order

Strict: every record is consumed exactly (only zero or LF_PADn bytes may remain), every byte of the debug blobs is attributed
to a named structure, any unknown record kind raises.  All addresses are RVAs."""
import collections, json, struct, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from pelib import mod, ROOT


class Bad(Exception): pass


class Cur:
    """Bounded little-endian reader."""
    def __init__(s, d, p, e): s.d, s.p, s.e = d, p, e
    def take(s, n):
        if n < 0 or s.p + n > s.e: raise Bad(f'overrun at {s.p:#x}+{n} > {s.e:#x}')
        r = s.d[s.p:s.p + n]; s.p += n; return r
    def u8(s): return s.take(1)[0]
    def u16(s): return struct.unpack('<H', s.take(2))[0]
    def u32(s): return struct.unpack('<I', s.take(4))[0]
    def i32(s): return struct.unpack('<i', s.take(4))[0]
    def st(s): return s.take(s.u8()).decode('latin1')
    def num(s):
        v = s.u16()
        if v < 0x8000: return v
        f = {0x8000: 'b', 0x8001: 'h', 0x8002: 'H', 0x8003: 'i', 0x8004: 'I', 0x8005: 'f', 0x8006: 'd', 0x8009: 'q', 0x800a: 'Q'}.get(v)
        if not f: raise Bad(f'numeric leaf {v:#x}')
        return struct.unpack('<' + f, s.take(struct.calcsize('<' + f)))[0]
    def pads(s):                                        # LF_PADn inside a field list
        while s.p < s.e and s.d[s.p] >= 0xf0:
            n = s.d[s.p] & 15
            if not n: raise Bad('LF_PAD0')
            s.take(n)
    def end_type(s):
        r = s.take(s.e - s.p)
        if len(r) > 3 or any(b != 0xf0 + len(r) - i for i, b in enumerate(r)): raise Bad(f'type tail {r.hex()}')
    def end_sym(s):
        r = s.take(s.e - s.p)
        if len(r) > 3 or any(r): raise Bad(f'symbol tail {r.hex()}')


LEAF = {0x0a: 'LF_VTSHAPE', 0x1001: 'LF_MODIFIER', 0x1002: 'LF_POINTER', 0x1003: 'LF_ARRAY', 0x1004: 'LF_CLASS', 0x1005: 'LF_STRUCTURE',
        0x1006: 'LF_UNION', 0x1007: 'LF_ENUM', 0x1008: 'LF_PROCEDURE', 0x1009: 'LF_MFUNCTION', 0x1201: 'LF_ARGLIST', 0x1203: 'LF_FIELDLIST',
        0x1204: 'LF_DERIVED', 0x1205: 'LF_BITFIELD', 0x1206: 'LF_METHODLIST', 0x403: 'LF_ENUMERATE', 0x1400: 'LF_BCLASS', 0x1401: 'LF_VBCLASS',
        0x1402: 'LF_IVBCLASS', 0x1404: 'LF_INDEX', 0x1405: 'LF_MEMBER', 0x1406: 'LF_STMEMBER', 0x1407: 'LF_METHOD', 0x1408: 'LF_NESTTYPE',
        0x1409: 'LF_VFUNCTAB', 0x140b: 'LF_ONEMETHOD'}
SYM = {1: 'S_COMPILE', 5: 'S_SSEARCH', 6: 'S_END', 9: 'S_OBJNAME', 0x206: 'S_THUNK32', 0x207: 'S_BLOCK32', 0x209: 'S_LABEL32', 0x400: 'S_PROCREF',
       0x401: 'S_DATAREF', 0x402: 'S_ALIGN', 0x403: 'S_LPROCREF', 0x1001: 'S_REGISTER', 0x1002: 'S_CONSTANT', 0x1003: 'S_UDT', 0x1006: 'S_BPREL32',
       0x1007: 'S_LDATA32', 0x1008: 'S_GDATA32', 0x1009: 'S_PUB32', 0x100a: 'S_LPROC32', 0x100b: 'S_GPROC32', 0x100d: 'S_REGREL32', 0x1013: 'S_COMPILE2'}
SST = {0x120: 'sstModule', 0x125: 'sstAlignSym', 0x127: 'sstSrcModule', 0x128: 'sstLibraries', 0x129: 'sstGlobalSym', 0x12a: 'sstGlobalPub',
       0x12b: 'sstGlobalTypes', 0x12d: 'sstSegMap', 0x133: 'sstFileIndex', 0x134: 'sstStaticSym'}
CALL = {0: '__cdecl', 4: '__fastcall', 7: '__stdcall', 0xb: '__thiscall'}
ACC = ['', 'private', 'protected', 'public']
MPROP = ['', 'virtual', 'static', 'friend', 'intro', 'pure', 'pureintro']
REG = {0: 'none', 1: 'al', 2: 'cl', 3: 'dl', 4: 'bl', 5: 'ah', 6: 'ch', 7: 'dh', 8: 'bh', 9: 'ax', 10: 'cx', 11: 'dx', 12: 'bx', 13: 'sp', 14: 'bp',
       15: 'si', 16: 'di', 17: 'eax', 18: 'ecx', 19: 'edx', 20: 'ebx', 21: 'esp', 22: 'ebp', 23: 'esi', 24: 'edi',
       **{128 + i: f'st{i}' for i in range(8)}}
PRIM = {0x00: 'NOTYPE', 0x03: 'void', 0x08: 'HRESULT', 0x10: 'signed char', 0x11: 'short', 0x12: 'long', 0x13: '__int64', 0x20: 'unsigned char',
        0x21: 'unsigned short', 0x22: 'unsigned long', 0x23: 'unsigned __int64', 0x30: 'bool', 0x40: 'float', 0x41: 'double', 0x42: 'long double',
        0x70: 'char', 0x71: 'wchar_t', 0x72: 'short', 0x73: 'unsigned short', 0x74: 'int', 0x75: 'unsigned int', 0x76: '__int64', 0x77: 'unsigned __int64'}
PSIZE = {0x03: 0, 0x08: 4, 0x10: 1, 0x11: 2, 0x12: 4, 0x13: 8, 0x20: 1, 0x21: 2, 0x22: 4, 0x23: 8, 0x30: 1, 0x40: 4, 0x41: 8, 0x42: 8, 0x70: 1, 0x71: 2,
         0x72: 2, 0x73: 2, 0x74: 4, 0x75: 4, 0x76: 8, 0x77: 8}


class CodeView:
    def __init__(s, m, data=None):
        s.m, d = m, data if data is not None else m.data
        s.d = d
        dbg = {x.struct.Type: x.struct for x in m.pe.DIRECTORY_ENTRY_DEBUG}
        s.base, s.size = dbg[2].PointerToRawData, dbg[2].SizeOfData
        s.used = []                                      # (start, end, what) file offsets inside the CodeView blob
        s.typefill, s.dirty = 0, []
        s.leafs, s.fields, s.syms = collections.Counter(), collections.Counter(), collections.Counter()
        s.secva = [0] + [x.VirtualAddress for x in m.pe.sections]
        if d[s.base:s.base + 4] != b'NB11': raise Bad('not NB11')
        lfo = struct.unpack_from('<I', d, s.base + 4)[0]
        s.mark(0, 8, 'header')
        c = Cur(d, s.base + lfo, s.base + s.size)
        ch, ce, n, nxt, fl = c.u16(), c.u16(), c.u32(), c.u32(), c.u32()
        if (ch, ce, nxt, fl) != (16, 12, 0, 0): raise Bad('directory header')
        s.dir = [(c.u16(), c.u16(), c.u32(), c.u32()) for _ in range(n)]
        s.mark(lfo, 16 + 12 * n, 'directory')
        s.modules, s.types, s.libs, s.sstn = {}, {}, [], collections.Counter()
        s.pub, s.gsym, s.ssym, s.scopes, s.src, s.segmap, s.findex = [], [], [], {}, {}, [], []
        for t, im, lo, cb in sorted(s.dir, key=lambda r: r[0] != 0x12b):   # types first
            if t not in SST: raise Bad(f'subsection {t:#x}')
            s.sstn[SST[t]] += 1; s.mark(lo, cb, SST[t])
            getattr(s, SST[t])(Cur(d, s.base + lo, s.base + lo + cb), im)
        s.tail = d[s.base + s.size:]

    def mark(s, lo, cb, w): s.used.append((lo, lo + cb, w))
    def rva(s, seg, off): return s.secva[seg] + off if seg and seg < len(s.secva) else None

    # ---- subsections -------------------------------------------------------------------------------------------------
    def sstModule(s, c, im):
        ov, lib, n, sty = c.u16(), c.u16(), c.u16(), c.take(2)
        if ov or sty != b'CV': raise Bad('sstModule')
        segs = [(c.u16(), c.u16(), c.u32(), c.u32()) for _ in range(n)]
        s.modules[im] = dict(name=c.st(), lib=lib, contrib=[(s.rva(a, o), cb) for a, _, o, cb in segs]); c.end_sym()

    def sstLibraries(s, c, im):
        while c.p < c.e: s.libs.append(c.st())

    def sstSegMap(s, c, im):
        n, nl = c.u16(), c.u16()
        s.segmap = [dict(zip(('flags', 'ovl', 'group', 'frame', 'segname', 'classname', 'off', 'cb'), struct.unpack('<6H2I', c.take(20)))) for _ in range(n)]
        if c.p != c.e: raise Bad('segmap')

    def sstFileIndex(s, c, im):
        nm, nr = c.u16(), c.u16(); st, ct = [c.u16() for _ in range(nm)], [c.u16() for _ in range(nm)]
        refs = [c.u32() for _ in range(nr)]; q = c.p; seen = set()
        def nam(o):
            k = Cur(c.d, q + o, c.e); r = k.st(); seen.update(range(q + o, k.p)); return r
        s.findex = [[nam(refs[a + i]) for i in range(n)] for a, n in zip(st, ct)]
        rest = [i for i in range(q, c.e) if i not in seen]
        if len(rest) > 3: raise Bad(f'fileindex rest {len(rest)}')
        if any(c.d[i] for i in rest): s.dirty.append((rest[0], rest[-1] + 1))

    def sstSrcModule(s, c, im):
        b = c.p; seen = [(b, 0)]
        def at(o): return Cur(c.d, b + o, c.e)
        nf, ns = c.u16(), c.u16(); fo = [c.u32() for _ in range(nf)]
        ranges = [(c.u32(), c.u32()) for _ in range(ns)]; segs = [c.u16() for _ in range(ns)]; seen[0] = (b, c.p); files = []
        for o in fo:
            f = at(o); n, pad = f.u16(), f.u16(); lo = [f.u32() for _ in range(n)]
            fr = [(f.u32(), f.u32()) for _ in range(n)]; name = f.st(); seen.append((b + o, f.p)); blocks = []
            for l, (a, e) in zip(lo, fr):
                g = at(l); sg, np = g.u16(), g.u16(); off = [g.u32() for _ in range(np)]; ln = [g.u16() for _ in range(np)]
                seen.append((b + l, g.p)); blocks.append(dict(start=s.rva(sg, a), end=s.rva(sg, e), lines=[(s.rva(sg, x), y) for x, y in zip(off, ln)]))
            files.append(dict(name=name, blocks=blocks))
        seen.sort(); p = b
        for a, e in seen + [(c.e, c.e)]:
            if a < p or a - p > 3: raise Bad(f'srcmodule gap/overlap {p - b:#x}..{a - b:#x}')
            if any(c.d[p:a]): s.dirty.append((p, a))      # alignment filler left uninitialised by the linker
            p = e
        s.src[im] = dict(files=files, ranges=[(s.rva(g, a), s.rva(g, e)) for g, (a, e) in zip(segs, ranges)])

    def sstGlobalTypes(s, c, im):
        if c.u32() != 2: raise Bad('type signature')         # CV_SIGNATURE_C11
        n = c.u32(); off = [c.u32() for _ in range(n)]; b = p = c.p
        for i, o in enumerate(off):
            if b + o != p:                               # cvpack never lets a record straddle a 4 KB page of the type area
                if o & 0xfff or b + o < p or any(c.d[p:b + o]): raise Bad(f'type {i} not contiguous')
                s.typefill += b + o - p; p = b + o
            q = Cur(c.d, p, c.e); L = q.u16(); r = Cur(c.d, q.p, q.p + L)
            if r.e > c.e: raise Bad('type overrun')
            s.types[0x1000 + i] = s.leaf(r); p = r.e
        if p != c.e: raise Bad(f'type bytes left {c.e - p}')

    def leaf(s, c):
        lf = c.u16(); k = LEAF.get(lf)
        if not k: raise Bad(f'leaf {lf:#x}')
        s.leafs[k] += 1; t = dict(k=k)
        if k == 'LF_MODIFIER': t.update(t=c.u32(), attr=c.u16())
        elif k == 'LF_POINTER':
            t.update(t=c.u32(), attr=c.u32()); t['mode'] = t['attr'] >> 5 & 7
            if t['attr'] & 31 != 10: raise Bad('pointer kind')
            if t['mode'] in (2, 3): t.update(cls=c.u32(), pm=c.u16())
        elif k == 'LF_ARRAY': t.update(t=c.u32(), idx=c.u32(), size=c.num(), name=c.st())
        elif k in ('LF_CLASS', 'LF_STRUCTURE'): t.update(n=c.u16(), prop=c.u16(), f=c.u32(), derived=c.u32(), vshape=c.u32(), size=c.num(), name=c.st())
        elif k == 'LF_UNION': t.update(n=c.u16(), prop=c.u16(), f=c.u32(), size=c.num(), name=c.st())
        elif k == 'LF_ENUM': t.update(n=c.u16(), prop=c.u16(), t=c.u32(), f=c.u32(), name=c.st())
        elif k == 'LF_PROCEDURE': t.update(ret=c.u32(), call=c.u8(), res=c.u8(), np=c.u16(), args=c.u32())
        elif k == 'LF_MFUNCTION': t.update(ret=c.u32(), cls=c.u32(), this=c.u32(), call=c.u8(), res=c.u8(), np=c.u16(), args=c.u32(), adj=c.i32())
        elif k == 'LF_ARGLIST': t['a'] = [c.u32() for _ in range(c.u32())]
        elif k == 'LF_DERIVED': t['a'] = [c.u32() for _ in range(c.u32())]
        elif k == 'LF_BITFIELD': t.update(t=c.u32(), len=c.u8(), pos=c.u8())
        elif k == 'LF_VTSHAPE':
            n = c.u16(); b = c.take((n + 1) // 2); t['d'] = [b[i // 2] >> (4 * (i & 1)) & 15 for i in range(n)]
        elif k == 'LF_METHODLIST':
            t['m'] = []
            while c.e - c.p >= 8:
                a, _, i = c.u16(), c.u16(), c.u32(); t['m'].append((a, i, c.u32() if a >> 2 & 7 in (4, 6) else None))
        elif k == 'LF_FIELDLIST':
            t['m'] = []
            while c.p < c.e:
                f = LEAF.get(c.u16()); s.fields[f] += 1
                if f == 'LF_BCLASS': r = dict(attr=c.u16(), t=c.u32(), off=c.num())
                elif f == 'LF_ENUMERATE': r = dict(attr=c.u16(), v=c.num(), name=c.st())
                elif f == 'LF_INDEX': c.u16(); r = dict(t=c.u32())
                elif f == 'LF_MEMBER': r = dict(attr=c.u16(), t=c.u32(), off=c.num(), name=c.st())
                elif f == 'LF_STMEMBER': r = dict(attr=c.u16(), t=c.u32(), name=c.st())
                elif f == 'LF_METHOD': r = dict(n=c.u16(), ml=c.u32(), name=c.st())
                elif f == 'LF_NESTTYPE': c.u16(); r = dict(t=c.u32(), name=c.st())
                elif f == 'LF_VFUNCTAB': c.u16(); r = dict(t=c.u32())
                elif f == 'LF_ONEMETHOD':
                    a, i = c.u16(), c.u32(); r = dict(attr=a, t=i, voff=c.u32() if a >> 2 & 7 in (4, 6) else None, name=c.st())
                else: raise Bad(f'field leaf {f}')
                r['k'] = f; t['m'].append(r); c.pads()
        c.end_type(); return t

    # ---- symbols -----------------------------------------------------------------------------------------------------
    def records(s, c):
        while c.p < c.e:
            at = c.p; L = c.u16(); r = Cur(c.d, c.p, c.p + L)
            if r.e > c.e: raise Bad('symbol overrun')
            c.p = r.e; ty = r.u16(); k = SYM.get(ty)
            if not k: raise Bad(f'symbol {ty:#x} at {at - s.base:#x}')
            s.syms[k] += 1; yield at, s.symbol(k, r)

    def symbol(s, k, c):
        t = dict(k=k)
        if k == 'S_COMPILE':
            t['machine'] = c.u8(); f = int.from_bytes(c.take(3), 'little')
            t.update(lang=f & 255, pcode=f >> 8 & 1, fprec=f >> 9 & 3, fpkg=f >> 11 & 3, ambdata=f >> 13 & 7, ambcode=f >> 16 & 7, mode32=f >> 19 & 1, ver=c.st())
        elif k == 'S_COMPILE2':
            t.update(flags=c.u32(), machine=c.u16()); v = [c.u16() for _ in range(6)]; t.update(fe='%d.%d.%d' % tuple(v[:3]), be='%d.%d.%d' % tuple(v[3:]), ver=c.st())
            t['args'] = c.take(c.e - c.p); return t
        elif k == 'S_SSEARCH': t.update(first=c.u32(), seg=c.u16())
        elif k == 'S_OBJNAME': t.update(sig=c.u32(), name=c.st())
        elif k == 'S_ALIGN': c.take(c.e - c.p); return t
        elif k == 'S_END': pass
        elif k in ('S_LPROC32', 'S_GPROC32'):
            t.update(parent=c.u32(), end=c.u32(), next=c.u32(), len=c.u32(), ds=c.u32(), de=c.u32(), t=c.u32()); o, g = c.u32(), c.u16()
            t.update(rva=s.rva(g, o), flags=c.u8(), name=c.st())
        elif k == 'S_THUNK32':
            t.update(parent=c.u32(), end=c.u32(), next=c.u32()); o, g = c.u32(), c.u16(); t.update(rva=s.rva(g, o), len=c.u16(), ord=c.u8(), name=c.st())
        elif k == 'S_BLOCK32':
            t.update(parent=c.u32(), end=c.u32(), len=c.u32()); o, g = c.u32(), c.u16(); t.update(rva=s.rva(g, o), name=c.st())
        elif k == 'S_LABEL32': o, g = c.u32(), c.u16(); t.update(rva=s.rva(g, o), flags=c.u8(), name=c.st())
        elif k == 'S_REGISTER': t.update(t=c.u32(), reg=c.u16(), name=c.st())
        elif k == 'S_CONSTANT': t.update(t=c.u32(), v=c.num(), name=c.st())
        elif k == 'S_UDT': t.update(t=c.u32(), name=c.st())
        elif k == 'S_BPREL32': t.update(off=c.i32(), t=c.u32(), name=c.st())
        elif k == 'S_REGREL32': t.update(off=c.i32(), t=c.u32(), reg=c.u16(), name=c.st())
        elif k in ('S_LDATA32', 'S_GDATA32', 'S_PUB32'):
            t['t'] = c.u32(); o, g = c.u32(), c.u16(); t.update(rva=s.rva(g, o), seg=g, off=o, name=c.st())
        elif k in ('S_PROCREF', 'S_DATAREF', 'S_LPROCREF'): t.update(sum=c.u32(), ib=c.u32(), imod=c.u16()); c.u16()
        c.end_sym(); return t

    def sstAlignSym(s, c, im):
        b = c.p
        if c.u32() != 2: raise Bad('alignsym signature')
        stack, root = [], []
        for at, r in s.records(c):
            r['at'] = at - b
            if r['k'] == 'S_END':
                o = stack.pop()
                if o['end'] != r['at']: raise Bad('scope end')
                continue
            if r['k'] in ('S_GPROC32', 'S_LPROC32', 'S_THUNK32', 'S_BLOCK32') and r['parent'] != (stack[-1]['at'] if stack else 0): raise Bad('scope parent')
            (stack[-1]['kids'] if stack else root).append(r)
            if r['k'] in ('S_GPROC32', 'S_LPROC32', 'S_THUNK32', 'S_BLOCK32'): r['kids'] = []; stack.append(r)
        if stack: raise Bad('unclosed scope')
        s.scopes[im] = root

    def symtab(s, c, out):
        hs, ha, cs, ch, ca = c.u16(), c.u16(), c.u32(), c.u32(), c.u32(); b = c.p
        if (hs, ha, cs, ch, ca) == (0, 0, 0, 0, 0) and c.p == c.e: return
        if (hs, ha) != (10, 12) or b + cs + ch + ca != c.e: raise Bad(f'symbol hash {hs},{ha}')
        recs = {}
        for at, r in s.records(Cur(c.d, b, b + cs)): recs[at - b] = r; r['k'] != 'S_ALIGN' and out.append(r)
        n = c.take(cs) and c.u16(); c.u16()
        if ch:
            heads = [c.u32() for _ in range(n)]; cnt = [c.u32() for _ in range(n)]
            refs = [(c.u32(), c.u32())[0] for _ in range(sum(cnt))]
            if sorted(refs) != [o for o in sorted(recs) if recs[o]['k'] != 'S_ALIGN']: raise Bad('symbol hash does not enumerate the records')
        if c.p != b + cs + ch: raise Bad('symbol hash size')
        n = c.u16(); c.u16(); [c.u32() for _ in range(n)]; cnt = [c.u32() for _ in range(n)]
        for _ in range(sum(cnt)):
            if c.u32() not in recs: raise Bad('address hash reference')
            c.u32()
        if c.p != c.e: raise Bad(f'address hash size {c.e - c.p}')
    def sstGlobalPub(s, c, im): s.symtab(c, s.pub)
    def sstGlobalSym(s, c, im): s.symtab(c, s.gsym)
    def sstStaticSym(s, c, im): s.symtab(c, s.ssym)

    def gaps(s):
        """Bytes of the CodeView blob not covered by a structure (alignment filler)."""
        p, g = 0, []
        for a, e, w in sorted(s.used):
            if a < p: raise Bad(f'overlap at {a:#x} {w}')
            if a > p: g.append((p, a, s.d[s.base + p:s.base + a]))
            p = e
        if p < s.size: g.append((p, s.size, s.d[s.base + p:s.base + s.size]))
        return g


# ---------------------------------------------------------------------------------------------------- COFF, lines, FPO
class Coff:
    """COFF symbols (18-byte records + string table), COFF line numbers and FPO_DATA of the debug directory."""
    def __init__(s, m):
        d, s.m = m.data, m
        dbg = {x.struct.Type: (x.struct.PointerToRawData, x.struct.SizeOfData) for x in m.pe.DIRECTORY_ENTRY_DEBUG}
        b, cb = dbg[1]
        ns, os_, nl, ol, s.c0, s.c1, s.d0, s.d1 = struct.unpack_from('<8I', d, b)
        fh = m.pe.FILE_HEADER
        if (b + os_, ns) != (fh.PointerToSymbolTable, fh.NumberOfSymbols): raise Bad('COFF header mismatch')
        st = b + os_ + 18 * ns; sl = struct.unpack_from('<I', d, st)[0]
        if st + sl != b + cb and b + cb - st - sl > 3: raise Bad('COFF string table end')
        s.syms, s.lines, i = [], [], 0
        while i < ns:
            r = d[b + os_ + 18 * i:][:18]; v, sec, ty, cl, na = struct.unpack_from('<IhHBB', r, 8)
            nm = r[:8].rstrip(b'\0') if r[:4] != b'\0' * 4 else d[st + struct.unpack_from('<I', r, 4)[0]:].split(b'\0', 1)[0]
            aux = [d[b + os_ + 18 * (i + 1 + k):][:18] for k in range(na)]
            if cl == 103: nm = b''.join(aux).rstrip(b'\0')
            s.syms.append(dict(i=i, name=nm.decode('latin1'), sec=sec, rva=v if sec > 0 else None, val=v, type=ty, cls=cl, aux=aux)); i += 1 + na
        fn = {x['i']: x for x in s.syms}
        for k in range(nl):
            a, n = struct.unpack_from('<IH', d, b + ol + 6 * k); s.lines.append((a, n))
        # layout: header, line numbers, symbols, strings; pmd.dll has zero COFF line numbers (the lines are in sstSrcModule only)
        if not (os_ == 32 and nl == 0 or ol == 32 and ol + 6 * nl == os_): raise Bad('COFF layout')
        b, cb = dbg[3]
        if cb % 16: raise Bad('FPO size')
        s.fpo = []
        for k in range(cb // 16):
            o, n, l, p, f = struct.unpack_from('<IIIHH', d, b + 16 * k)
            s.fpo.append(dict(rva=o, size=n, locals=l * 4, params=p * 4, prolog=f & 255, regs=f >> 8 & 7, seh=f >> 11 & 1, bp=f >> 12 & 1, frame=f >> 14))
        b, cb = dbg[4]
        s.misc = d[b + 12:b + cb].rstrip(b'\0').decode('latin1'); s.dbg = dbg


def undecorate(names):
    """MSVC undecoration through the system dbghelp.dll."""
    import ctypes
    f = ctypes.WinDLL('dbghelp').UnDecorateSymbolName; b = ctypes.create_string_buffer(4096)
    return {n: (b.value.decode('latin1') if n.startswith('?') and f(n.encode('latin1'), b, 4096, 0) else None) for n in names}


# ---------------------------------------------------------------------------------------------------- C++ type rendering
ANON = '__unnamed'
AGG = ('LF_CLASS', 'LF_STRUCTURE', 'LF_UNION')


def split_args(x):
    o, d, c = [], 0, ''
    for ch in x:
        d += (ch in '(<') - (ch in ')>')
        if ch == ',' and not d: o.append(c); c = ''
        else: c += ch
    return o + [c]


class Types:
    def __init__(s, cv):
        s.T = cv.types; s.udt = {}; s.us = False; s.names = {}
        for i, t in s.T.items():
            if t['k'] in AGG + ('LF_ENUM',) and not t['prop'] & 0x80 and ANON not in t['name']:
                if t['name'] in s.udt: raise Bad(f"duplicate definition {t['name']}")
                s.udt[t['name']] = i
        s.lost = s.lost_virtuals()
        s.fwd = sorted({t['name'] for t in s.T.values() if t['k'] in AGG and t['prop'] & 0x80} - set(s.udt))
    def base(s, n):
        b = [r['t'] for r in s.fields(s.udt[n]) if r['k'] == 'LF_BCLASS']; return s.T[b[0]]['name'] if b else None
    def lost_virtuals(s):
        """C2 writes a virtual inside an LF_METHOD overload list as a plain method.  Recover it where the vtable numbering of the class
        has exactly one hole and exactly one overload is overridden by a derived class: (class, name, type) -> slot offset."""
        out = {}
        for n, i in s.udt.items():
            if s.T[i]['k'] == 'LF_ENUM' or not s.T[i].get('vshape'): continue
            b = s.base(n); lo = len(s.T[s.T[s.udt[b]]['vshape']]['d']) if b and s.T[s.udt[b]].get('vshape') else 0
            hole = set(range(lo, len(s.T[s.T[i]['vshape']]['d']))) - {vo // 4 for *_, vo, r in s.expand(i) if vo is not None}
            if not hole: continue
            der = [x for x in s.udt if x != n and s.T[s.udt[x]]['k'] != 'LF_ENUM' and n in s.chain(x)]
            sig = lambda t: (s.T[t]['ret'], s.T[t]['args'])
            over = {(m, sig(ti)) for x in der for k, m, a, ti, vo, r in s.expand(s.udt[x]) if k == 'M' and a >> 2 & 7 == 1}
            c = [(m, ti) for k, m, a, ti, vo, r in s.expand(i) if k == 'M' and r['k'] == 'LF_METHOD' and not a >> 2 & 7 and (m, sig(ti)) in over]
            if len(hole) == len(c) == 1: out[n, c[0][0], c[0][1]] = 4 * hole.pop()
            else: out[n, None, None] = sorted(hole)
        return out
    def chain(s, n):
        o = []
        while n in s.udt and s.base(n): n = s.base(n); o.append(n)
        return o
    def res(s, i):
        """Resolve a forward reference to the full definition when the image has one."""
        t = s.T.get(i)
        return s.udt.get(t['name'], i) if t and t['k'] in AGG and t['prop'] & 0x80 else i
    def size(s, i):
        if i < 0x1000: return 4 if i >> 8 & 7 else PSIZE[i & 255]
        t = s.T[s.res(i)]; k = t['k']
        return (t['size'] if 'size' in t else 4 if k in ('LF_POINTER', 'LF_ENUM') else s.size(t['t']) if k in ('LF_MODIFIER', 'LF_BITFIELD') else 0)
    def args(s, i):
        a = s.T[i]['a']; return ', '.join('...' if x == 0 else s.decl(x) for x in a) or 'void'
    def decl(s, i, n=''):
        if i < 0x1000: return (PRIM[i & 255] + (' *' if i >> 8 & 7 else ' ') + n).rstrip() if n or i >> 8 & 7 else PRIM[i & 255]
        t = s.T[i]; k = t['k']
        if k == 'LF_MODIFIER':
            q = ('const ' if t['attr'] & 1 else '') + ('volatile ' if t['attr'] & 2 else ''); return s.decl(t['t'], q + n) if s.us else q + s.decl(t['t'], n)
        if k == 'LF_POINTER':
            q = ('const ' if t['attr'] >> 10 & 1 else '') + ('volatile ' if t['attr'] >> 9 & 1 else '')
            o = {0: '*', 1: '&'}.get(t['mode']) or s.T[t['cls']]['name'] + '::*'; n = (o + q + n).rstrip(); u = s.T.get(t['t'], {})
            c = CALL[u['call']] + ' ' if u.get('k') in ('LF_PROCEDURE', 'LF_MFUNCTION') and (s.us or u['call'] not in (0, 0xb)) else ''
            return s.decl(t['t'], f'({c}{n})' if u.get('k') in ('LF_PROCEDURE', 'LF_MFUNCTION', 'LF_ARRAY') else n)
        if k == 'LF_ARRAY':
            z = s.size(t['t']); return s.decl(t['t'], f"{n}[{t['size'] // z if z else 0}]")
        if k in ('LF_PROCEDURE', 'LF_MFUNCTION'): return s.decl(t['ret'], f"{n}({s.args(t['args'])})")
        if k in AGG + ('LF_ENUM',): return (t['name'] + ' ' + n).rstrip()
        if k == 'LF_BITFIELD': return s.decl(t['t'], n) + f" : {t['len']}"
        if k == 'LF_VTSHAPE': return ('void ' + n).rstrip()
        raise Bad(f'decl {k}')

    def mangled(s, names):
        """Index MSVC names: C2 writes bool as T_UCHAR, so only a mangled name can tell bool from unsigned char.  Fills
        names[(class or '', function, type)] = (mangled, bool in the return type, [bool in argument k], const, virtual)."""
        import re
        und = undecorate(set(names)); s.bycls = collections.defaultdict(list)
        ws = lambda x: re.sub(r'\s+', '', re.sub(r'\b(class|struct|enum|union) ', '', x)).replace('unsignedchar', 'bool')
        for n, u in und.items():
            q = u and re.match(r'(?:(public|protected|private): )?(virtual |static )?(.*?) ?(?:__thiscall|__cdecl|__stdcall) ((?:\w+::)*)(.+?)\((.*)\)( ?const)?\s*$', re.sub(r'\b(class|struct|enum|union) ', '', u))
            if q: s.bycls[q[4][:-2], q[5]].append((n, q[3], split_args(q[6]), bool(q[7]), q[2] == 'virtual '))
        def find(cls, m, ti):
            if (cls, m, ti) not in s.names:
                t = s.T[ti]; s.us = True
                a = [ws('...' if x == 0 else s.decl(x)) for x in s.T[t['args']]['a']] or ['void']; s.us = False; con = s.constthis(ti)
                c = [x for x in s.bycls.get((cls, m), []) if [ws(y) for y in x[2]] == a and x[3] == con]
                s.names[cls, m, ti] = (c[0][0], 'bool' in c[0][1], ['bool' in y for y in c[0][2]], c[0][3], c[0][4]) if c else None
            return s.names[cls, m, ti]
        s.find = find
    find = staticmethod(lambda cls, m, ti: None)
    def constthis(s, ti):
        t = s.T[ti]
        if t['k'] != 'LF_MFUNCTION' or t['this'] < 0x1000: return False
        u = s.T[s.T[t['this']]['t']]; return u['k'] == 'LF_MODIFIER' and bool(u['attr'] & 1)

    def method(s, cls, m, a, ti, vo):
        """One method declaration.  a = attribute word, vo = vtable byte offset of an introducing virtual."""
        t = s.T[ti]; p = a >> 2 & 7; ct = cls.split('::')[-1]; n = m
        con = ' const' if s.constthis(ti) else ''; b = s.find(cls, m, ti); uc = lambda x, f: x.replace('unsigned char', 'bool') if f else x
        al = ', '.join(uc('...' if x == 0 else s.decl(x), b and b[2][k]) for k, x in enumerate(s.T[t['args']]['a'])) or 'void'
        call = '' if t['call'] == (0 if p == 2 or t['k'] == 'LF_PROCEDURE' or 0 in s.T[t['args']]['a'] else 0xb) else CALL[t['call']] + ' '
        body = f"{call}{n}({al}){con}"
        noret = m in (ct, '~' + ct) or (m.startswith('operator ') and not m.startswith(('operator new', 'operator delete')))
        r = body if noret else uc(s.decl(t['ret']), b and b[1]) + (s.decl(t['ret'], body)[len(s.decl(t['ret'])):] if s.decl(t['ret'], body).startswith(s.decl(t['ret'])) else '')
        if not noret and body not in r: r = s.decl(t['ret'], body)
        return ('static ' if p == 2 else 'virtual ' if p in (1, 4, 5, 6) else '') + r + (' = 0' if p in (5, 6) else '') + ';' + \
            (f'  // vslot {vo // 4}' if vo is not None else '') + (' // bool?' if not b and 'unsigned char' in r else '')

    def fields(s, i):
        t = s.T[s.res(i)]; return s.T[t['f']]['m'] if t.get('f') else []

    def expand(s, i):
        """Flatten LF_METHOD lists: yields (kind, name, attr, type, voff, record)."""
        for r in s.fields(i):
            if r['k'] == 'LF_METHOD':
                for a, ti, vo in reversed(s.T[r['ml']]['m']):    # stored in reverse declaration order (proved by the round trip)
                    yield 'M', r['name'], a, ti, vo, r
            elif r['k'] == 'LF_ONEMETHOD': yield 'M', r['name'], r['attr'], r['t'], r['voff'], r
            else: yield r['k'], r.get('name'), r.get('attr'), r.get('t'), None, r

    def body(s, i, ind, seen=()):
        """Lines of the member list of aggregate i."""
        t = s.T[i]; cls = t['name']; out = []; acc = None; gen = []; pad = '    ' * ind
        kind = {'LF_CLASS': 'class', 'LF_STRUCTURE': 'struct', 'LF_UNION': 'union'}[t['k']]
        cur = 'private' if kind == 'class' else 'public'
        mem = [r for r in s.fields(i) if r['k'] == 'LF_MEMBER']; done = set()
        def data(r, ind):
            u = s.T.get(r['t']) or {}; b = u; ti = r['t']; arr = ''
            while b.get('k') == 'LF_ARRAY':
                arr += f"[{b['size'] // s.size(b['t'])}]"; ti = b['t']; b = s.T.get(ti) or {}
            c = f"{'    ' * ind}"; bit = f".{u['pos']}" if u.get('k') == 'LF_BITFIELD' else ''; cm = f"  // {r['off']:#x}{bit}"
            if b.get('name', '').endswith(ANON):          # unnamed aggregate / enum used for this member
                w = {'LF_ENUM': 'enum', 'LF_UNION': 'union', 'LF_STRUCTURE': 'struct', 'LF_CLASS': 'class'}[b['k']]
                if w == 'enum': return [c + 'enum { ' + ', '.join('%s = %d' % (x['name'], x['v']) for x in s.fields(ti)) + f" }} {r['name']}{arr};{cm}"]
                return [f'{c}{w} {{'] + s.body(ti, ind + 1) + [f"{c}}} {r['name']}{arr};{cm}, size {b['size']:#x}"]
            return [f"{c}{s.decl(r['t'], r['name'])};{cm}"]
        def group(ms, ind, inunion):
            """Rebuild unnamed unions/structs that CodeView flattens: a member that restarts at an earlier offset closes a variant."""
            o = []; k = 0
            end = lambda r: r['off'] + s.size(r['t'])
            bf = lambda r: s.T.get(r['t'], {}).get('k') == 'LF_BITFIELD'
            while k < len(ms):
                st = ms[k]['off']; j = k + 1; cuts = [k]; hi = end(ms[k]); last = None
                for q in range(k + 1, len(ms)):
                    if ms[q]['off'] == st and not (bf(ms[q]) and bf(ms[q - 1]) and s.T[ms[q]['t']]['pos'] > s.T[ms[q - 1]['t']]['pos']): last = q; cuts.append(q)
                    elif ms[q]['off'] < st: break
                if last is None or inunion and len(cuts) == 1: o += data(ms[k], ind); k += 1; continue
                hi = max(end(r) for r in ms[k:last]); j = last + 1
                while j < len(ms) and ms[j]['off'] < hi and ms[j]['off'] >= st: j += 1
                o.append('    ' * ind + 'union {')
                for a, b in zip(cuts, cuts[1:] + [j]):
                    if b - a == 1: o += data(ms[a], ind + 1)
                    else: o += ['    ' * (ind + 1) + 'struct {'] + group(ms[a:b], ind + 2, False) + ['    ' * (ind + 1) + '};']
                o.append('    ' * ind + '};'); k = j
            return o
        flat = [data(r, ind) for r in mem] if kind == 'union' else None
        blocks = {}
        if kind != 'union':                               # attach every regrouped block to its first member
            k = 0
            while k < len(mem):
                n = next(n for n in range(1, len(mem) - k + 1) if k + n == len(mem) or all(r['off'] > max(x['off'] for x in mem[k:k + n]) or
                         s.T.get(r['t'], {}).get('k') == 'LF_BITFIELD' and r['off'] >= max(x['off'] for x in mem[k:k + n]) for r in mem[k + n:]))
                blocks[id(mem[k])] = group(mem[k:k + n], ind, False); done.update(id(r) for r in mem[k + 1:k + n]); k += n
        else: blocks = {id(r): f for r, f in zip(mem, flat)}
        for k, n, a, ti, vo, r in s.expand(i):
            if k in ('LF_BCLASS', 'LF_VFUNCTAB', 'LF_VBCLASS', 'LF_IVBCLASS'):
                if k == 'LF_VFUNCTAB': out.append(f'{pad}// vfptr introduced here')
                continue
            if k == 'M' and a & 0x120: gen.append(n + (f' (vslot {vo // 4})' if vo is not None else '')); continue
            if id(r) in done: continue
            na = ACC[a & 3] if a is not None else cur
            if na and na != cur: out.append('    ' * (ind - 1) + na + ':'); cur = na
            if k == 'LF_MEMBER': out += blocks[id(r)]
            elif k == 'LF_STMEMBER': out.append(f'{pad}static {s.decl(ti, n)};')
            elif k == 'M':
                v = s.lost.get((cls, n, ti)); w = a if v is None else a | 0x10
                out.append(pad + s.method(cls, n, w, ti, vo if v is None else v) + (' (inferred: hole in the slot numbering, overridden below)' if v is not None else ''))
            elif k == 'LF_NESTTYPE':                      # access of nested types is not recorded; public is needed by outside users
                if cur != 'public': out.append('    ' * (ind - 1) + 'public:'); cur = 'public'
                u = s.T.get(ti)
                if u and u.get('name') == f'{cls}::{n}': out += s.define(ti, ind)
                elif n != ANON and ti >= 0x1000 or n != ANON and ti < 0x1000: out.append(f'{pad}typedef {s.decl(ti, n)};')
        if gen: out.append(f"{pad}// compiler generated: {', '.join(gen)}")
        return out

    def define(s, i, ind=0):
        t = s.T[i]; p = '    ' * ind; n = t['name'].split('::')[-1]
        if t['k'] == 'LF_ENUM':
            v = s.fields(i); o = [f"{p}enum {n} {{  // CV {i:#x}"]; e = -1
            for r in v: o.append(f"{p}    {r['name']}{'' if r['v'] == e + 1 else ' = %d' % r['v']},"); e = r['v']
            return o + [p + '};']
        w = {'LF_CLASS': 'class', 'LF_STRUCTURE': 'struct', 'LF_UNION': 'union'}[t['k']]
        b = [f"{ACC[r['attr'] & 3]} {s.T[r['t']]['name']}" for r in s.fields(i) if r['k'] == 'LF_BCLASS']
        return [f"{p}{w} {n}{' : ' + ', '.join(b) if b else ''} {{  // size {t['size']:#x}, CV {i:#x}"] + \
            [x.replace(t['name'] + '::', '') for x in s.body(i, ind + 1)] + [p + '};']

    def refs(s, i, val=True):
        """(name, by_value) of user types that must be complete / declared before type i can be written."""
        if i < 0x1000: return
        t = s.T[i]; k = t['k']
        if k in AGG + ('LF_ENUM',):
            if t['name'].endswith(ANON):
                for r in s.fields(i): yield from s.refs(r['t'], val) if r['k'] == 'LF_MEMBER' else ()
            else: yield t['name'], val or k == 'LF_ENUM'
        elif k in ('LF_MODIFIER', 'LF_ARRAY', 'LF_BITFIELD'): yield from s.refs(t['t'], val)
        elif k == 'LF_POINTER': yield from s.refs(t['t'], False)
        elif k in ('LF_PROCEDURE', 'LF_MFUNCTION'):
            yield from s.refs(t['ret'], False)
            for a in s.T[t['args']]['a']: yield from s.refs(a, False)
    def deps(s, i):
        me = s.T[i]['name']; out = set()
        for k, n, a, ti, vo, r in s.expand(i):
            if ti is None or k == 'M' and a & 0x120: continue
            if k == 'LF_NESTTYPE':
                if s.T.get(ti, {}).get('name', '').startswith(me + '::'): out |= s.deps(ti)
                continue
            for n2, v in s.refs(ti, k in ('LF_MEMBER', 'LF_BCLASS')):
                if v or '::' in n2: out.add(n2.split('::')[0])
        return out - {me.split('::')[0]}


SDK = Path('C:/tools/msvc6_sp5_pp/VC98/INCLUDE')
def sdk_tokens():
    """Identifiers of the VC6 SDK/CRT headers -> first header; separates platform types from engine types."""
    import re
    tok = {}
    for f in sorted(SDK.rglob('*.[hH]')):
        for w in set(re.findall(r'[A-Za-z_]\w+', f.read_text('latin1'))): tok.setdefault(w, f.name)
    if len(tok) < 50000: raise Bad('SDK headers missing')
    return tok
def origin(tok, name):
    n = name.split('::')[0]
    return tok.get(n) or (tok.get(n[:-2]) if n.endswith('__') else None)



ENGINE_TYPEDEFS = ('byte', 's16', 's32', 'u8', 'u16', 'u32')      # also spelled in some SDK header, but used by the engine


def emit_types(cv, T, tok):
    """db/pmd_types.h: engine types in dependency order; platform types are listed by name only."""
    eng = [n for n in T.udt if not origin(tok, n)]; sdk = sorted(n for n in T.udt if origin(tok, n))
    top = [n for n in eng if '::' not in n]; o = []
    td = {r['name']: r['t'] for r in cv.gsym if r['k'] == 'S_UDT' and r['name'] not in T.udt}
    td = {n: t for n, t in td.items() if n in ENGINE_TYPEDEFS or not origin(tok, n) and n not in ('KAFFINITY', 'LONG_PTR', 'ULONG_PTR', 'ssize_t', '_PMFN')}
    o += ['// Prism3D engine types recovered from the CodeView NB11 records of pmd.dll.  Generated by tools/codeview.py; do not edit.',
          '// Names, member order, offsets, access, virtual order and signatures are original (codeview).  CodeView does not keep:',
          '// typedef spelling inside declarations (u8 prints as unsigned char), parameter names, default arguments, inline bodies,',
          '// the position of the second and later overloads of a name, "virtual" on overriding functions declared without it,',
          '// the access of nested types and macros.  Unnamed unions are flattened by CodeView and regrouped here from offsets.  Offsets are relative to the enclosing',
          '// aggregate.  Overrides are marked virtual.', '#ifndef PMD_TYPES_H', '#define PMD_TYPES_H', '#include <windows.h>', '#include <stdarg.h>', '']
    o += [f'// {len(sdk)} platform (Win32/CRT/OLE/RPC) types also present, not repeated: ' + ', '.join(sdk), '']
    fw = [n for n in top if T.T[T.udt[n]]['k'] != 'LF_ENUM']
    kw = {'LF_CLASS': 'class', 'LF_STRUCTURE': 'struct', 'LF_UNION': 'union'}
    fwd = [n for n in T.fwd if not origin(tok, n)]
    o += ['// never defined in this image (forward references only)'] + [f'class {n};' for n in fwd] + ['']
    o += [f"{kw[T.T[T.udt[n]]['k']]} {n};" for n in fw] + ['']
    late = {n: t for n, t in td.items() if any('::' in x for x, _ in T.refs(t))}
    o += [f'typedef {T.decl(t, n)};' for n, t in sorted(td.items()) if n not in late] + ['']
    done, busy = set(), set()
    def put(n):
        if n in done or n not in T.udt or origin(tok, n): return
        if n in busy: raise Bad(f'by-value cycle at {n}')
        busy.add(n)
        for d in sorted(T.deps(T.udt[n]), key=lambda x: T.udt.get(x, 0)): put(d)
        done.add(n); o.extend(T.define(T.udt[n]) + [''])
    for n in sorted(top, key=lambda n: (T.T[T.udt[n]]['k'] != 'LF_ENUM', T.udt[n])): put(n)
    o += [f'typedef {T.decl(t, n)};' for n, t in sorted(late.items())] + ['', '#endif', '']
    return '\n'.join(o), eng, sdk, td


PROC = ('S_GPROC32', 'S_LPROC32')
def H(v): return None if v is None else f'{v:#x}'


def short(n): return n.replace('\\', '/').split('/')[-1]


def functions(cv, co, T):
    """One record per CodeView procedure, joined with COFF/public names, FPO data and line numbers."""
    names = collections.defaultdict(list)
    for x in co.syms:
        if x['cls'] in (2, 3) and x['type'] == 0x20 and x['rva'] is not None: names[x['rva']].append(x['name'])
    fpo = {f['rva']: f for f in co.fpo}; out = []
    for im, root in cv.scopes.items():
        ln = [(a, n, f['name']) for f in cv.src.get(im, {}).get('files', []) for b in f['blocks'] for a, n in b['lines']]
        for r in root:
            if r['k'] not in PROC: continue
            a, e = r['rva'], r['rva'] + r['len']; t = T.T[r['t']]; ar = T.T[t['args']]['a']; f = fpo.get(a)
            v = [k for k in r['kids'] if k['k'] in ('S_BPREL32', 'S_REGREL32', 'S_REGISTER')]
            place = lambda k: REG[k['reg']] if k['k'] == 'S_REGISTER' else (REG[k['reg']] + '%+d' % k['off'] if k['k'] == 'S_REGREL32' else k['off'])
            lim = (4 if f else 8) + sum(max(4, T.size(x) + 3 & ~3) for x in ar if x) + (4096 if 0 in ar else 0)
            par = [k for k in v if k['name'] == 'this' or k['k'] != 'S_REGISTER' and 0 < k['off'] < lim]
            L = sorted((x, n) for x, n, _ in ln if a <= x < e); fl = {short(q) for x, _, q in ln if a <= x < e}
            if len(fl) > 1: raise Bad('function in two files')
            d = dict(rva=H(a), size=r['len'], name=r['name'], mangled=names.get(a), tu=short(cv.modules[im]['name'])[:-4], static=r['k'] == 'S_LPROC32',
                     proto=T.decl(r['t'], r['name']) if t['k'] == 'LF_PROCEDURE' else T.method(r['name'].rsplit('::', 1)[0], r['name'].rsplit('::', 1)[1], 0, r['t'], None)[:-1],
                     call=CALL[t['call']], ret=T.decl(t['ret']), nargs=len(ar), dbg=[r['ds'], r['de']], nofpo=r['flags'] & 1,
                     params=[[k['name'], T.decl(k['t']), place(k)] for k in par], locals=[[k['name'], T.decl(k['t']), place(k)] for k in v if k not in par],
                     labels=[[k['name'], H(k['rva'])] for k in r['kids'] if k['k'] == 'S_LABEL32'],
                     statics=[[k['name'], T.decl(k['t']), H(k['rva'])] for k in r['kids'] if k['k'] in ('S_LDATA32', 'S_GDATA32')],
                     blocks=[k for k in r['kids'] if k['k'] == 'S_BLOCK32'],
                     fpo=f and dict((k, f[k]) for k in ('size', 'locals', 'params', 'prolog', 'regs', 'seh', 'bp', 'frame')),
                     file=fl.pop() if fl else None, lines=[[x - a, n] for x, n in L])
            out.append(d)
    return sorted(out, key=lambda d: int(d['rva'], 16))


def data_syms(cv, T):
    o = []
    for im, root in cv.scopes.items():
        for r in root:
            if r['k'] in ('S_GDATA32', 'S_LDATA32'):
                o.append(dict(rva=H(r['rva']), size=T.size(r['t']), name=r['name'], type=T.decl(r['t'], r['name']), tu=short(cv.modules[im]['name'])[:-4], static=r['k'] == 'S_LDATA32'))
    return sorted(o, key=lambda d: int(d['rva'], 16))


def symbols(m, cv, co):
    """All COFF symbols plus S_PUB32, by (rva, name)."""
    by = {}
    for x in co.syms:
        if x['cls'] in (103, 105): continue
        by[x['rva'] if x['rva'] is not None else -1, x['name']] = dict(rva=H(x['rva']), name=x['name'], src='coff', cls={2: 'extern', 3: 'static'}[x['cls']], sec=x['sec'], fn=x['type'] == 0x20)
        if x['rva'] is None: by[-1, x['name']]['val'] = H(x['val'])
    for r in cv.pub:
        k = (r['rva'] if r['rva'] is not None else -1, r['name'])
        if k in by: by[k]['src'] = 'coff+pub'
        else: by[k] = dict(rva=H(r['rva']), name=r['name'], src='pub', cls='extern', sec=r['seg'], fn=m.in_text(r['rva'] or 0))
    und = undecorate({n for _, n in by}); ex = {a: n for _, a, n in m.exports}
    for (a, n), x in by.items():
        if und[n]: x['und'] = und[n]
        if a in ex and x['cls'] == 'extern': x['export'] = ex[a]
        if n.startswith('??_C@') and a > 0: x['str'] = m.cstr(a)
    return [by[k] for k in sorted(by)]


def vtables(m, cv, co):
    nm = {}
    for x in co.syms:
        if x['rva'] and x['cls'] in (2, 3): nm.setdefault(x['rva'], x['name'])
    al = sorted(nm); o = []
    for a in al:
        if not nm[a].startswith('??_7'): continue
        e = next(b for b in al if b > a); sl = []
        while a + 4 * len(sl) < e and a + 4 * len(sl) in set(m.relocs_in(a, e)): sl.append(m.u32(a + 4 * len(sl)) - m.base)
        o.append(dict(rva=H(a), name=nm[a], slots=[[H(v), nm.get(v)] for v in sl]))
    return o


def types_json(T, tok):
    o = []
    for n, i in sorted(T.udt.items(), key=lambda x: x[1]):
        t = T.T[i]; r = dict(cv=H(i), name=n, kind=t['k'][3:].lower(), origin=origin(tok, n) or 'engine')
        if t['k'] == 'LF_ENUM': r['values'] = [[f['name'], f['v']] for f in T.fields(i)]
        else:
            r.update(size=t['size'], bases=[[T.T[f['t']]['name'], f['off'], ACC[f['attr'] & 3]] for f in T.fields(i) if f['k'] == 'LF_BCLASS'],
                     members=[[H(f['off']), T.size(f['t']), T.decl(f['t'], f['name']), ACC[f['attr'] & 3]] + ([T.T[f['t']]['pos']] if T.T.get(f['t'], {}).get('k') == 'LF_BITFIELD' else [])
                              for f in T.fields(i) if f['k'] == 'LF_MEMBER'],
                     statics=[T.decl(f['t'], f['name']) for f in T.fields(i) if f['k'] == 'LF_STMEMBER'])
            ms = []
            for k, m, a, ti, vo, f in T.expand(i):
                if k != 'M': continue
                l = T.lost.get((n, m, ti)); w = a if l is None else a | 0x10; vo = vo if l is None else l
                ms.append([T.method(n, m, w, ti, None)[:-1], ACC[a & 3], MPROP[w >> 2 & 7], vo // 4 if vo is not None else None, (T.find(n, m, ti) or [None])[0]] + (['generated'] if a & 0x120 else ['inferred'] if l is not None else []))
            r['methods'] = ms; r['vslots'] = len(T.T[t['vshape']]['d']) if t.get('vshape') else 0
        o.append(r)
    return o


def dump_rows(path, head, tables):
    """JSON with one record per line."""
    j = lambda x: json.dumps(x, separators=(',', ':'), ensure_ascii=False)
    p = ['{' + j(head)[1:-1]] + [f'{j(k)}:[\n' + ',\n'.join(j(r) for r in v) + '\n]' for k, v in tables.items()]
    path.write_text(',\n'.join(p) + '}\n', encoding='utf-8', newline='\n'); json.loads(path.read_text('utf-8')); return path.stat().st_size


# ---------------------------------------------------------------------------------------------------- validation
def mangled_methods(T, tok):
    """Compare the methods of every engine class with the mangled p3shared exports (arguments, const, virtual, static)."""
    ex = {n for _, _, n in mod('p3shared').exports if n.startswith('?')}; ok, bad = set(), []; cls = set(); tot = amb = 0
    for n, i in T.udt.items():
        if T.T[i]['k'] == 'LF_ENUM' or origin(tok, n): continue
        cls.add(n)
        for k, m, a, ti, vo, r in T.expand(i):
            if k != 'M' or a & 0x120: continue
            tot += 1; b = T.find(n, m, ti); uc = 'unsigned char' in T.decl(ti)
            if b and b[0] in ex:
                v = a >> 2 & 7 in (1, 4, 5, 6) or (n, m, ti) in T.lost
                if v == b[4]: ok.add(b[0])
                else: bad.append((b[0], a, vo))
            elif not b: amb += uc
    left = collections.Counter(); miss = []
    for (c, m), v in T.bycls.items():
        for x in v:
            if x[0] in ex and x[0] not in ok:
                if c in cls: miss.append(x[0])
                else: left[c or '(free functions)'] += 1
    return ok, bad, miss, left, tot, amb


def field_access(m, T, fs, cls, as_cls=None):
    """Follow this (ecx) through register copies in every method of cls; compare [this + disp] operands with offset and size of a declared member."""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); md.detail = True; X = capstone.x86
    mem = {}
    for r in T.fields(T.udt[as_cls or cls]):
        if r['k'] != 'LF_MEMBER': continue
        t = r['t']; n = T.size(t); b = T.T.get(t, {})
        while b.get('k') == 'LF_ARRAY': t = b['t']; b = T.T.get(t, {})
        e = T.size(t); sub = {4} if b.get('k') in AGG else {e} | ({4} if e == 8 else set())
        for o in range(0, n, 4 if b.get('k') in AGG else e): mem.setdefault(r['off'] + o, set()).update(sub)
        if e == 8: mem.setdefault(r['off'] + 4, set()).add(4)
    ok, bad = 0, []
    for f in fs:
        if not f['name'].startswith(cls + '::'): continue
        a = int(f['rva'], 16); this = {'ecx'}; rows = []
        for i in md.disasm(m.read(a, f['size']), a):
            for o in i.operands:
                if o.type == X.X86_OP_MEM and o.mem.base and i.reg_name(o.mem.base) in this and not o.mem.index and i.mnemonic != 'lea': rows.append((i.address, o.mem.disp, o.size))
            w = {i.reg_name(r) for r in i.regs_access()[1]}; src = i.op_str.split(', ')
            cp = i.mnemonic == 'mov' and len(src) == 2 and src[1] in this and src[0].isalpha()
            this -= {r for r in this if r in w or {'eax': 'al', 'ecx': 'cl', 'edx': 'dl', 'ebx': 'bl'}.get(r) in w}
            if i.mnemonic == 'call': this -= {'eax', 'ecx', 'edx'}
            if cp: this.add(src[0])
        for r in rows:
            if r[2] in mem.get(r[1], ()): ok += 1
            else: bad.append((f['name'], *map(H, r)))
    return ok, bad


def check(m, cv, co, T):
    fs = functions(cv, co, T); P = print; err = 0
    P('subsections', dict(cv.sstn)); P('leaves', dict(cv.leafs)); P('field leaves', dict(cv.fields)); P('symbols', dict(cv.syms))
    g = cv.gaps(); P(f'CodeView bytes {cv.size}: structures {sum(b - a for a, b, _ in cv.used)}, directory alignment filler {sum(b - a for a, b, _ in g)} (max {max(b - a for a, b, _ in g)}), type page filler {cv.typefill}, uninitialised filler runs {len(cv.dirty)}')
    q = []; p = m.text[0]                                                    # extents
    for f in fs:
        a, e = int(f['rva'], 16), int(f['rva'], 16) + f['size']
        if not (m.in_text(a) and e <= m.text[1]) or a < p: err += 1; P('BAD extent', f['name'])
        if a > p: q.append((p, a, 'gap'))
        p = e
        if not 0 <= f['dbg'][0] <= f['dbg'][1] <= f['size']: err += 1; P('BAD debug range', f['name'])
        if f['lines'] and (f['lines'][0][0] != 0 or f['lines'][-1][0] >= f['size']): P('line range', f['name'], f['lines'][0], f['size'])
    q.append((p, m.text[1], 'gap')); pads = 0; rest = []
    for a, e, _ in q:
        b = m.read(a, e - a)
        if set(b) <= {0xcc, 0x90, 0}: pads += e - a
        else: rest.append((a, e))
    crt = [(H(a), sz, cv.modules[i]['name'].split('\\')[-1]) for i, x in cv.modules.items() for a, sz in x['contrib'] if m.in_text(a) and i > 6]
    fb = sum(f['size'] for f in fs)
    P(f".text {m.text[1] - m.text[0]}: {len(fs)} procedures {fb} bytes, padding between {pads}, non-procedure bytes {sum(e - a for a, e in rest)} in {[(H(a), H(e)) for a, e in rest]}; library/thunk contributions {len(crt)} = {sum(x[1] for x in crt)} bytes")
    th = [r for x in cv.scopes.values() for r in x if r['k'] == 'S_THUNK32']; P('S_THUNK32', len(th), 'bytes', sum(r['len'] for r in th))
    un = undecorate({n for f in fs for n in f['mangled'] or []}); mis = []                 # names
    for f in fs:
        ns = f['mangled'] or []
        ok = any(n in (f['name'], '_' + f['name']) or f['name'].split('::')[-1] in (un[n] or '') or n.startswith('_' + f['name'] + '@') for n in ns)
        if not ok: mis.append((f['rva'], f['name'], ns))
    P(f'COFF function name agrees for {len(fs) - len(mis)}/{len(fs)}; disagree {mis}')
    pubs = {(r['rva'], r['name']) for r in cv.pub}; ext = {(x['rva'], x['name']) for x in co.syms if x['cls'] == 2 and x['rva']}
    P(f'S_PUB32 {len(pubs)}, COFF externals {len(ext)}, common {len(pubs & ext)}, only pub {len(pubs - ext)}, only coff {sorted(ext - pubs)[:4]}')
    ex = {a: n for _, a, n in m.exports}; P('exports named like the procedure', sum(ex.get(int(f['rva'], 16)) == f['name'] for f in fs), 'of', len(ex))
    fp = {f['rva']: f for f in co.fpo}; have = {int(f['rva'], 16) for f in fs}
    P('FPO records', len(co.fpo), 'for procedures', sum(a in have for a in fp), 'size mismatches', [(f['name'], f['size'], f['fpo']['size']) for f in fs if f['fpo'] and f['fpo']['size'] != f['size']],
      'procedures without FPO', [f['name'] for f in fs if not f['fpo']], 'frame kinds', dict(collections.Counter((f['fpo']['bp'], f['fpo']['frame']) for f in fs if f['fpo'])))
    P('params: declared == recorded for', sum(f['nargs'] == len([p for p in f['params'] if p[0] != 'this']) for f in fs), 'of', len(fs), [(f['name'], f['nargs'], len(f['params'])) for f in fs if f['nargs'] != len([p for p in f['params'] if p[0] != 'this'])])
    P('params: FPO dword count agrees', sum(f['fpo']['params'] == 4 * f['nargs'] or 'float' in str(f['params']) for f in fs if f['fpo']))
    bad = []                                                                 # struct layout
    for n, i in T.udt.items():
        t = T.T[i]
        if t['k'] == 'LF_ENUM':
            if len(T.fields(i)) != t['n']: bad.append((n, 'enum count'))
            continue
        cnt = sum(r['n'] if r['k'] == 'LF_METHOD' else 1 for r in T.fields(i))
        hi = max([r['off'] + T.size(r['t']) for r in T.fields(i) if r['k'] in ('LF_MEMBER', 'LF_BCLASS')] or [0])
        if cnt != t['n']: bad.append((n, 'count', cnt, t['n']))
        if hi > t['size'] or t['size'] - hi >= 8 and t['size'] > 1: bad.append((n, 'size', hi, t['size']))
    P('aggregates checked', len(T.udt), 'count/size violations', bad, 'lost virtuals recovered', T.lost)
    for f in {f['file'] for f in fs if f['file']}:                            # source order
        l = [(f2['lines'][0][1], f2['name']) for f2 in fs if f2['file'] == f]; P(f'  {f}: {len(l)} functions, address order == source order {l == sorted(l)}, lines {l[0][0]}..{max(f2["lines"][-1][1] for f2 in fs if f2["file"] == f)}')
    ok, no, miss, oth, tot, amb = mangled_methods(T, sdk_tokens())
    P(f'declared engine methods {tot}: {len(ok)} bound to a mangled p3shared export (arguments, const and virtual agree), {len(no)} contradict {no}; exports of these classes without a CodeView method {miss}; bool/unsigned char undecidable in {amb}')
    P('  p3shared exports of classes without definition here:', sum(oth.values()), oth.most_common(60))
    P('  virtual controls:', {k: T.find(*k)[4] if T.find(*k) else None for k in T.lost if k[1]})
    k, bad = field_access(m, T, fs, 'model_inst_t'); P(f'field accesses through this in model_inst_t methods: {k} hit a declared member with the right size, {len(bad)} do not {bad[:6]}')
    k, bad = field_access(m, T, fs, 'model_inst_t', 'entity_base_t'); P(f'  control with the layout of entity_base_t: {k} hits, {len(bad)} misses')
    n = 0                                                                    # negative controls: every corruption must raise or change the result
    lo = lambda t, i=None: next(o for a, b, o, c in cv.dir if SST[a] == t and i in (None, b))
    sc = next(r for r in cv.scopes[4] if r['k'] in PROC)['at']                # end pointer of the first procedure scope of pmd_dll.obj
    for off, what in ((0, 'signature'), (lo('sstAlignSym', 1) + 6, 'symbol kind'), (lo('sstGlobalTypes') + 4, 'type count'), (lo('sstStaticSym') + 4, 'hash size'), (lo('sstAlignSym', 4) + sc + 8, 'scope')):
        d = bytearray(cv.d); d[cv.base + off] ^= 0x41
        try: CodeView(m, bytes(d)); P('  NEGATIVE CONTROL NOT DETECTED', what)
        except (Bad, struct.error, KeyError, IndexError) as e: n += 1
    P('negative controls detected', n, 'of 5; errors', err)
    return fs


def roundtrip(cv, T, eng, mutate=None):
    """Compile db/pmd_types.h with the pinned compiler, link /debugtype:both, parse the result with this reader, compare every engine type."""
    import os, subprocess
    from pelib import Module
    w = ROOT / 'build/workers/CODEVIEW/rt'; w.mkdir(parents=True, exist_ok=True); v = SDK.parent.parent
    h = (ROOT / 'db/pmd_types.h').read_text()
    if mutate:
        if h.count(mutate[0]) != 1: raise Bad(f'mutation anchor {mutate[0]}')
        h = h.replace(*mutate)
    (w / 'rt.h').write_text(h); src = ['#include "rt.h"', 'extern "C" int sink(void *p) { return p != 0; }', 'extern "C" int __stdcall DllMain(void *, unsigned long, void *) { return 1; }']
    src += [f'int use{k}({n} *p) {{ return sink((void *)(p + 1)) + sizeof({n}); }}' for k, n in enumerate(n for n in eng if '::' not in n)]
    (w / 'rt.cpp').write_text('\n'.join(src))
    env = dict(os.environ, PATH=f'{v}/VC98/BIN;{v}/COMMON/MSDEV98/BIN;' + os.environ['PATH'], INCLUDE=f'C:/tools/dx8sdk/include;{SDK}', LIB=f'{v}/VC98/LIB')
    for a in (['CL.EXE', '/nologo', '/c', '/O2', '/G6', '/MD', '/Z7', 'rt.cpp'], ['LINK.EXE', '/nologo', '/dll', '/debug', '/debugtype:both', '/pdb:none', '/opt:noref', '/out:rt.dll', 'rt.obj', 'msvcrt.lib']):
        r = subprocess.run([f'{v}/VC98/BIN/{a[0]}'] + a[1:], cwd=w, env=env, capture_output=True, text=True)
        if r.returncode: return ['does not compile: ' + r.stdout[-1500:]]
    T2 = Types(CodeView(Module(w / 'rt.dll'))); diff = []
    def norm(T, i):
        o = [(T.T[i]['k'], T.T[i].get('size'), T.T[i]['prop'], T.T[i]['n'])]
        for k, n, a, ti, vo, r in T.expand(i):
            if k == 'M': t = T.T[ti]; o.append((k, n, a, T.decl(ti, 'f'), t['call'], T.decl(t['this']) if t.get('this') else None, vo, T.lost.get((T.T[i]['name'], n, ti))))
            elif k == 'LF_VFUNCTAB': o.append((k,))
            else:
                b = ti
                while T.T.get(b, {}).get('k') == 'LF_ARRAY': b = T.T[b]['t']
                o.append((k, n, a, r.get('v'), r.get('off'), T.size(ti) if ti else 0, repr(norm(T, b)) if ti and T.T.get(b, {}).get('name', '').endswith(ANON) else ti and T.decl(ti)))
        return o
    for n in eng:
        if ANON in n: continue
        if n not in T2.udt: diff.append(n + ' missing'); continue
        x, y = norm(T, T.udt[n]), norm(T2, T2.udt[n])
        if x != y: diff.append((n, [(p, q) for p, q in zip(x, y) if p != q][:2] or (len(x), len(y))))
    return diff


# ---------------------------------------------------------------------------------------------------- shared glue in the other modules
def masked(m, a, n):
    """Extent split into literal bytes and 4-byte fields: absolute fields from .reloc, rel32 fields of branches that leave the extent."""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); f = {r - a: ('abs', m.u32(r) - m.base) for r in m.relocs_in(a, a + n)}; end = a
    for i in md.disasm(m.read(a, n), a):
        end = i.address + i.size
        if i.mnemonic in ('call', 'jmp') and i.size == 5 and i.op_str.startswith('0x'):
            t = int(i.op_str, 16)
            if not a <= t < a + n: f[i.address + 1 - a] = ('rel', t)
    if end != a + n: raise Bad(f'disassembly of {a:#x} stops at {end:#x}')
    return f


def glue(m, fs):
    """Whole-extent matches of pmd procedures elsewhere.  Evidence RELOC_NORMALIZED only: literal bytes equal, relocation positions equal,
    alignment padding on both sides.  bound = operands proven equal (same import name or same string)."""
    import re
    from pelib import FIRST_PARTY
    out = []; pats = []
    for f in fs:
        a, n = int(f['rva'], 16), f['size']; fl = masked(m, a, n); b = m.read(a, n); rx = b''; p = 0
        for o in sorted(fl): rx += re.escape(b[p:o]) + b'.{4}'; p = o + 4
        pats.append((f, a, n, fl, re.compile(b'(?=' + rx + re.escape(b[p:]) + b')', re.S), n - 4 * len(fl)))
    def tgt(m, k, v):
        if k == 'rel': return ('fn', v)
        if v in m.imports: return ('imp', m.imports[v][1])
        sec = m.section_of(v); c = m.cstr(v) if sec in ('.data', '.rdata') else ''
        return ('str', c) if len(c) > 2 and c.isprintable() else (sec, v)
    for key in FIRST_PARTY:
        o = mod(key); tx = o.read(o.text[0], o.text[1] - o.text[0])
        for f, a, n, fl, rx, lit in pats:
            if key == 'pmd': continue
            for h in rx.finditer(tx):
                q = o.text[0] + h.start()
                if q & 15 or o.img[q - 1] not in (0x90, 0xcc, 0xc3, 0) and tx[h.start() - 3:h.start() - 2] != b'\xc2': continue
                e = o.read(q + n, -(q + n) & 15)
                if set(e) - {0x90, 0xcc}: continue
                if o.relocs and [r - q for r in o.relocs_in(q, q + n)] != sorted(k for k, v in fl.items() if v[0] == 'abs'): continue
                w = [(tgt(m, *fl[k]), tgt(o, fl[k][0], o.u32(q + k) - o.base if fl[k][0] == 'abs' else (q + k + 4 + o.u32(q + k)) & 0xffffffff)) for k in sorted(fl)]
                eq = sum(x == y for x, y in w if x[0] in ('imp', 'str')); df = [(x[1], y[1]) for x, y in w if x != y and 'str' in (x[0], y[0]) or x != y and x[0] == y[0] == 'imp']
                out.append(dict(module=key, rva=H(q), pmd=f['name'], pmd_rva=f['rva'], size=n, literal=lit, fields=len(w), bound=eq, differs=df[:4], relocs_checked=bool(o.relocs), evidence='RELOC_NORMALIZED'))
    raw = len(out); imp = lambda x: any(p[0] == '?' or q[0] == '?' for p, q in x['differs'] if isinstance(p, str) and isinstance(q, str) and p and q)
    out = [x for x in out if not imp(x) and (x['literal'] >= 16 or x['bound'] and not x['differs'])]      # short bodies match by chance
    glue.rejected = raw - len(out)
    g = collections.OrderedDict()                          # one record per (module, procedure): same = no contradicting operand, shape = other operands
    for x in out:
        r = g.setdefault((x['module'], x['pmd']), dict(module=x['module'], pmd=x['pmd'], pmd_rva=x['pmd_rva'], size=x['size'], literal=x['literal'], fields=x['fields'], bound=0,
                                                       same=[], shape=[], relocs_checked=x['relocs_checked'], evidence='RELOC_NORMALIZED'))
        r['shape' if x['differs'] else 'same'].append(x['rva'])
        if not x['differs']: r['bound'] = max(r['bound'], x['bound'])
    return list(g.values())


# the string is looked up twice and stored in two globals; the second global is named by its .bss position (--bss), an original bug
ALIAS = {'cmd_execute': 'cmd_execute_block'}


def if_loaders(fs):
    """Every '<x>_if_init' style function: ordered (symbol, global slot) lists resolved with GetProcAddress, grouped by function (int3/nop padding)."""
    from pelib import FIRST_PARTY
    import capstone, re
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); out = []
    host = {n for _, _, n in mod('prism3d').exports}
    for key in FIRST_PARTY:
        o = mod(key); gpa = [r for r, (d, n) in o.imports.items() if n == 'GetProcAddress']
        if not gpa: continue
        b = o.img; g = (gpa[0] + o.base).to_bytes(4, 'little'); seen = set()
        for h in re.finditer(re.escape(b'\x8b\x3d' + g) + b'|' + re.escape(b'\xff\x15' + g), b[o.text[0]:o.text[1]]):
            a = o.text[0] + h.start() & ~15
            while a > o.text[0] and b[a - 1] not in (0x90, 0xcc) and b[a - 1] != 0xc3 and b[a - 3] != 0xc2: a -= 16
            if a in seen: continue
            seen.add(a); names, slots, cur, end = [], [], None, a
            for i in md.disasm(o.read(a, 0x3000), a):
                end = i.address + i.size
                if i.mnemonic == 'push' and i.size == 5:
                    c = o.cstr(int(i.op_str, 16) - o.base) if o.base < int(i.op_str, 16) < o.base + o.size else ''
                    if re.fullmatch(r'\w{3,}', c): names.append(c)
                if i.mnemonic == 'mov' and i.op_str.endswith(', eax') and i.op_str.startswith('dword ptr [0x'): slots.append(int(i.op_str[13:-6], 16) - o.base)
                if i.mnemonic in ('ret', 'int3') : break
            if len(names) < 2: continue                      # CRT and one-off GetProcAddress users
            f = next((f['name'] for f in fs if key == 'pmd' and int(f['rva'], 16) == a), None); ok = len(names) == len(slots)
            out.append(dict(module=key, rva=H(a), size=end - a, pmd=f, n=len(names), slots_paired=ok, missing_in_host=[n for n in names if n not in host],
                            fns=[[n, H(v) if ok else None] + ([ALIAS[n]] if n in names[:k] and ok and v != slots[names.index(n)] else []) for k, (n, v) in enumerate(zip(names, slots if ok else names))]))
    ref = {tuple(f[0] for f in x['fns']): x['pmd'] for x in out if x['pmd']}
    for x in out: x['pmd'] = x['pmd'] or ref.get(tuple(f[0] for f in x['fns']))
    return out


# ---------------------------------------------------------------------------------------------------- compile tests
WORK = ROOT / 'build/workers/CODEVIEW/if'


def cl(name, src, *flags):
    """Compile C++ text with the pinned VC6 SP5 + Processor Pack; returns (symbols, sections) of the COFF object."""
    import os, subprocess
    WORK.mkdir(parents=True, exist_ok=True); v = SDK.parent.parent; (WORK / f'{name}.cpp').write_text(src)
    env = dict(os.environ, PATH=f'{v}/VC98/BIN;{v}/COMMON/MSDEV98/BIN;' + os.environ['PATH'], INCLUDE=f'C:/tools/dx8sdk/include;{SDK}')
    r = subprocess.run([f'{v}/VC98/BIN/CL.EXE', '/nologo', '/c', '/MD', *(flags or ('/O2', '/G6')), f'/Fo{name}.obj', f'{name}.cpp'], cwd=WORK, env=env, capture_output=True, text=True)
    if r.returncode: raise Bad(r.stdout[-1500:])
    d = (WORK / f'{name}.obj').read_bytes(); ns, = struct.unpack_from('<H', d, 2); sp, n = struct.unpack_from('<II', d, 8); st = sp + 18 * n; S, i = [], 0
    while i < n:
        r = d[sp + 18 * i:][:18]; v, sec, _, c, na = struct.unpack_from('<IhHBB', r, 8)
        nm = r[:8].rstrip(b'\0') if r[:4] != b'\0' * 4 else d[st + struct.unpack_from('<I', r, 4)[0]:].split(b'\0', 1)[0]
        S += [(nm.decode('latin1'), v, sec, c)] + [None] * na; i += 1 + na
    o = []
    for k in range(ns):
        h = d[20 + 40 * k:][:40]; sz, raw, rl, _, nr = struct.unpack_from('<IIIIH', h, 16)
        o.append((h[:8].rstrip(b'\0').decode(), d[raw:raw + sz] if raw else b'', [struct.unpack_from('<IIH', d, rl + 10 * q) for q in range(nr)]))
    return S, o


def plain(n):
    import re
    return re.sub(r'^\?(\w+)@@.*', r'\1', n) if n[0] == '?' else n[1:]
def bss_order(S, sec): return [plain(n) for v, n in sorted((v, n) for n, v, k, c in filter(None, S) if c == 2 and k > 0 and sec[k - 1][0] == '.bss')]


def loaders_check(ifs, cpp, flags=()):
    """Generate the *_if.cpp source of every module from (string, global) pairs, compile, compare whole extents: literal bytes, relocation
    positions, string contents, the GetProcAddress import and the global slot of each store."""
    tot = collections.Counter()
    for key in dict.fromkeys(x['module'] for x in ifs):
        o = mod(key); L = sorted((x for x in ifs if x['module'] == key), key=lambda x: int(x['rva'], 16)); src = ['#include <windows.h>', '']; slot = {}
        for k, x in enumerate(L):
            pr = [(f[0], f[2] if len(f) > 2 else f[0]) for f in x['fns']]; slot.update((f[-1] if len(f) > 2 else f[0], int(f[1], 16)) for f in x['fns'])
            src += [f'void (*{v})();' if v in cpp else f'extern "C" {{ void (*{v})(); }}' for v in dict.fromkeys(v for _, v in pr)]
            src += ['', f'void if{k}(void *handle)', '{'] + [f'    {v} = (void (*)())GetProcAddress((HMODULE)handle, "{n}");' for n, v in pr] + ['}', '']
        S, sec = cl(key, '\n'.join(src), *flags); bad = []
        for k, x in enumerate(L):
            t = next(q for q in S if q and q[0].startswith(f'?if{k}@@')); b = bytearray(sec[t[2] - 1][1][t[1]:]); a, n = int(x['rva'], 16), x['size']; q = bytearray(o.read(a, n)); why = []
            rel = [(f - t[1], S[i]) for f, i, _ in sec[t[2] - 1][2] if t[1] <= f < t[1] + n]
            for f, y in rel:
                v = o.u32(a + f) - o.base; b[f:f + 4] = q[f:f + 4] = bytes(4)
                ok = o.imports.get(v, ('', ''))[1] == 'GetProcAddress' if y[0].startswith('__imp_') else o.cstr(v) == sec[y[2] - 1][1][y[1]:].split(b'\0')[0].decode() if y[3] == 2 and y[0].startswith('??_C@') else y[3] == 2 and slot.get(plain(y[0])) == v
                if not ok: why.append(y[0])
            if o.relocs and [f for f, _ in rel] != [r - a for r in o.relocs_in(a, a + n)]: why.append('relocation positions')
            if b[:n] != q or why: bad.append((x['rva'], why[:2]))
            else: tot['functions'] += 1; tot['bytes'] += n
            tot['all'] += 1
        w = bss_order(S, sec); up = sum(slot[p] < slot[q] for p, q in zip(w, w[1:]))
        print(f"{key:10} loaders {len(L) - len(bad)}/{len(L)} {bad or ''} globals {len(w)}, .bss neighbours in the original order {up}/{len(w) - 1}")
    print('matched', dict(tot), 'flags', flags or ('/O2', '/G6'))


def bss_test(ifs, key, cand):
    """VC6 orders uninitialised globals of a translation unit by a hash of the name (ties: first declaration).  Show where candidate names fall
    among the known interface globals of a module; compare with the neighbours of the unknown slot."""
    L = [f[-1] if len(f) > 2 else f[0] for x in ifs if x['module'] == key for f in x['fns']]
    w = bss_order(*cl('bss', '\n'.join(f'extern "C" {{ void (*{n})(); }}' for n in dict.fromkeys(L + cand))))
    sl = {f[-1] if len(f) > 2 else f[0]: f[1] for x in ifs if x['module'] == key for f in x['fns']}
    for c in cand:
        i = w.index(c); print(c, 'after', [(n, sl.get(n)) for n in w[max(0, i - 3):i]], 'before', [(n, sl.get(n)) for n in w[i + 1:i + 4]])


def main():
    m = mod('pmd'); cv = CodeView(m); co = Coff(m); T = Types(cv); tok = sdk_tokens(); a = sys.argv[1:]
    from pelib import FIRST_PARTY
    T.mangled([n for k in FIRST_PARTY for n in [x[2] for x in mod(k).exports] + [x[1] for x in mod(k).imports.values()]] + [x['name'] for x in co.syms if x['cls'] == 2])
    h, eng, sdk, td = emit_types(cv, T, tok)
    if '--check' in a: return check(m, cv, co, T)
    if '--roundtrip' in a:
        d = roundtrip(cv, T, eng); print(f'round trip: {len(eng) - len(d)}/{len(eng)} engine types identical', d)
        for x in (('short prio;', 'int prio;'), ('virtual void set_delta_external(', 'void set_delta_external('), ('ET_BOOL,', 'ET_BOOL = 7,')):
            print('negative control', x, 'differences:', len(roundtrip(cv, T, eng, x)))
        return
    if '--lines' in a:
        for f in functions(cv, co, T): print(f['rva'], f['size'], f['tu'], f['file'], (f['lines'] or [[0, None]])[0][1], (f['lines'] or [[0, None]])[-1][1], f['proto'], sep='\t')
        return
    if '--dump' in a:
        def w(r, d=0):
            for x in r: print(' ' * d, x['k'], {k: (H(v) if k in ('t', 'rva') else v) for k, v in x.items() if k not in ('kids', 'k')}); w(x.get('kids', []), d + 2)
        for i in sorted(cv.scopes): print('== module', i, cv.modules[i]['name']); w(cv.scopes[i])
        return
    (ROOT / 'db').mkdir(exist_ok=True); (ROOT / 'db/pmd_types.h').write_text(h, newline='\n')
    fs, ds = functions(cv, co, T), data_syms(cv, T)
    if '--loaders' in a:
        cpp = {plain(x['name']) for x in co.syms if x['cls'] == 2 and x['name'].startswith('?') and '@@3' in x['name']}; ifs = if_loaders(fs)
        loaders_check(ifs, cpp); return loaders_check([x for x in ifs if x['module'] == 'pmd'], cpp, ('/O1', '/G6'))
    if '--bss' in a: return bss_test(if_loaders(fs), a[1], a[2:])
    if '--glue' in a:
        for x in glue(m, fs): print(*[x[k] for k in ('module', 'pmd', 'size', 'literal', 'fields', 'bound')], len(x['same']), x['same'][:3], 'other operands:', len(x['shape']), x['shape'][:3], sep='\t')
        print('rejected as too short or contradicting an import:', glue.rejected)
        for x in if_loaders(fs): print(x['module'], x['rva'], x['size'], x['pmd'], x['n'], x['slots_paired'], x['fns'][0], x['fns'][-1][0], 'not exported by host:', *x['missing_in_host'], sep='\t')
        return
    comp = [dict(module=i, name=cv.modules[i]['name'], lib=cv.libs[cv.modules[i]['lib']] or None, obj=next((r['name'] for r in cv.scopes.get(i, []) if r['k'] == 'S_OBJNAME'), None),
                 compile=next(({k: v for k, v in r.items() if k not in ('k', 'at', 'args')} for r in cv.scopes.get(i, []) if r['k'].startswith('S_COMPILE')), None),
                 contrib=[[H(x), n, m.section_of(x)] for x, n in cv.modules[i]['contrib']] if i > 6 or len(cv.modules[i]['contrib']) < 20 else len(cv.modules[i]['contrib']),
                 files=[f['name'] for f in cv.src.get(i, {}).get('files', [])]) for i in sorted(cv.modules)]
    head = dict(generator='tools/codeview.py', module='pmd', sha256=m.sha256, format='NB11', output=co.misc, evidence='codeview',
                notes='params/locals: [name, type, place]; integer place = offset from the return address slot (first argument 4) for FPO frames; lines: [offset in function, source line]; members: [offset, size, declaration, access, bitpos?]; interfaces.fns: [symbol passed to GetProcAddress, slot of the global, global name if different (bss order)]; methods: [declaration, access, property, vtable slot, mangled name if exported/imported by a first-party module (else inline, pure or private to an EXE/DLL), note?]')
    n1 = dump_rows(ROOT / 'db/pmd_codeview.json', head, dict(modules=comp, functions=fs, data=ds, vtables=vtables(m, cv, co), types=types_json(T, tok), glue=glue(m, fs), interfaces=if_loaders(fs),
                   typedefs=[dict(name=n, type=T.decl(t, n), origin=origin(tok, n) or 'engine') for n, t in sorted({r['name']: r['t'] for r in cv.gsym if r['k'] == 'S_UDT' and r['name'] not in T.udt}.items())]))
    sy = symbols(m, cv, co)
    n2 = dump_rows(ROOT / 'db/pmd_symbols.json', dict(generator='tools/codeview.py', module='pmd', sha256=m.sha256), dict(symbols=sy))
    print(f'{len(fs)} functions, {len(ds)} data, {len(eng)} engine + {len(sdk)} platform types, {len(sy)} symbols; {n1} + {n2} + {len(h)} bytes')


if __name__ == '__main__': main()

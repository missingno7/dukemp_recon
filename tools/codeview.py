"""Strict NB11 (CodeView 5, 32-bit type indices) + COFF symbol/line/FPO reader for pmd.dll, the only module with debug info.

  python -I tools/codeview.py            write db/pmd_codeview.json, db/pmd_symbols.json, db/pmd_types.h
  python -I tools/codeview.py --check    validation report (extents, coverage, names, struct layout, byte accounting, negatives)
  python -I tools/codeview.py --dump     human readable symbol/scope dump on stdout (redirect below build/)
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
        if len(rest) > 3 or any(c.d[i] for i in rest): raise Bad(f'fileindex rest {len(rest)}')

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
        va = [0] + [x.VirtualAddress for x in m.pe.sections]
        s.syms, s.lines, i = [], [], 0
        while i < ns:
            r = d[b + os_ + 18 * i:][:18]; v, sec, ty, cl, na = struct.unpack_from('<IhHBB', r, 8)
            nm = r[:8].rstrip(b'\0') if r[:4] != b'\0' * 4 else d[st + struct.unpack_from('<I', r, 4)[0]:].split(b'\0', 1)[0]
            aux = [d[b + os_ + 18 * (i + 1 + k):][:18] for k in range(na)]
            if cl == 103: nm = b''.join(aux).rstrip(b'\0')
            s.syms.append(dict(i=i, name=nm.decode('latin1'), sec=sec, rva=va[sec] + v if sec > 0 else None, val=v, type=ty, cls=cl, aux=aux)); i += 1 + na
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


class Types:
    def __init__(s, cv):
        s.T = cv.types; s.udt = {}
        for i, t in s.T.items():
            if t['k'] in AGG + ('LF_ENUM',) and not t['prop'] & 0x80 and ANON not in t['name']:
                if t['name'] in s.udt: raise Bad(f"duplicate definition {t['name']}")
                s.udt[t['name']] = i
        s.fwd = sorted({t['name'] for t in s.T.values() if t['k'] in AGG and t['prop'] & 0x80} - set(s.udt))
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
            q = ('const ' if t['attr'] & 1 else '') + ('volatile ' if t['attr'] & 2 else ''); return q + s.decl(t['t'], n)
        if k == 'LF_POINTER':
            q = ('const ' if t['attr'] >> 10 & 1 else '') + ('volatile ' if t['attr'] >> 9 & 1 else '')
            o = {0: '*', 1: '&'}.get(t['mode']) or s.T[t['cls']]['name'] + '::*'; n = (o + q + n).rstrip(); u = s.T.get(t['t'], {})
            c = CALL[u['call']] + ' ' if u.get('k') in ('LF_PROCEDURE', 'LF_MFUNCTION') and u['call'] not in (0, 0xb) else ''
            return s.decl(t['t'], f'({c}{n})' if u.get('k') in ('LF_PROCEDURE', 'LF_MFUNCTION', 'LF_ARRAY') else n)
        if k == 'LF_ARRAY':
            z = s.size(t['t']); return s.decl(t['t'], f"{n}[{t['size'] // z if z else 0}]")
        if k in ('LF_PROCEDURE', 'LF_MFUNCTION'): return s.decl(t['ret'], f"{n}({s.args(t['args'])})")
        if k in AGG + ('LF_ENUM',): return (t['name'] + ' ' + n).rstrip()
        if k == 'LF_BITFIELD': return s.decl(t['t'], n) + f" : {t['len']}"
        if k == 'LF_VTSHAPE': return ('void ' + n).rstrip()
        raise Bad(f'decl {k}')

    def method(s, cls, m, a, ti, vo):
        """One method declaration.  a = attribute word, vo = vtable byte offset of an introducing virtual."""
        t = s.T[ti]; p = a >> 2 & 7; ct = cls.split('::')[-1]; n = m
        con = ''
        if t['k'] == 'LF_MFUNCTION' and t['this'] >= 0x1000:
            u = s.T[s.T[t['this']]['t']]; con = ' const' if u['k'] == 'LF_MODIFIER' and u['attr'] & 1 else ''
        call = '' if t['call'] == (0 if p == 2 or t['k'] == 'LF_PROCEDURE' or 0 in s.T[t['args']]['a'] else 0xb) else CALL[t['call']] + ' '
        body = f"{call}{n}({s.args(t['args'])}){con}"
        noret = m in (ct, '~' + ct) or (m.startswith('operator ') and not m.startswith(('operator new', 'operator delete')))
        r = body if noret else s.decl(t['ret'], body)
        return ('static ' if p == 2 else 'virtual ' if p in (1, 4, 5, 6) else '') + r + (' = 0' if p in (5, 6) else '') + ';' + \
            (f'  // vslot {vo // 4}' if vo is not None else '')

    def fields(s, i):
        t = s.T[s.res(i)]; return s.T[t['f']]['m'] if t.get('f') else []

    def expand(s, i):
        """Flatten LF_METHOD lists: yields (kind, name, attr, type, voff, record)."""
        for r in s.fields(i):
            if r['k'] == 'LF_METHOD':
                for a, ti, vo in s.T[r['ml']]['m']: yield 'M', r['name'], a, ti, vo, r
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
            elif k == 'M': out.append(pad + s.method(cls, n, a, ti, vo))
            elif k == 'LF_NESTTYPE':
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
        return [f"{p}{w} {n}{' : ' + ', '.join(b) if b else ''} {{  // size {t['size']:#x}, CV {i:#x}"] + s.body(i, ind + 1) + [p + '};']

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


if __name__ == '__main__': pass

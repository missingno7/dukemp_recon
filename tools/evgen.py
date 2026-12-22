"""Mechanical recovery of the entity property records (static evalue_def_t X::evd_*) of duke_base.

  python -I tools/evgen.py            write src/duke_base/evalues/<class>.cpp, config/units.json entries, bindings in config/symbols.json
  python -I tools/evgen.py --stats    only report

Each record is read out of the original: static .data plus the stores of its initialiser. The class is the one whose virtual
get_evalue_root() returns the last record of the chain (vtable slot 0); its name is the registered/classname string plus the suffix _e, which every exported entity class carries (suffix: ours).
Naming rule evd_<property>: 37 of 37 readable exported records of p3shared follow it.
"""
import json, struct, sys
from collections import Counter
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from match import census, referers
from odis import MD
import capstone.x86 as X   # noqa: odis sets the path
from pelib import ROOT, mod

ET = 'STRUCT BASIC BOOL INT UNSIGNED U32 REAL POINT ANGLEPOINT WAYPOINT WAYROT STRING RECT SOUND COLOR ENUM MUSIC PMD PSM SHADER FILE SKIN SKMOD DENUM'.split()
CT = {2: 'bool', 3: 'int', 5: 'uint', 6: 'float', 7: 'vec3_t', 8: 'vec3_t', 12: 'rect_t', 14: 'vec4_t', 15: 'int', 23: 'int'}
OPS = {'bool': 'ME_BOOL', 'int': 'ME_INT', 'u32': 'ME_U32', 'real': 'ME_REAL', 'point': 'ME_POINT', 'rect': 'ME_RECT', 'string': 'ME_STRING', 'dstring': 'ME_DSTRING'}
M = mod('duke_base'); F = census()['duke_base']


def run(r, n):
    """Stores of a straight-line initialiser: address -> value | ('imp', name) | ('mem', rva); None if it does anything else."""
    reg, st = {}, {}
    for i in MD.disasm(M.read(r, n), r):
        o = i.operands
        if i.mnemonic == 'mov' and o[0].type == X.X86_OP_REG and o[1].type == X.X86_OP_MEM:
            if o[1].mem.base: return None
            a = o[1].mem.disp - M.base; reg[o[0].reg] = st.get(a, ('imp', M.imports[a][1]) if a in M.imports else ('mem', a))
        elif i.mnemonic == 'mov' and o[0].type == X.X86_OP_REG and o[1].type == X.X86_OP_IMM: reg[o[0].reg] = o[1].imm & 0xffffffff
        elif i.mnemonic == 'mov' and o[0].type == X.X86_OP_MEM and not o[0].mem.base:
            v = reg.get(o[1].reg) if o[1].type == X.X86_OP_REG else o[1].imm & 0xffffffff
            if v is None: return None
            st[o[0].mem.disp - M.base] = v
        elif i.mnemonic == 'or' and o[1].type == X.X86_OP_IMM and o[1].imm & 0xffffffff == 0xffffffff: reg[o[0].reg] = 0xffffffff
        elif i.mnemonic == 'xor' and o[0].reg == o[1].reg: reg[o[0].reg] = 0
        elif i.mnemonic == 'ret': return st
        else: return None
    return st


def collect():
    rec, vals = {}, {}
    for r, f in sorted(F.items()):
        if f['kind'] != 'static_init_body': continue
        st = run(r, f['size'])
        if st is None: continue
        g = [a - 0x30 for a, v in st.items() if isinstance(v, tuple) and v[0] == 'imp' and v[1].startswith('?me_') and '_get@@' in v[1]]
        inv = [a for a, v in st.items() if isinstance(v, tuple) and v[1] == '?me_invalid_call@@YAXXZ']
        if inv: g = [min(inv) - 0x30]
        if len(g) == 1:
            b = g[0]; w = [st.get(b + 4 * k, M.u32(b + 4 * k)) for k in range(23)]
            rec[b] = dict(rva=b, init=r, w=w, dyn=min(k for k in range(23) if b + 4 * k in st))
        else:
            for a, v in st.items(): vals[a] = v
    return rec, vals


def owners():
    """last record -> class (db/classes.json: get_evalue_root() read from vtable slot 0); the owner is the class whose base has another root"""
    rows = {r['id']: r for r in json.loads((ROOT / 'db/classes.json').read_text())['rows']}; out = {}
    for r in rows.values():
        e = r.get('evalue_root')
        if not e or not e.startswith('duke_base:'): continue
        b = rows.get(r['base'])
        if b is None or b.get('evalue_root') != e: out.setdefault(int(e[10:], 16), []).append(r['name'] or 'class_' + r['id'][12:])
    return out


def flt(u):
    v = struct.unpack('<f', struct.pack('<I', u))[0]
    for p in range(1, 10):
        s = f'{v:.{p}g}'
        if struct.pack('<f', float(s)) == struct.pack('<I', u): break
    s = repr(float(s)); return s + 'f'


def cstring(b): return '"' + ''.join(chr(c) if 32 <= c < 127 and c not in (34, 92) else '\\' + (chr(c) if c in (34, 92) else {10: 'n', 9: 't', 13: 'r'}.get(c, f'{c:03o}')) for c in b.encode('latin1')) + '"'


def isptr(v): return isinstance(v, int) and M.section_of(v - M.base) in ('.data', '.rdata')


def chains(rec):
    own = owners(); nxt = {b: (d['w'][0] - M.base if isinstance(d['w'][0], int) and d['w'][0] else d['w'][0]) for b, d in rec.items()}
    out = []; done = set()
    pointed = {n for b, n in nxt.items() if isinstance(n, int) and rec[b]['dyn'] > 0}
    for last in sorted(rec):
        if last in pointed: continue                                              # not the end of its class's chain
        c, b = [], last
        while True:
            c.append(b); done.add(b)
            if rec[b]['dyn'] == 0 or nxt[b] not in rec: break
            b = nxt[b]
        out.append((last, c[::-1], nxt[b], sorted(own.get(last, []))))
    use = Counter(b for _, c, _, _ in out for b in c); res, base = [], {}                 # a prefix shared by several chains is the property list of a common base class
    for last, c, p, n in out:
        k = sum(use[b] > 1 for b in c)
        if k and k < len(c):
            assert all(use[b] > 1 for b in c[:k]); base[c[k - 1]] = (c[k - 1], c[:k], p, sorted(own.get(c[k - 1], []))); c, p = c[k:], c[k - 1]
        res.append((last, c, p, n))
    res += base.values(); assert max(Counter(b for _, c, _, _ in res for b in c).values()) == 1
    return sorted(res, key=lambda x: x[0]), set(rec) - done


def emit(last, chain, parent, names, rec, vals, cls_of):
    cls = cls_of[last]; D, sym, E = {}, {}, {}
    if isinstance(parent, tuple):
        n = parent[1]; pf, pc = n[1:].split('@')[:2]; pdecl = f'class {pc} {{ public: P3SHARED static evalue_def_t {pf}; static evalue_def_t *last_evalue_def() {{ return &{pf}; }} }};'
    elif parent in rec:
        pc = cls_of[parent]; pf = 'evd_' + name(rec[parent]); pdecl = f'class {pc} {{ public: static evalue_def_t {pf}; static evalue_def_t *last_evalue_def() {{ return &{pf}; }} }};'
    else: pc = pdecl = None
    ev = lambda b: 'evd_' + name(rec[b])
    body = []
    for b in chain:
        w = rec[b]['w']; t = w[4]; ops = 'ME_GROUP' if t == 0 else OPS[w[12][1][4:].split('_get')[0]]; p = name(rec[b])
        if rec[b]['dyn'] == 0: nx = f'{pc}::last_evalue_def()'
        elif w[0] == 0: nx = '0'
        elif w[0] - M.base == parent: nx = f'&{pc}::{ev(parent)}'
        else: nx = f'&{cls}::{ev(w[0] - M.base)}'
        d = w[3]
        if d == 0: df = '0'
        elif isinstance(d, tuple) and d[0] == 'mem':
            v = f'def_{p}'; D.setdefault(d[1], f'static const char *{v} = {cstring(M.cstr(M.u32(d[1]) - M.base))};'); df = v
        elif isinstance(d, tuple): raise ValueError(f'default {d}')
        elif t not in CT: df = cstring(M.cstr(d - M.base))
        else:
            a = d - M.base; ty = CT[t]; v = f'def_{p}'
            if a in sym: v = sym[a]
            else:
                while v in sym.values(): v += '_'
                sym[a] = v; con = 'const ' if M.section_of(a) == '.rdata' else ''
                if ty in ('vec3_t', 'vec4_t', 'rect_t'):
                    n = 3 if ty == 'vec3_t' else 4; q = [vals.get(a + 4 * k) for k in range(n)]
                    if None in q or any(isinstance(z, tuple) for z in q): raise ValueError(f'{ty} default of {p} not initialised by constants')
                    D[a] = f'static {con}{ty} {v}({", ".join(map(flt, q))});'
                else:
                    u = M.u32(a); D[a] = f'static {con}{ty} {v} = ' + {'bool': ('true' if u & 255 else 'false'), 'float': flt(u)}.get(ty, str(u if ty == 'uint' else struct.unpack('<i', struct.pack('<I', u))[0])) + ';'
            df = '&' + v
        x = w[22]; ex = '0'
        if x:
            a = x - M.base
            if t == 15:
                e = f'enum_{p}'
                if a not in sym:
                    k, items = a, []
                    while M.u32(k): items.append(f'{cstring(M.cstr(M.u32(k) - M.base))}, (const char *){M.u32(k + 4)}'); k += 8
                    sym[a] = e; con = ' const' if M.section_of(a) == '.rdata' else ''
                    D[a] = f'static const char *{con.strip()}{" " if con else ""}{e}[] = {{ {", ".join(items)}, 0 }};'
                ex = f'(void *){sym[a]}'
            elif t == 23: D[a] = f'extern const char **denum_{p}(void *);'; ex = f'(void *)denum_{p}'; E[f'?denum_{p}@@YAPAPBDPAX@Z'] = a
            else: ex = '(void *)' + cstring(M.cstr(a))
        s = lambda v: str(struct.unpack('<i', struct.pack('<I', v))[0])
        size = {4: 'sizeof(int)', 12: 'sizeof(vec3_t)'}.get(w[6], str(w[6])) if t in (3, 15, 7, 8) else str(w[6])
        body.append(f'evalue_def_t {cls}::{ev(b)} = {{ {nx}, "{p}", 0, {df}, ET_{ET[t]}, {w[5]:#x}, {size}, {s(w[7])}, {w[8]:#x}, {s(w[9]) if w[9] == 0xffffffff else hex(w[9])}, {s(w[10]) if w[10] == 0xffffffff else hex(w[10])}, 0, {ops}, {ex} }};')
    H = [f'// Property records of {cls}. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.',
         '#include "entity/evalue.h"', '#include "p3math.h"' if any('vec3_t' in x or 'vec4_t' in x or 'rect_t' in x for x in D.values()) or 'sizeof(vec3_t)' in ''.join(body) else '', '']
    if pdecl: H.append(pdecl)
    H.append(f'class {cls}{" : public " + pc if pc else ""} {{ public: static evalue_def_t {", ".join(ev(b) for b in chain)}; }};')
    return cls, '\n'.join([x for x in H if x != ''] + [''] + [D[k] for k in sorted(D)] + [''] + body) + '\n', {**{f'?{ev(b)}@{cls}@@2Uevalue_def_t@@A': b for b in chain}, **E}


def name(d): return M.cstr(d['w'][1] - M.base)


def main(a):
    rec, vals = collect(); ch, lost = chains(rec)
    print(f'records {len(rec)}, chains {len(ch)}, named classes {sum(bool(c[3]) for c in ch)}, in no chain {len(lost)}')
    cls_of = {}
    for last, c, p, n in ch:
        for b in c: cls_of[b] = (n[0] + '_e' if n[0][:6] != 'class_' else n[0]) if n else f'class_{last:x}'
    dup = [k for k, v in Counter(cls_of[x[0]] for x in ch).items() if v > 1]
    for last, c, p, n in ch:
        if cls_of[last] in dup: cls_of.update({b: f'{cls_of[last]}_{last:x}' for b in c})
    if '--stats' in a:
        for last, c, p, n in ch: print(f'{last:#x} {len(c):3} {n} parent {p if isinstance(p, tuple) else hex(p)}')
        return
    out = ROOT / 'src/duke_base/evalues'; units = json.loads((ROOT / 'config/units.json').read_text())['units']
    units = [u for u in units if '/evalues/' not in u['src']]; sf = ROOT / 'config/symbols.json'; S = json.loads(sf.read_text()) if sf.exists() else {}
    S['duke_base'] = {k: v for k, v in S.get('duke_base', {}).items() if not v['evidence'].startswith('record name string')}
    for f in out.glob('*.cpp'): f.unlink()
    n = 0
    for last, c, p, nm in ch:
        try: cls, text, syms = emit(last, c, p, nm, rec, vals, cls_of)
        except (ValueError, KeyError, UnicodeError) as e: print('skipped', hex(last), nm, repr(e)); continue
        for k, r in syms.items(): S.setdefault('duke_base', {})[k] = {'rva': hex(r), 'evidence': 'record name string; class by get_evalue_root() and registration' if nm else 'record name string; class unnamed'}
        if (ROOT / f'src/duke_base/classes/{cls}.cpp').exists(): continue            # the class file (tools/classgen.py) owns these records
        (out / f'{cls}.cpp').write_text(text, encoding='ascii', newline='\n'); units.append({'module': 'duke_base', 'src': f'src/duke_base/evalues/{cls}.cpp'}); n += len(c)
    (ROOT / 'config/units.json').write_text('{"units": [\n' + ',\n'.join(json.dumps(u) for u in units) + '\n]}\n')
    sf.write_text(json.dumps(S, indent=0, sort_keys=True) + '\n'); print('written', n, 'records')


if __name__ == '__main__':
    if any(x.startswith('-') and x != '--stats' for x in sys.argv[1:]): raise SystemExit(__doc__)
    main(sys.argv[1:])

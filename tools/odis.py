"""Annotated disassembly: python -I tools/odis.py MODULE RVA|NAME [SIZE] [-b]   (-b: instruction bytes; diagnostic only)

Names: exports, imports, debug symbols of pmd, bindings in config/, accepted functions. Whether a name is original or ours is not shown here."""
import json, sys, re, functools, struct
sys.path.insert(0, __file__.rsplit('\\', 1)[0].rsplit('/', 1)[0])
from pelib import *
import capstone
MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); MD.detail = True


@functools.lru_cache(None)
def names(key):
    m = mod(key); d = {}
    p = ROOT / 'db/symbols.json'
    if p.exists():
        for k, v in json.loads(p.read_text()).get(key, {}).items(): d[int(k, 16)] = v
    for o, r, n in m.exports: d.setdefault(r, n)
    for s, (dll, n) in m.imports.items(): d[s] = '__imp_' + n
    import match                                                # late: match.py uses this file
    for n, (r, _) in match.known(key).items(): d.setdefault(r, n)
    for k, v in json.loads((ROOT / 'config/accepted.json').read_text()).items():
        if k.split(':')[0] == key: d.setdefault(int(k.split(':')[1], 16), v['name'])
    return d


@functools.lru_cache(None)
def short(n):
    """readable form of a decorated name"""
    from demangle import decl
    p, n = ('imp ', n[6:]) if n.startswith('__imp_') else ('', n)
    try: t = decl(n) or n
    except Exception: t = n
    return p + re.sub(r'\b(public|private|protected): ?|\b(virtual|static|__cdecl|__thiscall|class|struct|enum) ', '', str(t))


def label(m, va, d):
    r = va - m.base
    if r in d: return short(d[r])
    if m.section_of(r) in ('.rdata', '.data') and 0 < r < m.size:
        s = m.img[r:r + 60].split(b'\0')[0]
        if len(s) > 3 and all(9 <= c < 127 for c in s): return repr(s.decode())
        return f"{m.section_of(r)}:{r:#x}=" + f"{struct.unpack_from('<f', m.img, r)[0]:.6g}f" if r + 4 <= m.size else ''


def dis(m, rva, size, raw=True):
    d = names(m.key); out = []
    for i in MD.disasm(m.read(rva, size), rva):
        note = []
        for op in i.operands:
            v = None
            if op.type == capstone.x86.X86_OP_IMM: v = op.imm if i.group(capstone.CS_GRP_CALL) or i.group(capstone.CS_GRP_JUMP) else op.imm - m.base
            elif op.type == capstone.x86.X86_OP_MEM and op.mem.disp > 0x1000: v = op.mem.disp - m.base
            if v and 0x1000 <= v < m.size:
                l = label(m, v + m.base, d)
                if l: note.append(l)
        out.append((f"{i.address:06x} {i.bytes.hex():<22} {i.mnemonic} {i.op_str}" if raw else f"{i.address:05x} {i.mnemonic} {i.op_str}".replace('dword ptr ', '').replace(' ptr', '')) + (f"   ; {' '.join(note)}" if note else ''))
        if not size: break
    return out


def find(m, q):
    if re.fullmatch('0x[0-9a-fA-F]+', q): return int(q, 16)
    for r, n in names(m.key).items():
        if n == q: return r
    c = [(r, n) for r, n in names(m.key).items() if q in n and m.in_text(r)]
    if len(c) == 1: return c[0][0]
    raise SystemExit('\n'.join(f'{r:#x} {n}' for r, n in c[:40]) or 'no such symbol')


def guess_size(m, rva):  # up to the next export/padding boundary: diagnostic default only
    e = rva
    for i in MD.disasm(m.read(rva, 0x4000), rva):
        e = i.address + i.size
        if i.mnemonic in ('ret', 'jmp') and (e % 16 == 0 or m.img[e] in (0x90, 0xCC)): break
    return e - rva


if __name__ == '__main__':
    a = [x for x in sys.argv[1:] if x != '-b']; m = mod(a[0]); r = find(m, a[1])
    import match
    print('\n'.join(dis(m, r, int(a[2], 0) if len(a) > 2 else match.extents(m.key).get(r) or guess_size(m, r), '-b' in sys.argv)))

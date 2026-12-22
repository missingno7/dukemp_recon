"""Annotated disassembly: python -I tools/odis.py MODULE RVA|NAME [SIZE]   (names from exports and pmd COFF symbols; diagnostic only)"""
import sys, re, functools, struct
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
    return d


def label(m, va, d):
    r = va - m.base
    if r in d: return d[r]
    if m.section_of(r) in ('.rdata', '.data') and 0 < r < m.size:
        s = m.img[r:r + 60].split(b'\0')[0]
        if len(s) > 3 and all(9 <= c < 127 for c in s): return repr(s.decode())
        return f"{m.section_of(r)}:{r:#x}=" + f"{struct.unpack_from('<f', m.img, r)[0]:.6g}f" if r + 4 <= m.size else ''


def dis(m, rva, size):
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
        out.append(f"{i.address:06x} {i.bytes.hex():<22} {i.mnemonic} {i.op_str}" + (f"   ; {' '.join(note)}" if note else ''))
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
    m = mod(sys.argv[1]); r = find(m, sys.argv[2]); print('\n'.join(dis(m, r, int(sys.argv[3], 0) if len(sys.argv) > 3 else guess_size(m, r))))

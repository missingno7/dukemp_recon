"""Does the search see what the gate sees? An unchanged function must give the same code through every tool that compiles candidates and through the ordinary build of its unit.

  python -I tools/consistent.py [-n 36] [--seed 1] [--jobs 6] [-v] [MODULE:RVA ...]        about 25 seconds; exit code 1 on any difference; part of tools/publish.py

Accepted functions are taken out of their unit, in a scratch copy of src/ and config/, and handed over as a file with only the function, as drafts of open functions are. (With the function still
in the unit every tool replaces it there and the fault below cannot show.) One function of each unit. Compared with the object of the unit as it stands in src/ (code, relocations):
  attempt   the text that tools/attempt.py puts together (rescoring of drafts uses the same)
  search    the start value of tools/search.py, tools/ties.py and tools/slots.py: whole unit, and the scratch unit with renamed copies in which all variants are compiled
  evo       the text of tools/evo.py
Control: the same functions at the END of the unit. That was a real fault of search.py (2026-12-23): ties of registers, operands and stack slots depend on what stands in front, of 133 drafts of the old search rounds 8 were measured wrongly, two of them exact at their
place (0xc6750 scored 102 bytes, prism3d 0x6cb0 scored 4). Each function of FIXED is known to depend on its place, so the control must differ for all of them, otherwise the check could not show the fault.
"""
import argparse, json, random, re, shutil, sys, types
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import attempt, cc, evo, search as S
from coff import Obj

FIXED = '''duke_base:0x94f30 duke_base:0x574e0 duke_base:0xefb40 duke_base:0xc71f0 duke_base:0x3c050 duke_base:0x12750 duke_base:0x7b380 duke_base:0x116c40
ds8:0x2220 p3shared:0x6f10 psm:0x5cc0 skmod:0x24d0'''.split()   # of 637 larger accepted functions (over 500 bytes) 33 give other code at the end of their unit


def key(o, name, module, rva):
    """code with relocations of a function of an object"""
    g = S.judge(o, name, module, rva); return g and g['key']


def one(module, rva, v, top, tree):
    """{tool: 'same' or what differs}, control"""
    unit = cc.ROOT / v['unit']; name = v['name'].split('|')[-1]; T = S.Target(module, rva, unit, name, top); u = S.units(cc.ROOT)[module, v['unit']]
    flags = S.match.PROFILES[u.get('profile', 'dll')] + u.get('flags', []); real = key(Obj(cc.build(unit, flags)), name, module, rva); out = {}
    if real is None: raise S.Fail('no code in the unit')
    bare = tree / f'build/x/c_{module}_{rva:x}.cpp'; bare.write_text(f"// {v['unit']}\n{T.start}\n", encoding='latin1'); sub = T.title; (tree / v['unit']).write_text(T.text[:T.a] + T.text[T.b:], encoding='latin1')
    if any(d[0] and S.title(d[3]) == T.title and d[3] == S.items(T.start)[0][3] for d in S.items((tree / v['unit']).read_text(encoding='latin1'))): raise S.Fail('still in the unit')
    def ran(tool, f):
        try: k = f()
        except (S.Fail, cc.CompileError) as e: out[tool] = 'ERROR ' + ' '.join(str(e).split())[:200]; return
        out[tool] = 'same' if k == real else 'DIFFERENT CODE'
    def build(x, fl=None): return key(Obj(cc.build(x, fl or flags, include=T.include, name=unit.name)), name, module, rva)
    def by_attempt(): x, P = attempt.placed(module, rva, bare, sub); return build(x, P.flags)
    def by_search():
        P = S.Target(module, rva, bare, sub, top); g = S.work(P.ctx, [P.start] * 3)
        return P.real['key'] if all(q and q['key'] == P.real['key'] for q in g) else None
    def by_evo():
        path, x = evo.unit(module, rva, bare, [T.start], bare.read_text(encoding='latin1'), types.SimpleNamespace(unit='')); return build(x)
    ran('attempt', by_attempt); ran('search', by_search); ran('evo', by_evo)
    try: moved = build(T.text[:T.a] + T.text[T.b:] + '\n' + T.start + '\n') != real
    except cc.CompileError: moved = None
    return out, moved


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); p.add_argument('at', nargs='*'); p.add_argument('-n', type=int, default=24); p.add_argument('--seed', type=int, default=1)
    p.add_argument('--jobs', type=int, default=6); p.add_argument('-v', action='store_true'); a = p.parse_args(); top = S.scratch(); tree = top / 'tree'; L = {(m, r): v for m, r, v in S.sample(0, a.seed, 40, 4000)}
    want = [(q.split(':')[0], int(q.split(':')[1], 16)) for q in a.at or FIXED]; lost = [q for q in want if q not in L]; todo = [(q, L[q]) for q in want if q in L]; units = {v['unit'] for _, v in todo}
    for q, v in L.items() if not a.at else ():
        if len(todo) < len(want) + a.n and v['unit'] not in units: units.add(v['unit']); todo.append((q, v))
    for d in ('src', 'config'): shutil.copytree(cc.ROOT / d, tree / d)
    for d in ('tools', 'build/x'): (tree / d).mkdir(parents=True)
    def job(q):
        (m, r), v = q
        try: return one(m, r, v, top, tree)
        except (S.Fail, cc.CompileError) as e: return {'unit': 'ERROR ' + ' '.join(str(e).split())[:200]}, None
    try:
        with ThreadPoolExecutor(a.jobs) as ex: R = list(ex.map(job, todo))
    finally: shutil.rmtree(top, ignore_errors=True)
    bad = moved = loud = 0
    for ((m, r), v), (o, c) in zip(todo, R):
        b = {k: x for k, x in o.items() if x != 'same'}; silent = any(x[:5] != 'ERROR' for x in b.values()) or bool(b) and (m, r) in want; bad += silent; loud += bool(b) and not silent; moved += bool(c)
        if b or a.v: print(f"{m}:{r:#x}", v['name'][:60], v['unit'], b or 'same', '| at the end of the unit:', 'different' if c else 'same' if c is False else 'does not compile')
    for m, r in lost: print(f'{m}:{r:#x} is not an accepted function')
    print(f'{len(todo) - bad - loud} of {len(todo)} functions give the same code in every tool as in their unit, {bad} do not, {loud} are refused with an error message (no wrong measurement); control: {moved} differ at the end of the unit'); ok = not bad and not lost and (bool(a.at) or all(c for (q, _), (_, c) in zip(todo, R) if q in want))
    print('SEARCH CONSISTENT' if ok else 'SEARCH NOT CONSISTENT' if bad or lost else 'NO POWER: a function of FIXED no longer depends on its place, take another one'); return 0 if ok else 1


if __name__ == '__main__': sys.exit(main())

"""Regenerate the progress table of README.md (between the progress:begin/end markers).

  python -I tools/readme.py           rewrite the section
  python -I tools/readme.py --check   exit 1 if README.md is out of date

Numerator: config/accepted.json, which only a passing `tools/verify.py --accept` writes. Denominator: the first-party extents of db/functions.json
(tools/census.py, without padding, library code and import thunks). One address counts once, at its census size. The exception code of a matched function (entry `cleanup`) counts with it: verify.py has
compared it as part of the function.
"""
import json, re, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from match import extents
from pelib import ROOT, FIRST_PARTY, THIRD_PARTY

README, BEGIN, END = ROOT / 'README.md', '<!-- progress:begin -->', '<!-- progress:end -->'
PARTS = [('Game code (duke_base.dll)', ['duke_base']), ('Shared engine library (p3shared.dll)', ['p3shared']), ('Engine and main program (prism3d.exe)', ['prism3d']),
         ('OpenGL renderer (gl.dll)', ['gl']), ('Direct3D 8 renderer (dx8.dll)', ['dx8']), ('Model code (pmd.dll, psm.dll, skmod.dll)', ['pmd', 'psm', 'skmod']),
         ('Image, sound and other loaders (loaders.dll)', ['loaders']), ('Sound, input and client (ds8.dll, input.dll, client.dll)', ['ds8', 'input', 'client'])]


def bar(done, total, width=30):
    n = done * width // total                                          # round down: full only when complete
    return f"`{'█' * n}{'░' * (width - n)}` {done * 1000 // total / 10:.1f}%"


def cleanup(m, a):
    """adds the clean-up code (exception handlers) to the accepted functions of module m: it is compared with its function and listed there"""
    for r, n, v in [(int(r, 16), n, v) for v in list(a.values()) for r, n in v.get('cleanup', {}).items()]:
        assert extents(m, True).get(r) == n, f'{m}:{r:#x}: clean-up code is no extent of the census'
        a.setdefault(r, {'name': '', 'size': n, 'unit': v['unit'], 'part': 1})


def section():
    acc = {}
    for k, v in json.loads((ROOT / 'config/accepted.json').read_text(encoding='utf-8')).items():
        m, r = k.split(':'); acc.setdefault(m, {})[int(r, 16)] = v
    lib = {m: acc.pop(m, {}) for m in THIRD_PARTY}; assert set(acc) <= set(FIRST_PARTY)          # everything below counts the game only
    assert sorted(m for _, ms in PARTS for m in ms) == sorted(FIRST_PARTY)
    for m, a in acc.items(): cleanup(m, a)
    out = ['| Part | Byte-identical (STRICT) | Functions | Bytes |', '|---|---|---:|---:|']; T = [0] * 4; gen = [0, 0]
    def row(name, t): out.append(f'| {name} | {bar(t[2], t[3])} | {t[0]:,} / {t[1]:,} | {t[2]:,} / {t[3]:,} |')
    for name, ms in PARTS:
        t = [0] * 4
        for m in ms:
            e = extents(m, True); a = acc.get(m, {})
            assert set(a) <= set(e), f'{m}: accepted address outside the first-party census'
            t = [x + y for x, y in zip(t, (len(a), len(e), sum(e[r] for r in a), sum(e.values())))]
            g = [r for r in a if a[r]['unit'].startswith('src/vexgen/') or re.match(r'\?\w+_if_init@@', a[r]['name'])]; gen[0] += len(g); gen[1] += sum(e[r] for r in g)
        row(name, t); T = [x + y for x, y in zip(T, t)]
    row('**Total**', T); own = [v for a in acc.values() for v in a.values() if v.get('self')]; asm = [v for a in acc.values() for v in a.values() if v.get('asm', 'nasm') not in ('nasm', 'masm')]; sep = [e[1] for m in FIRST_PARTY for e in [(r, extents(m, True)[r]) for r, v in acc.get(m, {}).items() if v.get('asm') in ('nasm', 'masm')]]
    place = sum(bool(re.search(r'\?(sub|vf)_[0-9a-f]+@', v['name'])) for a in acc.values() for v in a.values())
    return '\n'.join(out + ['', f'Of this, {gen[0]:,} functions ({gen[1]:,} bytes) come from source that our tools generate: the functions that connect the modules. '
                                'The game classes were first drafted by a tool and are now written and maintained by hand. '
                                f'{place:,} matched functions still have a placeholder name such as `sub_e1930` or `vf_94`, and many members one such as `field_fa8`, because the original names are unknown. "Functions" includes the small pieces the compiler adds, such as start-up code and exception handlers. ' \
                                f'{sum(bool(v.get("part")) for a in acc.values() for v in a.values()):,} of the matched ones are clean-up code for exceptions; the checker compares it together with the function it belongs to.', '',
                               f'{len(own):,} of the matched functions use at least one variable or helper whose original name is unknown. There the bytes prove the code, and the '
                                'checker proves that our source always means the same thing by our name for it.', '',
                               f"{len(asm):,} of the matched functions ({sum(v['size'] for v in asm):,} bytes) contain a small helper in inline assembler, because the original had it there. Every such helper is on an "
                               f'approved list with evidence that the checker tests ([config/assembly.json](config/assembly.json)). A further {len(sep):,} functions ({sum(sep):,} bytes) come from separate assembler files, which the original had for the fast '
                               'versions of the vector and matrix routines ([src/p3shared/simd](src/p3shared/simd)). The checker proves this from the original machine code. All other assembler is rejected.', *library(lib)])


def library(lib):
    """one separate table: the part of a library that the game can reach (config/granny_scope.json, tools/granny_scope.py), never added to the game's total"""
    out = []
    for m, a in lib.items():
        if not a: continue
        cleanup(m, a)
        e = extents(m, True); s = {int(r, 16) for r in json.loads((ROOT / f'config/{m}_scope.json').read_text())['functions']}
        assert set(a) <= set(e) and s <= set(e), f'{m}: address outside the census'
        d = [r for r in a if r in s]; b, n = sum(e[r] for r in d), sum(e[r] for r in s)
        out += ['', f'Not part of the game and not counted above: `{m}.dll`, a library of a third party. We reconstruct only what the game uses.', '', '| Library | Byte-identical (STRICT) | Functions | Bytes |', '|---|---|---:|---:|', f'| {m}.dll, part the game uses | {bar(b, n)} | {len(d):,} / {len(s):,} | {b:,} / {n:,} |']
    return out


def main(a):
    s = README.read_text(encoding='utf-8'); i, j = s.index(BEGIN) + len(BEGIN), s.index(END); new = s[:i] + '\n\n' + section() + '\n\n' + s[j:]
    if '--check' in a: print('README', 'up to date' if new == s else 'OUT OF DATE'); return int(new != s)
    README.write_text(new, encoding='utf-8', newline='\n'); print(section()); return 0


if __name__ == '__main__': sys.stdout.reconfigure(encoding='utf-8'); sys.exit(main(sys.argv[1:]))

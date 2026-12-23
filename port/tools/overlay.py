"""Changed copies of files of src/ for the port build; src/ itself is never written.

  python -I port/tools/overlay.py OUT      writes OUT/files/... and OUT/overlay.yaml (for clang -ivfsoverlay: each copy is seen at the path of the original)

Four sources, meant to become empty except for port/functions/:
  port/overlay.json   lines that Visual C++ 6 and a 64-bit compiler must read differently. Every entry has its reason; it keeps the
                      machine code (int and pointer are the same there). When src/ has the new line, the script says so and the entry can go. Entries with
                      "port_only" would change the machine code.
  port/offsets.json   the same for offsets of members, made by port/tools/offsets.py
  port/functions/     functions in assembler, and those that call Windows, in units that are otherwise the engine's own. "// unit:" begins a function,
                      "// replaces:" is its first line in the unit, its end the next line that is only "}"
  near/               functions that do not match yet (docs/build.md), put into their unit as tools/build.py does it.
"""
import json, re, sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]


def near():
    """the folder with the functions, also when this is the tree of a lane, which has an empty one"""
    for r in (ROOT, *ROOT.parents):
        if (r / 'near').is_dir() and any((r / 'near').glob('*.cpp')): return r / 'near'
    raise SystemExit('no folder near/ with functions')


def main():
    out = Path(sys.argv[1]).resolve(); text, log = {}, []
    get = lambda f: text.get(f) or (near().parent if f.startswith('near/') else ROOT).joinpath(f).read_text(encoding='latin1').replace('\r\n', '\n')  # near/...: a function that waits there for its place in src/
    for c in json.loads((ROOT / 'port/overlay.json').read_text(encoding='utf8'))['changes']:
        for f, old, new, *k in c['edits']:  # k: how often the old text stands in the file, if not once
            t = get(f); n = t.count(old)
            if n == 0 and new and new in t: log.append(f'{f}: src/ has the new text now, drop the entry "{c["why"][:50]}"'); continue
            if n != (k or [1])[0]: raise SystemExit(f'port/overlay.json: {n} times in {f}: {old}')
            text[f] = t.replace(old, new)
    for f, edits in json.loads((ROOT / 'port/offsets.json').read_text(encoding='utf8')).items():
        for old, new in edits:
            if old not in get(f): raise SystemExit(f'{f} has changed: run port/tools/offsets.py again')
            text[f] = get(f).replace(old, new, 1)
    for p in sorted((ROOT / 'port/functions').glob('*.cpp')):
        for x in re.split(r'^(?=// unit:)', p.read_text(encoding='latin1').replace('\r\n', '\n'), flags=re.M)[1:]:
            u, r = (re.search(rf'^// {k}: (.*\S)', x, re.M)[1] for k in ('unit', 'replaces')); t = get(u); i = t.find('\n' + r + '\n{\n')
            if i < 0: raise SystemExit(f'{p}: no function "{r}" in {u}')
            text[u] = t[:i + 1] + x + t[t.index('\n}\n', i) + 3:]
    for p in sorted(near().glob('*.cpp')):
        x = get('near/' + p.name); u = re.search(r'^// unit: (\S+)', x, re.M)[1]; b = re.search(r'^// before: (.*\S)', x, re.M); t = get(u)
        if not b: text[u] = t + '\n' + x; continue
        m = [m.start() for m in re.finditer(rf'^{re.escape(b[1])}[ \t]*$', t, re.M)]
        if len(m) != 1: raise SystemExit(f'{p}: the line "{b[1]}" stands {len(m)} times in {u}')
        text[u] = t[:m[0]] + x + '\n' + t[m[0]:]
    roots = []; headers = not (out / 'headers.stamp').exists()
    for f, t in text.items():
        if f.startswith('near/'): continue
        p = out / 'files' / f; p.parent.mkdir(parents=True, exist_ok=True); b = t.encode('latin1')
        if not p.exists() or p.read_bytes() != b: p.write_bytes(b); headers |= f.endswith('.h')
        roots.append({'name': (ROOT / f).as_posix(), 'type': 'file', 'external-contents': p.as_posix()})
    for p in list((out / 'files').rglob('*.*')):  # copies that are not needed any more
        if p.is_file() and p.relative_to(out / 'files').as_posix() not in text: p.unlink(); headers |= p.suffix == '.h'
    if headers: (out / 'headers.stamp').write_text('the compiler names the original in its list of headers, so everything depends on this file\n')
    y = json.dumps({'version': 0, 'case-sensitive': False, 'use-external-names': False, 'roots': roots}, indent=1); q = out / 'overlay.yaml'
    if not q.exists() or q.read_text() != y: q.write_text(y)
    print(f'overlay: {len(text)} files', *log, sep='\n')


if __name__ == '__main__': main()

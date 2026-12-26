"""Runs the program of tests/sanitize/toolchain.cmake (AddressSanitizer, UndefinedBehaviorSanitizer, patterns in new and freed memory and in variables) and lists what it reports.

  cmake -S port -B build/run/san -G Ninja -DCMAKE_TOOLCHAIN_FILE=<absolute path>/port/tests/sanitize/toolchain.cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo;  ninja -C build/run/san main
  python -I port/tests/sanitize.py [menu fight levels ...]      without names: menu, options, fight, saves, pool. Each run in build/run/tests/san_NAME

Every place in the source counts once: kind, file and line, how often, in which runs, and the calls that led there.
"""
import argparse, collections, os, re, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent)); import run
from run import ROOT, MAIN, MENU, level_names
LLVM = Path('C:/tools/llvm-23.1.7/clang+llvm-23.1.7-x86_64-pc-windows-msvc')
OPTIONS = {'ASAN_SYMBOLIZER_PATH': str(LLVM / 'bin/llvm-symbolizer.exe'), 'UBSAN_OPTIONS': 'print_stacktrace=1',
           # odr 1: two classes of one name in different units are compared only by size; whether they agree is what tools/layouts.py checks
           'ASAN_OPTIONS': 'halt_on_error=0:detect_leaks=0:max_malloc_fill_size=1000000000:malloc_fill_byte=190:max_free_fill_size=1000000000:free_fill_byte=221:quarantine_size_mb=64:detect_odr_violation=1:print_legend=0:check_initialization_order=1'}
GOD = 'give health 1000\ngive all\n'
WALK = ''.join(f'{t} {k}\n' for i in range(12) for t, k in ((11000 + 1500 * i, f'keydown {(0xcd, 0xcb)[i // 3 % 2]}'), (11300 + 1500 * i, 'keydown 0x1d'), (11500 + 1500 * i, 'keyup 0x1d'), (11700 + 1500 * i, 'keydown 0x2a'),
                                                           (12200 + 1500 * i, 'keyup 0x2a'), (12300 + 1500 * i, f'keyup {(0xcd, 0xcb)[i // 3 % 2]}')))
RUNS = {
    'menu': ('12000 key 0xd0\n13000 key 0x1c\n15000 key 0x01\n16000 key 0xd0\n16500 key 0x1c\n18000 key 0x01\n19000 quit\n', []),
    # The graphics options, twice: slider, vsync and frame limit, once with ACCEPT, once with Escape; the program ends with what the port put into the page
    'options': (MENU + ''.join(f'{b} ui s menu_graphics:screen:ui_hdl_options_graphics ui/scripts/scr_options_graphics.sc\n{b + 1500} pointer {x} 77\n{b + 1700} button 0\n{b + 2500} pointer 345 110\n{b + 2700} button 0\n{b + 3500} pointer 370 294\n{b + 3700} button 0\n{end}'
                for b, x, end in ((5000, 480, '9500 pointer 560 434\n9800 button 0\n'), (13000, 380, '17500 key 0x01\n'))) + '20000 quit\n', []),
    'fight': (MENU + '5000 map e01p01_a01\n10500 give health 1000\n10600 give all\n' + WALK + '30000 kill\n34000 key 0x1c\n40000 quit\n', []),
    # A game that is begun, gets its name (Enter: My Game), goes on in the second part of episode 2 (`map` alone is not a game that can be saved), is saved there, loaded three ways, and saved with the question for the name
    'saves': (MENU + '5000 new 1\n9000 map e01p02_a01\n11000 key 0x1c\n13000 load "My Game" 1 1 1 r\n20000 key 0x39\n24000 give all\n25000 quicksave\n27000 quickload 1\n31000 save\n33000 key 0x1c\n36000 load "My Game" 1 1 1 q\n43000 load "My Game" 1 1 1 r\n50000 key 0x39\n51000 quit\n', []),
    # The smallest pool there is, 32 MB (-env mm_pool_size cannot say it: the number goes through '%g' as in the original). Little memory for models, sounds and pictures, so blocks are thrown away, moved and loaded again all the time
    'pool': (MENU + '5000 map e01p01_a01\n10500 give health 1000\n' + WALK + ''.join(f'{11200 + 700 * i} {("mm_defrag", "mm_flush")[i % 2]}\n' for i in range(24)) + '30000 map e02p01_a01\n38000 mm_defrag\n39000 mm_flush\n42000 quit\n', [], {'DUKEMP_RAM_MB': '48'}),
}
# Places that the original has as well and that can do no harm: (kind, file, why)
KNOWN = [('reference binding to null pointer', 'array.h', 'the address of the first element of an empty array; nobody reads it'),
         ('out of bounds', 'rend_viewport.cpp', 'the pointer in front of the stack; the next line pushes'),
         ('heap-buffer-overflow', 'game_track_e.cpp', 'adjust_offset reads step_count[-1] after the last segment and does not use it'),
         ("valid value for type 'bool'", 'wave_effector_e.cpp', 'whether a mesh is seen, before the first picture says so: at worst its waves are calculated once for nothing')]


def short(text):
    """without the folder of the project; functions of near/ lie in the main tree"""
    for f in (ROOT, MAIN): text = re.sub(re.escape(f.as_posix()).replace('/', r'[\\/]+') + r'[\\/]+', '', text)
    return text


def one(a, name, script, args, timeout=600, env={}):
    r = run.Run(a, 'san_' + name, args, {'script.txt': script}, {'DUKEMP_SCRIPT': 'script.txt', **OPTIONS, **env}, timeout); return name, r


def reports(text):
    """(kind, place, calls) of each report"""
    lines = text.splitlines(); i = 0
    while i < len(lines):
        m = re.match(r'(.*?):(\d+):\d+: runtime error: (.*)', lines[i]); n = re.match(r'==\d+==ERROR: AddressSanitizer: (.*)', lines[i])
        if not m and not n: i += 1; continue
        head = lines[i]; calls = []; i += 1
        while i < len(lines) and not re.match(r'(.*?):(\d+):\d+: runtime error: |==\d+==ERROR', lines[i]):
            c = re.match(r'\s+#(\d+) \S+ in (.*)', lines[i])
            if c: calls.append((int(c[1]), short(c[2])))
            i += 1
        first = next((c for _, c in calls if re.search(r'\.(cpp|h|c):\d+', c) and 'sanitize' not in c), calls[0][1] if calls else '')
        if m: yield re.sub(r'0x[0-9a-f]+|-?\d[\d.e+]*', 'N', m[3]), f'{Path(m[1]).name}:{m[2]}', head, calls
        else: yield 'asan: ' + n[1].split(' on ')[0].split(' (')[0], first, head, calls


def main():
    p = argparse.ArgumentParser(); p.add_argument('names', nargs='*'); p.add_argument('--exe', type=Path, default=ROOT / 'build/run/san/dukemp.exe'); p.add_argument('--data', type=Path, default=MAIN / 'assets/gog'); p.add_argument('--window', default='640x480')
    p.add_argument('--jobs', type=int, default=5); p.add_argument('--calls', type=int, default=6); p.add_argument('--only', default=''); a = p.parse_args(); jobs = []
    for n in a.names or list(RUNS):
        if n == 'levels': jobs += [(l, MENU + f'5000 map {l}\n14000 give health 1000\n14100 give all\n' + re.sub(r'^(\d+)', lambda m: str(int(m[1]) + 4000), WALK, flags=re.M) + '36000 quit\n', []) for l in level_names(a) if a.only in l]
        else: jobs.append((n, *RUNS[n]))
    found = {}; ok = True
    with ThreadPoolExecutor(a.jobs) as ex:
        for name, r in ex.map(lambda j: one(a, *j[:3], env=j[3] if len(j) > 3 else {}), jobs):
            text = (r.dir / 'stderr.txt').read_text(encoding='latin1'); l = [x for x in reports(text) if not any(k in x[0] and f in x[1] for k, f, _ in KNOWN)]; print(f'{name}: exit code {r.code} after {r.time:.0f} s, {len(l)} reports, errors {collections.Counter(r.errors).most_common(3)}', flush=True); ok &= r.code == 0 and not l
            for kind, place, head, calls in l: x = found.setdefault((kind, place), [0, set(), head, calls]); x[0] += 1; x[1].add(name)
    for (kind, place), (n, runs, head, calls) in sorted(found.items(), key=lambda x: -x[1][0]):
        print(f'\n{n} x {kind}  {place}  ({len(runs)} runs: {" ".join(sorted(runs)[:4])})\n   {head[-200:]}'); print(*(f'      {i} {c}' for i, c in calls[:a.calls]), sep='\n')
    sys.exit(not ok)


if __name__ == '__main__': main()

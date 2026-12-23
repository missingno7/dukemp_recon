"""Names for the addresses that port/platform/pc_crash.cpp writes.  python -I port/tools/trace.py EXE < text"""
import re, subprocess, sys
sys.path.insert(0, __file__.rsplit('trace', 1)[0])
import survey
t = sys.stdin.read(); a = re.findall(r'^at ([0-9a-f]+)', t, re.M); print(*re.findall(r'^crash.*', t, re.M))
for i, x in enumerate(a):
    x = int(x, 16) - (i > 0)
    if x < 0 or x > 1 << 32: print('?'); continue
    o = subprocess.run([str(survey.CLANG.with_name('llvm-symbolizer.exe')), '--relative-address', '-i', '-f', '-C', f'--obj={sys.argv[1]}', hex(x)], capture_output=True, text=True).stdout.split('\n')
    print('; '.join(f'{f} {re.sub(r".*PORT.", "", p.replace(chr(92), "/"))}' for f, p in zip(o[::2], o[1::2]) if f)[:300])

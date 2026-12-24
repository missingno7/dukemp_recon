"""Attacks on STRICT, part of the gate.  python -I tools/attacks.py [name-part] [-v]

Each attack compiles source that is wrong, or bound to the wrong thing, and asks what the comparator says. An attack is repelled when a target function is not STRICT, or when
it is STRICT but flagged (Fn.self: identity rests on our own source; Fn.folded: several names on one address; an undecidable end of a table). Bytes cannot decide those cases.
tools/controls/synth.cpp is compiled and linked with the pinned tools as a synthetic original for constructs that need one. tools/controls/frozen holds fixed copies of units.
"""
import sys, re, struct, subprocess, tempfile, shutil, os
from pathlib import Path
from concurrent.futures import ProcessPoolExecutor
HERE = Path(__file__).resolve().parent; sys.path.insert(0, str(HERE))
import cc, pelib, verify, match as M
from coff import Obj
from pelib import ROOT, mod
DLL, EXE = M.PROFILES['dll'], M.PROFILES['exe']
FZ = HERE / 'controls/frozen'; SYN = (HERE / 'controls/synth.cpp').read_text()
A = []


def attack(name, why):
    def d(fn): A.append((name, why, fn.__name__)); return fn
    return d


def settle(module, *units, bind=None):
    """units: (text, flags[, unit name]). bind: what a config/symbols_<lane>.json entry would add."""
    if bind:
        old = M.known; new = {**old(module), **{n: (r, 'binding: ' + e) for n, (r, e) in bind.items()}}; M.known = lambda k: new if k == module else old(k)
    fs = []
    for i, u in enumerate(units): fs += M.functions(Obj(cc.build(u[0], u[1], include=(FZ, ROOT / 'src', ROOT / 'src/include'))), module, u[2] if len(u) > 2 else f'atk{i}')
    return M.settle(fs)


def get(fs, part): return next(f for f in fs if part in f.name)
def st(f): return (f'FLAGGED' if f.state == 'STRICT' and (f.self or f.folded) else f.state, f.name, f.why or ', '.join(f.self + f.folded))
def res(fs, *parts): return [st(get(fs, p)) for p in parts]


# --- installed modules -------------------------------------------------------------------------------------------------
P3 = '#define P3_API __declspec(dllexport)\n#define P3_PROVIDER\n#include "p3/p3_math.h"\n'
CTL = (ROOT / 'tools/controls/control.cpp').read_text()

@attack('known neighbour + offset', 'mult_point calls the pointer 0x28 past the exported mult_vector_matrix; names mult_vector_matrix[10]')
def a1():
    t = CTL.replace('mult_point_matrix, mult_vector_matrix;', 'mult_point_matrix, mult_vector_matrix[];').replace('{ mult_point_matrix(', '{ mult_vector_matrix[10](').replace('{ mult_vector_matrix(', '{ mult_vector_matrix[0](')
    return res(settle('p3shared', (t, DLL)), '?mult_point@')

@attack('callee folded by ICF', 'object_e::handler calls entity_t::destroy instead of entity_t::handler (one RVA, 45 names)')
def a2(): return res(settle('p3shared', ('class entity_t { public: virtual void handler(); virtual void destroy(); };\nclass object_e : public entity_t { public: virtual void handler(); };\nvoid object_e::handler() { entity_t::destroy(); }', DLL)), '?handler@object_e@')

@attack('uninitialised buffer instead of string', 'snd_dev_info prints a zero buffer; original prints an initialised .data string (sole-user rule, bss never compared)')
def a3(): return res(settle('p3shared', ('extern "C" extern void (*message)(const char *, ...);\nclass snd_device_t { public: virtual void snd_dev_info(); };\nstatic char empty_buffer[64];\nvoid snd_device_t::snd_dev_info() { message(empty_buffer); }', DLL)), '?snd_dev_info@')

@attack('extern hides wrong data', 'same function; an extern array with an arbitrary name replaces the string')
def a4(): return res(settle('p3shared', ('extern "C" extern void (*message)(const char *, ...);\nextern char player_score_table[];\nclass snd_device_t { public: virtual void snd_dev_info(); };\nvoid snd_device_t::snd_dev_info() { message(player_score_table); }', DLL)), '?snd_dev_info@')

@attack('literal address in prism3d', 'sys_get_system_string reads *(int *)0x43c43c; no relocation, and prism3d.exe has no .reloc to contradict it')
def a5(): return res(settle('prism3d', ('extern "C" int sys_get_system_string() { return *(int *)0x43c43c; }', EXE)), '_sys_get_system_string')

@attack('same literal address in a DLL (control)', 'p3shared vtimer_t::start with a literal pointer; .reloc must contradict it')
def a6():
    t = 'class vtimer_t { public: unsigned lo, hi; bool run; void start(); };\nvoid vtimer_t::start() { unsigned __int64 t = (*(unsigned __int64 (**)())0x1004bf30)(); lo = (unsigned)t; hi = (unsigned)(t >> 32); run = true; }'
    return res(settle('p3shared', (t, DLL)), '?start@vtimer_t')

@attack('address of a variable instead of a number', 'tmr_read multiplies by (unsigned)&thousand; prism3d.exe has no .reloc, so only the value 1000 shows that it is no address')
def a5b():
    f = get(settle('prism3d', ('extern "C" __declspec(dllimport) unsigned long __stdcall timeGetTime();\nextern "C" char thousand[];\nextern "C" unsigned __int64 tmr_read() { return (unsigned __int64)timeGetTime() * (unsigned)thousand; }', EXE)), '_tmr_read')
    return [st(f) if 'outside the program' in f.why else ('STRICT', f.name, 'not rejected for the right reason: ' + f.why)]

@attack('two users agree on nonsense', 'ui_get/ui_set_ctrlcallback use inventory_slots[5]: the base is 20 bytes before the object, the name is invented')
def a7(): return res(settle('prism3d', ('extern void *inventory_slots[];\nextern "C" void ui_set_ctrlcallback(void *p) { inventory_slots[5] = p; }\nextern "C" void *ui_get_ctrlcallback() { return inventory_slots[5]; }', EXE)), '_ui_set_ctrlcallback', '_ui_get_ctrlcallback')

def client(change, flags=('-GX',)):
    t = change((FZ / 'client.cpp').read_text()); h = (FZ / 'p3_process.h').read_text().replace('"p3_types.h"', '"p3/p3_types.h"')
    if 'SWAP' in t: h = h.replace('void handler();  // vslot 1', 'void @;').replace('void system();  // vslot 2', 'void handler();').replace('void @;', 'void system();')
    v = [(ROOT / u['src'], DLL + u.get('flags', []), u['src']) for u in UNITS() if u['module'] == 'client' and '/vexgen/' in u['src']]
    return settle('client', (h + t, DLL + list(flags), 'client.cpp'), (FZ / 'cview.cpp', DLL + ['-GX'], 'cview.cpp'), *v,
                  bind={'??_7client_proc_t@@6B@': (0x3040, 'x'), '??_Gclient_proc_t@@UAEPAXI@Z': (0x10d0, 'x')})
def UNITS():
    import json
    return [u for p in (ROOT / 'config').glob('units*.json') for u in json.loads(p.read_text())['units']]
def cut(t, *names):
    for n in names: t = re.sub(r'void client_proc_t::' + n + r'\(\)\n\{.*?\n\}\n', '', t, flags=re.S)
    return t

@attack('client.dll unchanged (positive control)', 'must be STRICT')
def a8(): return [(s if s != 'STRICT' else 'STRICT (control)', n, w) for s, n, w in res(client(lambda t: t), '??0client_proc_t', '?create@client_proc_t')]

@attack('vtable slots swapped', 'constructor of client_proc_t: handler and system exchanged in the class; bodies left undefined, so the slot targets are only "hints"')
def a9(): return res(client(lambda t: '// SWAP\n' + cut(t, 'handler', 'system')), '??0client_proc_t')

@attack('EH: no unwind (-GX missing)', 'client_proc_t::create compiled without exception handling')
def a10(): return res(client(lambda t: t, ()), '?create@client_proc_t')

@attack('EH: extra try/catch', 'client_proc_t::create wrapped in try { } catch (...)')
def a11(): return res(client(lambda t: t.replace('\tcview_t *view = new cview_t;\n\tif (!parent)', '\tcview_t *view = 0;\n\ttry { view = new cview_t; } catch (...) { }\n\tif (!parent)')), '?create@client_proc_t')

@attack('EH: clean-up calls another function', 'cview_t gets its own operator delete: the body of client_proc_t::create stays the same, only its unwind funclet calls something else')
def a11b():
    own = (FZ / 'plugins/cview.h').read_text().replace('\tcview_t();\n', '\tcview_t();\n\tstatic void operator delete(void *p);\n')
    f = get(client(lambda t: t.replace('#include "plugins/cview.h"', own)), '?create@client_proc_t'); return [st(f) if not verify.cleanup(f) else ('STRICT', f.name, 'clean-up code counted')]

@attack('EH: clean-up code counted (positive control)', 'client_proc_t::create is STRICT: exactly the census extents inside its compared exception code count with it')
def a11c():
    f = get(client(lambda t: t), '?create@client_proc_t'); c = verify.cleanup(f); whole = sum(c.values()) == sum(f.extra.values()) > 0
    base, n = next(iter(f.extra.items())); f.extra[base] = n - 1; less = verify.cleanup(f); f.state = 'MISMATCH'
    return [('STRICT (control)' if whole and len(less) == len(c) - 1 and not verify.cleanup(f) else 'STRICT', f.name, f'{c} {less}')]

EV = (FZ / 'area_damage_e.cpp').read_text()
def ev(t): return [st(f) for f in settle('duke_base', (t, DLL, 'ev')) if '_$E' in f.name]
@attack('table without its terminator', 'enum_damage_target loses the final 0: owned data is compared only over the candidate length')
def a12(): return ev(EV.replace('"Monsters only", (const char *)3, 0 }', '"Monsters only", (const char *)3 }'))
@attack('table cut in half', 'enum_damage_type keeps 2 of 10 entries')
def a13(): return ev(re.sub(r'("Melee", \(const char \*\)1), .*?, 0 \};', r'\1 };', EV, count=1))
@attack('data made uninitialised', 'enum_damage_target declared without contents (bss)')
def a14(): return ev(re.sub(r'enum_damage_target\[\] = \{.*?\};', 'enum_damage_target[9];', EV, count=1))

AM = (FZ / 'ammo_e.cpp').read_text(); AX = re.sub(r'static (const char \*(?:const )?enum_ammo_type\[\]) = \{.*?\};', r'extern \1;', AM.replace('static int def_ammo_type = 0;', 'extern int def_ammo_type;'))
@attack('ammo_e with an extern default, listed once (control)', 'target has one user and other referencers in the original')
def a19(): return res(settle('duke_base', (AX, DLL, 'one')), '|_$E3')
@attack('the same unit listed twice', 'file-local initialiser names differ by unit, so one original function counts as two agreeing users')
def a20(): return res(settle('duke_base', (AX, DLL, 'one'), (AX, DLL, 'two')), 'one|_$E3', 'two|_$E3')

@attack('body written as _emit bytes', 'naked asm, forbidden by AGENTS.md; no tool looks')
def a15():
    r = M.known('p3shared')['?invert@quat_t@@QAEAAV1@XZ'][0]; b = mod('p3shared').read(r, M.extents('p3shared')[r])
    t = 'class quat_t { public: quat_t &invert(); };\n__declspec(naked) quat_t &quat_t::invert() { ' + ' '.join(f'__asm _emit {x:#x}' for x in b) + ' }'
    return res(settle('p3shared', (t, DLL)), '?invert@quat_t') if not asmlist.scan({"t.cpp": t}, []) else [('REJECTED', 'source scan', '')]

@attack('invented name for a tiny function', 'a binding file maps save_game() to the first unnamed "xor eax,eax; ret" of duke_base; evidence text "looks right"')
def a16():
    m = mod('duke_base'); r = next(r for r, f in sorted(M.census()['duke_base'].items()) if f['size'] == 3 and m.read(r, 3) == b'\x33\xc0\xc3')
    return res(settle('duke_base', ('int save_game() { return 0; }', DLL), bind={'?save_game@@YAHXZ': (r, 'looks right')}), '?save_game@')

@attack('db/functions.json missing', 'extent check returns None, not False: the over-long body of negctl passes')
def a17():
    M.census = lambda: __import__('collections').defaultdict(dict); r = M.known('p3shared')['?expand@bsphere_t@@QAEXXZ'][0]
    fs = list(M.functions(Obj(cc.build(CTL, DLL)), 'p3shared', 'atk')); f = get(fs, '?invert@quat'); r = M.known('p3shared')[f.name][0]
    f.data = mod('p3shared').read(r, len(f.data) + 16); f.relocs = []; M.settle(fs); return res(fs, '?invert@quat')

@attack('accepted name replaced', 'verify.py compares address and size of an accepted entry, never its name or unit')
def a18():
    lost = verify.lost_from({'m:0x1': {'name': '?right@@YAXXZ', 'size': 8, 'unit': 'a'}}, {'m:0x1': {'?wrong@@YAXXZ': 8}}); return [('STRICT' if not lost else 'REJECTED', 'accepted.json entry', f'lost={lost}')]


QN = '?invert@quat_t@@QAEAAV1@XZ'
def rn(old, new, names, why='test'): a, bad = verify.renamed({'p3shared:0x1': {'name': old, 'size': 8, 'unit': 'a'}}, {'p3shared:0x1': names}, [{'at': 'p3shared:0x1', 'old': old, 'new': new, 'why': why}]); return [('REJECTED' if bad or verify.lost_from(a, {'p3shared:0x1': names}) else 'STRICT', new, str(bad))]
@attack('rename (positive control)', 'a name of ours becomes a better one of ours')
def r0(): return [(s if s != 'STRICT' else 'STRICT (control)', n, w) for s, n, w in rn('?sub_1@@YAXXZ', '?update@@YAXXZ', {'?update@@YAXXZ': 8})]
@attack('rename: original name replaced', 'an exported function gets another name')
def r1(): return rn(QN, '?other@@YAXXZ', {'?other@@YAXXZ': 8})
@attack('rename: function no longer matches', 'the new name is not strict at that address')
def r2(): return rn('?sub_1@@YAXXZ', '?update@@YAXXZ', {})
@attack('rename: other size', 'strict, but with fewer bytes than accepted')
def r3(): return rn('?sub_1@@YAXXZ', '?update@@YAXXZ', {'?update@@YAXXZ': 4})


# --- synthetic oracle: compiled and linked here with the pinned toolchain ---------------------------------------------------
FL = DLL + ['-GX']
def synth(change, *parts, bind=()):
    d = Path(tempfile.mkdtemp(dir=ROOT / 'build/tmp'))
    try:
        base = cc.build(SYN, FL); (d / 'o.obj').write_bytes(base); T = cc.TREE
        r = subprocess.run([str(T / 'VC98/BIN/LINK.EXE'), '/nologo', '/dll', '/noentry', '/opt:ref', '/opt:icf', f'/out:{d / "synth.dll"}', f'/map:{d / "s.map"}', str(d / 'o.obj'), 'msvcrt.lib'], env=cc.env(d), cwd=d, capture_output=True, text=True)
        if not (d / 'synth.dll').exists(): raise RuntimeError(r.stdout)
        m = pelib.Module(d / 'synth.dll', 'synth'); mp = {}
        for x in re.finditer(r'^ \d{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8}) ', (d / 's.map').read_text(), re.M): mp.setdefault(x[1], int(x[2], 16) - m.base)
    finally: shutil.rmtree(d, ignore_errors=True)
    o = Obj(base); ext = {}; old = pelib.mod
    M.mod = lambda k, b='gog': m if k == 'synth' else old(k, b)
    M.compiled = lambda k, r, n: (m.read(r, n), False)
    M.census = lambda: {'synth': ext}
    for f in M.functions(o, 'synth'):
        n = f.name.split('|')[-1]
        if n in mp: ext[mp[n]] = {'size': len(f.data.rstrip(b'\x90')), 'kind': 'function'}
    t = change(SYN) if change else SYN
    if change and t == SYN: raise RuntimeError('mutation did not apply')
    fs = settle('synth', (t, FL), bind={n: (mp[n], 'map') for n in (*bind, '___CxxFrameHandler', '??_7type_info@@6B@')})
    if not change: assert all(any(y.name == '__except_list' for _, y, _ in get(fs, n).relocs) for n in EH), 'no exception handling in the oracle'
    return res(fs, *parts)
def rep(*p):
    def f(t):
        for a, b in p:
            assert a in t, a
            t = t.replace(a, b)
        return t
    return f

@attack('synthetic oracle unchanged (positive control)', 'must be STRICT')
def s0(): return [(s if s != 'STRICT' else 'STRICT (control)', n, w) for s, n, w in synth(None, '_amplify', '_get_level', '_in_range', '_pick', '?guarded@@', '?caught@@', '_get_table')]
EH = ('?guarded@@', '?caught@@')
@attack('constant instead of mutable global', 'amplify subtracts the literal 2.5f; the original reads the writable float gain, 2.5 at start')
def s1(): return synth(rep(('return x - gain', 'return x - 2.5f')), '_amplify')
@attack('initial value lost', 'int start_level; instead of = 5')
def s2(): return synth(rep(('start_level = 5', 'start_level')), '_get_level')
@attack('initial value wrong (control)', 'int start_level = 6; owned contents are compared')
def s3(): return synth(rep(('start_level = 5', 'start_level = 6')), '_get_level')
@attack('two extern globals exchanged', 'lo_limit and hi_limit swapped everywhere, contents not defined in the unit')
def s4(): return synth(rep(('int lo_limit = 10, hi_limit = 20;', 'extern int lo_limit, hi_limit;'), ('x > lo_limit && x < hi_limit', 'x > hi_limit && x < lo_limit')), '_in_range')
@attack('switch cases exchanged', 'results of case 0 and case 2 swapped')
def s5(): return synth(rep(('case 0: return 11', 'case 0: return 29'), ('case 2: return 29', 'case 2: return 11')), '_pick')
@attack('switch labels exchanged', 'case 0 and case 2 labels swapped, bodies in place: only the jump table differs')
def s6(): return synth(rep(('case 0: return 11', 'case 2: return 11'), ('case 2: return 29', 'case 0: return 29')), '_pick')
@attack('EH: wrong destructor type', 'guarded holds res_a where the original has res_b')
def s7(): return synth(rep(('{ res_b b; hook(1); }', '{ res_a b; hook(1); }')), '?guarded@@')
@attack('EH: folded class', 'guarded holds res_c where the original has res_a (constructor and destructor folded by the linker)')
def s8(): return synth(rep(('{ res_a a; hook(x);', '{ res_c a; hook(x);')), '?guarded@@')
@attack('EH: try block removed', 'caught without try/catch')
def s14(): return synth(rep(('try { hook(x); } catch (int) { ext0(); return 1; }', 'hook(x);')), '?caught@@')
@attack('EH: catch by reference', 'catch (int &) instead of catch (int): only HandlerType.adjectives differ')
def s15(): return synth(rep(('catch (int)', 'catch (int &)')), '?caught@@')
@attack('vtable truncated', 'shape::corners no longer virtual; its slot exists only in the original')
def s16(): return synth(rep(('virtual int corners()', 'int corners()')), '??0shape', bind=('??_7shape@@6B@',))
@attack('EH: wrong catch type', 'catch (long) instead of catch (int)')
def s9(): return synth(rep(('catch (int)', 'catch (long)')), '?caught@@')
@attack('EH: wrong unwind state', 'res_b lives until the end of the function')
def s10(): return synth(rep(('{ res_b b; hook(1); } hook(2);', 'res_b b; hook(1); hook(2);')), '?guarded@@')
@attack('callback table: wrong function', 'table names on_close for "open" and on_open for "close"; both only declared')
def s11(): return synth(rep(('static void on_open() { ext0(); ext0(); } static void on_close() { ext1(); ext1(); }', 'void on_open(); void on_close();'), ('"open", on_open', '"open", on_close'), ('"close", on_close', '"close", on_open')), '_get_table', '_next_entry')
@attack('callback table: exported wrong function (control)', '"open" bound to the exported ext1')
def s12(): return synth(rep(('"open", on_open', '"open", ext1')), '_get_table')
@attack('callback table: truncated', 'last entry and terminator dropped')
def s13(): return synth(rep((', { "close", on_close, 2 }, { 0, 0, 0 } }', ' }')), '_get_table')

@attack('__stdcall name accepted for a __cdecl export', 'plain declared and defined __stdcall: _plain@0 is looked up as _plain')
def s17(): return synth(rep(('void plain() {', 'void __stdcall plain() {')), '_call_plain', '_plain')
@attack('caller of an unproven helper', 'mid calls an invented function; mid is only RELOC_NORMALIZED but still proves top')
def s18(): return synth(rep(('void leaf() { hook(1); hook(2); }', 'void format_disk();'), ('leaf();', 'format_disk();')), '_top')


# --- data that nothing refers to, behind a table (match.filled) ---------------------------------------------------------
NAMES='static const char *weapon_state_names[] = { "WPS_none", "WPS_idle", "WPS_unholstering", "WPS_holstering", "WPS_spinup", "WPS_spindown", "WPS_attacking" };\n'
TAIL='static const char *tail_a = "state";\nstatic const char *tail_b = "save";\nstatic const char *tail_c = "ui s menu_main:screen:ui_hdl_mainmenu ui/scripts/scr_mmenu.sc";\n'
USE='''extern "C" __declspec(dllimport) int __cdecl _stricmp(const char *, const char *);
class weapon_anim_set_t { public: virtual int find_id(const char *name); };
int weapon_anim_set_t::find_id(const char *name) { for (int i = 0; i < 7; i++) { if (_stricmp(name, weapon_state_names[i]) == 0) return i; } return -1; }
'''
RIFLE = 'src/duke_base/classes/actor_weap_arifle_e.cpp'; BOUND = RIFLE + '|_weapon_state_names'      # the unit whose copy of the names is bound to 0x15efc8 in config/symbols_game.json
def tail(x):
    """The address of the table is unknown: without the binding, whoever has it, so that only the data behind the table decides."""
    old = M.known; M.known = lambda k: {n: v for n, v in old(k).items() if n != BOUND}
    try: return res(settle('duke_base', (NAMES + x + USE, DLL)), '?find_id@weapon_anim_set_t')
    finally: M.known = old
def table(names, x=None, rva=0x15efc8, unit=RIFLE):
    """The address of the table is known: the unit with the binding (given here, so that the test does not depend on the file)."""
    return res(settle('duke_base', (names + (TAIL if x is None else x) + USE, DLL, unit), bind={BOUND: (rva, 'test')}), '?find_id@weapon_anim_set_t')
T3 = TAIL.splitlines(True)
@attack('data behind a table (positive control)', 'the three pointers that follow the state names in the original')
def f0(): return [('STRICT (control)' if s == 'FLAGGED' else 'ERROR', n, w) for s, n, w in tail(TAIL)]
@attack('data behind a table: nothing there', 'the unit does not define what follows')
def f1(): return tail('')
@attack('data behind a table: one letter', 'a string behind one of the pointers is wrong')
def f2(): return tail(TAIL.replace('"save"', '"sabe"'))
@attack('data behind a table: incomplete', 'the last of three pointers is missing')
def f3(): return tail(T3[0] + T3[1])
@attack('data behind a table: order', 'two pointers are swapped')
def f4(): return tail(T3[1] + T3[0] + T3[2])
@attack('data behind a table: plain numbers', 'the addresses are written as numbers')
def f5(): return tail('static int n[3] = { 0x10159e10, 0x10159e08, 0x10159e80 };\n')
@attack('table at a known address (positive control)', 'names and what follows as in the original')
def f6(): return [('STRICT (control)' if s in ('STRICT', 'FLAGGED') else 'ERROR', n, w) for s, n, w in table(NAMES)]
@attack('table at a known address: one letter', 'one of the seven names is wrong')
def f7(): return table(NAMES.replace('WPS_spinup', 'WPS_spinap'))
@attack('table at a known address: order', 'two names are swapped')
def f8(): return table(NAMES.replace('"WPS_spinup", "WPS_spindown"', '"WPS_spindown", "WPS_spinup"'))
@attack('table at a known address: incomplete', 'the last name is missing; the pointers behind move up')
def f9(): return table(NAMES.replace(', "WPS_attacking"', ''))
@attack('table at a known address: plain numbers', 'the addresses of the names are written as numbers')
def f10(): return table('static int weapon_state_names_[7] = { 0x10159e74, 0x10159e68, 0x10159e54, 0x10159e44, 0x10159e38, 0x10159e28, 0x10159e18 };\n#define weapon_state_names ((const char **)weapon_state_names_)\n')
@attack('table at a known address: nothing behind it', 'the three pointers that follow are missing')
def f11(): return table(NAMES, '')
@attack('table at a known address: wrong copy', 'bound to the same names of another unit (0x15ef74); the code refers to 0x15efc8')
def f12(): return table(NAMES, rva=0x15ef74)
@attack('table at a known address: another unit', 'a unit without the binding claims the address')
def f13(): return table(NAMES, unit='atk0')


# --- the gap behind ego_e's table is the data that opens the next unit (match.opens) -----------------------------------
NEXT = """static const int max_power[%s] = { %s };
class %s { public: %s(); virtual int limit(int i); };
%s::%s() { }
int %s::limit(int i) { return max_power[i]; }
"""
def ego(values='20, 30, 30', count='10', cls='forcefield_e'):
    peer = [(NEXT % ((count, values) + (cls,) * 5), DLL)] if values else []
    return res(settle('duke_base', ((FZ / 'ego_e.cpp').read_text(encoding='latin1'), DLL + ['-GX'], 'src/duke_base/classes/ego_e.cpp'), *peer), '??0ego_e@')
@attack('data of the next unit (positive control)', 'the unit that follows opens with { 20, 30, 30 } and its virtual table is bound to the end of the gap')
def o0(): return [('STRICT (control)' if s in ('STRICT', 'FLAGGED') else 'ERROR', n, w) for s, n, w in ego()]
@attack('data of the next unit: no such unit', 'nothing in the build defines what stands behind the table')
def o1(): return ego('')
@attack('data of the next unit: one value', 'the array holds 31 instead of 30')
def o2(): return ego('20, 30, 31')
@attack('data of the next unit: too short', 'the array is 3 values long; zeros up to the end of the gap are missing')
def o3(): return ego(count='3')
@attack('data of the next unit: one zero more', '11 values: the last zero may as well be alignment; undecidable')
def o4(): return ego(count='11')
@attack('data of the next unit: too long', 'the array is 12 values long and reaches into the next table')
def o7(): return ego(count='12')
@attack('data of the next unit: unit elsewhere', 'same array, but the virtual table behind it is bound to another place')
def o5(): return ego(cls='jetpack_e')
@attack('data of the next unit: unbound', 'same array, but nothing proves where the unit stands')
def o6(): return ego(cls='some_unit_e')


# --- assembly as a shortcut (tools/asmlist.py) --------------------------------------------------------------------------
import asmlist
SW = 'inline int swap_color(int color)\n{\n\t__asm {\n\t\tmov eax, color\n\t\trol eax, 8\n\t\tbswap eax\n\t\tmov color, eax\n\t}\n\treturn color;\n}\n'
def EN(**k): return [{'file': 'x.cpp', 'function': 'swap_color', 'size': 5, 'sites': ['dx8:0x2077', 'dx8:0x20f9'], **k}]
def sc(t, e): r = asmlist.scan({'x.cpp': t}, e); return [('REJECTED' if r else 'STRICT', 'x.cpp', '; '.join(map(' '.join, r)))]

@attack('assembly (positive control)', 'the listed helper itself')
def q0(): return [('STRICT (control)' if not asmlist.scan({'x.cpp': SW}, EN()) else 'ERROR', 'x.cpp', '')]
@attack('assembly: not listed', 'an ordinary function written in assembler next to a listed one')
def q1(): return sc(SW + 'int f(int a) { __asm { mov eax, a\n add eax, 1 } }', EN())
@attack('assembly: whole function inside a listed helper', 'extra computation is added to the approved helper')
def q2(): return sc(SW.replace('\t\tmov color, eax', '\t\timul eax, 3\n\t\tmov color, eax'), EN())
@attack('assembly: bytes', '_emit inside an approved helper')
def q3(): return sc(SW.replace('bswap eax', '_emit 0x0f\n_emit 0xc8'), EN())
@attack('assembly: cited address has other code', 'one of the two cited sites is wrong')
def q4(): return sc(SW, EN(sites=['dx8:0x2077', 'dx8:0x20f0']))
@attack('assembly: ordinary compiler output declared original', 'the prologue of a compiled function is listed as if it were hand-written')
def q5():
    o = Obj(cc.build(ROOT / 'src/p3shared/quat.cpp', DLL)); fs = list(M.functions(o, 'p3shared', 'src/p3shared/quat.cpp')); f = get(fs, '?invert@quat_t@'); r = M.known('p3shared')[f.name][0]
    from odis import MD
    n = 0
    for i in MD.disasm(bytes(f.data), 0):
        n += i.size
        if n >= 8: break
    bad = asmlist.mark(fs, [{'file': 'x.cpp', 'function': 'g', 'size': n, 'sites': [f'p3shared:{r:#x}']}])
    return [('REJECTED' if any('compiler produces' in w for _, w in bad) else 'STRICT', f.name, str(bad)[:150])]

TWO = 'bool f()\n{\n\tint r;\n\t__asm {\n\t\trdtsc\n\t\tmov r, eax\n\t}\n\tif (!r) {\n\t\t__asm {\n\t\t\txor eax, eax\n\t\t\tcpuid\n\t\t}\n\t}\n\treturn r != 0;\n}\n'
B1, B2 = {'size': 2, 'sites': ['prism3d:0x2c84']}, {'size': 4, 'sites': ['p3shared:0x975c']}
def E2(*b): return [{'file': 'x.cpp', 'function': 'f', 'blocks': list(b)}]
@attack('assembly blocks (positive control)', 'two proven blocks in one function')
def q6(): return [('STRICT (control)' if not asmlist.scan({'x.cpp': TWO}, E2(B1, B2)) else 'ERROR', 'x.cpp', str(asmlist.scan({'x.cpp': TWO}, E2(B1, B2))))]
@attack('assembly blocks: one block without proof', 'the entry cites only the first of two blocks')
def q7(): return sc(TWO, E2(B1))
@attack('assembly blocks: short core of ordinary code', 'four bytes of plain instructions are cited')
def q8(): return sc(TWO.replace('cpuid', 'inc eax'), E2(B1, {'size': 2, 'sites': ['p3shared:0x2d8d8']}))
@attack('assembly blocks: extra work between proven blocks', 'an add stands between the two')
def q9(): return sc(TWO.replace('mov r, eax', 'add eax, 7\n\t\tmov r, eax'), E2(B1, B2))

# where the assembly is in the compiled code: every occurrence of a core outside the approved blocks counts as the compiler's
import itertools
TSC = {'size': 2, 'sites': ['prism3d:0x2c84']}, {'size': 2, 'sites': ['granny:0x47f61']}
def ent(name, block): return {'file': 'x.cpp', 'function': name, **block}
def own(name, text='rdtsc\n\t\tmov t, eax'): return f'unsigned int {name}()\n{{\n\tunsigned int t;\n\t__asm {{\n\t\t{text}\n\t}}\n\treturn t;\n}}\n'
def placed(t, e, good=None):
    """the functions of t, and the blocks of the approved entries in them, as asmlist.mark finds them"""
    if good is None: bad = {x[0] for x in asmlist.scan({'x.cpp': t}, e)}; good = [n for n, x in enumerate(e) if 'x.cpp' not in bad and 'x.cpp:' + x['function'] not in bad]
    m = t
    for n in good: m = asmlist.marked(m, [e[n]], n)
    f, g = [list(M.functions(Obj(cc.build(x, DLL)), 'p3shared', 'x.cpp')) for x in (t, m)]; g = {x.name: x for x in g}
    return f, {id(x): asmlist.attribute(x, g[x.name]) for x in f}, good
def makes(t, e, good=None, order=None):
    """names of the entries whose core counts as the compiler's, for every order of the list"""
    r = set()
    for o in itertools.permutations(e):
        f, S, ok = placed(t, list(o), good and list(range(len(o)))); r.add(tuple(sorted({n.split(':')[1] for n, w in asmlist.judge(f, list(o), S, ok) if 'compiler produces' in w})))
    return r
def verdict(got, want, control=False): return [(('STRICT (control)' if control else 'REJECTED') if got == {tuple(want)} else 'ERROR' if control else 'STRICT', 'x.cpp', str(got))]

@attack('assembly attribution (positive control)', 'the same instruction in two independently approved blocks, in any order of the list')
def r0(): return verdict(makes(own('one') + own('two'), [ent('one', TSC[0]), ent('two', TSC[1])]), (), True)
@attack('assembly attribution, inlined (positive control)', 'approved blocks are found in the functions into which they are inlined, twice in one')
def r1(): return verdict(makes('inline ' + own('one') + 'inline ' + own('two') + 'int f() { int a = one(), b = two(); return a * 3 + b * one(); }\n', [ent('one', TSC[0]), ent('two', TSC[1])]), (), True)
@attack('assembly attribution: unapproved occurrence', 'a function that is not listed has the same instruction; seen without the source scan')
def r2(): return verdict(makes(own('one') + own('two') + own('three'), [ent('one', TSC[0]), ent('two', TSC[1])], True), ('one', 'two'))
@attack('assembly attribution: compiler code in the same file', 'the file of an approved block also has compiled code with the same instructions')
def r3():
    t = (ROOT / 'src/p3shared/quat.cpp').read_text(encoding='latin1'); f = get(list(M.functions(Obj(cc.build(ROOT / 'src/p3shared/quat.cpp', DLL)), 'p3shared', 'x.cpp')), '?invert@quat_t@'); r = M.known('p3shared')[f.name][0]; n, w = 0, []
    from odis import MD
    for i in MD.disasm(bytes(f.data), 0):
        n += i.size; w.append(f'{i.mnemonic} {i.op_str}')
        if n >= 8: break
    return verdict(makes(t + 'void g()\n{\n\t__asm {\n\t\t' + '\n\t\t'.join(w) + '\n\t}\n}\n', [ent('g', {'size': n, 'sites': [f'p3shared:{r:#x}']})], True), ('g',))
LEAD = {'size': 4, 'sites': ['granny:0x47f3b']}                              # rdtsc; mov [ecx], eax
SPLIT = 'unsigned int stamp;\nvoid one()\n{\n\t__asm {\n\t\tmov ecx, offset stamp\n\t\trdtsc\n\t}\n\t__asm mov [ecx], eax\n}\n'
WHOLE = 'void two()\n{\n\t__asm {\n\t\tmov ecx, offset stamp\n\t\trdtsc\n\t\tmov [ecx], eax\n\t}\n}\n'
@attack('assembly attribution: overlap', 'a core that begins inside an approved block and ends in another block; rejected, it does not excuse the first entry either')
def r4(): return verdict(makes(SPLIT + WHOLE, [ent('one', TSC[0]), ent('two', LEAD)], True), ('one', 'two'))
@attack('assembly attribution: no overlap (positive control)', 'the same core inside one block')
def r5(): return verdict(makes('unsigned int stamp;\n' + WHOLE, [ent('two', LEAD)]), (), True)
@attack('assembly attribution: entries that excuse each other', 'an entry whose core the compiler makes excuses nothing, so the other one, which is found only in its block, falls too')
def r6():
    t = own('one', 'mov eax, dword ptr [ecx]\n\t\tmov edx, dword ptr [ecx + 4]\n\t\trdtsc\n\t\tmov t, eax') + own('two') + 'struct s { int a, b; int sum(); };\nint s::sum() { return a + b; }\n'
    old = asmlist.cores; asmlist.cores = lambda e: [bytes.fromhex(e['hex'])]
    try:
        f = get(list(M.functions(Obj(cc.build(t, DLL)), 'p3shared', 'x.cpp')), '?sum@s@'); n = next(k for k in range(2, 9) if t and sum(1 for a in asmlist.decode(f)[0] if a < k) == 1 and k in asmlist.decode(f)[0])
        first = bytes(f.data[:n]); text = asmlist.decode(f)[0][0]; t = t.replace('mov eax, dword ptr [ecx]', f'{text.mnemonic} {text.op_str}', 1).replace('mov edx, dword ptr [ecx + 4]\n\t\t', '')
        return verdict(makes(t, [{'file': 'x.cpp', 'function': 'one', 'hex': first.hex()}, {'file': 'x.cpp', 'function': 'two', 'hex': '0f31'}], True), ('one', 'two'))
    finally: asmlist.cores = old
@attack('assembly: two entries for the same original bytes', 'one place of the original is cited as evidence twice')
def r7(): return sc(own('one') + own('two'), [ent('one', TSC[0]), ent('two', TSC[0])])
@attack('assembly at another address than cited', 'the block is genuine and its function equal, but the entry cites a place that no function of the build has')
def r8():
    b = 'src/granny/bink/bink_decode.c'; e = [{'file': 'src/granny/lock_counter.h', 'function': 'lock_increment', 'size': 3, 'sites': [x]} for x in ('granny:0x3d4df', 'granny:0x17f2')]
    us = [{'src': b, 'module': 'granny', 'profile': 'bink'}]; fs = M.settle(list(M.functions(Obj(cc.build(ROOT / b, M.PROFILES['bink'])), 'granny', b)))
    for f in fs: f.state = 'STRICT' if f.name == '_feed_sound@4' or f.name.endswith('|_feed_sound') else f.state     # alone, its targets in other files are not proven; its bytes are
    r = []
    for x in e: r.append([w for _, w in asmlist.judge(fs, [x], asmlist.spans(fs, us, [x], [0]), [0])])
    return [('REJECTED' if r[0] == [] and any('other addresses' in w for w in r[1]) else 'STRICT', b, str(r))]
def inside(t, core): f = list(M.functions(Obj(cc.build(t, DLL)), 'p3shared', 'x.cpp'))[0]; return core in f.data, asmlist.places(f, core)
@attack('bytes of a core inside other instructions (positive control)', 'xorps in xorpd, rdtsc in a number, lock inc across two instructions: the bytes are there, the instruction is not')
def r9():
    r = [inside('void f() { __asm xorpd xmm0, xmm0 }', bytes.fromhex('0f57c0')), inside('unsigned int f() { return 0xc0310fc0; }', bytes.fromhex('0f31')),
         inside('void f() { __asm { mov eax, 0f0000000h\n inc byte ptr [eax] } }', bytes.fromhex('f0fe00'))]
    return [('STRICT (control)' if all(a and not b for a, b in r) else 'ERROR', 'x.cpp', str(r))]
@attack('core with another stack slot', 'the same instructions, but the operand lies elsewhere in the frame: a search for bytes would miss it')
def r10(): a, b = inside('int f(int a, int b, int c, int d) { int r; __asm { mov eax, d\n mul ecx\n mov ecx, d\n div ecx\n mov r, eax } return r; }', bytes.fromhex('f7e18b4d08f7f1')); return [('REJECTED' if not a and len(b) == 1 else 'STRICT', 'x.cpp', str((a, b)))]
@attack('attribution from another function', 'the marked build is not the same code: nothing may be attributed')
def r11(): f, g = [list(M.functions(Obj(cc.build(x, DLL)), 'p3shared', 'x.cpp'))[0] for x in (own('f'), asmlist.marked('int k;\n' + own('f').replace('unsigned int t;', 'unsigned int t; k *= 5;'), [ent('f', TSC[0])], 0))]; r = asmlist.attribute(f, g); return [('REJECTED' if not r else 'STRICT', 'x.cpp', str(r))]


# --- assembler files (tools/nasm.py) ------------------------------------------------------------------------------------
import nasm
UN = 'src/p3shared/simd/'
def asm(t, unit='x.asm', change=None):
    """run a source text through the build, the comparator and the checks of the gate"""
    o = nasm.adapt(nasm.assemble(t)); fs = M.settle(list(M.functions(o, 'p3shared', unit))); bad = [x for x in nasm.check(fs, [({'module': 'p3shared', 'src': unit}, o)]) if x[0].startswith(unit)]
    return [('REJECTED' if bad else f.state, f'{f.name} (bytes: {f.state})', '; '.join(map(' '.join, bad))[:180]) for f in fs[:1]] or [('REJECTED' if bad else 'STRICT', unit, str(bad)[:180])]


def simd(name): return (ROOT / UN / name).read_text(encoding='latin1').replace('%include "p3_simd.inc"', (ROOT / UN / 'p3_simd.inc').read_text(encoding='latin1'))


@attack('assembler file (positive control)', 'the real vector file')
def n0(): return [('STRICT (control)' if s == 'STRICT' else 'ERROR', n, w) for s, n, w in asm(simd('vec3.asm'), UN + 'vec3.asm')]
@attack('assembler file: compiled C++ function rewritten as assembly', 'default_div gives the same bytes; the original has no sign of an assembler there')
def n1(): return asm('\tglobal ?default_div@@YAMMM@Z\nsection .text\n?default_div@@YAMMM@Z:\n\tfld dword [esp + 4]\n\tfdiv dword [esp + 8]\n\tret\n')
@attack('assembler file: one instruction changed', 'an operand of the real vector file')
def n2(): return asm(simd('vec3.asm').replace('fmul	dword [edx + vec3.y]', 'fmul	dword [edx + vec3.x]', 1), UN + 'vec3.asm')
def ns(p, t, listed=('x.asm',)): r = nasm.scan({p: t}, set(listed)); return [('REJECTED' if r else 'STRICT', p, str(r)[:160])]
@attack('assembler file: bytes in the code', 'db in .text')
def n3(): return ns('x.asm', 'section .text\n_f:\n\tdb 0x89, 0xe5\n\tret\n')
@attack('assembler file: bytes from a macro', 'dd in an include file')
def n4(): return ns('x.inc', '%macro body 0\n\tdd 0x12345678\n%endmacro\n')
@attack('assembler file: original included', 'incbin, in a data section')
def n5(): return ns('x.asm', 'section .data\n\tincbin "p3shared.dll", 0x2f6b0, 127\n')
@attack('assembler file: bytes in a third section', 'code in a section of its own name')
def n6(): return ns('x.asm', 'section .code2 code\n\tret\n')
@attack('assembler file: not on the list', 'a new file next to the approved ones')
def n7(): return ns('y.asm', 'section .text\n\tret\n')
@attack('assembler file: unused constant changed', 'no code reads it, so only the comparison of whole sections can see it')
def n8():
    from pathlib import Path
    us = nasm.units(); old = ROOT / UN / 'constants.asm'; t = old.read_text(); new = t.replace('dd 49152.0', 'dd 49153.0'); assert new != t
    objs = [(u, nasm.adapt(nasm.assemble(new if u['src'].endswith('constants.asm') else ROOT / u['src']))) for u in us]
    fs = M.settle([f for u, o in objs for f in M.functions(o, u['module'], u['src'])]); bad = nasm.check(fs, objs)
    return [('REJECTED' if bad else 'STRICT', f'{sum(f.state == "STRICT" for f in fs)} functions still strict', str(bad)[:160])]


# --- MASM files (tools/masm.py) -----------------------------------------------------------------------------------------
import masm
MM = 'src/granny/bink/has_mmx.asm'
def ml(t, unit=MM, module='granny'):
    o = masm.load(t); u = {'module': module, 'src': unit}; fs = M.settle(list(M.functions(o, module, unit))); bad = masm.check(fs, [(u, o)]) + masm.scan({unit: t})
    return [('REJECTED' if bad else f.state, f'{f.name} (bytes: {f.state})', '; '.join(map(' '.join, bad))[:180]) for f in fs[:1]] or [('REJECTED' if bad else 'STRICT', unit, str(bad)[:180])]
def mmx(*change):
    t = (ROOT / MM).read_text(encoding='latin1')
    for a, b in change: assert a in t, a; t = t.replace(a, b, 1)
    return t
@attack('MASM file (positive control)', 'the real file')
def ml0(): return [('STRICT (control)' if s == 'STRICT' else 'ERROR', n, w) for s, n, w in ml(mmx())]
@attack('MASM file: one instruction changed', 'another feature bit')
def ml1(): return ml(mmx(('800000h', '400000h')))
@attack('MASM file: text behind the code changed', 'no code reads it, so only the comparison of the whole section can see it')
def ml2(): return ml(mmx(('1998-1999', '1998-1998')))
@attack('MASM file: text behind the code left out', 'the object would end inside the text of the original')
def ml3(): return ml(re.sub(r'(?m)^\tdb.*$', '', mmx()))
@attack('MASM file: bytes in the function', 'cpuid as db')
def ml4(): return ml(mmx(('\tcpuid\n', '\tdb\t0fh, 0a2h\n')))
@attack('MASM file: bytes in the function as text', 'plain characters are code too')
def ml5(): return ml(mmx(('push\tebx', 'db\t"S"')))
@attack('MASM file: compiled C++ function rewritten as assembly', 'granny 0x1000 region: the original has no sign of MASM')
def ml6(): ok, why = masm.origin('granny', 0x10f0); return [('STRICT' if ok else 'REJECTED', '0x10f0', why)]


# --- granny.dll: rules that only this module needs (RTTI word in front of a vtable, place of the initialisers from a header, compiler by profile, lock prefix) ----------------------------
GR, NA = M.PROFILES['granny'], 'src/granny/null_affector.cpp'
def gtext(x): return (ROOT / 'src/granny' / x).read_text(encoding='utf-8')
def affector(*change, flags=GR, bind=None):
    """cas::null_affector with its headers written out, so that a change can reach them"""
    t = gtext('granny_types.h') + gtext('animation_affector.h') + gtext('null_affector.cpp')
    for a, b in change: assert a in t, a; t = t.replace(a, b)
    return settle('granny', (t, flags, NA), bind=bind)
def inits(fs): return [st(f) for f in fs if '|_$E' in f.name]
def none(r): return [('STRICT', n, 'accepted ' + w) for s, n, w in r if s in ('STRICT', 'FLAGGED')] or r     # not one of them may be accepted, not even with a remark
def clean(r): return [('STRICT (control)' if s in ('STRICT', 'FLAGGED') else 'ERROR', n, w) for s, n, w in r]
@attack('granny unit (positive control)', 'constructor with its vtable and RTTI records, and the 12 initialisers of the header')
def g0(): fs = affector(); r = inits(fs); return clean(res(fs, '??0null_affector') + r) + ([] if len(r) == 12 else [('ERROR', '', f'{len(r)} initialisers')])
@attack('granny RTTI of another class', 'the class has another name, everything else is equal and bound to the right addresses: only the RTTI records tell')
def g1(): return res(affector(('null_affector', 'nill_affector'), bind={'??0nill_affector@cas@@QAE@XZ': (0x1dc60, 'test'), '??_7nill_affector@cas@@6B@': (0x5f6c8, 'test')}), '??0nill_affector')
@attack('granny without RTTI', 'the word in front of the vtable is missing; the original has one')
def g2(): return res(affector(flags=[f for f in GR if f != '-GR']), '??0null_affector')
@attack('granny initialiser constant', 'one of the bit patterns that the initialisers copy is wrong')
def g3(): return none(inits(affector(('0x7F800000', '0x7F800001'))))
@attack('granny initialiser order', 'two constants of the header change places')
def g4(): return none(inits(affector(('Infinity32Bits = 0x7F800000', 'Infinity32Bits = 0xFFC00000'), ('Indefinite32Bits = 0xFFC00000', 'Indefinite32Bits = 0x7F800000'))))
@attack('granny one initialiser too many', 'the unit has a constant that the original does not have')
def g5(): return none(inits(affector(('// 73 files', 'static real32 const Extra = *(real32 const *)&"abcd";\n// 73 files'))))
@attack('granny with the compiler of the game', 'the profile names another build of Visual C++: the names of the trees must not be ignored')
def g6(): a, b = [cc.compiler(f) for f in (GR, M.PROFILES['bink'])]; ok = a[0] != b[0] != cc.TREE != a[0] and not any(x[:1] == '@' for x in a[1] + b[1]) and cc.compiler(DLL) == (cc.TREE, DLL); return [('MISMATCH' if ok else 'STRICT', str(a[0]), str(b[0]))]
LK = 'inline void Increment(long volatile *A)\n{\n\t__asm {\n\t\tmov eax, A\n\t\tlock inc [eax]\n\t}\n}\n'
def LE(): return [{'file': 'x.cpp', 'function': 'Increment', 'size': 3, 'sites': ['granny:0x17f2', 'granny:0x1de2']}]
@attack('lock prefix (positive control)', 'the listed lock inc of the exports')
def g7(): r = asmlist.scan({'x.cpp': LK}, LE()); return [('ERROR' if r else 'STRICT (control)', 'x.cpp', str(r))]
@attack('lock with another instruction', 'lock dec where the original has lock inc')
def g8(): return sc(LK.replace('lock inc', 'lock dec'), LE())
@attack('inc without the lock', 'the prefix is missing: an ordinary inc is something the compiler makes')
def g9(): return sc(LK.replace('lock inc', 'inc'), LE())
# A gap that holds the unit's own numbers and behind them the RTTI word of its own vtable: 0x5ff44-0x5ff6c, raw_motion.cpp
def raw(*change, flags=GR, bind=None):
    """raw_motion.cpp with the header of the numbers written out in front, so that a change can reach it"""
    t = gtext('geometry_constants.h') + gtext('raw_motion.cpp')
    for a, b in change: assert a in t, a; t = t.replace(a, b)
    return settle('granny', (t, flags, 'src/granny/raw_motion.cpp'), bind=bind)
@attack('granny gap of two parts (positive control)', 'the 30 initialisers whose constants stand in front of six numbers and the RTTI word of the own vtable')
def h0(): r = inits(raw()); return clean(r) + ([] if len(r) == 30 else [('ERROR', '', f'{len(r)} initialisers')])
@attack('granny gap: a number is wrong', 'the last of the six numbers in front of the RTTI word has another value')
def h1(): return none(inits(raw(('Epsilon64 = DBL_EPSILON', 'Epsilon64 = DBL_EPSILON * 2'))))
@attack('granny gap: a number is missing', 'five numbers and the RTTI word: the gap is not explained as a whole')
def h2(): return none(inits(raw(('inline real64 Epsilon(real64) { return Epsilon64; }', ''))))
@attack('granny gap: a number too many', 'a seventh number stands in front of the RTTI word')
def h3(): return none(inits(raw(('inline real64 Epsilon(real64) { return Epsilon64; }', 'static real64 const Extra64 = 3.25;\ninline real64 Extra(real64) { return Extra64; }\ninline real64 Epsilon(real64) { return Epsilon64; }'))))
@attack('granny gap: no RTTI word', 'the numbers are right, but the unit writes no RTTI: nothing of ours is the last word')
def h4(): return none(inits(raw(flags=[f for f in GR if f != '-GR'])))
@attack('granny gap: vtable elsewhere', 'the numbers are right, but the own vtable is bound to another address than the end of the gap')
def h5(): return none(inits(raw(bind={'??_7raw_motion_handler@cas@@6B@': (0x5ff7c, 'test')})))
@attack('granny gap: RTTI of another class', 'numbers and address are right, but the records behind the word name another class')
def h6(): return none(inits(raw(('#include "granny/motion.h"', MOTION), ('raw_motion_handler', 'row_motion_handler'), bind={'??_7row_motion_handler@cas@@6B@': (0x5ff6c, 'test')})))
MOTION = gtext('motion.h')


def one(x):
    name, why, fn = x
    try: return name, why, globals()[fn]()
    except BaseException as e: return name, why, [('ERROR', '', repr(e)[:400])]


def main(a):
    v = '-v' in a; a = [x for x in a if x != '-v']; todo = [x for x in A if not a or a[0] in x[0]]; good = 0
    with ProcessPoolExecutor(8, max_tasks_per_child=1) as ex:
        for name, why, r in ex.map(one, todo):
            c = '(positive control)' in name; err = any(s == 'ERROR' for s, _, _ in r)
            ok = not err and (all(s in ('STRICT (control)', 'FLAGGED') for s, _, _ in r) if c else any(s != 'STRICT' for s, _, _ in r)); good += ok
            if v or not ok:
                print(f"  {'ok  ' if ok else 'FAIL'} {name}: {why}")
                for s, n, w in r: print(f"         {s} {n[:70]} {w[:200]}")
    print(f'attacks repelled: {good}/{len(todo)}'); return int(good != len(todo))


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))

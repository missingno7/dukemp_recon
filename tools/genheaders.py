"""First-draft headers of the Prism3D API in db/headers/, and their acceptance test.

  python -I tools/genheaders.py           write db/headers/*.h from db/api.json, db/api_classes.json, db/pmd_types.h
  python -I tools/genheaders.py --glue    rebuild the generated *_if_init functions of all DLLs and compare the bytes
  python -I tools/genheaders.py --negative   the test must reject damaged headers
  python -I tools/genheaders.py --test    compile stub TUs with the pinned VC6 SP5 PP and compare the emitted decorated names

Declarations come from decorated names (PROVEN) and, for the classes in pmd.dll's CodeView, from the complete original definition (PROVEN).
A class without CodeView layout keeps "layout unknown": no member is invented.  P3_API is dllexport in p3shared.dll and dllimport elsewhere;
P3_IF(ret, name, args) is an exported C function in the providing module and a function pointer global in its clients (the vexgen *_if glue)."""
import collections, json, re, struct, sys, time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import demangle as D, pelib
ROOT = Path(__file__).resolve().parent.parent; OUT = ROOT / 'db/headers'
API, CLS = json.loads((ROOT / 'db/api.json').read_text()), json.loads((ROOT / 'db/api_classes.json').read_text())
CB = {r['name']: r for r in CLS}
# cluster -> classes (free functions by prefix below).  Order is resolved topologically.
CLUSTER = {
    'math': 'vec2_t vec3_t vec4_t quat_t matrix_t axial_t bbox_t bsphere_t rect_t srect_t region_t randomizer_t',
    'containers': 'bmem_manager vptrlist_t vdatalist_t vptrhash_t vdatahash_t accel_t accel_table_t id_sys_t dstring_t mbio_t arg_t spatialhash_t tmatcher_t font_data_t',
    'process': 'vprocess_t dlguard_proc_t pmd_dlguard_t game_proc_t vtimer_t',
    'memory': 'c_link_t c_item_t c_item_ops memory_manager',
    'defs': 'def_obj_t def_pool_t text_parser_t cvar_t',
    'evalue': 'evalue_def_t wire_t pin_t pin_acc_t',
    'entity': 'entity_base_t entity_t rpl_data_t edit_draw_command_t cdata_t object_e light_t mass_t material_t logic_e texture_e particle_texture_e',
    'entities': 'world_e area_e entry_point_e camera_e decal_e force_e inventory_e light_e particle_e sound_e spawnpoint_e startpos_e',
    'collide': 'colldesc_t collision_history_t cd_object_t cd_box_t cd_8hedr_t cd_mesh_t cd_multi_t vis_t visbsp_entry_t',
    'device': 'hw_device_t inp_device_t snd_device_t',
    'render': None,                                          # every remaining CodeView type
    'pml': 'pml_buffer_t', 'model': 'pmd_part_t pmd_header_t pmd_packed_data_t pmd_animation_t model_inst_t'}
FWD = []
WHERE = {c: k for k, v in CLUSTER.items() if v for c in v.split()}
FREE = [(r'me_|evaluedef', 'evalue'), (r'hbmp_|rgb_|rgba_|pcx_|png_|tga_|jpeg|decompress_jpeg|detect_jpeg|read_jpeg|get_jpeg|store_palette|map_|default_|scheise', 'image'),
        (r'crc|adler', 'checksum'), (r'z_', 'zlib'), (r'v_|p3d|p3shared|bit_|get_cpuflag', 'system'), (r'vtmr', 'process'), (r'cdata_|draw_kdop|bad_kdop|gdata', 'collide'),
        (r'r_ops', 'render'), (r'light_env', 'entities'), (r'mm_mem|mem(cpy|set)32', 'system'), (r'', 'math')]
nn = lambda s: re.sub(r'\s+|\w+::|__cdecl', '', s.replace('unsigned char', 'bool').replace('(void)', '()').replace('virtual ', '').replace('static ', ''))


def mdecl(d, short=True):
    """C++ declaration of a parsed decorated method/function/data (unqualified)."""
    t = d['type']
    if d['kind'] == 'data': return D.decl(t, d['base'])
    if d.get('special') == 'conversion': t = t[:2] + (None,) + t[3:]
    cc = '' if t[1] == '__thiscall' or (t[1] == '__cdecl' and (d['static'] or not d['scope'] or t[3][-1] == ('prim', '...'))) else t[1]
    own = d['scope'][-1] + '::' if d['scope'] and short and '::' not in d['base'] else None
    r = D.decl(('func', cc, *t[2:]), d['base']); return r.replace(own, '') if own else r


def methods(c):
    return [D.parse(m[3]) for m in CB[c]['methods'] + CB[c]['statics'] if '`' not in m[0]] if c in CB else []


def flit(v): return repr(struct.unpack('<f', struct.pack('<I', v))[0]) + 'f'


def finish(d, txt):
    """Default arguments (constructor closure) and in-class bodies (exported string literal)."""
    c = '::'.join(d['scope']); r = CB.get(c, {}); body = dict(r.get('inline_in_class', ())).get(d['name'])
    if d.get('special') == 'ctor' and r.get('ctor_defaults') and len(d['type'][3]) == len(r['ctor_defaults']) and d['type'][3][0] != ('prim', 'void'):
        a = [D.decl(t) + ' = ' + (flit(v) if t == ('prim', 'float') else str(v)) for t, v in zip(d['type'][3], r['ctor_defaults'])]
        return f"{d['base']}({', '.join(a)});  // default arguments: `default constructor closure'"
    return txt + (f' {{ return "{body}"; }}' if body else ';')


def cv_chunks():
    """Top-level blocks of db/pmd_types.h in its (topological) order: name -> lines; plus the typedef lines."""
    L = (ROOT / 'db/pmd_types.h').read_text(encoding='latin1').splitlines(); out, tds, i = {}, [], 0
    while i < len(L):
        m = re.match(r'(class|struct|union|enum) (\w+)[^;]*\{', L[i])
        if m:
            j = i
            while not L[j].startswith('};'): j += 1
            out[m[2]] = L[i:j + 1]; i = j
        elif L[i].startswith('typedef'): tds.append(L[i])
        elif re.fullmatch(r'(class|struct) \w+;', L[i]): FWD.append(L[i])
        i += 1
    return out, tds


def merge(c, L):
    """CodeView definition with the decorated names merged in: P3_API on the exported members, bool resolved, bodies/defaults added."""
    left = methods(c); out = []
    for l in L:
        s = re.match(r'^    (?! )((?:virtual |static )?[^{};]*\)(?: const)?|static [^;(]+);(.*)$', l)
        if s and not s[1].startswith('typedef'):
            hit = next((d for d in left if nn(mdecl(d)) == nn(s[1])), None)
            if hit:
                left.remove(hit); q = 'virtual ' if s[1].startswith('virtual ') or hit.get('virtual') else 'static ' if hit['static'] else ''
                l = f"    P3_API {q}{finish(hit, mdecl(hit))}{'' if '// default' in l else re.sub(r' *// bool[?]', '', s[2])}"
        out.append(l)
    if left:                                                 # exported but absent from (or different in) the CodeView record
        at = len(out) - 1; ins = ['    // exported, not in the CodeView definition (compiler generated destructor or changed header)']
        acc = None
        for d in left:
            if d['access'] != acc: ins.append(d['access'] + ':'); acc = d['access']
            ins.append(f"    P3_API {'virtual ' if d.get('virtual') else 'static ' if d['static'] else ''}{finish(d, mdecl(d))}")
        out[at:at] = ins
    return out, left


def purecalls(m):
    """Import thunks jmp [_purecall]."""
    s = next(s for s, (d, n) in m.imports.items() if n == '_purecall'); v = b'\xff\x25' + struct.pack('<I', s + m.base); p = m.img.find(v)
    while p >= 0: yield p, v; p = m.img.find(v, p + 1)


def fresh(c):
    """Class known only from decorated names: introduced virtuals in slot order, then the rest grouped by access."""
    r = CB[c]; b = r.get('base'); L = [f"class {c}{' : public ' + b if b else ''} {{  // layout unknown" + ('' if r['key'] else '; class key unknown') +
                                       (f"; base: {r['base_source']}" if b else '')]
    ms = methods(c); order = {}; pure = []; m = pelib.mod('p3shared'); pc = {t for t, n in purecalls(m)}
    match = lambda d, x: d.get('virtual') and (d.get('special') == 'dtor' if x == '~' else nn(mdecl(dict(d, type=('func', '', None) + d['type'][3:]))) == nn(x))
    for n, t, nm, src, intro, st in r.get('slots', ()):
        if intro != c or not nm: continue
        x = [nm] if isinstance(nm, str) else nm; d = next((d for d in ms if d['name'] not in order and any(match(d, y) for y in x)), None)
        if d: order[d['name']] = (n, isinstance(nm, list), src)
        elif int(t, 16) in pc:                               # pure virtual: the declaration is that of its overrides
            o = next((d for k in CB for d in methods(k) if match(d, x[0])), None)
            if o: pure.append((n, o)); order[id(o)] = (n, False, src)
    ms.sort(key=lambda d: (d['name'] not in order, order.get(d['name'], (0,))[0])); acc = None
    for n, o in pure: ms.append(dict(o, name=id(o), pure=True))
    ms.sort(key=lambda d: (d['name'] not in order, order.get(d['name'], (0,))[0]))
    for d in ms:
        if d.get('pure'):
            if acc != 'public': L.append('public:'); acc = 'public'
            L.append(f"    virtual {mdecl(d)} = 0;  // vslot {order[d['name']][0]}; pure (_purecall), declaration from its overrides"); continue
        if d['access'] != acc: L.append(d['access'] + ':'); acc = d['access']
        o = order.get(d['name']); note = f"  // vslot {o[0]}{' (order within an identical-code group unknown)' if o[1] else ''}" if o else ''
        L.append(f"    P3_API {'virtual ' if d.get('virtual') else 'static ' if d['static'] else ''}{finish(d, mdecl(d))}{note}")
    return L + ['};']


def types():
    k = {}
    for r in API['exports'] + API['imports']:
        if r['name'][:1] == '?' and r['name'][:4] != '??_C' and r.get('dll', 'p3shared.dll') == 'p3shared.dll':
            for _, key, n in D.walk(D.parse(r['name']).get('type') or ()): k[n] = D.KEY[key]
    return k


def put(p, t):
    for k in range(20):                                      # a scanner may hold a just written file for a moment
        try: return p.write_text(t, encoding='latin1', newline='\n')
        except PermissionError: time.sleep(.2)
    raise SystemExit(f'cannot write {p}')


def generate():
    chunks, tds = cv_chunks(); keys = types(); unmatched = {}; text = {}
    for c, L in chunks.items():
        if L[0].startswith('enum'): text[c] = L
        else: text[c], u = merge(c, L); unmatched.update({c: u} if u else {})
    for c in CB:
        if c not in chunks: text[c] = fresh(c)
    where = lambda c: 'enums' if text[c][0].startswith('enum') else WHERE.get(c, 'render')
    need = {}
    for c, L in text.items():
        s = '\n'.join(re.sub(r'//.*', '', l) for l in L); need[c] = {b for b in re.findall(r': public (\w+)', L[0])} | \
            {t for t in re.findall(r'^ +(?:const )?(\w+) \w+(?:\[\d+\])*;', s, re.M) if t in text and t != c} | {c2 for c2 in re.findall(r'\b(\w+)::\w+', s) if c2 in text and c2 != c}
    order, state = [], {}
    def visit(c):
        if state.get(c) == 1: raise SystemExit(f'cycle at {c}')
        if c in state: return
        state[c] = 1; [visit(x) for x in sorted(need[c]) if x in text]; state[c] = 2; order.append(c)
    for c in list(chunks) + sorted(CB): visit(c)
    files = collections.defaultdict(list); inc = collections.defaultdict(set)
    for c in order:
        files[where(c)] += text[c] + ['']
        inc[where(c)] |= {where(x) for x in need[c] if x in text} - {where(c), 'enums'}
    for r in API['exports']:                                 # free functions and data
        if r['module'] != 'p3shared' or r['name'][:4] == '??_C' or r['name'].startswith('DLL_'): continue
        if r['name'][0] == '?':
            d = D.parse(r['name'])
            if d['scope']: continue
            files[next(f for p, f in FREE if re.match(p, d['base']))].append(f"{'extern ' if d['kind'] == 'data' else ''}P3_API {mdecl(d)};")
        else:
            p = next((x for x in API['pointers'] if x['name'] == r['name']), {}); f = next(f for q, f in FREE if re.match(q, r['name']))
            if p.get('sig'): files[f].append(f'extern "C" P3_API {p["sig"]};  // {p["source"]}')
            elif r['kind'] == 'code': files[f].append(f'P3_UNPROVEN_FN({r["name"]});')
            else: files[f].append(f'P3_UNPROVEN({r["name"]});  // {"function pointer, signature unknown" if p.get("evidence") == "function_pointer" else "data, type unknown"}')
    # cluster graph must be acyclic
    def reach(a, seen):
        for b in inc[a]:
            if b not in seen: seen.add(b); reach(b, seen)
        return seen
    for f in list(inc):
        if f in reach(f, set()): raise SystemExit(f'header cycle through {f}: {sorted(inc[f])}')
    OUT.mkdir(parents=True, exist_ok=True)
    old = set(OUT.glob('*.h'))
    names = set(keys) | set(text)
    fwd = [f"{'class' if n not in keys and text[n][0].startswith('class') else keys.get(n) or text[n][0].split()[0]} {n};" + ('  // class key unknown' if n in CB and not CB[n]['key'] else '')
           for n in sorted(names) if '::' not in n and keys.get(n) != 'enum' and not (n in text and text[n][0].startswith('enum')) and not n.startswith('_')]
    fwd += sorted({l for l in FWD if l.split()[1][:-1] not in names})
    opaque = [f'enum {n};  // enumerators unknown' for n in sorted(keys) if keys[n] == 'enum' and n not in text]
    base = [f'// {OUT.name}/: generated by tools/genheaders.py; do not edit.', '#ifndef P3_TYPES_H', '#define P3_TYPES_H', '#include <windows.h>', '#include <stdio.h>', '#include <stdarg.h>', '#include <sys/stat.h>',
            '', '// p3shared.dll was built with per-member __declspec(dllexport); its clients call through __imp_ (dllimport).', '#ifndef P3_API', '#define P3_API __declspec(dllimport)', '#endif',
            '// Exported undecorated names whose declaration is not proven: name only.', '#define P3_UNPROVEN(name) extern "C" P3_API void *name', '#define P3_UNPROVEN_FN(name) extern "C" P3_API void name(void)', '',
            '// Run-time resolved C API.  P3_PROVIDER: the exporting module; otherwise the client side pointer filled by GetProcAddress.', '#ifdef P3_PROVIDER',
            '#define P3_IF(ret, name, args) extern "C" __declspec(dllexport) ret __cdecl name args', '#define P3_IF_UNPROVEN(name) extern "C" __declspec(dllexport) void __cdecl name(void)', '#else',
            '#define P3_IF(ret, name, args) extern "C" ret (__cdecl *name) args', '#define P3_IF_UNPROVEN(name) extern "C" void (__cdecl *name)(void)', '#endif',
            '#define P3_IF_CPP(ret, name, args) extern ret (__cdecl *name) args  // dead client pointer, C++ linkage in pmd.dll', '', *fwd, '', *opaque, '']
    put(OUT / 'p3_types.h', '\n'.join(base + [l for c in order if where(c) == 'enums' for l in text[c]] + ['', *[t for t in tds if '::' not in t], '', '#endif', '']))
    for f, L in files.items():
        if f == 'enums': continue
        extra = [t for t in tds if '::' in t and WHERE.get(re.search(r'(\w+)::', t)[1]) == f]; g = f'P3_{f.upper()}_H'
        put(OUT / f'p3_{f}.h', '\n'.join([f'#ifndef {g}', f'#define {g}', '#include "p3_types.h"', *[f'#include "p3_{i}.h"' for i in sorted(inc[f])], '', *L, *extra, '#endif', '']))
    groups = collections.defaultdict(list); prov = collections.defaultdict(list)
    cpp = {n for n, x in pmd_globals().items() if x[0] == '?'}   # client pointers with C++ linkage: no header declared them any more
    for r in API['cfuncs']:
        n = r['name']
        if n.startswith('DLL_') or re.match(r'Get|Message|Sym', n) or r['module'] in ('p3shared', 'duke_base'): continue
        g = n.split('_')[0]; g = {'verbose': 'message', 'warning': 'message', 'error': 'message', 'strace': 'message', 'v': 'message', 'citem': 'ci', 'mem': 'mm', 'gl': 'rend', 'tmr': 'sys'}.get(g, g)
        if r.get('sig'): m = re.match(r'(.*?)__cdecl ' + n + r'(\(.*\))$', r['sig']); l = f"P3_IF{'_CPP' if n in cpp else ''}({m[1].strip()}, {n}, {m[2]});" + ('  // bool or unsigned char' if 'uchar_or_bool' in r['sig'] else '') + (f"  // {r['source']}" if r['evidence'] == 'strong' else '')
        else:
            k = {'inferred_site': f"{r['args']} argument words (call sites)", 'inferred_both': f"{r['args']} argument words (call sites and callee)", 'lower_bound': f"at least {r['args']} argument words (callee)", 'unknown': 'nothing known'}[r['evidence']]
            l = f'P3_IF_UNPROVEN({n});  // {k}'
        groups[g].append(l + ('' if r['module'] else '  // dead: requested by the glue, exported by no module')); prov[g].append((n, r['module'], bool(r['module'])))
    for r in API['exports']:
        if r['module'] == 'prism3d' and r['name'][0] == '?': d = D.parse(r['name']); groups[d['base'].split('_')[0]] += ['#ifdef P3_PROVIDER', f'__declspec(dllexport) {mdecl(d)};  // sic: exported with C++ linkage because the definition is misspelled', '#endif']
    for g, L in groups.items():
        h = f'IF_{g.upper()}_H'; put(OUT / f'if_{g}.h', '\n'.join([f'#ifndef {h}', f'#define {h}', '#include "p3_types.h"', '#ifndef P3_BOOL8', '#define P3_BOOL8', 'typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char', '#endif', '', *L, '', '#endif', '']))
    for p in old - {OUT / 'p3_types.h', *(OUT / f'p3_{f}.h' for f in files), *(OUT / f'if_{g}.h' for g in groups)}: p.unlink()
    return dict(files=len(files) + len(groups), classes=len(text), unmatched=unmatched, text=text, order=order, where=where, chunks=chunks)


# ---- acceptance test ---------------------------------------------------------------------------------------------------------
def coff(o):
    n, = struct.unpack_from('<H', o, 2); p, ns = struct.unpack_from('<II', o, 8); st = p + 18 * ns; sec, sy, i = [], [], 0
    for k in range(n):
        h = o[20 + 40 * k:60 + 40 * k]; z, q, rp, _, nr = struct.unpack_from('<IIIIH', h, 16)
        sec.append((h[:8].rstrip(b'\0').decode(), o[q:q + z], [struct.unpack_from('<IIH', o, rp + 10 * j) for j in range(nr)]))
    while i < ns:
        r = o[p + 18 * i:p + 18 * i + 18]; nm = r[:8]
        if nm[:4] == b'\0' * 4: a = st + int.from_bytes(nm[4:], 'little'); nm = o[a:o.index(b'\0', a)]
        sy += [(nm.rstrip(b'\0').decode('latin1'), *struct.unpack_from('<IhHBB', r, 8))] + [None] * r[17]; i += 1 + r[17]
    return sec, sy


def exported(sec):
    t = b''.join(s[1] for s in sec if s[0] == '.drectve').decode('latin1'); return {x.split(',')[0]: x.endswith(',DATA') for x in re.findall(r'[/-]EXPORT:(\S+)', t, re.I)}


def explib(o, ex):
    """Import library built by LIB 6.00 from the stub object alone; the .exp name table must reproduce ordinal and order of the original."""
    import cc, shutil, subprocess, tempfile
    d = Path(tempfile.mkdtemp(dir=ROOT / 'build/tmp'))
    try:
        (d / 'p3shared.obj').write_bytes(o); r = subprocess.run([str(cc.TREE / 'VC98/BIN/LIB.EXE'), '/nologo', '/def', '/name:p3shared.dll', '/out:p3shared.lib', 'p3shared.obj'], cwd=d, env=cc.env(d), capture_output=True, text=True)
        if not (d / 'p3shared.exp').exists(): raise SystemExit(r.stdout + r.stderr)
        sec, _ = coff((d / 'p3shared.exp').read_bytes()); b = next(s[1] for s in sec if s[0] == '.edata'); L = (d / 'p3shared.lib').read_bytes(); shutil.copy(d / 'p3shared.lib', ROOT / 'build/workers/API/p3shared.lib')
    finally: shutil.rmtree(d, ignore_errors=True)
    obase, nf, nn_ = struct.unpack_from('<III', b, 16); names = b[b.index(b'p3shared.dll\0') + 13:].split(b'\0')[:nn_]; names = [x.decode('latin1') for x in names]
    want = [r['name'] for r in sorted((r for r in API['exports'] if r['module'] == 'p3shared'), key=lambda r: r['ordinal'])]
    return sum(a == b for a, b in zip(names, want)), len(want), dict(note=[f'ordinal base {obase}, functions {nf}, names {nn_}, library {len(L)} bytes'])


def zero(t): return '' if t == ('prim', 'void') or t is None else 'return *(%s)0;' % D.decl(('ptr', t[1] if t[0] == 'ref' else t, '')) if t[0] != 'cv' else 'return *(%s)0;' % D.decl(('ptr', t[2], ''))


def negative():
    """Damage one declaration at a time: the acceptance test must notice each."""
    def swap(t): a, b = re.search(r'.*recomp_tree.*\n', t)[0], re.search(r'.*query_box.*\n', t)[0]; return t.replace(a, '@@').replace(b, a, 1).replace('@@', b)
    cases = [('two virtuals of cd_object_t swapped', 'p3_collide.h', swap), ('default argument of cd_multi_t dropped', 'p3_collide.h', lambda t: re.sub(r'(cd_multi_t\(unsigned int|cd_multi_t\(int) = 8', r'\1', t)),
             ('in-class body of area_e::get_default_name dropped', 'p3_entities.h', lambda t: t.replace('{ return "area"; }', ';')), ('base of texture_e changed to entity_base_t', 'p3_entity.h', lambda t: t.replace('class texture_e : public entity_t', 'class texture_e : public entity_base_t')),
             ('kdop_node_t declared as struct', 'p3_types.h', lambda t: t.replace('class kdop_node_t;', 'struct kdop_node_t;'))]
    for n, f, fn in cases:
        def hook():
            p = OUT / f; t = p.read_text(encoding='latin1'); u = fn(t)
            if u == t: raise SystemExit(f'control not applied: {n}')
            put(p, u)
        try: bad = [k.split(':')[0] for k, (a, b, d) in test(hook).items() if a != b or d.get('length_differs') or d.get('extra')]
        except Exception as e: bad = ['compile error: ' + str(e).split('error ')[-1][:70].strip()] if 'error' in str(e) else [repr(e)[:80]]
        print(f'  {"detected" if bad else "MISSED  "} {n}: {bad}')
    generate()


def test(hook=None):
    import cc
    g = generate(); hook and hook(); incs = '\n'.join(f'#include "{p.name}"' for p in sorted(OUT.glob('p3_*.h'))); ifs = '\n'.join(f'#include "{p.name}"' for p in sorted(OUT.glob('if_*.h')))
    dis = '#pragma warning(disable: 4716 4715 4700 4273 4291 4190)\n'; res = {}; FL = ['/O2', '/MD', '/GX', '/W1']
    ex = {r['name']: r['kind'] == 'data' for r in API['exports'] if r['module'] == 'p3shared'}
    # A: the provider side.  Every exported member/function/datum is defined; the .drectve /EXPORT list must equal the export table of p3shared.dll
    body = []
    for n, data in ex.items():
        if n[:4] in ('??_C', '??_F') or n.startswith('DLL_'): continue
        if n[0] != '?':
            p = next((x for x in API['pointers'] if x['name'] == n), {}); r = next(x for x in API['exports'] if x['module'] == 'p3shared' and x['name'] == n)
            body.append(f'{p["sig"]};' if p.get('sig') else f'void {n}(void) {{}}' if r['kind'] == 'code' else f'void *{n};'); continue
        d = D.parse(n); q = '::'.join(d['scope'] + [d['base']])
        if n in dict(CB.get('::'.join(d['scope']), {}).get('inline_in_class', ())): continue
        dd = dict(d, base=q)
        if d['kind'] == 'data': body.append(mdecl(dd) + ';')
        else: body.append(mdecl(dd) + (' ' if d.get('special') != 'ctor' else ' ') + '{ ' + ('' if d.get('special') else zero(d['type'][2])) + ' }' if d.get('special') not in ('operator',) or d['type'][2] is None else mdecl(dd) + ' { ' + zero(d['type'][2]) + ' }')
    sizes = [f"typedef char size_{c}[sizeof({c}) == {CB[c]['codeview_size']} ? 1 : -1];" for c in CB if CB[c].get('codeview_size')]
    src = f'#define P3_API __declspec(dllexport)\n#include <new.h>\n{incs}\n{dis}' + '\n'.join(sizes + body + ['extern "C" __declspec(dllexport) int DLL_register(void) { return 0; }', 'extern "C" __declspec(dllexport) void DLL_shutdown(void) {}']) + '\n'
    (ROOT / 'build/workers/API/stub_provider.cpp').write_text(src); o = cc.build(src, FL, include=(OUT,)); sec, sy = coff(o)
    got = {(k[1:] if k[0] == '_' else k): v for k, v in exported(sec).items()}
    miss, extra, kind = sorted(set(ex) - set(got)), sorted(set(got) - set(ex)), sorted(n for n in set(ex) & set(got) if ex[n] != got[n])
    res['A provider: p3shared export table'] = (len(ex) - len(miss), len(ex), dict(missing=miss, extra=extra, data_flag_differs=kind))
    res['A3 LIB /DEF on the stub object: ordinals and name order'] = explib(o, ex)
    # A2: the virtual tables emitted for those classes, slot by slot, against the original tables
    vt = {}
    for nm, v, s, ty, sc, au in [x for x in sy if x]:
        if nm.startswith('??_7') and s > 0: vt[D.parse(nm)['scope'][-1] if D.parse(nm)['scope'] else nm] = [sy[r[1]][0] for r in sorted(sec[s - 1][2])]
    ok = tot = exact = 0; bad = []; lens = []; pcs = {t for t, _ in purecalls(pelib.mod('p3shared'))}; rva = collections.defaultdict(set)
    for r in API['exports']:
        if r['module'] == 'p3shared': rva[r['name']].add(int(r['rva'], 16))
    for c in CLS:
        if c['name'] not in vt or 'slots' not in c: continue
        if len(vt[c['name']]) != len(c['slots']): lens.append((c['name'], len(vt[c['name']]), len(c['slots'])))
        for n, t, nm, src_, intro, st in c['slots']:
            g1 = vt[c['name']][n] if n < len(vt[c['name']]) else None; tot += 1; t = int(t, 16)
            hit = t in pcs if g1 == '__purecall' else t in rva[g1] if g1 in rva else (g1 or '')[:4] in ('??_G', '??_E') and nm == '~'
            ok += bool(hit); bad += [] if hit else [(c['name'], n, nm, g1)]; exact += isinstance(nm, str) and bool(hit)
    res['A2 virtual tables: address of the emitted symbol == original slot'] = (ok, tot, dict(length_differs=lens, bad=bad, order_unknown=[tot - exact]))
    inlined = {n for r in CLS for n, _ in r.get('inline_in_class', ())}
    # B: the client side.  Every p3shared name is referenced through dllimport; the __imp_ symbols must be the export names
    body = []; k = 0
    for n in ex:
        if n[:4] in ('??_C', '??_F') or n.startswith('DLL_'): continue
        k += 1
        if n[0] != '?': body.append(f'void *r{k}() {{ return (void *)&{n}; }}'); continue
        d = D.parse(n); c = '::'.join(d['scope'])
        if not c: body.append(f'void *r{k}() {{ return (void *)&{d["base"]}; }}' if d['kind'] == 'data' else f'void r{k}() {{ {D.decl(("ptr", d["type"], ""), "p")} = {d["base"]}; use(&p); }}'); continue
        a = ', '.join('*(%s)0' % D.decl(('ptr', t[1] if t[0] == 'ref' else t[2] if t[0] == 'cv' else (t[0], t[1], '') if t[0] == 'ptr' else t, '')) for t in d['type'][3] if t[0] != 'prim' or t[1] not in ('void', '...')) if d['kind'] == 'function' else ''
        this = f"(({'const ' if d['kind'] == 'function' and d['type'][4] else ''}{c} *)this)"
        if d['kind'] == 'data': e = f'use(&{c}::{d["base"]});'
        elif d.get('special') == 'ctor': body.append(f'struct r{k} : {c} {{ r{k}(); }}; r{k}::r{k}() : {c}({a}) {{}}'); continue
        elif d['static']: e = f'{c}::{d["base"]}({a});'
        elif d['access'] == 'protected': e = f'{c}::{d["base"]}({a});'
        else: e = f'{this}->{c}::{d["base"]}({a});'
        body.append(f'struct r{k} : {c} {{ void t(); }}; void r{k}::t() {{ {e} }}' if d['access'] == 'protected' else f'struct r{k} {{ void t(); }}; void r{k}::t() {{ {e} }}')
    src = f'#include <new.h>\n{incs}\n{dis}void use(void *); extern void *mem;\n' + '\n'.join(body) + '\n'
    (ROOT / 'build/workers/API/stub_client.cpp').write_text(src); sec, sy = coff(cc.build(src, FL, include=(OUT,)))
    imp = {x[0][6:] for x in sy if x and x[0].startswith('__imp_')}; via = {x[0] for x in sy if x and x[2] == 0 and x[0] in inlined}; imp |= via; imp = {n[1:] if n[0] == '_' else n for n in imp}; want = {n for n in ex if n[:4] not in ('??_C', '??_F') and not n.startswith('DLL_')}
    res['B client: __imp_ names of p3shared'] = (len(want & imp), len(want), dict(missing=sorted(want - imp), extra=sorted(x for x in imp - want if '@' in x)[:50], only_through_vtables=sorted(via)))
    # C: providers and clients of the C API
    pr = [r for r in API['cfuncs'] if r['module'] and r['name'] in ifs_names()]; body = []
    for r in pr:
        if r['evidence'] == 'proven':
            t = next(v for v in [sig_type(r['name'])]); body.append(D.decl(t, r['name']) + ' { ' + zero(t[2]) + ' }')
        else: body.append(f'void __cdecl {r["name"]}(void) {{}}')
    for r in API['exports']:
        if r['module'] == 'prism3d' and r['name'][0] == '?': d = D.parse(r['name']); body.append(mdecl(d) + ' {}'); pr.append(dict(name=r['name']))
    src = f'#define P3_PROVIDER\n{incs}\n{ifs}\n{dis}' + '\n'.join(body) + '\n'; sec, _ = coff(cc.build(src, FL, include=(OUT,))); got = {k if k[0] == '?' else k[1:] for k in exported(sec)}; want = {r['name'] for r in pr}
    res['C provider: C names of prism3d/skmod/psm/pmd/client/gl'] = (len(got & want), len(want), dict(missing=sorted(want - got), extra=sorted(got - want)))
    pm = json.loads((ROOT / 'db/api.json').read_text()); ns = sorted({r['name'] for r in pm['slots'] if r['module'] == 'pmd'})
    src = f'{incs}\n{ifs}\n{dis}void use(void *);\nvoid t() {{\n' + '\n'.join(f'use(&{n});' for n in ns) + '\n}\n'; _, sy = coff(cc.build(src, FL, include=(OUT,))); got = {x[0] for x in sy if x}
    real = pmd_globals(); w = {real[n] for n in ns if n in real}
    res['C client: pointer globals against pmd.dll COFF'] = (len(got & w), len(ns), dict(missing=sorted(w - got)))
    return res


def glue_source(names, var):
    """The original glue is one generated assignment per name; the types do not reach the machine code."""
    return '#include <windows.h>\n' + '\n'.join(f'extern "C" void (*{n})();' for n in dict.fromkeys(var)) + '\nvoid g(void *lib)\n{\n' + \
        '\n'.join(f'\t{v} = (void (*)())GetProcAddress((HMODULE)lib, "{n}");' for n, v in zip(names, var)) + '\n}\n'


def glue(damage=lambda n: n):
    """Compile every *_if_init function from its name list and compare all bytes, strings, the import and the slot of every relocation."""
    import cc; tot = collections.Counter(); at = {(r['module'], r.get('variable', r['name'])): int(r['slot'], 16) for r in API['slots']}   # one variable, one slot
    for g in API['glue']:
        m = pelib.mod(g['module']); a = int(g['rva'], 16); sec, sy = coff(cc.build(glue_source(damage(g['names']), g.get('vars', g['names'])), ['/O2', '/MD', '/GX', '/Gy']))
        t = next(s for s in sec if s[0] == '.text' and s[1]); b = bytearray(t[1]); z = g['size']; ok = 0 <= len(b) - z < 16 and set(b[z:]) <= {0x90}; b = b[:z]; o = bytearray(m.read(a, z))   # COMDAT padding is not part of the function
        for va, si, ty in t[2]:
            nm, _, s = sy[si][:3]; w = m.u32(a + va) - m.base; b[va:va + 4] = o[va:va + 4] = bytes(4)
            ok &= m.imports.get(w, '--')[1] == 'GetProcAddress' if nm == '__imp__GetProcAddress@8' else m.cstr(w).encode() == sec[s - 1][1].rstrip(b'\0') if nm.startswith('??_C') else at.get((g['module'], nm[1:])) == w
        ok &= b == o; tot.update(functions=1, bytes=g['size'], matched=ok, matched_bytes=g['size'] * ok)
        if not ok and damage(['a', 'b']) == ['a', 'b']: print('  differs', g['module'], g['rva'], g['names'][0])
    print('glue functions rebuilt from their name lists:', dict(tot))


def ifs_names():
    return set(re.findall(r'^P3_IF(?:_UNPROVEN|_CPP)?\((?:.*?, )?(\w+)(?:, \(|\))', '\n'.join(p.read_text() for p in OUT.glob('if_*.h')), re.M))


def sig_type(n):
    import apidb; return apidb.cv_signatures()[n][0]


def pmd_globals():
    sys.path.insert(0, str(ROOT / 'tools')); from pelib import mod
    m = mod('pmd'); fh = m.pe.FILE_HEADER; p, ns = fh.PointerToSymbolTable, fh.NumberOfSymbols; o = m.data; out = {}; st = p + 18 * ns; i = 0
    while i < ns:
        r = o[p + 18 * i:p + 18 * i + 18]; nm = r[:8]
        if nm[:4] == b'\0' * 4: a = st + int.from_bytes(nm[4:], 'little'); nm = o[a:o.index(b'\0', a)]
        nm = nm.rstrip(b'\0').decode('latin1')
        if r[16] == 2 and struct.unpack_from('<h', r, 12)[0] == 3: out[nm[1:].split('@@')[0]] = nm
        i += 1 + r[17]
    return out


if __name__ == '__main__':
    if '--negative' in sys.argv: negative(); sys.exit()
    if '--glue' in sys.argv: glue(); print('control, first two strings of every list swapped (cmd_execute occurs twice, its list is unchanged):'); glue(lambda n: [n[1], n[0], *n[2:]]); print('control, last two strings swapped:'); glue(lambda n: [*n[:-2], n[-1], n[-2]]); sys.exit()
    if '--test' in sys.argv:
        bad = 0
        for k, (a, b, d) in test().items():
            print(f'{k}: {a}/{b} = {100 * a / b:.2f}%'); bad += a != b
            for q, v in d.items():
                if v: print(f'   {q} ({len(v)}): {v[:40]}')
        sys.exit(bool(bad))
    g = generate(); print({k: g[k] for k in ('files', 'classes')}, 'exported members missing from CodeView:', {c: [d['name'] for d in u] for c, u in g['unmatched'].items()})

"""Structures that a 64-bit compiler lays out differently from unit to unit: the same class is declared twice, in src/ or in src/ and port/, and the declarations disagree about what is a pointer.
With 32 bits int and pointer have one size and nobody notices; the port would write to the wrong member, or, where the places agree, only to half of it.

  python -I port/tools/layouts.py       exit code 1 when a class has two layouts.  Classes of different modules that only share their name are listed in KNOWN;
                                       FRONT: classes of which every declaration must have the same members at the same places up to here, or as far as it goes.
"""
import collections, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, __file__.rsplit('layouts', 1)[0])
import survey
KNOWN = {
 'entity_proc_t': 'the class itself (prism3d), and it with members of server_t (duke_base, p3shared): VIEWS',
 'model_inst_t': 'pmd.dll and skmod.dll each have a class of this name',
 'world_mesh_t': 'three views of mesh_t (map_resources.cpp), each as long as its unit needs; the game holds pointers to them: VIEWS',
 'pin_t': 'script.cpp declares it empty, uses only its functions',
}
FRONT = {'snd_element_t': (120, 'the end belongs to the device: p3shared leaves it out, port/platform/sound.cpp has its own members there')}
G, U = 'src/duke_base/game_process.cpp', 'src/prism3d/ui_mgr.cpp'
SK = 'src/skmod/skmod.cpp', 'skmod_inst_t'
VIEWS = [  # the same place seen through two classes: (unit, class, member), (unit, class, member)
 (('src/prism3d/server.cpp', 'server_t', 'world'), (G, 'entity_proc_t', 'world')), (('src/prism3d/server.cpp', 'server_t', 'map'), (G, 'entity_proc_t', 'unk_3f8')),
 (('src/prism3d/server.cpp', 'server_t', 'world'), ('src/p3shared/object_e.cpp', 'entity_proc_t', 'world')), (('src/prism3d/server.cpp', 'entity_proc_t', 'sid'), (G, 'entity_proc_t', 'sid')),
 ((U, 'ui_mgr_t', 'panel'), (G, 'ui_process_t', 'panels')), ((U, 'ui_mgr_t', 'phigh'), (G, 'ui_process_t', 'panel_count')),
 *[(('src/prism3d/snd.cpp', 'snd_element_t', a), ('src/p3shared/snd_device.cpp', 'snd_element_t', b)) for a, b in (('user', 'user'), ('volume', 'volume'), ('tag', 'tag'), ('unk_58', 'priofactor'))],
 *[(('src/prism3d/snd.cpp', 'snd_element_t', a), ('port/platform/sound.cpp', 'snd_element_t', b)) for a, b in (('item', 'item'), ('user', 'user'), ('volume', 'volume'), ('room_type', 'room_type'), ('tag', 'tag'), ('unk_58', 'priofactor'), ('unk_5c', 'unk_5c'), ('unk_60', 'voice'))],
 (('src/prism3d/input.cpp', 'trigger_t', 'axis'), ('src/duke_base/game_module.cpp', 'trigger_t', 'axis')), (('src/prism3d/input.cpp', 'trigger_t', 'button'), ('src/duke_base/game_module.cpp', 'trigger_t', 'buttons')),
 (('src/prism3d/input.cpp', 'trigger_t', 'has_force'), ('src/duke_base/game_module.cpp', 'trigger_t', 'has_force')),
 (('src/client/client.cpp', 'cview_t', 'visible'), ('src/prism3d/wm.cpp', 'gwindow_t', 'state')),
 *[((G.replace('game_process', 'map_resources'), 'mesh_t', a), (u, k, b)) for a, u, k, b in (('center', 'src/duke_base/classes/class_12d858.cpp', 'world_mesh_t', 'center'), ('vertices', 'src/duke_base/classes/stairs_e.cpp', 'world_mesh_t', 'vertices'),
   ('vertex_count', 'src/duke_base/classes/stairs_e.cpp', 'world_mesh_t', 'vertex_count'), ('plane', 'src/duke_base/classes/actor_proj_homing_grenade_e.cpp', 'world_mesh_t', 'plane'), ('radius', 'src/duke_base/classes/actor_proj_homing_grenade_e.cpp', 'world_mesh_t', 'radius'),
   ('vertices', 'src/duke_base/electric_effect.cpp', 'effect_mesh_t', 'vertices'), ('vertex_count', 'src/duke_base/electric_effect.cpp', 'effect_mesh_t', 'vertex_count'))],
 *[((*SK, a), (u, k, b)) for u, k, x in (('src/duke_base/particle_system.cpp', 'model_inst_t', 'part_count=part_count v_counts=vertex_counts i_counts=index_counts tcoords=texcoords shaders=shaders'),
   ('src/duke_base/model_effect.cpp', 'effect_skin_t', 'part_count=part_count v_counts=vertex_counts i_counts=index_counts'), ('src/duke_base/classes/actor_teleffect_e.cpp', 'skmod_model_mem_t', 'v_counts=vertex_counts i_counts=index_counts tcoords=coords'))
   for a, b in (p.split('=') for p in x.split())],
 *[(('src/p3shared/font.cpp', 'font_data_t', a), ('src/loaders/ld_font.cpp', 'font_t', b)) for a, b in (('shader', 'shaders'), ('glyph', 'glyphs'), ('unk_2058', 'kerns'), ('shader_count', 'shader_count'), ('current', 'unk_2864'), ('height', 'height'), ('default_kern', 'default_kern'))],
 *[(('src/loaders/shd_proc.cpp', c, a), ('src/loaders/ld_shd.cpp', d, b)) for c, d, a, b in (('layer_t', 'shd_pass_t', 'code', 'unk_18'), ('layer_t', 'shd_pass_t', 'resources', 'unk_24'), ('pass_t', 'shd_layer_t', 'code', 'unk_2c'), ('pass_t', 'shd_layer_t', 'layers', 'passes'),
   ('shader_t', 'shd_data_t', 'pass_count', 'layer_count'), ('shader_t', 'shd_data_t', 'resource_table', 'items'), ('shader_t', 'shd_data_t', 'pass_table', 'layers'), ('shader_t', 'shd_data_t', 'layer_table', 'unk_2c'), ('shader_t', 'shd_data_t', 'code_table', 'unk_30'))],
]


NUMBER = re.compile(r'(unsigned |signed )?(int|long|float)( int)? \w+$')


def layouts(u):
    r = subprocess.run(survey.command_for(u, extra=['-Xclang', '-fdump-record-layouts-complete']), cwd=survey.ROOT, capture_output=True, text=True, errors='replace'); out = {}
    for b in r.stdout.split('*** Dumping AST Record Layout')[1:]:
        L = [l for l in b.splitlines() if '|' in l]
        if not L: continue
        m = re.match(r'\s*0 \| (?:class|struct|union) (.+?)(?: \(empty\))?$', L[0])
        if not m or '(' in m[1]: continue
        f = tuple((int(x[1]), ' '.join(x[2].split())) for x in (re.match(r'\s*(\d+)(?::\S+)? \|   (\S.*)', l) for l in L[1:]) if x); size = re.search(r'sizeof=(\d+)', b); out[m[1]] = (int(size[1]), f)
    return u, out, [l for l in r.stderr.splitlines() if ' error: ' in l and 'cast' not in l]  # casts: survey.py


def main():
    all_, unit = collections.defaultdict(lambda: collections.defaultdict(list)), {}; n = bad = 0
    with ThreadPoolExecutor(6) as ex:
        for u, o, e in ex.map(layouts, dict.fromkeys(x for l in survey.port_units().values() for x in l)):
            n += 1; unit[u] = o
            if e: bad += 1; print(u, 'does not compile:', e[0])
            for k, (size, f) in o.items(): all_[k][(size, tuple(a for a, t in f if not re.search(r'\((base|primary base)\)|vtable', t)))].append((u, f))
    for k, (end, _) in FRONT.items():
        v = collections.defaultdict(list)
        for l in all_[k].values():
            for u, f in l: v[tuple((a, '*' in t) for a, t in f if a < end)].append(u)
        if not v or any(x != max(v, key=len)[:len(x)] for x in v): bad += 1; print(f'{k}: {len(v)} different beginnings:', *(f'{l[0]} {[a for a, _ in x]}' for x, l in v.items()), sep='\n   ')
    for k, v in sorted(all_.items()):
        sizes = {s for s, _ in v}
        if len(sizes) > 1 and k not in KNOWN and k not in FRONT:
            bad += 1; print(k, {s: sorted(u for (t, _), l in v.items() if t == s for u, _ in l)[:3] for s in sizes})
        kinds = collections.defaultdict(dict)  # place -> {pointer or number: (unit, member)}
        for l in v.values():
            for u, f in l:
                for a, t in f:
                    if '*' in t or NUMBER.match(t): kinds[a].setdefault('*' in t, (u, t))
        for a, d in kinds.items():
            if len(d) > 1 and d[True][0] != d[False][0] and k not in KNOWN and k not in FRONT: bad += 1; print(f'{k} +{a}: pointer {d[True]}, number {d[False]}')
        if len(sizes) == 1 and len(v) > 1 and '-v' in sys.argv: print('  offsets differ', k, len(v), [l[0][0] for l in v.values()][:4])
    def place(u, k, m):
        for a, t in unit[u].get(k, (0, ()))[1]:
            if t.split()[-1].split('[')[0] == m: return a
    for a, b in VIEWS:
        x, y = place(*a), place(*b)
        if x is None or x != y: bad += 1; print('view', a, x, b, y)
    print(f'{n} units, {len(VIEWS)} views, {len(all_)} classes, {bad} with a difference'); sys.exit(bool(bad))


if __name__ == '__main__': main()

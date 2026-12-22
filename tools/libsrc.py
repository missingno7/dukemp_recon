"""Compare code of released third-party source and libraries with the original modules.

  python -I tools/libsrc.py            whole ogg/vorbis/vorbisfile DLLs from Xiph source; single functions of ds8 and p3shared (about 5 s)
  python -I tools/libsrc.py --bisect   every downloaded revision and the other compilers (about 40 s)

Input: archives in research/sources/<name>/ (URL, SHA-256, licence: docs/sources.md), checked against PIN and read from the archive.
CL and LINK are called directly with the switches of the release's own win32/*_dynamic.dsp; none of its build files runs.
LINK sorts import thunks and picks the survivor of identical COMDATs (ICF) with the qsort of its host MSVCRT, so it runs in a private
directory with the VS6 SP4 msvcrt.dll (C:/tools/vc6_sp4_host_crt); with the current Windows one the import order differs.
The DLL comparison masks only the two link time stamps and the PE checksum. Output: build/workers/SOURCES/link/<case>/ (DLL + MAP), names.json.
Single functions (ds8: DX8.1 dxerr8.lib; p3shared: zlib, IJG): bytes with relocated fields masked, relocation offsets equal, then every
relocation is resolved: one address per symbol, and the contents of each target the object itself defines must be equal. "open" lists
the symbols it does not define; their addresses are not proven here. The adaptation glue is ours (inferred), the bodies come from the archives.
"""
import hashlib, json, os, re, shutil, struct, subprocess, sys, tarfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import cc
from coff import Obj, archive_members
from pelib import ROOT, Module, mod, pefile

SRC, OUT, TOOLS = ROOT / 'research/sources', ROOT / 'build/workers/SOURCES', Path('C:/tools')
PIN = {'libogg-1.0rc3': 'e907b7bc56de5a9dd0c5f062c7b0340a6295671cf2c6ad994d5f62919c9e1b0b',
       'ogg-git-e92c722f79': 'e178ea8867c2e143f92f1a547536181a2ffde2c4c71897b0d22262ca66dac5ee',
       'ogg-git-7050eef652': '82896ea3e4a6c38ee7c99b970aebed703b2b0862f1f0d717bf2530e5eed1d071',
       'libvorbis-1.0rc2': 'bc9ddf648ae79ef65cff6199f998e65fd8c8f9dbe92e96731cb52ec2cfcbe5ce',
       'vorbis-git-242f9d2a49': '7ab6146e933ac57a695c9b0c68f983b8b29a94428f31e68dbb85bdb147bff540',
       'vorbis-git-51b21ae555': 'd455466921aff305be2e2acfa7bdb5ef0448e69ea8b9f6fd443cfef8618290fb',
       'vorbis-git-d594bdea8b': '68a116ffdb9b8bedf5e1961477b372a171633688c2b8a51a33264eb383af238a',
       'vorbis-git-669884bb7b': 'ecbe44eb6817a41734f5a2542a2a85e8c03d7a8b656fe2a645f920e70cb3832a',
       'vorbis-git-e825a4e82b': '598dc4af2590d233f1d4cd91ad1891ed97cb46f8351f125e5bc6da6e16a79956',
       'vorbis-git-2496ee460f': 'd53aa29a41efdd6b5925dcdf88756a6cf7735f16de88fe7a589543dc225a07fe',
       'vorbis-git-c7ee9e381e': '4cfdc943006eabf4539dfd81eef03ed242935e237849f57d02dcbeeb27f2e4f3',
       'vorbis-git-b09d95f2ae': '2482b09129cc8b190dd59618e8ae0c70840be7e040bff1512550733e00b1721a',
       'zlib-1.1.3': 'cae5847bc0e1cf113d3f70d037400da3e47c2e2b7b1c96b0b08447a5fbb906f4',
       'zlib-1.1.4': '9e3e973174f9910fd51539ef9ce94c86a3943d4f897fab8e9adf4b19e6a8291e',
       'ijg-jpegsrc.v6b': '75c3ec241e9996504fe02a9ed4d12f16b74ade713972f3db9e65ce95cd27e35d',
       'ijg-jpegsrc.v6a': '0e963fdd29d5049f61f3dc137bdc9437473a0ad505dbcfc8925f0fcad46c5929',
       'dx81sdk-dxerr8': 'd6bbd48cf70a44ae3b23ac8b86b2060c406032a01ea9f08d6e710b5cf8fd46be',
       'libvorbis-1.0': '8ef7507c22aaddb9d99a4341c5b3e720932541f4b75b08f19fce473f054c620f'}
OGG, VORBIS, TREE = 'libogg-1.0rc3', 'vorbis-git-c7ee9e381e', 'msvc6_sp5'      # the identified case
CRT_SHA = '887eb5ce93edb7192ca3e9220f07f9ca0f94db02af5862ebcbdfcb852db99fd1'
CFLAGS = '/O2 /GX /DWIN32 /DNDEBUG /D_WINDOWS /D_MBCS /D_USRDLL /YX /FD'.split()   # /YX matters: iir.c is an include of envelope.c
LIBS = [x + '.lib' for x in 'kernel32 user32 gdi32 winspool comdlg32 advapi32 shell32 ole32 oleaut32 uuid odbc32 odbccp32'.split()]


def source(name):
    """pinned archive, unpacked once into its own directory"""
    a = next((SRC / name).glob('*.tar.gz'))
    if hashlib.sha256(a.read_bytes()).hexdigest() != PIN[name]: raise SystemExit(f'{a}: wrong SHA-256')
    x = SRC / name / 'x'
    if not x.exists():
        with tarfile.open(a) as t: t.extractall(x, filter='data')
    return next(x.iterdir())


def linker(tree):
    """LINK.EXE beside a forwarding MSVCRT.DLL (SP4 CRT for the tools, msvcr100 for names only ADVAPI32 needs)"""
    d = OUT / f'host_{tree.name}'; link = d / 'LINK.EXE'
    if (d / 'LINK.EXE.local').exists(): return link
    shutil.rmtree(d, ignore_errors=True); d.mkdir(parents=True)
    crt = TOOLS / 'vc6_sp4_host_crt/msvcrt.dll'; b = tree / 'VC98/BIN'; win = Path(os.environ['SystemRoot']) / 'SysWOW64'
    if cc.sha(crt) != CRT_SHA: raise SystemExit(f'{crt}: wrong SHA-256')
    shutil.copy(crt, d / 'sp4crt.dll')
    for f in (b / 'LINK.EXE', b / 'CVTRES.EXE', tree / 'COMMON/MSDEV98/BIN/MSPDB60.DLL'): shutil.copy(f, d / f.name.upper())
    needs = lambda p: {i.name.decode() for x in pefile.PE(str(p)).DIRECTORY_ENTRY_IMPORT if x.dll.lower() == b'msvcrt.dll' for i in x.imports if i.name}
    tools = needs(link) | needs(d / 'MSPDB60.DLL'); rest = needs(win / 'advapi32.dll') - tools
    (d / 'crt.def').write_text('LIBRARY MSVCRT\nEXPORTS\n' + ''.join(f' {n}={m}.{n}\n' for m, s in (('sp4crt', tools), ('msvcr100', rest)) for n in sorted(s)))
    r = subprocess.run([str(b / 'LINK.EXE'), '/nologo', '/dll', '/noentry', '/machine:ix86', '/def:crt.def', '/out:msvcrt.dll'], cwd=d,
                       env=cc.env(d, tree), capture_output=True, text=True, stdin=subprocess.DEVNULL)
    if r.returncode: raise SystemExit(r.stdout)
    (d / 'LINK.EXE.local').touch(); return link


def dsp_sources(p):
    """C files in project order = link order"""
    return [Path(m.replace('\\', '/')).stem for m in re.findall(r'^SOURCE=(\S+\.c)\s*$', p.read_text(errors='replace'), re.M)]


def masked(data):
    b = bytearray(data); pe = pefile.PE(data=data, fast_load=True); h = pe.FILE_HEADER.get_file_offset()
    ed = pe.OPTIONAL_HEADER.DATA_DIRECTORY[0].VirtualAddress
    for o in (h + 4, pe.OPTIONAL_HEADER.get_field_absolute_offset('CheckSum'), pe.get_offset_from_rva(ed) + 4): b[o:o + 4] = bytes(4)
    return bytes(b)


def case(ogg, vorbis, tree, pool, flags=CFLAGS):
    """build the three DLLs; {module: path or error}"""
    t = TOOLS / tree; o, v = source(ogg), source(vorbis); d = OUT / 'link' / f'{ogg}+{vorbis}+{tree}'
    shutil.rmtree(d, ignore_errors=True); d.mkdir(parents=True)
    w = v / 'win32'
    if any(not (v / f'lib/{n}.c').exists() for n in dsp_sources(w / 'vorbis_dynamic.dsp')): w = source(VORBIS) / 'win32'   # project older than its sources
    mods = {'ogg': (o / 'win32/ogg.def', dsp_sources(o / 'win32/ogg_dynamic.dsp'), o / 'src', ['/MT', *flags], [o / 'include'], []),
            'vorbis': (w / 'vorbis.def', dsp_sources(w / 'vorbis_dynamic.dsp'), v / 'lib', ['/MD', *flags],
                       [o / 'include', v / 'include', v / 'lib'], ['ogg.lib']),
            'vorbisfile': (w / 'vorbisfile.def', dsp_sources(w / 'vorbisfile_dynamic.dsp'), v / 'lib', ['/MD', *flags, '/D_WIN32'],
                           [o / 'include', v / 'include'], ['ogg.lib', 'vorbis.lib'])}
    def comp(src, fl, inc):
        try: return cc.build(src, fl, include=inc, tree=t)
        except cc.CompileError as e: return str(e)
    jobs = {k: [(n, pool.submit(comp, sd / f'{n}.c', fl, inc)) for n in names] for k, (_, names, sd, fl, inc, _) in mods.items()}
    out = {}
    for k, (deff, *_, libs) in mods.items():
        objs = [(n, j.result()) for n, j in jobs[k]]; bad = [x for _, x in objs if isinstance(x, str)]
        if bad: out[k] = 'compile: ' + bad[0].strip().splitlines()[-1][-110:]; continue
        for n, x in objs: (d / f'{n}.obj').write_bytes(x)
        r = subprocess.run([str(linker(t)), *LIBS, *libs, '/nologo', '/dll', '/machine:I386', f'/def:{deff}', f'/out:{k}.dll', f'/implib:{k}.lib', f'/map:{k}.map',
                            *(f'{n}.obj' for n, _ in objs)], cwd=d, env=cc.env(d, t), capture_output=True, text=True, stdin=subprocess.DEVNULL)
        out[k] = d / f'{k}.dll' if r.returncode == 0 else 'link: ' + r.stdout.strip().splitlines()[-1][-110:]
    return out


def fkey(m, r, n, calls):
    """function bytes with absolute fixups and outside rel32 zeroed"""
    b = bytearray(m.read(r, n))
    for q in m.relocs_in(r, r + n): b[q - r:q - r + 4] = bytes(4)
    for c in calls: b[c:c + 4] = bytes(4)
    return bytes(b)


def map_functions(path):
    """[(rva, name, object)] of a LINK map, code only"""
    return [(int(a, 16) - 0x10000000, n, o) for n, a, o in re.findall(r'^ 0001:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8}) f\s+(?:i )?(\S+)', path.read_text(errors='replace'), re.M)]


def report(k, dll, funcs):
    if not isinstance(dll, Path): return f'{k:10} {dll}'
    import capstone
    a, b = mod(k), Module(dll, k); fs = [f for f in funcs if f['m'] == k and f['kind'] == 'function']; own = [f for f in fs if not f.get('lib')]
    eq = [f for f in fs if a.read(int(f['rva'], 16), f['size']) == b.read(int(f['rva'], 16), f['size'])]
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); found = []
    for f in own:   # anywhere in the rebuilt .text, relocations masked
        r, n = int(f['rva'], 16), f['size']
        calls = [i.address - r + 1 for i in cs.disasm(a.read(r, f['code']), r) if i.size == 5 and i.bytes[0] in (0xE8, 0xE9)]
        want, fix = fkey(a, r, n, calls), [q - r for q in a.relocs_in(r, r + n)]
        head = a.read(r, min([n, 8, *fix, *calls])); p = b.text[0] - 16
        while (p := p + 16) < b.text[1]:
            if b.img.startswith(head, p) and [q - p for q in b.relocs_in(p, p + n)] == fix and fkey(b, p, n, calls) == want: found.append(f); break
    x, y = masked(a.data), masked(b.data); s = lambda l: f"{len(l)}/{sum(f['size'] for f in l)}"
    secs = ' '.join(f"{n}:{'=' if a.read(va, vs) == b.read(va, vs) and b.sections.get(n, (0, 0))[:2] == (va, vs) else 'differs'}" for n, (va, vs, _) in a.sections.items() if n != '.rdata')
    return (f"{k:10} file {'IDENTICAL' if x == y else str(sum(p != q for p, q in zip(x, y)) + abs(len(x) - len(y))) + ' bytes differ'}; own functions/bytes {s(own)}, "
            f"masked-equal {s(found)}, equal in place {s([f for f in eq if f in own])}, with library {s(eq)} of {s(fs)}; {secs}")

INFLATE_PRE = """typedef unsigned int uInt; typedef unsigned char Byte;
struct inflate_huft_s { union { struct { Byte Exop; Byte Bits; } what; uInt pad; } word; uInt base; }; typedef struct inflate_huft_s inflate_huft;
#define uIntf uInt
#define exop word.what.Exop
#define bits word.what.Bits
#define Z_NULL 0
#define Z_OK 0
#define FAR
#define MANY 1440
#define BMAX 15
#define Z_DATA_ERROR (-22)
#define Z_MEM_ERROR (-22)
#define Z_BUF_ERROR (-22)
"""
INFLATE_GLUE = """
static uInt fixed_bl, fixed_bd; static inflate_huft *fixed_tl, *fixed_td; static inflate_huft fixed_mem[544];
struct z_inflate_state_t { int pad[23]; int mode; uInt lbits, dbits; inflate_huft *ltree, *dtree; };
int inflate_trees_bits(uInt *c, uInt *bb, inflate_huft **tb, inflate_huft *hp) {
  int r; uInt hn = 0; uInt v[19];
  r = huft_build(c, 19, 19, 0, 0, tb, bb, hp, &hn, v);
  if (r != 0 || *bb == 0) return -22;
  return 0;
}
int inflate_trees_dynamic(uInt nl, uInt nd, uInt *c, uInt *bl, uInt *bd, inflate_huft **tl, inflate_huft **td, inflate_huft *hp) {
  int r; uInt hn = 0; uInt v[288];
  r = huft_build(c, nl, 257, cplens, cplext, tl, bl, hp, &hn, v);
  if (r != 0 || *bl == 0) return r;
  r = huft_build(c + nl, nd, 0, cpdist, cpdext, td, bd, hp, &hn, v);
  if (r != 0 || (*bd == 0 && nl > 257)) return r;
  return 0;
}
void z_inflate_global_init(void) {
  int k; uInt f = 0; uInt c[288]; uInt v[288];
  for (k = 0; k < 144; k++) c[k] = 8;
  for (; k < 256; k++) c[k] = 9;
  for (; k < 280; k++) c[k] = 7;
  for (; k < 288; k++) c[k] = 8;
  fixed_bl = 9;
  huft_build(c, 288, 257, cplens, cplext, &fixed_tl, &fixed_bl, fixed_mem, &f, v);
  for (k = 0; k < 30; k++) c[k] = 5;
  fixed_bd = 5;
  huft_build(c, 30, 0, cpdist, cpdext, &fixed_td, &fixed_bd, fixed_mem, &f, v);
}
int inflate_codes_new(z_inflate_state_t *s, uInt bl, uInt bd, inflate_huft *tl, inflate_huft *td) {
  s->lbits = bl; s->dbits = bd; s->ltree = tl; s->dtree = td; s->mode = 0; return 0;
}
"""
JPEG_PRE = """#include <string.h>
typedef unsigned char JSAMPLE; typedef int INT32; typedef int ISLOW_MULT_TYPE;
#define BITS_IN_JSAMPLE 8
#define MAXJSAMPLE 255
#define CENTERJSAMPLE 128
#define DCTSIZE 8
#define DCTSIZE2 64
#define SIZEOF(x) ((unsigned int)sizeof(x))
#define MEMZERO(p,n) memset(p,0,n)
#define MEMCOPY memcpy
#define RIGHT_SHIFT(x,n) ((x)>>(n))
#define SHIFT_TEMPS
struct comp_t { int id; unsigned short *dc, *ac, *quant; int h, v; int *coef, *pix; };
extern void *(*mm_alloc)(unsigned int); extern JSAMPLE *range_mem, *range; extern int *Cr_r_tab, *Cb_b_tab; extern INT32 *Cr_g_tab, *Cb_g_tab;
extern char hdr[0xad4], scan[0x44]; extern comp_t comp[4]; extern int pos, ncomp, nmcu;
"""


def text(name, file): return (source(name) / file).read_text(errors='replace').replace('\r', '')
def cut(t, a, b, after=''): i = t.index(a, t.index(after)); return t[i:t.index(b, i) + len(b)]


def inflate_source(v):
    t = text(v, 'inftrees.c'); body = cut(t, '{\n', '\n}\n', 'local int huft_build(')
    tables = cut(t, 'local const uInt cplens[31]', '/*\n   Huffman code decoding')[:-len('/*\n   Huffman code decoding')].replace('local', 'static')
    return (INFLATE_PRE + tables + 'static int huft_build(uInt *b, uInt n, uInt s, const uInt *d, const uInt *e, inflate_huft **t, uInt *m, inflate_huft *hp, uInt *hn, uInt *v)\n'
            + body + INFLATE_GLUE)


def jpeg_init_source(v):
    rng = cut(text(v, 'jdmaster.c'), 'table += CENTERJSAMPLE;', '\n}', 'prepare_range_limit_table (').replace('cinfo->sample_range_limit', 'range')
    t = text(v, 'jdcolor.c'); ycc = cut(t, 'for (i = 0, x = -CENTERJSAMPLE', '\n  }\n', 'build_ycc_rgb_table (').replace('cconvert->', '')
    alloc = ''.join(f'  {n} = ({c} *) mm_alloc((MAXJSAMPLE+1) * SIZEOF({c}));\n' for n, c in (('Cr_r_tab', 'int'), ('Cb_b_tab', 'int'), ('Cr_g_tab', 'INT32'), ('Cb_g_tab', 'INT32')))
    return (JPEG_PRE + cut(t, '#define SCALEBITS', '+ 0.5))\n') + 'void jpeg_init(void) {\n  JSAMPLE *table; int i; INT32 x;\n  range_mem = (JSAMPLE *) mm_alloc(2048);\n'
            '  MEMZERO(range_mem, 2048);\n  table = range_mem + (MAXJSAMPLE+1);\n  range = table;\n  for (i = 0; i < 256; i++) table[i] = (JSAMPLE) i;\n  '
            + rng[:-2] + '\n' + alloc + '  ' + ycc + '  pos = 0;\n  memset(hdr, 0, sizeof(hdr)); memset(comp, 0, sizeof(comp)); memset(scan, 0, sizeof(scan));\n}\n')


def idct_source(v):
    """not equal: only the two IDCT passes are IJG text, the block loop around them is a guess"""
    t = text(v, 'jidctint.c'); after = 'jpeg_idct_islow ('; f = cut(t, '{\n', '\n}\n', after); k = f.index('  /* Pass 1: process columns')
    decl = re.sub(r'\n.*(inptr|quantptr|wsptr|outptr|range_limit|JCOEFPTR|ctr|workspace|SHIFT).*', '', f[2:k])
    b = f[k:-2].replace('inptr = coef_block;', 'inptr = comp[i].coef + j*64;').replace('(ISLOW_MULT_TYPE *) compptr->dct_table', 'comp[i].quant')
    b = b.replace('outptr = output_buf[ctr] + output_col;', 'outptr = out + ctr*8;')
    const = cut(t, '#if BITS_IN_JSAMPLE == 8\n#define CONST_BITS', '/* Dequantize a coefficient'); const = re.sub(r'(?s)#if BITS_IN_JSAMPLE == 8\n#define MULTIPLY.*', '', const)
    return (JPEG_PRE + '#define ONE ((INT32)1)\n#define FIX(x) ((INT32)((x)*(1<<CONST_BITS)+0.5))\n#define DESCALE(x,n) RIGHT_SHIFT((x)+(ONE<<((n)-1)),n)\n'
            '#define MULTIPLY(v,c) ((v)*(c))\n#define DEQUANTIZE(c,q) (((INT32)(c))*(q))\n#define RANGE_MASK 1023\n' + const +
            'bool idct_all() {\n for (int i = 0; i < ncomp; i++) {\n  comp[i].pix = (int *) mm_alloc(comp[i].h*comp[i].v*nmcu*64*sizeof(int));\n'
            '  for (int j = 0; j < comp[i].h*comp[i].v*nmcu; j++) {\n   int *out = comp[i].pix + j*64;\n' + decl +
            '   int *inptr; unsigned short *quantptr; int *wsptr; int *outptr; int ctr; int workspace[64]; JSAMPLE *range_limit = range + 128;\n' + b + '\n  }\n }\n return true;\n}\n')


def compare(key, rva, n, obj, name):
    """one object function against the original extent: masked bytes, relocation offsets, then every relocation resolved"""
    import capstone, difflib
    m = mod(key); base = m.pe.OPTIONAL_HEADER.ImageBase
    y = next(s for s in obj.symbols.values() if s.type == 0x20 and s.section > 0 and re.fullmatch(rf'[?_]?{name}(@.*)?', s.name)); sec = obj.sections[y.section - 1]
    end = min([s.value for s in obj.symbols.values() if s.section == y.section and s.type == 0x20 and s.value > y.value] + [len(sec.data)])
    c = bytearray(sec.data[y.value:end]); o = bytearray(m.read(rva, n)); rel = [r for r in sec.relocs if y.value <= r.off < end]
    while len(c) > n and c[-1] == 0x90: c.pop()     # section padding
    raw = bytes(o); add = {r.off: struct.unpack_from('<i', c, r.off - y.value)[0] for r in rel}
    fix = [q - rva for q in m.relocs_in(rva, rva + n)]
    if len(c) == n:
        for r in rel: k = r.off - y.value; c[k:k + 4] = o[k:k + 4] = bytes(4)
    if c != o or fix != [r.off - y.value for r in rel if r.type == 6]:
        cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        l = lambda b: [i.mnemonic if i.mnemonic[0] == 'j' else re.sub(r'0x[0-9a-f]{5,}', 'X', f'{i.mnemonic} {i.op_str}') for i in cs.disasm(bytes(b), 0)]
        return f'NOT equal: {len(c)} bytes against {n}, instruction similarity {difflib.SequenceMatcher(None, l(raw), l(c), False).ratio():.3f}'
    at, wrong, data, opened = {}, [], 0, set()
    for r in rel:
        k = r.off - y.value; s = obj.symbols[r.sym]; v = struct.unpack_from('<i', raw, k)[0]
        t = (v - base if r.type == 6 else rva + k + 4 + v) - add[r.off]
        if at.setdefault(s.index, t) != t: wrong.append(s.name)
        if s.section <= 0: opened.add(s.name); continue
        d = obj.sections[s.section - 1]
        if d.index == sec.index: wrong += [s.name] * (t != rva + s.value - y.value); continue
        if d.name.startswith('.text'): opened.add(s.name); continue      # own entry in the list
        if d.name.startswith('.bss') or not any(d.data): opened.add(s.name); continue
        z = min([q.value for q in obj.symbols.values() if q.section == s.section and q.value > s.value] + [len(d.data)])
        b = d.data[s.value:z]; data += len(b)
        if m.read(t, len(b)) != b: wrong.append(s.name)
    return (f"EQUAL {n} bytes, {len(rel)} relocations, {len(at)} symbols, {'CONFLICT ' + ' '.join(sorted(set(wrong))) if wrong else 'all consistent'}, "
            f"{data} bytes of referenced data equal" + (f"; open: {' '.join(sorted(opened))}" if opened else ''))


def functions(pool):
    lib = SRC / 'dx81sdk-dxerr8/DxErr8.lib'
    if hashlib.sha256(lib.read_bytes()).hexdigest() != PIN['dx81sdk-dxerr8']: raise SystemExit(f'{lib}: wrong SHA-256')
    o = Obj(next(b for n, b in archive_members(lib.read_bytes()) if 'dxerr8.obj' in n.lower()))
    print('== ds8: dxerr8.obj of the DirectX 8.1 SDK library\n   0x4286 DXGetErrorString8A', compare('ds8', 0x4286, 10638, o, 'DXGetErrorString8A'))
    fl, t = ['/O2', '/G6', '/MD'], TOOLS / 'msvc6_sp5_pp'
    z = [('huft_build', 0x2e450, 1192), ('inflate_trees_bits', 0x2f330, 84), ('inflate_trees_dynamic', 0x2f390, 190), ('z_inflate_global_init', 0x2e360, 237), ('inflate_codes_new', 0x2ef80, 42)]
    jobs = [(v, f, pool.submit(cc.build, s(v), fl, tree=t)) for v, s, f in (
        ('zlib-1.1.3', inflate_source, z), ('zlib-1.1.4', inflate_source, z), ('ijg-jpegsrc.v6b', jpeg_init_source, [('jpeg_init', 0x12610, 344)]),
        ('ijg-jpegsrc.v6a', jpeg_init_source, [('jpeg_init', 0x12610, 344)]), ('ijg-jpegsrc.v6a', idct_source, [('idct_all', 0x13400, 1504)]),
        ('ijg-jpegsrc.v6b', idct_source, [('idct_all', 0x13400, 1504)]))]
    for v, fs, j in jobs:
        print('== p3shared:', v)
        try: ob = Obj(j.result())
        except cc.CompileError as e: print('   compile:', str(e)[-300:]); continue
        for n, r, k in fs: print(f'   {r:#x} {n}', compare('p3shared', r, k, ob, n))



def main():
    funcs = [f for f in json.loads((ROOT / 'db/functions.json').read_text())['functions'] if f['m'] in ('ogg', 'vorbis', 'vorbisfile')]
    cases = [(OGG, VORBIS, TREE)]
    if '--bisect' in sys.argv:
        cases += [(OGG, v, TREE) for v in PIN if 'vorbis' in v and v != VORBIS] + [(o, VORBIS, TREE) for o in PIN if o.startswith('ogg-git')]
        cases += [(OGG, VORBIS, t) for t in ('msvc6_rtm', 'msvc6_sp3', 'msvc6_sp4', 'msvc6_sp5_pp', 'msvc6_sp6')]
    with ThreadPoolExecutor(8) as pool:
        for i, c in enumerate(cases):
            print('==', *c); r = case(*c, pool)
            for k in ('ogg', 'vorbis', 'vorbisfile'): print('  ', report(k, r[k], funcs))
            if i == 0:
                rows = [{'m': k, 'rva': hex(a), 'name': n, 'obj': o} for k in r if isinstance(r[k], Path) for a, n, o in map_functions(r[k].with_suffix('.map'))]
                (OUT / 'names.json').write_text('[\n' + ',\n'.join(map(json.dumps, rows)) + '\n]\n')
        functions(pool)
        if '--bisect' in sys.argv:
            print('== control: identified case without /YX'); r = case(OGG, VORBIS, TREE, pool, [f for f in CFLAGS if f != '/YX'])
            for k in r: print('  ', report(k, r[k], funcs))
            case(*cases[0], pool)


if __name__ == '__main__': main()

"""number trace for the compiler of granny.dll (msvc6_sp5): live_numbers_sp5.trace(text,flags,include,sub)"""
import sys,tempfile,shutil,inspect,textwrap,json
from pathlib import Path
sys.path[:0]=['tools']
import ties,cc,match,attempt
from coff import Obj
src=textwrap.dedent(inspect.getsource(ties.Dbg.go)).replace("cc.TREE","TREE5").replace("s.rd(0x1075cdd1,3)==b'\\x8b\\x49\\x04'","s.rd(0x10723758,3)==b'\\x56\\x57\\x8b'")
assert src.count('TREE5')>=2 and '0x10723758' in src
TREE5=cc.TREES['@sp5']; g=dict(ties.__dict__,TREE5=TREE5); exec(src,g)
class Dbg5(ties.Dbg): go=g['go']
def constname(d,s):
    for o in (0x24,0x28,0x20,0x2c):
        q=d.u32(s+o)
        if 0x10000<q<0x70000000:
            w=d.rd(q,0x24); import struct
            if w[8]==7: return f'const {struct.unpack_from("<i",w,0x18)[0]}'
            if w[8] in (2,3,4): return 'const adr'
    return 'const?'
WHO={0x10720d43:'NewLive',0x10721465:'rw-use',0x10721530:'rw-def',0x10728158:'sym',0x1072f60a:'const'}
def trace(text,flags,include,sub):
    ev=[]; on=[0]; live={}
    def nm(d,p):
        s=d.u32(p)
        if not s: return '?'
        a=d.u32(s); k=d.u32(s+4)&0xff; key=d.u32(s+0x1c); r=''
        for o in NAMEOFF:
            n=d.u32(a+o) if a else 0
            if n>0x10000: r=d.st(n); break
        if k in(0xc,0xd): r=constname(d,s)
        return (r or f't')+f'/{key}'
    def start(d,g):
        a=d.u32(g['esi']); s=''
        for o in NAMEOFF:
            n=d.u32(a+o)
            if n>0x10000: s=d.st(n); break
        on[0]=sub in s; live.clear()
        if on[0]: ev.append(('func',s))
    def alloc(d,g):
        if on[0]: p=g['esi']; n=d.u32(p+0x1c); live[n]=nm(d,p); w=d.u32(g['esp']+8); ev.append(('new',n,live[n],WHO.get(w,hex(w))))
    def free(d,g):
        if on[0]: n=d.u32(g['ecx']+0x1c); p=g['ecx']; s=lambda v:v-(1<<32) if v>>31 else v; ev.append(('free',n,live.get(n),hex(d.u32(g['esp'])),s(d.u32(p+0xc)),s(d.u32(p+0x3c)),d.u32(p+0x24),d.u32(p+0x40)))
    def enter(d,g):
        if on[0]: ev.append(('reload',g['esi'],live.get(g['esi'])))
    t=Path(tempfile.mkdtemp())
    try:
        (t/'v.cpp').write_text(text,encoding='latin1'); log=Dbg5().go([*[f for f in flags if f[0]!='@'],'v.cpp'],t,tuple(Path(x) for x in include),{0x10726db8:start,0x107237e5:alloc,0x10724a85:free,0x10724967:enter})
        if not (t/'v.obj').exists(): raise SystemExit(log[-1500:])
        return ev,(t/'v.obj').read_bytes()
    finally: shutil.rmtree(t,ignore_errors=True)
NAMEOFF=[0x18]
def unit():
    u=next(u for p in (cc.ROOT/'config').glob('units*.json') for u in json.loads(p.read_text())['units'] if u['src']=='src/granny/session.cpp')
    p=cc.ROOT/'src/granny/session.cpp'; return p.read_text(encoding='latin1'),match.PROFILES[u.get('profile','granny')]+u.get('flags',[]),(p.parent,cc.ROOT/'src',cc.ROOT/'src/include')
if __name__=='__main__':
    t,f,i=unit(); ev,o=trace(t,f,i,sys.argv[1] if len(sys.argv)>1 else 'LockSequenceForRayIntersection')
    r=attempt.measure(Obj(o),'granny',0x37780,'session::LockSequenceForRayIntersection'); print(r if isinstance(r,str) else {k:r[0][k] for k in('diff','ours','size')})
    for e in ev: print(*e)

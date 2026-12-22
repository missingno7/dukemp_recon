"""Inline decisions of the compiler for one source file, as a tree (diagnostic; rules in docs/idioms.md):  python -I tools/inl.py FILE.cpp [-f NAME] [flags]"""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from c2dbg import *
def callee(d,e):
    a=d.u32(e+0x1c); y=d.u32(a+0x14); s=y if d.rd(a+8,1)==b'\4' else d.u32(d.u32(y+8)); return s
def trace(src,flags=('-O2','-G6','-MD','-W3'),include=(cc.ROOT/'src',cc.ROOT/'src/include')):
    """[ (function, size, budget, [site]) ]; site = dict(name,size,depth,budget,n,ok,why,sub)"""
    roots=[]; st=[]; nm={}
    def name(d,s):
        return nm.setdefault((s,d.u16(s+0x62)),d.st(d.u32(s+0x18)))
    def root(d,g):
        s=d.u32(g['esi']); r=dict(name=name(d,s),size=d.u16(s+0x62),budget=g['edi'],sub=[]); roots.append(r); st[:]=[r]
    def site(d,g):
        s=callee(d,d.u32(g['ecx']+4)); p=g['esp']; x=dict(name=name(d,s),size=d.u16(s+0x62),force=bool(d.u32(s+0x68)&0x2000),depth=d.u32(p+4),budget=C.c_int(d.u32(d.u32(p+12))).value,n=d.u32(p+20),sub=[],ok=None,why='')
        st[-1]['sub'].append(x); st.append(x); x['p']=d.u32(p+12)
    def size(d,g): 
        if not g['eax']: st[-1]['why']='budget'
    def ok(d,g): x=st.pop(); x['ok']=True; x['left']=C.c_int(d.u32(x['p'])).value
    def no(d,g): x=st.pop(); x['ok']=False; x['why']=x['why'] or 'form'
    def rej(why):
        def h(d,g): st[-1]['sub'].append(dict(name=name(d,g['esi']),size=d.u16(g['esi']+0x62),ok=False,why=why,sub=[],budget=0,n=0,depth=0))
        return h
    o=Dbg().run(src,list(flags),{0x10740fc1:root,0x1075cc65:site,0x1075ccb7:size,0x1075cd24:ok,0x1075cd30:no,0x10741465:rej('flags'),0x1077cb6f:rej('args'),0x1077cb83:rej('recursion'),0x1077cb8a:rej('noinline')},include)
    return roots,o
def show(x,ind=0,out=print):
    if ind==0: out(f"{x['name']}  size {x['size']} budget {x['budget']}")
    for y in x['sub']:
        out('  '*(ind+1)+('' if y['ok'] else 'CALL ')+f"{y['name']} size {y['size']} of {y['budget']}/{y['n']}"+(f" [{y['why']}]" if y['why'] else '')+(' force' if y.get('force') else ''))
        show(y,ind+1,out)
if __name__=='__main__':
    a=sys.argv[1:]; f=''
    if '-f' in a: i=a.index('-f'); f=a[i+1]; del a[i:i+2]
    I=[]
    r,o=trace(Path(a[0]),["-O2","-G6","-MD","-W3","-GX",*a[1:]],(*I,cc.ROOT/"src",cc.ROOT/"src/include"))
    for x in r:
        if f in x['name']: show(x)

"""live_numbers.py MODULE RVA FILE NAME [-q]: who numbers live ranges, who frees numbers, split rounds, reload groups"""
import sys,tempfile,shutil,struct
from pathlib import Path
sys.path.insert(0,'tools')
import regs,ties,attempt
from coff import Obj
CALL={0x1072ea39:'CreateGlobregs',0x107305d6:'x305d1',0x10744a54:'NewLiveRanges',0x10745043:'rewrite-use',0x10745107:'rewrite-def',0x1077ba95:'x7ba90',0x10799a26:'x99a21',0x10708970:'SubstDef',0x107305a1:'Subsume?',0x10731890:'x3188b',0x10731c6a:'x31c65',0x10744488:'parent',0x107675c4:'Spill1',0x10767adc:'x67ad7',0x1076fe9b:'x6fe96',0x1076ff69:'x6ff64',0x10774a0c:'FoldAway'}
def numtrace(text,flags,include,sub):
    ev=[]; on=[0]; live={}
    def nm(d,p):
        s=d.u32(p)
        if not s: return '?'
        a=d.u32(s); n=d.u32(a+0x18) if a else 0; k=d.u32(s+4)&0xff; key=d.u32(s+0x1c)
        r=(d.st(n) if n>0x10000 else '') or f't{key}'
        if k==0xd:
            v=d.u32(s+0x28); x=d.u32(v+0x18); x=x-(1<<32) if x>>31 else x; c=d.u32(d.u32(s+0x30)+0x14); r=f'const {x} [b{x&63}]' if d.u32(v+8)&255==7 else 'adr '+(lambda q:(d.st(d.u32(q+0x18)) if d.u32(q+0x18)>0x10000 else '?')+f'<{d.u32(q+0x28):x} k{d.u32(q+0x1c)}> [b{d.u32(q+0x28)&63}]')(d.u32(v+0x14) if d.u32(v+8)&255!=3 else d.u32(d.u32(d.u32(v+0x14)+8)))
        return f'{r}/k{key}'
    def start(d,g):
        on[0]=0
        n=d.st(d.u32(d.u32(g['ecx'])+0x18)); on[0]=sub in n
        if on[0]: ev.append(('func',n)); live.clear()
    def alloc(d,g):
        if on[0]: p=g['esi']; n=d.u32(p+0x1c); live[n]=nm(d,p); ev.append(('new',n,live[n],CALL.get(d.u32(g['esp']+8),hex(d.u32(g['esp']+8)))))
    def free(d,g):
        if on[0]: p=g['ecx']; n=d.u32(p+0x1c); ev.append(('free',n,live.get(n)+(f' uses {d.u32(d.u32(d.u32(p)+0x30)+0x14)}' if d.u32(p) and d.u32(d.u32(p)+4)&255==0xd and d.u32(d.u32(p)+0x30) else ''),CALL.get(d.u32(g['esp']),hex(d.u32(g['esp']))),'nohash' if g['edx'] else ''))
    def color(d,g):
        if on[0]: ev.append(('COLOR',d.u32(0x107ad96c)))
    def rnd(d,g):
        if on[0]: ev.append(('ROUND',))
    def enter(d,g):
        if on[0]: ev.append(('reload',g['esi'],live.get(g['esi']),hex(d.u32(g['ebp']))))
    def split(d,g):
        return
        if on[0]: ev.append(('splitpoint',hex(d.u32(g['esp']))))
    def pick(d,g):
        if on[0]: p=d.u32(g['esp']+0x10); ev.append(('colour',d.u32(p+0x1c),live.get(d.u32(p+0x1c)),regs.REG[g['edi']] if g['edi']<9 else g['edi']))
    def spill(d,g):
        if on[0]: n=d.u32(g['edx']+0x1c); ev.append(('spill',n,live.get(n)))
    bps={0x1071be2a:start,0x10706400:alloc,0x107068f2:free,0x1073122d:color,0x10744400:rnd,0x10706528:enter,0x10744000:split,0x10709a90:pick,0x10742cfa:spill}
    t=Path(tempfile.mkdtemp())
    try:
        (t/'v.cpp').write_text(text,encoding='latin1'); log=ties.Dbg().go([*flags,'v.cpp'],t,tuple(Path(x) for x in include),bps)
        if not (t/'v.obj').exists(): raise SystemExit(log[-1500:])
        return ev,(t/'v.obj').read_bytes()
    finally: shutil.rmtree(t,ignore_errors=True)
if __name__=='__main__':
    m,r,f,n=sys.argv[1:5]
    import match,cc
    d=regs.Draft(m,int(r,16),f,n)
    ev,o=numtrace(d.text,d.flags,d.include,n.split('::')[-1])
    res=attempt.measure(Obj(o),m,int(r,16),d.name); print(regs.score(res) if not isinstance(res,str) else res)
    for e in ev: print(*e)

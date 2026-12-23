"""Stack slots of one function (diagnostic; rules in docs/idioms.md): python -I tools/slots.py FILE.cpp [-f NAME] [--exe] [-Iextra or other flags]  (flags of the unit if FILE is one)  -> offset (from esp after the prologue), size, uses, key, members"""
import sys, json
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from inl import *
import cc, match
def slots(src,flags,include,sub):
    out={}; cur=['']
    def root(d,g): cur[0]=d.st(d.u32(d.u32(g['esi'])+0x18))
    def entry(d,g): cur[0]=d.st(d.u32(d.u32(g['ecx'])+0x18))
    def mem(d,g):
        if sub not in cur[0]: return
        s=g['esi']; t=d.u32(0x107b15e8)+g['ebx']; n=d.u32(s+0x18) if d.rd(s+4,1)!=b'\3' else 0
        raw=[d.u32(s+4*i) for i in range(24)]
        out.setdefault(cur[0],{}).setdefault(g['ebx']//24,dict(off=C.c_int(g['edi']).value,size=d.u32(t+8),uses=d.u32(t+12),m=[]))['m'].append((d.rd(s+4,1)[0],d.st(n) if n>0x10000 else '',raw[8],raw))
    Dbg().run(src,list(flags),{0x1074764f:entry,0x107479fd:mem},include)
    return out
if __name__=='__main__':
    a=sys.argv[1:]
    if not a or a[0] in ('-h','--help'): sys.exit(__doc__)
    f=a.pop(a.index('-f')+1) if '-f' in a else ''; exe='--exe' in a; extra=[x for x in a[1:] if x not in ('-f','--exe')]; R=cc.ROOT.resolve(); p=Path(a[0]).resolve()
    u=next((u for q in (R/'config').glob('units*.json') for u in json.loads(q.read_text())['units'] if (R/u['src']).resolve()==p),None)
    r=slots(Path(a[0]),(match.PROFILES['exe'] if exe or u and u['module']=='prism3d' else ['-O2','-G6','-MD','-W3']+(u.get('flags',[]) if u else ['-GX']))+extra,(cc.ROOT/'src',cc.ROOT/'src/include'),f)
    for fn,c in r.items():
        print(fn)
        for k in sorted(c):
            x=c[k]; print(f"{k:3} off {x['off']:#6x} size {x['size']:3} uses {x['uses']:3} key {1000*x['uses']//x['size']:6}  "+' '.join(f"{'t' if q==3 else n}:{z}" for q,n,z,raw in x['m']))
        if '-r' in a: print([hex(v) for v in c[0]['m'][0][3]])

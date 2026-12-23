"""ties.py MODULE RVA FILE.cpp [options]: why VC6 orders the operands or instructions of a function in another way.
FILE holds one function definition as for tools/search.py. The compiler back end (C2.DLL) runs under a debugger on copies of the function; our file is never patched.

  (no option)        ties of the operand sort that change the code when they turn: operands with key and symbol number, the order that
                     brings the code nearer to the original; more symbol numbers in front (a simulation); regions of the scheduler that differ
                     and whether an earlier or later cut would help
  --ties [REGEX]     every sort with operands, keys and symbol numbers (regex on line and operands)
  --values           the numbers of the first value numbering: expression, line, number mod 4
  --nodes [LO-HI]    scheduler nodes (cycle, sequence, line, priority, depth, successors) beside the original, hidden conversions included
  --try [MINUTES]    combines neutral edits of tools/search.py whose measured shifts of the keys add up to something new, then walks on;
                     compiles only new sums; prints texts that are equal. -s: sign of a state is the length of the scheduler regions
  -j N               compiles at once (6)

A simulated order is a diagnosis, never a match: only a natural spelling that gives it counts. Facts: docs/idioms.md, "Lane TIES2".
Keys (high half is compared): plain variable m#N 64*N; value numbers N in order of first appearance of each distinct address, load and
sum in the function; conversions that leave no code still count in the 80 tuples of a scheduler region."""
import ctypes as C, ctypes.wintypes as W, struct, os, sys, re, tempfile, shutil, time, collections, itertools, random, subprocess, json
from pathlib import Path
from concurrent.futures import ProcessPoolExecutor, wait, FIRST_COMPLETED
ROOT=next(p for p in Path(__file__).resolve().parents if (p/'tools/search.py').exists() and (p/'config').is_dir())
sys.path.insert(0,str(ROOT/'tools'))
import cc, search, c2dbg, attempt

ASM=r"""bits 32
org 0x5A000000
; cave 1: operand sort of C2 (0x10725527). logs keys of ties
sort:
 pushad
 mov esi,ecx
.o: test esi,esi
 jz .out
 mov edi,[esi]
.i: test edi,edi
 jz .no
 mov eax,[esi+12]
 mov edx,[edi+12]
 cmp eax,edx
 je .s
 shr eax,16
 shr edx,16
 cmp eax,edx
 je .hit
.s: mov edi,[edi]
 jmp .i
.no: mov esi,[esi]
 jmp .o
.hit:
 mov edi,[BUF]
 cmp edi,BUF+0x7f0000
 ja .out
 mov eax,[esp+32]
 and eax,0xffff
 or eax,0xAAAA0000
 stosd
 xor eax,eax
 cmp dword [esp+32],0x1071fee4
 jne .l
 movzx eax,word [ebp+0x10]
.l: stosd
 mov esi,ecx
.k: mov eax,[esi+12]
 stosd
 mov esi,[esi]
 test esi,esi
 jnz .k
 mov dword [edi],0xFFFFFFFF
 add edi,4
 mov [BUF],edi
.out:
 popad
 sub esp,0x1c
 push ebx
 push ebp
 push 0x1072552c
 ret
align 16
; cave 2: 0x10714a63 mov [0x107b1b94],eax : a scheduler region was cut
region:
 pushad
 test eax,eax
 jz .out
 mov ebx,eax
 mov esi,[0x107b1b98]
 xor ecx,ecx
 xor edx,edx
.c: inc ecx
 cmp dword [esi+4],0x263
 jne .n
 inc edx
.n: cmp esi,ebx
 je .d
 mov esi,[esi]
 test esi,esi
 jz .d
 cmp ecx,200
 jb .c
.d: mov edi,[BUF]
 cmp edi,BUF+0x7f0000
 ja .out
 mov eax,0xBBBB0000
 stosd
 mov eax,ecx
 stosd
 mov eax,edx
 stosd
 mov dword [edi],0xFFFFFFFF
 add edi,4
 mov [BUF],edi
.out: popad
 test eax,eax
 mov [0x107b1b94],eax
 push 0x10714a68
 ret
align 16
; cave 3: first statement of the optimiser for a function 0x1076e0e0 is a breakpoint, not here
times 0x1000-($-$$) db 0
BUF: dd BUF+4
"""
from coff import Obj
from c2dbg import k,SI,PI,EV,CTX,OF
k.VirtualAllocEx.argtypes=[W.HANDLE,C.c_void_p,C.c_size_t,W.DWORD,W.DWORD]; k.VirtualAllocEx.restype=C.c_void_p
CAVE=0x5A000000; BUF=CAVE+0x1000
def assemble():
    import json,subprocess,functools
    p=json.loads(cc.LOCK.read_text())['nasm']; assert cc.sha(p['path'])==p['sha256']
    d=Path(tempfile.mkdtemp())
    try: (d/'a.asm').write_text(ASM); subprocess.run([p['path'],'-f','bin','-o',str(d/'a.bin'),str(d/'a.asm')],check=True); b=(d/'a.bin').read_bytes()
    finally: shutil.rmtree(d,ignore_errors=True)
    return b,b.index(b'\x60\x85\xc0')
CODE=[]
class Dbg(c2dbg.Dbg):
    def cave(s,which):
        if not CODE: CODE.append(assemble())
        b,r=CODE[0]
        if k.VirtualAllocEx(s.h,CAVE,0x900000,0x3000,0x40)!=CAVE: raise MemoryError
        s.wr(CAVE,b)
        if 'sort' in which: s.wr(0x10725527,b'\xe9'+struct.pack('<i',CAVE-0x1072552c))
        if 'region' in which: s.wr(0x10714a63,b'\xe9'+struct.pack('<i',CAVE+r-0x10714a68))
    def drain(s):
        e=s.u32(BUF); n=e-BUF-4
        if n<=0: return ()
        d=s.rd(BUF+4,n); s.wr(BUF,struct.pack('<I',BUF+4)); return struct.unpack(f'<{n//4}I',d)
    def st(s,a):
        b=b''
        while b'\0' not in b and len(b)<512:
            z=s.rd(a+len(b),64)
            if z==bytes(64) and a&63: z=s.rd(a+len(b),64-(a+len(b))%64)
            b+=z
        return b.split(b'\0')[0].decode('latin1')
    def go(s,args,cwd,include,bps,cave=None):
        """CL args in cwd; handlers get (dbg, regs) and may return {register: value}"""
        cl=str(cc.TREE/'VC98/BIN/CL.EXE'); cmd=' '.join(['"'+cl+'"','/nologo','/c',*args])
        env='\0'.join(f'{a}={b}' for a,b in cc.env(cwd,cc.TREE,include).items())+'\0\0'; log=open(cwd/'dbg.log','w+b'); import msvcrt
        h=msvcrt.get_osfhandle(log.fileno()); os.set_handle_inheritable(h,True)
        si=SI(); si.cb=C.sizeof(SI); si.w=0; pi=PI(); si.x7=0x100; si.o=h; si.e=h
        if not k.CreateProcessW(cl,C.create_unicode_buffer(cmd),None,None,True,0x1|0x400|0x08000000,C.create_unicode_buffer(env),str(cwd),C.byref(si),C.byref(pi)): raise C.WinError(C.get_last_error())
        ps={}; ev=EV(); live={}; step={}; ths={}
        while True:
            if not k.WaitForDebugEvent(C.byref(ev),120000): raise TimeoutError
            c=0x10002; code=ev.code
            if code==1:
                u=bytes(ev.u[:32]); cd,=struct.unpack_from('<I',u); ad=struct.unpack_from('<Q',u,16)[0]; s.h=ps[ev.pid]
                if cd in(0x80000003,0x4000001f) and (ev.pid,ad) in live:
                    t=ths.get(ev.tid)
                    if t is None: t=ths[ev.tid]=k.OpenThread(0x1fffff,False,ev.tid)
                    x=C.create_string_buffer(CTX+16); struct.pack_into('<I',x,0,0x10007); k.Wow64GetThreadContext(t,x)
                    g={r:struct.unpack_from('<I',x,o)[0] for r,o in OF.items()}; w=bps[ad](s,g)
                    if w:
                        for r,v in w.items(): struct.pack_into('<I',x,OF[r],v&0xffffffff)
                    s.wr(ad,live[(ev.pid,ad)]); struct.pack_into('<I',x,OF['eip'],ad); struct.pack_into('<I',x,OF['efl'],g['efl']|0x100); k.Wow64SetThreadContext(t,x); step[ev.tid]=ad
                elif cd in(0x80000004,0x4000001e) and ev.tid in step: s.wr(step.pop(ev.tid),b'\xcc')
                elif cd not in(0x80000003,0x4000001f): c=0x80010001
            elif code==3:
                u=bytes(ev.u); ps[ev.pid]=struct.unpack_from('<Q',u,8)[0]; f=struct.unpack_from('<Q',u,0)[0]; f and k.CloseHandle(f)
            elif code==6:
                u=bytes(ev.u[:16]); fh,base=struct.unpack('<QQ',u); fh and k.CloseHandle(fh); s.h=ps[ev.pid]
                if base==0x10700000 and s.rd(0x1075cdd1,3)==b'\x8b\x49\x04':
                    if cave: s.cave(cave)
                    for a in bps: live[(ev.pid,a)]=s.rd(a,1); s.wr(a,b'\xcc')
            elif code==5:
                ps.pop(ev.pid)
                if not ps: k.ContinueDebugEvent(ev.pid,ev.tid,c); break
            k.ContinueDebugEvent(ev.pid,ev.tid,c)
        for t in ths.values(): k.CloseHandle(t)
        for q in(pi.p,pi.t): k.CloseHandle(q)
        log.seek(0); t=log.read().decode('latin1'); log.close(); return t
COMM=0x1071fee4
def symof(d,o):
    b=d.rd(o,0x38); w=struct.unpack('<14I',b); kd=w[2]&0xff
    if kd in(1,2,3) and w[5]>0x10000:
        s=w[5]; v=struct.unpack('<16I',d.rd(s,64)); nm=''
        if v[6]>0x10000: nm=''.join(c if ' '<c<'\x7f' else '?' for c in d.st(v[6])[:28])
        return dict(k=kd,s=s,num=v[7],nm=nm,off=w[6],par=v[2],poff=v[9],tup=v[5])
    return dict(k=kd,w=w)
def isym(d,o,dep=0,acc=None):
    if acc is None: acc=[]
    x=symof(d,o)
    if 'num' in x:
        t=x['tup']
        if x['k']==1 and t>0x10000: tupsym(d,t,dep,acc)
        else:
            p=x['par']; q=f"({d.u32(p+0x1c)}.{x['poff']:x})" if p>0x10000 and p!=x['s'] else ''
            acc.append(f"{x['nm'] or ('t' if x['k']==1 else 'm')}{q}#{x['num']}"+(f"+{x['off']:x}" if x['off'] else ''))
    elif x['k'] in(5,6):
        s=[]
        for q in x['w'][12:14]:
            if q>0x10000: a=[]; isym(d,q,dep+1,a); s.append('/'.join(a))
        acc.append('['+' , '.join(s)+(f' +{x["w"][6]:x}' if 0<x['w'][6]<0x10000 else '')+']')
    elif x['k']==7: acc.append('const')
    elif x['k']==12: tupsym(d,o,dep,acc)
    else: acc.append(f"k{x['k']}")
    return acc
def tupsym(d,t,dep,acc):
    if dep>4: acc.append('..'); return
    q=d.u32(t+0x1c); l=[]
    while q and len(l)<6: a=[]; isym(d,q,dep+1,a); l.append('/'.join(a)); q=d.u32(q)
    acc.append(f"{d.u32(t+4):x}({' '.join(l)})")
class Fn:
    def __init__(s): s.sums=[]; s.regs=[]; s.slabs=[]; s.start=None; s.reset=None
def pack(T,ctx,bodies,force=None,sums=True,sched=False,desc=True,more=None):
    """bodies: full texts of the function. force: per copy dict(flip={tie: (i,j)}, burn=[(where,kind,n)], cut={region: n}). [(judge result or None, Fn)]"""
    X=search.context(ctx); pk=X['pack']; force=force or [{}]*len(bodies); d=Path(tempfile.mkdtemp(dir=X['dir'])); live=list(range(len(bodies))); R=[(None,None)]*len(bodies)
    try:
        for _ in range(8):
            t=X['head']+X['before']+pk['proto']+''.join(search.renamed(pk,i,bodies[i][pk['brace']:]) if 'cls' in pk else f'\n#line 1 "zz{i}.q"\n{pk["pre"]}zz{i}_{pk["name"]}{pk["post"]}{bodies[i][pk["brace"]:]}\n' for i in live)+'#line 1 "rest.q"\n'+X['after']; (d/'v.cpp').write_text(t,encoding='latin1')
            args=[*X['flags'],*(['-Yupre.h',f"-Fp{X['dir']}/pre.pch"] if X['pch'] else []),'v.cpp']
            F={}; cur=[None,None,0]; pend=[None]; order=[]
            def who(nm):
                m=re.match(r'\?\??[01]?zz(\d+)_|_zz(\d+)_',nm); return int(m[1] or m[2]) if m else None
            def reset(q,g): pend[0]=Fn(); pend[0].reset=len(order); order.append(None); cur[0]=None; bs=force_at.get(len(order)-1); bs and burn(q,bs,'reset')
            def burn(q,l,where):
                for w,kd,n in l:
                    if w!=where: continue

                    a=q.u32({'t':0x107b1694,'m':0x107b16a0,'l':0x107b1698}[kd])
                    if a>0x10000: v=min(q.u32(a+4)+0x58*n,q.u32(a+8)); q.wr(a+4,struct.pack('<I',v))
            def begin(q,g):
                nm=q.st(q.u32(q.u32(g['esi'])+0x18)); i=who(nm); cur[0]=i; order and order.__setitem__(-1,i)
                if i is None: return
                f=F.setdefault(i,pend[0] or Fn()); room=lambda p:(lambda a:(q.u32(a+8)-q.u32(a+4))//0x58 if a>0x10000 else -1)(q.u32(p)); f.start=(q.u32(0x107b16b8),room(0x107b1694),room(0x107b16a0),room(0x107b1698)); burn(q,force[i].get('burn',()),'opt')
            def slab(q,g):
                f=F.get(cur[0]) if cur[0] is not None else pend[0]
                if f: r=q.u32(g['esp']); f.slabs.append((q.u32(0x107b16b8),{0x10701761:'t',0x107017d5:'m',0x1070180a:'c',0x1070182b:'l'}.get(r,'-'),cur[0] is not None))
            def srt(q,g):
                i=cur[0]
                if i is None: return
                ret=q.u32(g['esp'])
                t=g[{COMM:'ebp',0x1071f712:'esi',0x1071f727:'ebx'}[ret]] if ret in(COMM,0x1071f712,0x1071f727) else 0; l=[]; o=g['ecx']
                while o: v=struct.unpack('<4I',q.rd(o,16)); l.append((v[3],o)); o=v[0]
                if desc is None:
                    c=sorted(l,key=lambda x:-x[0]); c=[a for a,_ in c]
                    if any(a>>16==b>>16 for a,b in zip(c,c[1:])): F[i].sums.append((q.u16(t+0x10) if t else 0,tuple(c)))
                    return
                z=sorted(l,key=lambda x:-x[0]); cl=[a>>16 for a,_ in z]; tie=any(a==b for a,b in zip(cl,cl[1:]))
                if not tie and not sums=='all': return
                op=q.u32(t+4) if t else 0; ln=q.u16(t+0x10) if t else 0; ret!=COMM and (op:=op+(ret&0xffff)*0x10000); D=[(a,'/'.join(isym(q,o)) if desc else '') for a,o in z]; f=F[i]; key=(ln,op,tuple(re.sub(r'#\d+','#',x) for _,x in sorted(D,key=lambda y:y[1]))); same=len({x for _,x in D})<2
                f.sums.append((op,ln,D,key,same)); fl=force[i].get('flip')
                if fl and (key,None) in fl or fl and any(kk==key for kk,_ in fl):
                    for kk,(a,b) in fl:
                        if kk==key and b<len(z) and z[a][0]>>16==z[b][0]>>16: q.wr(z[a][1]+0xc,struct.pack('<I',z[b][0])); q.wr(z[b][1]+0xc,struct.pack('<I',z[a][0]))
            sc=[None,0]
            def sbegin(q,g): sc[0]=who(q.st(q.u32(q.u32(g['ecx'])+0x18))); sc[1]=0
            def region(q,g):
                i=sc[0]
                if i is None: return
                n=sc[1]; sc[1]+=1; h=force[i].get('cut',{}).get(n); F.setdefault(i,Fn()).regs.append([])
                if h: return dict(edx=h)
            bps={0x10719150:reset,0x1076e0e0:begin,0x1071c6fb:slab}
            if sums: bps[0x10725527]=srt
            if sched or any('cut' in f for f in force): bps[0x1070dc44]=sbegin; bps[0x10714d8f]=region
            force_at={}; seen=set()
            def first(q,g):
                i=cur[0]
                if i is None or i in seen: return
                seen.add(i); a=q.u32(0x107b1698); n=sum(z for w,_,z in force[i]['burn'] if w=='expr'); v=min(q.u32(a+4)+0x58*n,q.u32(a+8)); n and q.wr(a+4,struct.pack('<I',v))
            if any(b[0]=='expr' for f in force for b in f.get('burn',())):
                for f in force: f.setdefault('burn',())
                bps[0x1070183d]=first
            if any(b[0]=='reset' for f in force for b in f.get('burn',())):
                Dbg().go(args,d,X['include'],{0x10719150:reset,0x1076e0e0:begin}); force_at={n:force[i]['burn'] for n,i in enumerate(order) if i is not None and force[i].get('burn')}; order.clear(); F.clear()
            if more: bps.update(more(cur,F))
            log=Dbg().go(args,d,X['include'],bps); bad={int(x) for x in re.findall(r'(?m)^zz(\d+)\.q\(\d+\) : (?:fatal )?error',log)}
            if not bad and ('INTERNAL COMPILER ERROR' in log or (d/'v.obj').exists() and (d/'v.obj').stat().st_size<20):      # CL died on one of the forced orders: halve until it stands alone
                if len(live)>1:
                    for part in (live[:len(live)//2],live[len(live)//2:]):
                        for i,x in zip(part,pack(T,ctx,[bodies[i] for i in part],[force[i] for i in part],sums,sched,desc,more)): R[i]=x
                return R
            if (d/'v.obj').exists():
                o=Obj((d/'v.obj').read_bytes()); c=search.codes(o)
                for n in c:
                    i=who(n)
                    if i is not None and i in live: 
                        R[i]=(search.verdict(o,c,n,'',X),F.get(i))
                        if F.get(i): F[i].obj=(o,n)
                return R
            if not bad: raise SystemExit(log[-1500:])
            live=[i for i in live if i not in bad]
            if not live: return R
        return R
    finally: shutil.rmtree(d,ignore_errors=True)
def target(m,r,f,**kw):
    unit=kw.pop('unit',False); T=search.Target(m,r,f,kw.pop('name',''),search.scratch(),**kw)
    if unit: P=T.packed(search.context(str(T.layout('unit')))); T.ctx=str(P)
    X=search.context(T.ctx)
    if 'pack' not in X:                              # fewer than four equal copies: tools/search.py goes without them
        P=T.packed(X)
        if P:
            got=search.work(str(P),[T.start]*4); good=next((i for i,g in enumerate(got) if not g or g['key']!=got[0]['key'] or abs(g['score']-T.real['score'])>.01),4)
            if good: K=search.context(str(P)); K['pack']['n']=good; T.ctx,T.step=str(P),good; T.how+=f', {good} copies'
    return T

def fast(T,ctx,bodies,what=('sort','region'),count=None):
    """[(judge result, [(line, keys)], [(tuples, hidden)])] of every body; about as fast as a plain compile"""
    X=search.context(ctx); pk=X['pack']; d=Path(tempfile.mkdtemp(dir=X['dir'])); live=list(range(len(bodies))); R=[(None,None,None)]*len(bodies)
    try:
        for _ in range(8):
            t=X['head']+X['before']+pk['proto']+''.join(search.renamed(pk,i,bodies[i][pk['brace']:]) if 'cls' in pk else f'\n#line 1 "zz{i}.q"\n{pk["pre"]}zz{i}_{pk["name"]}{pk["post"]}{bodies[i][pk["brace"]:]}\n' for i in live)+'#line 1 "rest.q"\n'+X['after']+'\nint zz_last_(int a) { return a + 1; }\n'; (d/'v.cpp').write_text(t,encoding='latin1')
            args=[*X['flags'],*(['-Yupre.h',f"-Fp{X['dir']}/pre.pch"] if X['pch'] else []),'v.cpp']; cur=[None]; L={}
            def begin(q,g):
                w=q.drain()
                if cur[0] is not None: L[cur[0]]=w
                nm=q.st(q.u32(q.u32(g['esi'])+0x18)); m=re.match(r'\?\??[01]?zz(\d+)_|_zz(\d+)_',nm); cur[0]=int(m[1] or m[2]) if m else None
                if count is not None and cur[0] is not None:
                    def used(p,first): a=q.u32(p); return (q.u32(a+4)-a-0xc)//0x58 if a>0x10000 else 0
                    c=q.u32(0x107b16b8); f=0; z=q.u32(0x107b168c)
                    while z and f<999: f+=1; z=q.u32(z+0x28)
                    f2=0; z=q.u32(0x107b1688)
                    while z and f2<999: f2+=1; z=q.u32(z+0x28)
                    count[cur[0]]=dict(slabs=c//32,t=used(0x107b1694,0),m=used(0x107b16a0,0),ft=f,fm=f2)
            def vn0(q,g):
                if cur[0] in count: count[cur[0]]['e0']=q.u32(0x107c46d8)
            def vn1(q,g):
                if cur[0] in count: count[cur[0]]['e']=q.u32(0x107c46d8)
            B={0x1076e0e0:begin}
            if count is not None: B.update({0x1073e27e:vn0,0x1073e283:vn1})
            log=Dbg().go(args,d,X['include'],B,cave=what); bad={int(x) for x in re.findall(r'(?m)^zz(\d+)\.q\(\d+\) : (?:fatal )?error',log)}
            warn=collections.defaultdict(str)
            for i,x in re.findall(r'(?m)^zz(\d+)\.q\(\d+\) : (warning [^\r\n]*)',log): warn[int(i)]+=x+'\n'
            for f in set(re.findall(r"error C2065: '(\w+)'",log)): bad|={i for i in live if re.search(rf'(?<![\w.>]){f}\(',bodies[i])}
            if (d/'v.obj').exists():
                o=Obj((d/'v.obj').read_bytes()); c=search.codes(o)
                for n in c:
                    m=re.match(r'\?\??[01]?zz(\d+)_|_zz(\d+)_',n)
                    if not m: continue
                    i=int(m[1] or m[2]); S=[]; G=[]; w=L.get(i,()); a=0
                    while a<len(w):
                        e=w.index(0xFFFFFFFF,a); r=w[a:e]
                        if r[0]>>16==0xBBBB: G.append(r[1:3])
                        else: S.append((r[1],tuple(sorted(r[2:],reverse=True))))
                        a=e+1
                    if i in live: R[i]=(search.verdict(o,c,n,warn[i],X),S,G)
                return R
            live=[i for i in live if i not in bad]
            if not bad: print(log[-600:])
            if not live or not bad: return R
        return R
    finally: shutil.rmtree(d,ignore_errors=True)

def ties(T,text=None,**kw):
    R=pack(T,T.ctx,[text or T.start],**kw); S=collections.OrderedDict()
    for s in R[0][1].sums:
        if not s[4]: S[s[3]]=s
    return R[0],S
def moves(S):
    out=[]
    for key,s in S.items():
        l=s[2]
        for a in range(len(l)):
            for b in range(a+1,len(l)):
                if l[a][0]>>16==l[b][0]>>16 and l[a][1]!=l[b][1]: out.append((key,(a,b)))
    return out
def solve(T,S,kmax=3,text=None):
    M=moves(S); best=[]; n=min(T.step,64); text=text or T.start
    def many(L):
        out=[]
        for i in range(0,len(L),n):
            p=L[i:i+n]; out+=[(j['score'],j['diff'],f) for f,(j,_) in zip(p,pack(T,T.ctx,[text]*len(p),force=[dict(flip=f) for f in p])) if j]
        return out
    R=many([[m] for m in M]); R.sort(key=lambda x:x[0]); top=R[:]; z=T.real['score'] if text==T.start else 1e9
    pool=[r[2][0] for r in R if r[0]!=z][:14]
    for k_ in range(2,kmax+1):
        if R and R[0][0]==0: break
        c=[list(x) for x in itertools.combinations(pool,k_)][:256]; R=sorted(R+many(c),key=lambda x:(x[0],len(x[2])))
    return M,R

def burns(T,ns=range(32),base=None,how=('expr','l')):
    out={}
    ns=list(ns); st=min(T.step,64)
    for i in range(0,len(ns),st):
        p=ns[i:i+st]; R=pack(T,T.ctx,[base or T.start]*len(p),force=[dict(burn=[(*how,n)]) for n in p],sums=False)
        for n,(j,_) in zip(p,R): out[n]=j and (j['score'],j['diff'])
    return out

def cuts(T,text=None,hs=(1,2,3,4,5,6,7,8,-1,-2,-3,-4)):
    text=text or T.start; n=min(T.step,64); R=pack(T,T.ctx,[text],sched=True,sums=False); nr=len(R[0][1].regs)
    L=[{r:h} for r in range(nr) for h in hs]; out=[]
    for i in range(0,len(L),n):
        p=L[i:i+n]; out+=[(j['score'],j['diff'],c) for c,(j,_) in zip(p,pack(T,T.ctx,[text]*len(p),force=[dict(cut=c) for c in p],sums=False)) if j]
    return nr,sorted(out,key=lambda x:x[0])

OPN={0x24e:'addr',0x26e:'add',0x26f:'sub',0x263:'conv',0x24c:'mov',0x27e:'cmp'}
def hook(OUT,only=None):
    """OUT[copy] = [(number, line, text)] for every expression that gets a number in the first value numbering"""
    def more(cur,F):
        st={'n':None}
        def new(q,g):
            if cur[0] is not None and (g['ecx']&0xff)==15: st['p']=1
        def got(q,g):
            if cur[0] is None or not st.get('p'): return
            st['p']=0; st.setdefault('new',[]).append(q.u32(g['eax']+0x1c))
        def addr(q,g):
            i=cur[0]
            if i is None: return
            for n in st.pop('new',[]): OUT.setdefault(i,[]).append((n,q.u16(g['esi']+0x10),'&'+'/'.join(isym(q,g['edi']))))
        def expr(q,g):
            i=cur[0]
            if i is None: return
            for n in st.pop('new',[]):
                a=[]; tupsym(q,g['esi'],0,a); OUT.setdefault(i,[]).append((n,q.u16(g['esi']+0x10),a[0]))
        def fin(q,g):
            i=cur[0]
            if i is None: return
            for n in st.pop('new',[]): OUT.setdefault(i,[]).append((n,0,'?'))
        return {0x10701701:new,0x1070183d:got,0x1070175b:got,0x10733974:addr,0x10733bb4:expr,0x1073e283:fin}
    return more

def sched(T,text=None):
    R=[]; cur=[None]; CY={}; fin=[None]
    who=lambda nm:nm.startswith('?zz0_') or '_zz0_' in nm[:6] or 'zz0_' in nm[:9]
    def begin(d,g): cur[0]=g['ecx'] if who(d.st(d.u32(d.u32(g['ecx'])+0x18))) else None
    def after(d,g):
        if not cur[0]: return
        r=d.u32(0x107b1b9c); a=d.u32(r); e=d.u32(r+4); N=[]; n=a; k_=0
        while n and k_<400:
            b=d.rd(n,0x40); v=struct.unpack('<16I',b); t=v[7]; ed=[]; q=v[3]
            while q and len(ed)<60: qq=struct.unpack('<6I',d.rd(q,24)); ed.append((qq[3],qq[5]&0xffff)); q=qq[0]
            N.append(dict(n=n,t=t,op=d.u32(t+4) if t else 0,line=d.u16(t+0x10) if t else 0,pr=v[10],seq=struct.unpack_from('<H',b,0x36)[0],depth=struct.unpack_from('<H',b,0x34)[0],ed=ed))
            if n==e: break
            n=v[0]; k_+=1
        R.append(N)
    def issue(d,g):
        if cur[0]: CY[(len(R)-1,g['esi'])]=(d.u32(0x107b1b60),g['eax'])
    def last(d,g):
        if not cur[0]: return
        r=[]; f=d.u32(d.u32(cur[0]+8)); t=d.u32(f+0x1c); n=0
        while t and n<6000:
            h=d.rd(t,12); nx,op,fl=struct.unpack('<3I',h)
            if (fl>>8)&1: r.append((t,op))
            t=nx; n+=1
        fin[0]=r
    F=pack(T,T.ctx,[text or T.start],sums=False,more=lambda c,f:{0x1070dc44:begin,0x10714a26:after,0x10715bc4:issue,0x10717d2c:last})[0]
    return R,CY,fin[0],F
def nodes(T,text=None,lo=0,hi=1<<30):
    R,CY,fin,(j,F)=sched(T,text); o,n=F.obj; q=attempt.measure(o,T.module,T.rva,n); h,sm,A,B=q; print(h['ours'],h['diff'],'insns',len(B),'tuples',len(fin))
    if len(fin)>len(B): fin=[x for x in fin if 0<x[1]<0x246]
    TT={x[0]:i for i,x in enumerate(fin)}; side={}
    for tag,i,jj,k_,l in sm.get_opcodes():
        for z in range(k_,l): side[z]=('  ' if tag=='equal' else '| ')+(A[i+z-k_][1] if i+z-k_<jj else '')
    src=(text or T.start).split('\n')
    for ri,N in enumerate(R):
        nm={x['n']:x for x in N}; X=[x for x in N if x['t'] in TT or x['op']==0x263 or 0x246<=x['op']<0x2b0]; off=[int(B[TT[x['t']]][1][:4],16) for x in X if x['t'] in TT and TT[x['t']]<len(B)]
        if not off or max(off)<lo or min(off)>hi: continue
        print(f'-- region {ri}: {len(N)-2} tuples')
        for x in sorted(X,key=lambda x:CY.get((ri,x['n']),(9999,0))[:2]):
            z=TT.get(x['t']); s=B[z][1] if z is not None and z<len(B) else f'~~ hidden {x["op"]:x}'; e=' '.join(f"{nm[a]['seq']}:{l}" for a,l in x['ed'] if a in nm); c=CY.get((ri,x['n']),('?',0))
            print(f"{s[:44]:44} c{c[0]}.{c[1]} seq {x['seq']:3} L{x['line']:3} pr {x['pr']:6x} dep {x['depth']:3} ->{e[:34]:34} {side.get(z,'')[:44]}")

def job(ctx,texts,sched):
    try: R=fast(None,ctx,texts)
    except Exception as e: return [(None,None)]*len(texts)
    return [(j,None if j is None else hash((tuple(k_ for l,k_ in s if l),))) if not sched else (j,j and hash(tuple(g))) for j,s,g in R]
def regions(): pass
def walk(T,ex,minutes=1,jobs=6,sched=False,slack=0,seed=1,log=print,kinds=None,extra=None,many=8):
    S=search.Search(T,ex,jobs,minutes*60,seed); S.begin(); base=S.start; z=base['score']; rng=random.Random(seed)
    end=time.time()+minutes*60; nodes=[]; sigs={}; seen={T.start}; stat=collections.defaultdict(lambda:[0,0,0]); best=(z,T.start,()); n=0
    def add(text,path,score,sig):
        nodes.append(dict(text=text,path=path,score=score,todo=None,used=0)); sigs[sig]=text
    r=job(T.ctx,[T.start],sched)[0]; add(T.start,(),z,(r[0]['key'],r[1])); fly={}
    def pick():
        live=[x for x in nodes if x['todo'] is None or x['todo']]
        return min(rng.sample(live,min(len(live),12)),key=lambda x:(x['score'],len(x['path'])*30+x['used'])) if live else None
    step=min(T.step,64)
    while True:
        while len(fly)<jobs+1 and time.time()<end:
            x=pick()
            if not x: break
            if x['todo'] is None:
                try: E=search.Edits(x['text'],S.types,S.know).all()
                except Exception: E={}
                E=[(k_,t) for t,(k_,p) in E.items() if t not in seen and (not kinds or k_.rstrip('*') in kinds)]
                if extra: E+=[(k_,t) for k_,t in extra(x['text']) if t not in seen]
                w=lambda k_:(stat[k_][1]+1)/(stat[k_][0]+8); E.sort(key=lambda q:rng.expovariate(1)*w(q[0])); x['todo']=E
            b=[]
            while x['todo'] and len(b)<step:
                q=x['todo'].pop()
                if q[1] not in seen: seen.add(q[1]); b.append(q)
            x['used']+=len(b)
            if b: fly[ex.submit(job,T.ctx,[t for _,t in b],sched)]=x,b
        if not fly: break
        for f in wait(fly,return_when=FIRST_COMPLETED)[0]:
            x,b=fly.pop(f)
            for (k_,t),(j,h) in zip(b,f.result()):
                n+=1; st=stat[k_]; st[0]+=1
                if not j or j['warn']>base['warn']: continue
                p=x['path']+(k_,)
                if j['score']<best[0]: best=(j['score'],t,p); log(f"  {j['score']} {j['diff']} {p}")
                if j['equal']:
                    if t.count('\n')<900 and all(len(q)>40 or 1 for q in t): sol=stat.setdefault('=',[]); sol.append((p,t)); 
                    if len(stat['='])>=many:
                        for g in fly: g.cancel()
                        return best,n,nodes,stat
                    continue
                sig=(j['key'],h)
                if j['score']<=z+slack and sig not in sigs: st[1]+=1; add(t,p,j['score'],sig)
        if time.time()>end+2: break
    return best,n,nodes,stat
def match_paren(s,i,d=1):
    o,c=('(',')') if d==1 else (')','('); o2,c2=('[',']') if d==1 else (']','['); n=0
    while 0<=i<len(s):
        if s[i] in (o,o2): n+=1
        elif s[i] in (c,c2):
            n-=1
            if n==0: return i
        i+=d
    return None
def prim_left(s,i):
    """start of the postfix expression that ends before i"""
    while i>0 and s[i-1]==' ': i-=1
    while i>0:
        if s[i-1] in ')]':
            j=match_paren(s,i-1,-1)
            if j is None: return None
            i=j; continue
        if s[i-1].isalnum() or s[i-1] in '_.': i-=1; continue
        if s[i-2:i]=='->': i-=2; continue
        if s[i-2:i]=='::': i-=2; continue
        break
    return i
def prim_right(s,i):
    while i<len(s) and s[i]==' ': i+=1
    if s[i] in '-!&*': i+=1
    if s[i]=='(' :
        j=match_paren(s,i); 
        if j is None: return None
        i=j+1
        if i<len(s) and (s[i].isalnum() or s[i]=='('): return prim_right(s,i)      # cast
    while i<len(s):
        if s[i].isalnum() or s[i] in '_.': i+=1; continue
        if s[i:i+2] in('->','::'): i+=2; continue
        if s[i] in '([':
            j=match_paren(s,i)
            if j is None: return None
            i=j+1; continue
        break
    return i
def products(b):
    """(a,z) of every product a * b [* c] or quotient that is not in parentheses of its own"""
    R=[]
    i=0
    while True:
        m=re.compile(r' [*/] ').search(b,i)
        if not m: break
        a=prim_left(b,m.start()); z=prim_right(b,m.end())
        while z and re.match(r' [*/] ',b[z:]): z=prim_right(b,z+3)
        i=max(m.end(),z or 0)
        if a is None or z is None or a==m.start(): continue
        if a and z<len(b) and b[a-1]=='(' and b[z]==')': continue
        if re.match(r'(return|int|float|vec3_t|class_\w+|char|const)\b',b[a:m.start()].strip()): continue
        R.append((a,z))
    return R
def more_edits(t):
    """edits tools/search.py does not have: a vector element through dp(), a component copy as macro, a whole right side in parentheses or with a cast"""
    out=[]; seen=collections.defaultdict(list)
    for m in re.finditer(r'(?<![\w.>)\]])((?:\w+(?:\[[^\[\]]*\])*(?:\.|->))*\w+)\[([012])\]',t): seen[m[1]].append(m)
    for n,L in seen.items():
        for q in [[m] for m in L]+[L]+[[m for m in L if re.match(r'\s*[-+*/]?=[^=]',t[m.end():])]]+[[m for m in L if not re.match(r'\s*[-+*/]?=[^=]',t[m.end():])]]:
            if q:
                x=t
                for m in reversed(q): x=x[:m.start()]+f'{n}.dp()[{m[2]}]'+x[m.end():]
                out.append(('dp',x))
    for m in re.finditer(r'\.dp\(\)(?=\[)',t): out.append(('dp',t[:m.start()]+t[m.end():]))
    for m in re.finditer(r'(?m)^(\s*[^=\n;(]*[^=\n;(<>!+*/-]\s*[-+*/]?=\s*)([^=\n;][^\n;]*);$',t):
        e=m[2]
        if e[0]!='(' or e[-1]!=')': out.append(('whole',t[:m.start(2)]+'('+e+')'+t[m.end(2):]))
        if not e.startswith('(float)'): out.append(('floats',t[:m.start(2)]+'(float)('+e+')'+t[m.end(2):]))
    for a,z in products(t):
        if a>t.index('{'): out.append(('product',t[:a]+'('+t[a:z]+')'+t[z:]))
    for m in re.finditer(r'(\d)\.0f\b',t): out.append(('double',t[:m.end()-1]+t[m.end():]))
    return out
def run(m,r,f,minutes,jobs,sched=False,slack=0):
    T=target(m,r,f); assert 'pack' in search.context(T.ctx),'no pack'
    with ProcessPoolExecutor(jobs) as ex: b,n,N,st=walk(T,ex,minutes,jobs,sched,slack,extra=more_edits)
    k_=sorted(((v[1],v[0],q) for q,v in st.items() if q!='=' and v[1]),reverse=True)[:14]
    print(m,hex(r),'start',T.real['score'],'best',b[0],'tried',n,'states',len(N),b[2],k_)
    if b[1]!=T.start:
        for p,x in st.get('=',[]): print('== equal',p); print('\n'.join(search.diff(T.start,x)))
        '=' in st or print('\n'.join(search.diff(T.start,b[1])))

def measure(ctx,texts):
    try: return fast(None,ctx,texts)
    except Exception: return [(None,None,None)]*len(texts)
def addup(T,jobs,limit=6000,kmax=3,log=print):
    """single neutral edits, the shift of every key they cause, then only those sets whose shifts add up to a new sum"""
    with ProcessPoolExecutor(jobs) as ex:
        S=search.Search(T,ex,jobs,600,1); S.begin(); E=[(k_,tuple(p)) for t,(k_,p) in search.Edits(T.start,S.types,S.know).all().items()]; n=min(T.step,64)
        def many(L):
            Z=[L[i:i+n] for i in range(0,len(L),n)]; return [r for f in [ex.submit(measure,T.ctx,[S.apply(T.start,x) if hasattr(S,'apply') else patch(T.start,x) for x in z]) for z in Z] for r in f.result()]
        base=measure(T.ctx,[T.start])[0]; flat=lambda s:tuple(k_ for l,ks in s for k_ in ks); b=flat(base[1]); G={}; found=[]; near=(base[0]['score'],()); kinds=collections.Counter()
        def look(L,R):
            nonlocal near
            for x,(j,s,g) in zip(L,R):
                if not j: continue
                if j['equal']: found.append(x)
                if j['score']<near[0]: near=(j['score'],x); log('  better',j['score'],j['diff'])
                if j['key']==base[0]['key'] and len(s)==len(base[1]):
                    v=flat(s)
                    if len(v)==len(b): yield x,(tuple(p-q for p,q in zip(v,b)),tuple(g))
        L=[p for _,p in E]; kd={p:k_ for k_,p in E}; zero=tuple(0 for _ in b)
        for x,(v,g) in look(L,many(L)):
            if v!=zero or g!=tuple(base[2]): kinds[kd[x]]+=1; G.setdefault((v,g),x)
        log(f'{len(L)} single edits, {len(G)} different shifts {dict(kinds.most_common(8))}'); one=[(v,x) for (v,g),x in G.items()]; done={v for v,_ in one}|{zero}; level=one
        for k_ in range(2,kmax+1):
            C_=[]
            for v,x in level:
                for w,y in one:
                    if any(a<d and c<b_ or a==c for a,b_,_ in x for c,d,_ in y): continue
                    z=tuple(p+q for p,q in zip(v,w))
                    if z in done: continue
                    done.add(z); C_.append((z,tuple(sorted(x+y))))
                    if len(C_)>=limit: break
                if len(C_)>=limit: break
            R=list(look([x for _,x in C_],many([x for _,x in C_]))); log(f'{len(C_)} sets of {k_}: {len(R)} leave the code as it is'); level=[(v,x) for x,(v,g) in R]
            if found or not level: break
    for x in found[:6]: print('== equal'); print('\n'.join(search.diff(T.start,patch(T.start,x))))
    if not found and near[1]: print('== nearest',near[0]); print('\n'.join(search.diff(T.start,patch(T.start,near[1]))))
    return found
def patch(t,p):
    for a,b,n in sorted(p,reverse=True): t=t[:a]+n+t[b:]
    return t
def report(T):
    (j,F),S=ties(T); src=T.start.split('\n'); line=lambda n:src[n-1].strip()[:70] if 0<n<=len(src) else ''; z=T.real['score']
    print(f'{T.module} {T.rva:#x}: {T.real["diff"]} bytes differ, score {z}; {len(S)} sorts with a tie; the function starts at slab {F.start[0]//32}')
    if not z: return
    M,R=solve(T,S); good=[r for r in R if r[0]<z]
    for sc,df,fl in good[:3]:
        print(f'\nturned: {sc}, {df} bytes' + ('  <- sole cause' if not sc else ''))
        for key,(x,y) in fl:
            print(f'  line {key[0]}: {line(key[0])}'); D=S[key][2]
            for i,(k_,q) in enumerate(D): print(f'    {k_:8x} {q[:150]}'+('  <- must sort behind the other marked operand' if i==min(x,y) else '  <- must come first' if i==max(x,y) else ''))
    if not good: print('no single tie, pair or triple of the operand sort brings the code nearer: the cause lies elsewhere')
    for how,w in ((('opt','m'),'variables more in front of the optimiser'),(('opt','t'),'temporaries more in front of the optimiser'),(('reset','t'),'temporaries more in the front end'),(('expr','l'),'expression values more')):
        d=collections.defaultdict(list)
        for n,q in burns(T,how=how).items():
            if q and q[0]<z: d[q].append(n)
        for q,n in sorted(d.items())[:2]: print(f'{w}: {n} -> {q[0]}, {q[1]} bytes')
    nr,C_=cuts(T); C_=[x for x in C_ if x[0]<z]; print(f'\n{nr} regions of the scheduler; '+('no other cut brings the code nearer' if not C_ else 'a cut moved by n tuples helps: '+', '.join(f'region {r} by {n} -> {s}, {d} bytes' for s,d,c in C_[:5] for r,n in c.items())))
    o,n=pack(T,T.ctx,[T.start],sums=False)[0][1].obj; q=attempt.measure(o,T.module,T.rva,n)
    if not isinstance(q,str):
        h,sm,A,B=q; w=[x for x in sm.get_opcodes() if x[0]!='equal']
        for tag,i1,i2,j1,j2 in w[:6]: print('first difference' if tag is w[0][0] else 'then',f'{A[i1][1][:44] if i1<len(A) else "-":46}ours {B[j1][1][:44] if j1<len(B) else "-"}')
def main(a):
    import argparse
    p=argparse.ArgumentParser(description=__doc__,formatter_class=argparse.RawDescriptionHelpFormatter); p.add_argument('module'); p.add_argument('rva'); p.add_argument('file'); p.add_argument('--ties',nargs='?',const='.'); p.add_argument('--values',action='store_true'); p.add_argument('--nodes',nargs='?',const='0-ffffffff'); p.add_argument('--try',dest='tries',nargs='?',const='1'); p.add_argument('-s',dest='sched',action='store_true'); p.add_argument('-j',type=int,default=6); p.add_argument('--name',default=''); p.add_argument('--unit',action='store_true',help='keep the whole file around the function'); a=p.parse_args(a)
    try: T=target(a.module,int(a.rva,16),a.file,name=a.name,unit=a.unit)
    except search.Fail as e: raise SystemExit(str(e))
    if 'pack' not in search.context(T.ctx): raise SystemExit('no copies of this function can stand in one file: '+T.how)
    if a.ties:
        S=collections.OrderedDict(); src=T.start.split('\n')
        for s in pack(T,T.ctx,[T.start],sums='all')[0][1].sums:
            if s[0]<0x10000 and re.search(a.ties,str(s[1])+' '+str(s[2])): S[s[3]]=s
        for s in S.values(): print(f'L{s[1]} {s[0]:x} {src[s[1]-1].strip()[:50] if 0<s[1]<=len(src) else "":50} '+'  '.join(f'{k_:x} {q}' for k_,q in s[2])[:240])
    elif a.values:
        O={}; pack(T,T.ctx,[T.start],more=hook(O),sums=False); src=T.start.split('\n'); q=None
        for n,l,t in O.get(0,()):
            if l!=q: print(f'-- {l}: {src[l-1].strip() if 0<l<=len(src) else ""}'); q=l
            print(n,n&3,t[:150])
    elif a.nodes: lo,hi=(int(x,16) for x in a.nodes.split('-')); nodes(T,None,lo,hi)
    elif a.tries:
        if not addup(T,a.j) and float(a.tries)>0:
            with ProcessPoolExecutor(a.j) as ex: b,n,N,st=walk(T,ex,float(a.tries),a.j,a.sched,extra=more_edits)
            print('walk: start',T.real['score'],'best',b[0],'tried',n,'states',len(N))
            for p,x in st.get('=',[]): print('== equal',p); print('\n'.join(search.diff(T.start,x)))
            if b[1]!=T.start and '=' not in st: print('== nearest',b[2]); print('\n'.join(search.diff(T.start,b[1])))
    else: report(T)
if __name__=='__main__': main(sys.argv[1:])

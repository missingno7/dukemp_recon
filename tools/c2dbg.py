"""Traces the inliner of the pinned C2.DLL: runs CL.EXE under a debugger, reads registers at three places. Diagnostic only, the compiler is unchanged on disk."""
import ctypes as C, ctypes.wintypes as W, struct, os, sys, tempfile, shutil
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import cc
k=C.WinDLL('kernel32',use_last_error=True)
class SI(C.Structure): _fields_=[('cb',W.DWORD),('r',C.c_void_p),('d',C.c_void_p),('t',C.c_void_p)]+[(f'x{i}',W.DWORD) for i in range(8)]+[('w',W.WORD),('c2',W.WORD),('l2',C.c_void_p),('i',W.HANDLE),('o',W.HANDLE),('e',W.HANDLE)]
class PI(C.Structure): _fields_=[('p',W.HANDLE),('t',W.HANDLE),('pid',W.DWORD),('tid',W.DWORD)]
class EV(C.Structure): _fields_=[('code',W.DWORD),('pid',W.DWORD),('tid',W.DWORD),('pad',W.DWORD),('u',C.c_ubyte*160)]
k.ReadProcessMemory.argtypes=[W.HANDLE,C.c_void_p,C.c_void_p,C.c_size_t,C.c_void_p]; k.WriteProcessMemory.argtypes=k.ReadProcessMemory.argtypes
k.OpenThread.restype=W.HANDLE; k.OpenThread.argtypes=[W.DWORD,W.BOOL,W.DWORD]
k.Wow64GetThreadContext.argtypes=k.Wow64SetThreadContext.argtypes=[W.HANDLE,C.c_void_p]
k.CloseHandle.argtypes=[W.HANDLE]; k.FlushInstructionCache.argtypes=[W.HANDLE,C.c_void_p,C.c_size_t]
CTX=716; OF=dict(edi=0x9c,esi=0xa0,ebx=0xa4,edx=0xa8,ecx=0xac,eax=0xb0,ebp=0xb4,eip=0xb8,efl=0xc0,esp=0xc4)
class Dbg:
    """run(src text or Path, flags, {va: handler(dbg, regs)}, include)"""
    def rd(s,a,n):
        b=(C.c_ubyte*n)(); return bytes(b) if k.ReadProcessMemory(s.h,a,b,n,None) else bytes(n)
    def u32(s,a): return struct.unpack('<I',s.rd(a,4))[0]
    def u16(s,a): return struct.unpack('<H',s.rd(a,2))[0]
    def st(s,a):
        b=b''.join(s.rd(a+i,64) for i in range(0,512,64)); return b.split(b'\0')[0].decode('latin1')
    def wr(s,a,b): k.WriteProcessMemory(s.h,a,b,len(b),None); k.FlushInstructionCache(s.h,a,len(b))
    def run(s,src,flags,bps,include=(cc.ROOT/'src',cc.ROOT/'src/include')):
        d=Path(tempfile.mkdtemp(dir=cc.ROOT/'build/tmp'))
        try:
            if isinstance(src,Path): f=src.resolve(); include=(f.parent,*include)
            else: f=d/'t.cpp'; f.write_text(src,encoding='latin1')
            cl=str(cc.TREE/'VC98/BIN/CL.EXE'); cmd=' '.join(['"'+cl+'"','/nologo','/c',*flags,f'/Fo{d/"o.obj"}',str(f)])
            env='\0'.join(f'{a}={b}' for a,b in cc.env(d,cc.TREE,include).items())+'\0\0'
            si=SI(); si.cb=C.sizeof(SI); pi=PI()
            if not k.CreateProcessW(cl,C.create_unicode_buffer(cmd),None,None,False,0x1|0x400|0x08000000,C.create_unicode_buffer(env),str(d),C.byref(si),C.byref(pi)): raise C.WinError(C.get_last_error())
            ps={}; ev=EV(); live={}; step={}; n=0
            while True:
                if not k.WaitForDebugEvent(C.byref(ev),60000): raise TimeoutError
                c=0x10002; u=bytes(ev.u)
                if ev.code==3:
                    ps[ev.pid]=struct.unpack_from('<Q',u,8)[0]; k.CloseHandle(struct.unpack_from('<Q',u,0)[0]) if struct.unpack_from('<Q',u,0)[0] else 0
                elif ev.code==6:
                    fh,base=struct.unpack_from('<QQ',u); k.CloseHandle(fh) if fh else 0
                    s.h=ps[ev.pid]
                    if base==0x10700000 and s.rd(0x1075cdd1,3)==b'\x8b\x49\x04':
                        for a in bps: live[(ev.pid,a)]=s.rd(a,1); s.wr(a,b'\xcc')
                elif ev.code==5:
                    ps.pop(ev.pid)
                    if not ps: k.ContinueDebugEvent(ev.pid,ev.tid,c); break
                elif ev.code==1:
                    code,=struct.unpack_from('<I',u); ad=struct.unpack_from('<Q',u,16)[0]; s.h=ps[ev.pid]
                    if code in(0x80000003,0x4000001f) and (ev.pid,ad) in live:
                        t=k.OpenThread(0x1fffff,False,ev.tid); x=C.create_string_buffer(CTX+16); struct.pack_into('<I',x,0,0x10007); k.Wow64GetThreadContext(t,x)
                        g={r:struct.unpack_from('<I',x,o)[0] for r,o in OF.items()}; bps[ad](s,g)
                        s.wr(ad,live[(ev.pid,ad)]); struct.pack_into('<I',x,OF['eip'],ad); struct.pack_into('<I',x,OF['efl'],g['efl']|0x100); k.Wow64SetThreadContext(t,x); k.CloseHandle(t); step[ev.tid]=ad
                    elif code in(0x80000004,0x4000001e) and ev.tid in step: s.wr(step.pop(ev.tid),b'\xcc')
                    elif code not in(0x80000003,0x4000001f): c=0x80010001
                k.ContinueDebugEvent(ev.pid,ev.tid,c)
            for h in(pi.p,pi.t): k.CloseHandle(h)
            o=d/'o.obj'; return o.read_bytes() if o.exists() else None
        finally: shutil.rmtree(d,ignore_errors=True)
if __name__=='__main__':
    def dump(d,g):
        e=d.u32(g['ecx']+4); a=d.u32(e+0x1c); y=d.u32(a+0x14); s=y if d.rd(a+8,1)==b'\4' else d.u32(d.u32(y+8))
        print('site',hex(e),'callee',hex(s),'size',d.u16(s+0x62),[d.u32(g['esp']+4*i) for i in range(6)])
        for i in range(0,0xb0,4):
            v=d.u32(s+i); t=d.st(v) if v>0x10000 else ''
            if len(t)>2 and t.isprintable(): print('   +',hex(i),hex(v),t[:60])
    r=Dbg().run('extern int g[9];inline void hh(int a){g[0]=a;g[1]=a;g[2]=a;}\nvoid ff(int*p){hh(p[0]);hh(p[1]);}\n',cc and ['-O2','-G6','-MD'],{0x1075cc65:dump}); print(r and len(r))

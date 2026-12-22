"""PE inventory: linker, timestamp, Rich entries, sections, debug dir, import/export counts. Read-only."""
import sys,struct,hashlib,site,json,datetime
site.addsitedir(site.getusersitepackages())
import pefile
def rich(d):
    e=d.find(b'Rich',0x80,0x400)
    if e<0: return []
    k=struct.unpack_from('<I',d,e+4)[0]; out=[]; p=e-8
    while p>0x40:
        a,b=struct.unpack_from('<II',d,p); a^=k; b^=k
        if a==0x536e6144 : break
        if a or b: out.append((a>>16,a&0xffff,b))
        p-=8
    return out[::-1]
def info(p):
    d=open(p,'rb').read(); pe=pefile.PE(data=d); o=pe.OPTIONAL_HEADER
    r=dict(path=p,size=len(d),sha256=hashlib.sha256(d).hexdigest(),machine=hex(pe.FILE_HEADER.Machine),linker=f'{o.MajorLinkerVersion}.{o.MinorLinkerVersion}',
     time=datetime.datetime.fromtimestamp(pe.FILE_HEADER.TimeDateStamp,datetime.timezone.utc).isoformat(),chars=hex(pe.FILE_HEADER.Characteristics),base=hex(o.ImageBase),entry=hex(o.AddressOfEntryPoint),
     align=[o.SectionAlignment,o.FileAlignment],symtab=[pe.FILE_HEADER.PointerToSymbolTable,pe.FILE_HEADER.NumberOfSymbols],
     sections=[(s.Name.rstrip(b'\0').decode('latin1'),hex(s.VirtualAddress),s.Misc_VirtualSize,s.SizeOfRawData) for s in pe.sections],
     rich=rich(d),overlay=len(d)-(pe.get_overlay_data_start_offset() or len(d)))
    r['imports']={i.dll.decode():len(i.imports) for i in getattr(pe,'DIRECTORY_ENTRY_IMPORT',[])}
    e=getattr(pe,'DIRECTORY_ENTRY_EXPORT',None); r['exports']=len(e.symbols) if e else 0
    r['exportname']=e.name.decode() if e and e.name else None
    r['debug']=[(x.struct.Type,x.struct.SizeOfData,getattr(x.entry,'PdbFileName',b'').decode('latin1') if x.entry else '') for x in getattr(pe,'DIRECTORY_ENTRY_DEBUG',[])]
    return r
if __name__=='__main__':
    for p in sys.argv[1:]:
        r=info(p)
        print('==',p,r['size'],r['sha256'][:16],r['time'],'link',r['linker'],'base',r['base'],'exports',r['exports'],r['exportname'],'debug',r['debug'],'symtab',r['symtab'],'ovl',r['overlay'])
        print('  sec',r['sections']); print('  rich',r['rich']); print('  imp',r['imports'])

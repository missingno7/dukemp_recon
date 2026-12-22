"""Shared read-only PE access. Module key = lower-case file name without extension. Addresses are RVAs everywhere.

  from pelib import mod, MODULES;  m = mod('duke_base');  m.read(rva, n); m.u32(rva); m.relocs; m.exports; m.imports
"""
import bisect, functools, hashlib, json, site, struct
from pathlib import Path
site.addsitedir(site.getusersitepackages())
import pefile

ROOT = Path(__file__).resolve().parent.parent
PATHS = {
    'prism3d': 'prism3d.exe', 'p3shared': 'p3shared.dll', 'duke_base': 'duke/sys/duke_base.dll',
    'client': 'sys/client.dll', 'ds8': 'sys/ds8.dll', 'dx8': 'sys/dx8.dll', 'gl': 'sys/gl.dll', 'input': 'sys/input.dll',
    'loaders': 'sys/loaders.dll', 'pmd': 'sys/pmd.dll', 'psm': 'sys/psm.dll', 'skmod': 'sys/skmod.dll',
    'granny': 'sys/granny.dll', 'ogg': 'sys/ogg.dll', 'vorbis': 'sys/vorbis.dll', 'vorbisfile': 'sys/vorbisfile.dll',
    'dukenukemmp': 'DukeNukemMP.exe'}
MODULES = list(PATHS)
FIRST_PARTY = MODULES[:12]


class Module:
    def __init__(self, path, key=None):
        self.path, self.key = Path(path), key or Path(path).stem.lower()
        self.data = self.path.read_bytes()
        self.sha256 = hashlib.sha256(self.data).hexdigest()
        pe = self.pe = pefile.PE(data=self.data)
        self.base = pe.OPTIONAL_HEADER.ImageBase
        self.entry = pe.OPTIONAL_HEADER.AddressOfEntryPoint
        self.size = pe.OPTIONAL_HEADER.SizeOfImage
        img = bytearray(self.size)
        self.sections = {}
        for s in pe.sections:
            raw = self.data[s.PointerToRawData:s.PointerToRawData + min(s.SizeOfRawData, max(s.Misc_VirtualSize, s.SizeOfRawData))]
            img[s.VirtualAddress:s.VirtualAddress + len(raw)] = raw
            self.sections[s.Name.rstrip(b'\0').decode('latin1')] = (s.VirtualAddress, s.Misc_VirtualSize, s.SizeOfRawData)
        self.img = bytes(img[:self.size])
        self.text = (self.sections['.text'][0], self.sections['.text'][0] + self.sections['.text'][1])
        self.relocs = sorted(e.rva for b in getattr(pe, 'DIRECTORY_ENTRY_BASERELOC', []) for e in b.entries if e.type == 3)  # empty for the EXEs
        self.exports = [(s.ordinal, s.address, (s.name or b'').decode('latin1')) for s in pe.DIRECTORY_ENTRY_EXPORT.symbols] \
            if hasattr(pe, 'DIRECTORY_ENTRY_EXPORT') else []
        self.imports = {i.address - self.base: (d.dll.decode().lower(), i.name.decode('latin1') if i.name else f'#{i.ordinal}')
                        for d in getattr(pe, 'DIRECTORY_ENTRY_IMPORT', []) for i in d.imports}  # IAT slot rva -> (dll, name)

    def read(self, rva, n): return self.img[rva:rva + n]
    def u32(self, rva): return struct.unpack_from('<I', self.img, rva)[0]
    def cstr(self, rva):
        e = self.img.find(b'\0', rva); return self.img[rva:e].decode('latin1')
    def section_of(self, rva):
        for n, (va, vs, rs) in self.sections.items():
            if va <= rva < va + max(vs, rs): return n
    def in_text(self, rva): return self.text[0] <= rva < self.text[1]
    def relocs_in(self, a, b): return self.relocs[bisect.bisect_left(self.relocs, a):bisect.bisect_left(self.relocs, b)]


@functools.lru_cache(None)
def mod(key): return Module(ROOT / 'assets/duke' / PATHS[key], key)


def verify_oracles():
    want = json.loads((ROOT / 'config/oracles.json').read_text())['primary']['modules']
    bad = [k for k in MODULES if mod(k).sha256 != want[k]['sha256']]
    if bad: raise SystemExit(f'oracle hash mismatch: {bad}')
    return len(want)


if __name__ == '__main__': print('oracles verified:', verify_oracles())

"""Minimal i386 COFF object and archive (.lib) reader: sections, relocations, symbols, @comp.id."""
import struct
from dataclasses import dataclass, field


@dataclass
class Reloc:
    off: int
    sym: int
    type: int    # 6 = DIR32, 7 = DIR32NB, 0x14 = REL32


@dataclass
class Sec:
    index: int   # 1-based
    name: str
    data: bytes
    chars: int
    relocs: list = field(default_factory=list)
    comdat: tuple = None  # (selection, associated section)


@dataclass
class Sym:
    index: int
    name: str
    value: int
    section: int
    type: int
    cls: int
    aux: bytes


class Obj:
    def __init__(self, data: bytes, name=""):
        self.name = name
        self.data = data
        (self.machine, nsec, self.timestamp, symptr, nsyms, optsz, self.chars) = struct.unpack_from("<HHIIIHH", data, 0)
        if self.machine not in (0x14C, 0):
            raise ValueError(f"{name}: machine {self.machine:#x}")
        strtab_off = symptr + 18 * nsyms
        self.strtab = data[strtab_off:]
        self.sections = []
        for i in range(nsec):
            s = 20 + optsz + 40 * i
            raw_name = data[s:s + 8]
            vs, va, size, raw, relp, linp, nrel, nlin, ch = struct.unpack_from("<IIIIIIHHI", data, s + 8)
            nm = raw_name.rstrip(b"\0").decode("latin1")
            if nm.startswith("/"):
                nm = self._str(int(nm[1:]))
            body = data[raw:raw + size] if raw and not ch & 0x80 else bytes(size) if ch & 0x80 else b""
            sec = Sec(i + 1, nm, body, ch)
            for k in range(nrel):
                o, si, t = struct.unpack_from("<IIH", data, relp + 10 * k)
                sec.relocs.append(Reloc(o, si, t))
            self.sections.append(sec)
        self.symbols = {}
        k = 0
        while k < nsyms:
            p = symptr + 18 * k
            raw = data[p:p + 8]
            if raw[:4] == b"\0\0\0\0":
                nm = self._str(struct.unpack_from("<I", raw, 4)[0])
            else:
                nm = raw.rstrip(b"\0").decode("latin1")
            value, secn, typ, cls, naux = struct.unpack_from("<IhHBB", data, p + 8)
            aux = data[p + 18:p + 18 + 18 * naux]
            self.symbols[k] = Sym(k, nm, value, secn, typ, cls, aux)
            if cls == 3 and value == 0 and naux and 0 < secn <= nsec:  # section definition aux
                sec = self.sections[secn - 1]
                if sec.chars & 0x1000:  # COMDAT
                    ln, nr, nl, ck, num, sel = struct.unpack_from("<IHHIHB", aux, 0)
                    sec.comdat = (sel, num)
            k += 1 + naux

    def _str(self, off):
        return self.strtab[off:self.strtab.index(b"\0", off)].decode("latin1")

    def comp_ids(self):
        return [s.value for s in self.symbols.values() if s.name == "@comp.id"]


def archive_members(data: bytes):
    """Yield (member name, bytes) for COFF objects in an `!<arch>` library (skips linker members)."""
    if data[:8] != b"!<arch>\n":
        raise ValueError("not an archive")
    p = 8
    longnames = b""
    while p + 60 <= len(data):
        hdr = data[p:p + 60]
        name = hdr[:16].decode("latin1").strip()
        size = int(hdr[48:58].decode().strip())
        body = data[p + 60:p + 60 + size]
        if name == "/" or name == "/":
            pass
        elif name == "//":
            longnames = body
        else:
            if name.startswith("/") and name[1:].isdigit():
                o = int(name[1:])
                end = longnames.find(b"\0", o)
                nm = longnames[o:end if end >= 0 else None].decode("latin1").rstrip("/\n")
            else:
                nm = name.rstrip("/")
            yield nm, body
        p += 60 + size + (size & 1)

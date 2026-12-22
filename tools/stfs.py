"""Read-only STFS (Xbox 360 LIVE/PIRS/CON) reader with SHA-1 verification.

  python -I tools/stfs.py                     extract both packages to build/workers/XBOX/x/{xj,xa}, write inventory.json
  python -I tools/stfs.py selftest            negative controls (corrupt copies must be detected)
No decryption of any kind: files are written exactly as stored.
"""
import hashlib, json, struct, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / 'build/workers/XBOX'


def i24(b): return int.from_bytes(b, 'little')


def fat(v):
    d, t = v >> 16, v & 0xffff
    return f'{1980+(d>>9):04}-{d>>5&15:02}-{d&31:02} {t>>11:02}:{t>>5&63:02}:{(t&31)*2:02}'


class Stfs:
    def __init__(self, data):
        d = self.d = data
        if d[:4] not in (b'LIVE', b'PIRS', b'CON '): raise ValueError('not an XContent package')
        self.magic = d[:4].decode().strip()
        self.header_size = struct.unpack_from('>I', d, 0x340)[0]
        self.start = (self.header_size + 0xfff) & ~0xfff
        if struct.unpack_from('>I', d, 0x3a9)[0] != 0: raise ValueError('not an STFS volume (SVOD?)')
        self.separation = d[0x37b]
        self.shift = 0 if (self.start == 0xb000 or self.separation & 1) else 1
        self.table_count = struct.unpack_from('<H', d, 0x37c)[0]
        self.table_block = i24(d[0x37e:0x381])
        self.top_hash = d[0x381:0x395]
        self.allocated, self.free = struct.unpack_from('>II', d, 0x395)
        self.content_id_ok = hashlib.sha1(d[0x344:self.start]).digest() == d[0x32c:0x340]
        self.content_type, self.title_id = struct.unpack_from('>I', d, 0x344)[0], struct.unpack_from('>I', d, 0x360)[0]
        self.display_name = d[0x411:0x511].decode('utf-16-be').rstrip('\0')
        self.title_name = d[0x1691:0x1711].decode('utf-16-be').rstrip('\0')

    def _block(self, n): return self.d[self.start + n * 0x1000:self.start + n * 0x1000 + 0x1000]

    def _data_no(self, b):
        r = (((b + 0xaa) // 0xaa) << self.shift) + b
        if b < 0xaa: return r
        r += ((b + 0x70e4) // 0x70e4) << self.shift
        return r if b < 0x70e4 else r + (1 << self.shift)

    def _hash_no(self, b, level):
        s = self.shift
        step0, step1 = (0xab, 0x718f) if not s else (0xac, 0x723a)
        if level == 0:
            if b < 0xaa: return 0
            n = (b // 0xaa) * step0 + (((b // 0x70e4) + 1) << s)
            return n if b // 0x70e4 == 0 else n + (1 << s)
        if level == 1: return step0 if b < 0x70e4 else (1 << s) + (b // 0x70e4) * step1
        return step1

    def _top_level(self): return 0 if self.allocated <= 0xaa else 1 if self.allocated <= 0x70e4 else 2

    def entry(self, b):
        """Level-0 hash entry (20-byte sha1, status, next block) of data block b, verified up to the top hash."""
        want = self.top_hash
        top = self._top_level()
        # For two-copy volumes pick whichever copy matches its parent hash.
        for level in range(top, -1, -1):
            no = self._hash_no(b, level)
            for copy in range(1 + self.shift):
                t = self._block(no + copy)
                if hashlib.sha1(t).digest() == want: break
            else:
                raise ValueError(f'hash table L{level} for block {b:#x} fails SHA-1')
            i = (b // (0xaa ** level)) % 0xaa
            e = t[i * 0x18:i * 0x18 + 0x18]
            want = e[:20]
        return e

    def block(self, b):
        e = self.entry(b)
        data = self._block(self._data_no(b))
        if hashlib.sha1(data).digest() != e[:20]: raise ValueError(f'data block {b:#x} fails SHA-1')
        return data, int.from_bytes(e[21:24], 'big')

    def chain(self, first, count, contiguous):
        b = first
        for i in range(count):
            data, nxt = self.block(b)
            yield data
            b = b + 1 if contiguous else nxt

    def files(self):
        raw = b''.join(self.chain(self.table_block, self.table_count, False))
        out = []
        for o in range(0, len(raw), 0x40):
            e = raw[o:o + 0x40]
            n = e[0x28] & 0x3f
            if not n: break
            parent = struct.unpack_from('>h', e, 0x32)[0]
            name = e[:n].decode('latin1')
            if name in ('.', '..') or any(c in name for c in '/\\:'): raise ValueError(f'unsafe name {name!r}')
            path = name if parent == -1 else out[parent]['path'] + '/' + name
            out.append(dict(path=path, dir=bool(e[0x28] & 0x80), contiguous=bool(e[0x28] & 0x40), blocks=i24(e[0x29:0x2c]),
                            first=i24(e[0x2f:0x32]), size=struct.unpack_from('>I', e, 0x34)[0],
                            created=fat(struct.unpack_from('>I', e, 0x38)[0]), modified=fat(struct.unpack_from('>I', e, 0x3c)[0])))
        return out

    def read(self, f):
        need = (f['size'] + 0xfff) // 0x1000
        return b''.join(self.chain(f['first'], need, f['contiguous']))[:f['size']]


def packages():
    for key in ('xj', 'xa'):
        p = [x for x in (ROOT / 'build/x' / key).rglob('*') if x.is_file()]
        assert len(p) == 1, p
        yield key, p[0]


def extract():
    inv = {}
    for key, path in packages():
        data = path.read_bytes()
        s = Stfs(data)
        files = s.files()
        meta = dict(package=str(path.relative_to(ROOT)), size=len(data), sha256=hashlib.sha256(data).hexdigest(), magic=s.magic,
                    header_size=hex(s.header_size), shift=s.shift, content_type=hex(s.content_type), title_id=f'{s.title_id:08X}',
                    display_name=s.display_name, title_name=s.title_name, content_id_sha1_ok=s.content_id_ok,
                    allocated_blocks=s.allocated, free_blocks=s.free, files=[])
        for f in files:
            dst = OUT / 'x' / key / f['path']
            if f['dir']:
                dst.mkdir(parents=True, exist_ok=True)
                continue
            blob = s.read(f)
            assert len(blob) == f['size']
            dst.parent.mkdir(parents=True, exist_ok=True)
            dst.write_bytes(blob)
            meta['files'].append(dict(path=f['path'], size=f['size'], sha256=hashlib.sha256(blob).hexdigest(), head=blob[:4].hex(),
                                      created=f['created'], modified=f['modified']))
        inv[key] = meta
        print(key, meta['magic'], meta['display_name'], '|', len(meta['files']), 'files, content id ok', s.content_id_ok,
              'allocated', s.allocated, 'shift', s.shift)
    (OUT / 'inventory.json').write_text(json.dumps(inv, indent=1))


def selftest():
    """Negative controls: one flipped bit in a data block, a level-0 table, and the top hash must each raise."""
    key, path = next(packages())
    data = path.read_bytes()
    s = Stfs(data)
    f = max(s.files(), key=lambda f: f['size'])
    s.read(f)
    for what, off in (('data block', s.start + s._data_no(f['first']) * 0x1000 + 5),
                      ('L0 table', s.start + s._hash_no(f['first'], 0) * 0x1000 + 5), ('top hash', 0x381)):
        bad = bytearray(data)
        bad[off] ^= 1
        try:
            t = Stfs(bytes(bad))
            t.read(f)
        except ValueError as e:
            print('detected', what, '->', e)
            continue
        raise SystemExit(f'NOT detected: {what}')


if __name__ == '__main__':
    selftest() if sys.argv[1:] == ['selftest'] else extract()

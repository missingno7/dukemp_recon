// ZIP archives (0x5100-0x5cab). File, type and function names: ours, except 'zip_filesystem' and the messages.
#include <windows.h>
#include <io.h>
#include <stdlib.h>
#include <string.h>
#include "prism3d/vfs.h"
#include "p3/p3_system.h"
#include "p3/p3_zlib.h"

struct zip_archive_t {  // size 0x20; vfs_mount::priv
	int fd;
	long pos;               // 0x4: of the file
	CRITICAL_SECTION lock;  // 0x8
};

struct zip_entry_t {  // size 0x14; vfs_inode::priv
	unsigned short method;
	int packed_size;  // 0x4
	int size;         // 0x8
	long offset;      // 0xc: local file header
	long data;        // 0x10: compressed data, 0 - not known yet
};

enum { ZIP_IN_SIZE = 0x8000, ZIP_DICT_SIZE = 0x8000, ZIP_WINDOW_SIZE = 0x17f80 };

struct zip_stream_t {  // size 0x2001c
	z_inflate_state_t z;
	char unk_34[0x5c];
	unsigned char in[ZIP_IN_SIZE];           // 0x90
	int window_size;                         // 0x8090
	long window_pos;                         // 0x8094: position of the window in the unpacked file
	long file_pos;                           // 0x8098: next compressed byte
	unsigned char buffer[ZIP_WINDOW_SIZE];   // 0x809c
};

#pragma pack(push, 1)
struct zip_local_t {  // size 0x1e
	unsigned long signature;
	unsigned short version;
	unsigned short flags;
	unsigned short method;         // 0x8
	unsigned short time;
	unsigned short date;
	unsigned long crc;             // 0xe
	unsigned long packed_size;     // 0x12
	unsigned long size;            // 0x16
	unsigned short name_length;    // 0x1a
	unsigned short extra_length;   // 0x1c
};

struct zip_central_t {  // size 0x2e
	unsigned long signature;
	unsigned short version_made;
	unsigned short version;
	unsigned short flags;
	unsigned short method;          // 0xa
	unsigned short time;            // 0xc
	unsigned short date;            // 0xe
	unsigned long crc;              // 0x10
	unsigned long packed_size;      // 0x14
	unsigned long size;             // 0x18
	unsigned short name_length;     // 0x1c
	unsigned short extra_length;    // 0x1e
	unsigned short comment_length;  // 0x20
	unsigned short disk;
	unsigned short int_attr;
	unsigned long ext_attr;         // 0x26
	unsigned long offset;           // 0x2a
};

struct zip_end_t {  // size 0x16
	unsigned long signature;
	unsigned short disk;
	unsigned short start_disk;
	unsigned short disk_entries;
	unsigned short entries;         // 0xa
	unsigned long size;
	unsigned long offset;           // 0x10
	unsigned short comment_length;
};
#pragma pack(pop)

#define ZIP_LOCAL_SIG 0x04034b50
#define ZIP_CENTRAL_SIG 0x02014b50
#define ZIP_END_SIG 0x06054b50
#define ZIP_STORED 0
#define ZIP_DEFLATED 8

#define GET16(p) ((unsigned short)(((unsigned short)((const unsigned char *)&(p))[1] << 8) + ((const unsigned char *)&(p))[0]))
#define GET32(p) ((((((((const unsigned char *)&(p))[3] << 8) + ((const unsigned char *)&(p))[2]) << 8) \
	+ ((const unsigned char *)&(p))[1]) << 8) + ((const unsigned char *)&(p))[0])

static int zip_probe(const char *path);
static vfs_mount *zip_create(const char *path);
static void zip_destroy(vfs_mount *m);
static void zip_release(vfs_inode *n);
int zip_mount(vfs_inode *dir, vfs_mount *m, int order);
static vfs_file *zip_open(vfs_inode *n, int flags, unsigned short mode);
static int zip_close(vfs_file *f);
long zip_read(vfs_file *f, void *buf, unsigned int size, long *pos);
static long zip_write(vfs_file *f, const void *buf, unsigned int size, long *pos);
static long zip_seek(vfs_file *f, long offset, int whence);
static int zip_stat(vfs_inode *n, struct _stat *st);
static int zip_unlink(vfs_dirent *e, vfs_inode *dir);

static vfs_ops zipfs_ops = {
	"zip_filesystem",
	zip_probe,
	zip_create,
	zip_destroy,
	zip_release,
	zip_mount,
	zip_open,
	zip_close,
	zip_read,
	zip_write,
	zip_seek,
	zip_stat,
	vfs_inode_fstat,
	zip_unlink
};

static void zip_reset(zip_stream_t *s, long pos);
int zip_inflate(vfs_file *f, zip_stream_t *s);

static void zip_release(vfs_inode *n)
{
	mem_sys_free(n->priv);
	vfs_free_inode(n);
}

static void zip_destroy(vfs_mount *m)
{
	zip_archive_t *a = (zip_archive_t *)m->priv;

	_close(a->fd);
	DeleteCriticalSection(&a->lock);
	mem_sys_free(a);
	vfs_free_mount(m);
}

inline int read_archive(zip_archive_t *a, long pos, void *buf, int size)
{
	int r;

	EnterCriticalSection(&a->lock);
	if (pos != a->pos && _lseek(a->fd, pos, SEEK_SET) < 0)
		return -1;
	r = _read(a->fd, buf, size);
	a->pos = pos + (r < 0 ? 0 : r);
	LeaveCriticalSection(&a->lock);
	return r;
}

static vfs_file *zip_open(vfs_inode *n, int flags, unsigned short mode)
{
	zip_entry_t *e = (zip_entry_t *)n->priv;
	vfs_file *f;

	if (!e->data) {
		zip_local_t h;

		if (read_archive((zip_archive_t *)n->mount->priv, e->offset, &h, sizeof(h)) != sizeof(h)) {
			error("<zipfs> failed to read local file header");
			return (vfs_file *)-errno;
		}
		if (GET16(h.method) != e->method || GET32(h.packed_size) != e->packed_size || GET32(h.size) != e->size) {
			error("<zipfs> critical values different in local file header");
			return (vfs_file *)-EIO;
		}
		e->data = e->offset + sizeof(h) + GET16(h.extra_length) + GET16(h.name_length);
	}
	f = vfs_new_file(n);
	if (e->method) {
		zip_stream_t *s = (zip_stream_t *)mem_sys_alloc(sizeof(zip_stream_t));

		f->stream = s;
		s->z.window = s->buffer;
		s->window_size = ZIP_WINDOW_SIZE;
		zip_reset(s, e->data);
	}
	n->refs++;
	n->mount->refs++;
	return f;
}

static void zip_reset(zip_stream_t *s, long pos)
{
	z_inflate_block_init(&s->z);
	s->window_pos = 0;
	s->file_pos = pos;
	s->z.next_out = s->z.window;
	s->z.avail_out = s->window_size;
	s->z.next_in = s->in;
	s->z.avail_in = 0;
}

static int zip_close(vfs_file *f)
{
	if (((zip_entry_t *)f->inode->priv)->method == ZIP_DEFLATED) {
		z_inflate_destroy(&f->stream->z);
		mem_sys_free(f->stream);
	}
	f->inode->mount->refs--;
	vfs_put_inode(f->inode, 1);
	vfs_free_file(f);
	return 0;
}

static long zip_seek(vfs_file *f, long offset, int whence)
{
	switch (whence) {
	case SEEK_CUR:
		offset += f->pos;
		break;
	case SEEK_END:
		offset += ((zip_entry_t *)f->inode->priv)->size;
		break;
	}
	if (offset < 0)
		return -EINVAL;
	return f->pos = offset;
}

static int zip_stat(vfs_inode *n, struct _stat *st)
{
	zip_entry_t *e = (zip_entry_t *)n->priv;

	st->st_mode = _S_IFREG;
	st->st_size = e->size;
	return 0;
}

static long zip_write(vfs_file *f, const void *buf, unsigned int size, long *pos)
{
	return -EROFS;
}

static int zip_unlink(vfs_dirent *e, vfs_inode *dir)
{
	return -EROFS;
}

static int zip_probe(const char *path)
{
	const char *ext = strrchr(path, '.');

	if (!ext)
		return -EINVAL;
	if (strcmp(ext, ".zipfs") && strcmp(ext, ".zip"))
		return -EINVAL;
	return 0;
}

static vfs_mount *zip_create(const char *path)
{
	int fd = _open(path, _O_RDONLY);
	zip_archive_t *a;
	vfs_mount *m;

	if (fd < 0)
		return (vfs_mount *)-errno;
	m = vfs_new_mount(path, 0, &zipfs_ops);
	a = (zip_archive_t *)mem_sys_alloc(sizeof(zip_archive_t));
	m->priv = a;
	a->fd = fd;
	a->pos = 0;
	InitializeCriticalSection(&a->lock);
	return m;
}

static vfs_inode *zip_new_inode(const zip_central_t *h);

inline unsigned long rotate_left(unsigned long v, int n)
{
	n &= 31;
	return (v >> (32 - n)) | (v << n);
}

inline void add_to_sum(unsigned long *sum, const zip_central_t *h)
{
	*sum ^= rotate_left(h->time * h->date, h->method + h->offset) ^ h->crc;
}

static vfs_inode *zip_new_inode(const zip_central_t *h)
{
	vfs_inode *n = vfs_new_inode();
	zip_entry_t *e;

	n->ops = &zipfs_ops;
	e = (zip_entry_t *)mem_sys_alloc(sizeof(zip_entry_t));
	n->priv = e;
	if (h) {
		e->method = GET16(h->method);
		e->packed_size = GET32(h->packed_size);
		e->size = GET32(h->size);
		e->offset = GET32(h->offset);
		e->data = 0;
	}
	return n;
}

void vfs_register_pak()
{
	vfs_register_type(&zipfs_ops);
}

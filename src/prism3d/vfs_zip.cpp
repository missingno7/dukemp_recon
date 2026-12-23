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
	z_inflate_state_t z;                     // 0x90 bytes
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
		r = -1;  // sic: the lock is kept
	else {
		r = _read(a->fd, buf, size);
		a->pos = pos + (r < 0 ? 0 : r);
		LeaveCriticalSection(&a->lock);
	}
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

long zip_read(vfs_file *f, void *buf, unsigned int size, long *pos)
{
	zip_entry_t *e = (zip_entry_t *)f->inode->priv;
	zip_archive_t *a = (zip_archive_t *)f->inode->mount->priv;
	int r;

	if (!size)
		return 0;
	if (*pos + size > e->size) {
		size = e->size - *pos;
		if (!size)
			return 0;
	}
	if (e->method == ZIP_STORED)
		size = read_archive(a, e->data + *pos, buf, size);
	else {
		zip_stream_t *s = f->stream;
		bool whole = *pos == 0 && size == e->size;

		if (whole) {
			// Unpack straight into the buffer of the caller.
			z_inflate_destroy(&s->z);
			s->z.window = (unsigned char *)buf;
			s->window_size = size;
			zip_reset(s, e->data);
			r = zip_inflate(f, s);
			z_inflate_destroy(&s->z);
			s->z.window = s->buffer;
			s->window_size = ZIP_WINDOW_SIZE;
			zip_reset(s, e->data);
			if (r < 0)
				return r;
		} else {
			unsigned int left;
			long at;

			if (*pos < s->window_pos) {
				z_inflate_destroy(&s->z);
				zip_reset(s, e->data);
				while (*pos < s->window_pos) {
					r = zip_inflate(f, s);
					if (r < 0)
						return r;
				}
			}
			while (*pos >= s->window_pos + s->window_size) {
				r = zip_inflate(f, s);
				if (r < 0)
					return r;
			}
			left = size;
			at = *pos;
			for (;;) {
				unsigned char *src = s->z.window + (at - s->window_pos);
				unsigned int n = s->z.next_out - src;

				if (n > left)
					n = left;
				mm_memcpy(buf, src, n);
				buf = (char *)buf + n;
				at += n;
				left -= n;
				if (!left)
					break;
				r = zip_inflate(f, s);
				if (r < 0)
					return r;
			}
		}
	}
	*pos += size;
	return size;
}

// Position in the unpacked file.
#define UNPACKED(s) ((s)->window_pos + ((s)->z.next_out - (s)->z.window))

// Unpacks until the window is full or the file ends. Returns the number of new bytes.
int zip_inflate(vfs_file *f, zip_stream_t *s)
{
	zip_archive_t *a = (zip_archive_t *)f->inode->mount->priv;
	zip_entry_t *e = (zip_entry_t *)f->inode->priv;
	int total = 0;

	for (;;) {
		unsigned char *old;
		int r;

		if (s->z.next_out - s->z.window == s->window_size) {
			int n = s->window_size - ZIP_DICT_SIZE;

			memmove(s->z.window, s->z.window + n, ZIP_DICT_SIZE);
			s->window_pos += n;
			s->z.next_out -= n;
			s->z.avail_out = s->window_size - ZIP_DICT_SIZE;
			if ((int)s->z.avail_out > e->size - UNPACKED(s))
				s->z.avail_out = e->size - UNPACKED(s);
		}
		if (!s->z.avail_in) {
			int n = e->data + e->packed_size - s->file_pos;

			if (n > ZIP_IN_SIZE)
				n = ZIP_IN_SIZE;
			if (read_archive(a, s->file_pos, s->in, n) != n)
				return -errno;
			s->file_pos += n;
			s->z.next_in = s->in;
			s->z.avail_in = n;
		}
		old = s->z.next_out;
		r = z_inflate_block(&s->z);
		total += s->z.next_out - old;
		if (r == -EAGAIN) {
			if (s->file_pos != e->data + e->packed_size)
				continue;
			if (!(s->z.last & 1) || UNPACKED(s) != e->size)
				return -EIO;
		} else if (r == -ENOSPC) {
			if (UNPACKED(s) != e->size)
				return total;
			return -EIO;
		} else if (r)
			continue;
		if (s->z.last & 1) {
			if (UNPACKED(s) != e->size)
				return -EIO;
			return total;
		}
	}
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

int zip_mount(vfs_inode *dir, vfs_mount *m, int order)
{
	zip_archive_t *a = (zip_archive_t *)m->priv;
	unsigned long sum = 0;
	zip_central_t h;
	zip_end_t end;
	unsigned int count, length, i;
	long pos;

	if (_lseek(a->fd, -(long)sizeof(end), SEEK_END) < 0)
		return -EIO;
	if (_read(a->fd, &end, sizeof(end)) != sizeof(end)) {
		error("<zipfs> failed to read end");
		return -EIO;
	}
	if (end.signature != ZIP_END_SIG) {
		error("<zipfs> invalid end signature");
		return -EIO;
	}
	count = end.entries;
	pos = end.offset;
	if (_lseek(a->fd, pos, SEEK_SET) != pos)
		return -EIO;
	for (i = 0; i < count; i++) {
		char name[256];

		if (_read(a->fd, &h, sizeof(h)) != sizeof(h)) {
			error("<zipfs> failed to read entry");
			if (i)
				break;
			return -EIO;
		}
		if (h.signature != ZIP_CENTRAL_SIG) {
			error("<zipfs> invalid entry signature");
			if (i)
				break;
			return -EIO;
		}
		length = h.name_length;
		if (length >= sizeof(name)) {
			error("<zipfs> too long entry");
			if (i)
				break;
			return -EIO;
		}
		if (_read(a->fd, name, length) != length) {
			error("<zipfs> failed to read filename");
			if (i)
				break;
			return -EIO;
		}
		name[length] = '\0';
		if (_lseek(a->fd, h.extra_length + h.comment_length, SEEK_CUR) < 0) {
			error("<zipfs> failed to seek extra and comment");
			if (i)
				break;
			return -EIO;
		}
		if (length && name[length - 1] != '/' && !(h.ext_attr & 0x10)) {
			switch (GET16(h.method)) {
			case ZIP_STORED:
			case ZIP_DEFLATED: {
				vfs_dirent *e = vfs_create_path(dir, m, name, order);

				e->inode = zip_new_inode(&h);
				vfs_mount_add(m, e->inode);
				add_to_sum(&sum, &h);
				break;
			}
			default:
				error("<zipfs> unknown compression method used: %d", h.method);
			}
		}
	}
	message("<zipfs> %s [crc32_%#x]", m->name, sum);
	a->pos = _lseek(a->fd, 0, SEEK_CUR);
	return 0;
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

// Operations of directory inodes (0x46e0-0x4975). An opened directory reads as a list of zero-terminated names. File and function names: ours.
#include <string.h>
#include "prism3d/vfs.h"

static void dir_release(vfs_inode *n);
vfs_file *dir_open(vfs_inode *n, int flags, unsigned short mode);
static int dir_close(vfs_file *f);
static long dir_read(vfs_file *f, void *buf, unsigned int size, long *pos);
static long dir_write(vfs_file *f, const void *buf, unsigned int size, long *pos);
static long dir_seek(vfs_file *f, long offset, int whence);
static int dir_stat(vfs_inode *n, struct _stat *st);
static int dir_unlink(vfs_dirent *e, vfs_inode *dir);

vfs_ops vfs_dir_ops = {
	"Directory_fs_operations",
	0,
	0,
	0,
	dir_release,
	0,
	dir_open,
	dir_close,
	dir_read,
	dir_write,
	dir_seek,
	dir_stat,
	vfs_inode_fstat,
	dir_unlink
};

static void dir_release(vfs_inode *n)
{
	for (int i = 0; i <= n->hash_mask; i++)
		mem_sys_free(n->hash[i]);
	mem_sys_free(n->hash);
	vfs_free_inode(n);
}

// The names of the entries one after another, each once: the same name can come from several devices.
vfs_file *dir_open(vfs_inode *n, int flags, unsigned short mode)
{
	vfs_file *f;
	int size, i;
	char *d;

	if (VFS_ACCESS(flags) != _O_RDONLY)
		return (vfs_file *)-EISDIR;
	f = vfs_new_file(n);
	size = 1;
	for (i = 0; i <= n->hash_mask; i++)
		if (n->hash[i]) {
			int last = -1;

			for (vfs_dirent **p = n->hash[i]; *p; p++)
				if ((*p)->length != last || memcmp((*p)->name, p[-1]->name, (*p)->length)) {
					last = (*p)->length;
					size += (*p)->length + 1;
				}
		}
	d = f->names = (char *)mem_sys_alloc(size);
	for (i = 0; i <= n->hash_mask; i++)
		if (n->hash[i]) {
			int last = -1;

			for (vfs_dirent **p = n->hash[i]; *p; p++)
				if ((*p)->length != last || memcmp((*p)->name, p[-1]->name, (*p)->length)) {
					last = (*p)->length;
					memcpy(d, (*p)->name, (*p)->length);
					d += (*p)->length;
					*d++ = '\0';
				}
		}
	f->inode = n;
	n->refs++;
	*d = '\0';
	return f;
}

static int dir_close(vfs_file *f)
{
	vfs_put_inode(f->inode, 1);
	mem_sys_free(f->names);
	vfs_free_file(f);
	return 0;
}

static long dir_read(vfs_file *f, void *buf, unsigned int size, long *pos)
{
	unsigned int n = 0;
	const char *s;

	if (*pos != f->pos)
		return -EINVAL;
	s = f->names + *pos;
	while (*s) {
		unsigned int length = strlen(s) + 1;

		if (length > size - n)
			break;
		memcpy(buf, s, length);
		n += length;
		buf = (char *)buf + length;
		s += length;
	}
	*pos += n;
	if (n == 0 && *s)
		return -EINVAL;
	return n;
}

static long dir_write(vfs_file *f, const void *buf, unsigned int size, long *pos)
{
	return -EINVAL;
}

static long dir_seek(vfs_file *f, long offset, int whence)
{
	return -EINVAL;
}

static int dir_stat(vfs_inode *n, struct _stat *st)
{
	st->st_size = 0;
	st->st_mode = n->mode;
	return 0;
}

static int dir_unlink(vfs_dirent *e, vfs_inode *dir)
{
	return -EISDIR;
}

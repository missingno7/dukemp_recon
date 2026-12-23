// Directories of the operating system (0x4a40-0x50f4). File and function names: ours; 'osfs_wrapper' is the name in the table.
#include <windows.h>
#include <io.h>
#include <string.h>
#include "prism3d/vfs.h"
#include "p3/p3_system.h"

static int os_probe(const char *path);
static vfs_mount *os_create(const char *path);
static void os_release(vfs_inode *n);
static int os_mount(vfs_inode *dir, vfs_mount *m, int order);
static vfs_file *os_open(vfs_inode *n, int flags, unsigned short mode);
static int os_close(vfs_file *f);
static long os_read(vfs_file *f, void *buf, unsigned int size, long *pos);
static long os_write(vfs_file *f, const void *buf, unsigned int size, long *pos);
static long os_seek(vfs_file *f, long offset, int whence);
static int os_stat(vfs_inode *n, struct _stat *st);
static int os_fstat(vfs_file *f, struct _stat *st);
static int os_unlink(vfs_dirent *e, vfs_inode *dir);

vfs_ops vfs_osfs_ops = {
	"osfs_wrapper",
	os_probe,
	os_create,
	vfs_free_mount,
	os_release,
	os_mount,
	os_open,
	os_close,
	os_read,
	os_write,
	os_seek,
	os_stat,
	os_fstat,
	os_unlink
};

static void os_release(vfs_inode *n)
{
	mem_sys_free(n->priv);
	vfs_free_inode(n);
}

static vfs_file *os_open(vfs_inode *n, int flags, unsigned short mode)
{
	char path[512];
	vfs_file *f;
	int fd;

	if (v_snprintf(path, sizeof(path), "%s%s", n->mount->name, n->priv) == sizeof(path))
		return (vfs_file *)-EINVAL;
	fd = _open(path, flags & (_O_WRONLY | _O_RDWR | _O_APPEND | _O_CREAT | _O_TRUNC | _O_EXCL), mode);
	if (fd < 0)
		return (vfs_file *)-errno;
	f = vfs_new_file(n);
	f->fd = fd;
	n->refs++;
	n->mount->refs++;
	return f;
}

static int os_close(vfs_file *f)
{
	int r = _close(f->fd);

	f->inode->mount->refs--;
	vfs_put_inode(f->inode, 1);
	vfs_free_file(f);
	if (r)
		return -errno;
	return 0;
}

static long os_read(vfs_file *f, void *buf, unsigned int size, long *pos)
{
	long r = _read(f->fd, buf, size);

	*pos += r;
	return r;
}

static long os_write(vfs_file *f, const void *buf, unsigned int size, long *pos)
{
	long r = _write(f->fd, buf, size);

	*pos += r;
	return r;
}

static long os_seek(vfs_file *f, long offset, int whence)
{
	long r = _lseek(f->fd, offset, whence);

	if (r < 0)
		return -errno;
	return f->pos = r;
}

static int os_stat(vfs_inode *n, struct _stat *st)
{
	char path[512];

	if (v_snprintf(path, sizeof(path), "%s%s", n->mount->name, n->priv) == sizeof(path))
		return -EINVAL;
	if (_stat(path, st) < 0)
		return -errno;
	return 0;
}

static int os_fstat(vfs_file *f, struct _stat *st)
{
	if (_fstat(f->fd, st) < 0)
		return -errno;
	return 0;
}

static int os_unlink(vfs_dirent *e, vfs_inode *dir)
{
	vfs_inode *n = e->inode;
	vfs_dirent **p;
	char path[512];

	if (VFS_ACCESS(n->mount->access) == _O_RDONLY)
		return -EPERM;
	if (v_snprintf(path, sizeof(path), "%s%s", n->mount->name, n->priv) == sizeof(path))
		return -EINVAL;
	if (_unlink(path) < 0)
		return -errno;
	for (p = dir->hash[e->hash & dir->hash_mask]; *p != e; p++)
		;
	for (; (*p = p[1]) != 0; p++)
		;
	vfs_put_inode(n, 1);
	vfs_free_dirent(e);
	return 0;
}

vfs_inode *vfs_new_os_inode(const char *path)
{
	vfs_inode *n = vfs_new_inode();

	n->ops = &vfs_osfs_ops;
	n->priv = v_strdup(path);
	return n;
}

static int os_scan(char *path, int left, vfs_inode *dir, vfs_mount *m, int order);

static int os_mount(vfs_inode *dir, vfs_mount *m, int order)
{
	char path[512];
	int r;

	strcpy(path, m->name);
	r = os_scan(path, sizeof(path) - strlen(path), dir, m, order);
	return VFS_IS_ERR(r) ? r : 0;
}

// Makes entries for the files and directories under path; left is the free space behind it.
static int os_scan(char *path, int left, vfs_inode *dir, vfs_mount *m, int order)
{
	struct _stat st;
	WIN32_FIND_DATA fd;
	HANDLE h;
	int base = strlen(path);
	vfs_dirent *e, *up;

	if (v_snprintf(path + base, left, "*", m->name) >= left)
		return -EINVAL;
	h = FindFirstFile(path, &fd);
	if (h == INVALID_HANDLE_VALUE)
		return -ENOENT;
	do {
		int length = strlen(fd.cFileName);

		if ((length == 1 && fd.cFileName[0] == '.') || (length == 2 && fd.cFileName[0] == '.' && fd.cFileName[1] == '.'))
			continue;
		if (v_snprintf(path + base, left, "%s", fd.cFileName) >= left)
			continue;
		if (_stat(path, &st) < 0)
			continue;
		if (VFS_IS_DIR(st.st_mode)) {
			if (left < 2)
				continue;
			strcpy(path + base + length, "/");
			e = vfs_find_dir(dir, fd.cFileName, length);
			if (VFS_IS_ERR(e)) {
				e = vfs_new_dirent(fd.cFileName, length);
				if (VFS_IS_ERR(e))
					continue;
				e->inode = vfs_new_dir();
				if (VFS_IS_ERR(e->inode)) {
					vfs_free_dirent(e);
					continue;
				}
				e->order = order;
				vfs_add_dirent(dir, e);
				e->inode->parent = dir;
				up = vfs_new_dirent("..", 2);
				up->order = 0xffff;
				up->inode = dir;
				dir->refs++;
				vfs_add_dirent(e->inode, up);
			}
			vfs_mount_add(m, e->inode);
			os_scan(path, left - length - 1, e->inode, m, order);
		} else {
			e = vfs_new_dirent(fd.cFileName, length);
			if (VFS_IS_ERR(e))
				continue;
			e->inode = vfs_new_os_inode(path + strlen(m->name));
			if (VFS_IS_ERR(e->inode)) {
				vfs_free_dirent(e);
				continue;
			}
			e->inode->mode = _S_IFREG;
			e->order = order;
			vfs_mount_add(m, e->inode);
			vfs_add_dirent(dir, e);
		}
	} while (FindNextFile(h, &fd));
	FindClose(h);
	return 0;
}

static int os_probe(const char *path)
{
	if (!*path)
		return 0;
	return path[strlen(path) - 1] == '/' ? 0 : -EINVAL;
}

static vfs_mount *os_create(const char *path)
{
	return vfs_new_mount(path, 0, &vfs_osfs_ops);
}

// Virtual file system. The interface and the console commands (0x2cd0-0x46db).
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include "prism3d/vfs.h"
#include "prism3d/cmd.h"
#include "p3/p3_system.h"
#include <direct.h>
#include <io.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

// Mounted devices: [0] is the writable fallback device, [1] the directory on which everything else is mounted.
static vfs_inode *vfs_root;
static vfs_mount **vfs_device_list;
static int num_vfs_devices;
static vfs_ops **fs_types;

static void mount_f();
static void umount_f();
static void vfs_drivers_f();

static cmd_t mount_cmd = { "mount", mount_f };
static cmd_t umount_cmd = { "umount", umount_f };
static cmd_t vfs_drivers_cmd = { "vfs_drivers", vfs_drivers_f };

#define VFS_MODE_RDWR 2
#define VFS_FALLBACK_ORDER 0xfffe

vfs_mount *vfs_new_mount(const char *name, vfs_inode *dir, const vfs_ops *ops)
{
	vfs_mount *m = (vfs_mount *)mem_sys_alloc(sizeof(vfs_mount));

	m->refs = 0;
	m->name = v_strdup(name);
	m->dir = dir;
	m->inodes = 0;
	m->num_inodes = 0;
	m->ops = ops;
	m->priv = 0;
	return m;
}

vfs_inode *vfs_new_inode()
{
	vfs_inode *n = (vfs_inode *)mem_sys_alloc(sizeof(vfs_inode));

	n->refs = 1;
	n->links = 0;
	n->mount = 0;
	n->mode = 0;
	n->ops = 0;
	n->priv = 0;
	return n;
}

vfs_file *vfs_new_file(vfs_inode *n)
{
	vfs_file *f = (vfs_file *)mem_sys_alloc(sizeof(vfs_file));

	f->refs = 1;
	f->inode = n;
	f->pos = 0;
	f->unk_c = 0;
	f->fd = 0;
	return f;
}

#define DIR_HASH_SIZE 16

void vfs_make_dir(vfs_inode *n)
{
	vfs_dirent *e;

	n->hash = (vfs_dirent ***)mem_sys_alloc(DIR_HASH_SIZE * sizeof(vfs_dirent **));
	n->refs++;
	n->hash_mask = DIR_HASH_SIZE - 1;
	n->parent = 0;
	n->ops = &vfs_dir_ops;
	for (int i = 0; i < DIR_HASH_SIZE; i++)
		n->hash[i] = 0;
	n->mode = _S_IFDIR;
	e = vfs_new_dirent(".", 1);
	e->inode = n;
	vfs_add_dirent(n, e);
}

vfs_inode *vfs_new_dir()
{
	vfs_inode *n = vfs_new_inode();

	vfs_make_dir(n);
	return n;
}

vfs_dirent *vfs_new_dirent(const char *name, int length)
{
	vfs_dirent *e;

	if (length <= 0)
		return (vfs_dirent *)-EINVAL;
	e = (vfs_dirent *)mem_sys_alloc(length + offsetof(vfs_dirent, name));
	memcpy(e->name, name, length);
	e->length = length;
	e->hash = vfs_hash(name, length);
	e->inode = 0;
	e->order = 0;
	return e;
}

int vfs_hash(const char *name, int length)
{
	int hash = 0;

	while (--length >= 0)
		hash += name[length];
	return hash;
}

inline int compare_names(const vfs_dirent *a, const vfs_dirent *b)
{
	int r = memcmp(a->name, b->name, a->length < b->length ? a->length : b->length);

	if (r)
		return r;
	if (a->length > b->length)
		return 1;
	if (a->length < b->length)
		return -1;
	return 0;
}

void vfs_free_dirent(vfs_dirent *e)
{
	mem_sys_free(e);
}

void vfs_free_inode(vfs_inode *n)
{
	mem_sys_free(n);
}

void vfs_free_file(vfs_file *f)
{
	mem_sys_free(f);
}

void vfs_free_mount(vfs_mount *m)
{
	mem_sys_free(m->inodes);
	mem_sys_free(m->name);
	mem_sys_free(m);
}

int vfs_put_inode(vfs_inode *n, int count)
{
	int left = n->refs -= count;

	if (left <= 0) {
		n->ops->release(n);
		return 0;
	}
	return left;
}

// The lists are sorted by name; entries of the same name are sorted by falling mount order.
void vfs_add_dirent(vfs_inode *dir, vfs_dirent *e)
{
	vfs_dirent **list = dir->hash[e->hash & dir->hash_mask];
	int pos = 0;
	int count = 0;

	if (list) {
		while (list[pos]) {
			int r = compare_names(list[pos], e);

			if (r < 0 || (r == 0 && list[pos]->order > e->order))
				pos++;
			else
				break;
		}
		count = pos;
		while (list[count])
			count++;
		count++;
	}
	if (!(count & 15)) {
		list = (vfs_dirent **)mem_sys_realloc(list, (count + 16) * sizeof(vfs_dirent *));
		dir->hash[e->hash & dir->hash_mask] = list;
		if (!count)
			list[1] = 0;
	}
	for (; count > pos; count--)
		list[count] = list[count - 1];
	list[pos] = e;
}

void vfs_mount_add(vfs_mount *m, vfs_inode *n)
{
	if (n->mount == m)
		return;
	if (!(m->num_inodes & 31))
		m->inodes = (vfs_inode **)mem_sys_realloc(m->inodes, (m->num_inodes + 32) * sizeof(vfs_inode *));
	m->inodes[m->num_inodes] = n;
	m->num_inodes++;
	n->mount = m;
	n->links++;
	n->refs++;
}

void vfs_mount_add_unique(vfs_mount *m, vfs_inode *n)
{
	if (n->mount == m)
		return;
	for (int i = 0; i < m->num_inodes; i++)
		if (m->inodes[i] == n)
			return;
	if (!(m->num_inodes & 31))
		m->inodes = (vfs_inode **)mem_sys_realloc(m->inodes, (m->num_inodes + 32) * sizeof(vfs_inode *));
	m->inodes[m->num_inodes] = n;
	m->num_inodes++;
	n->mount = m;
	n->links++;
	n->refs++;
}

vfs_dirent *vfs_find(vfs_inode *dir, const char *name, int length)
{
	vfs_dirent **p;
	int h;

	if (!VFS_IS_DIR(dir->mode))
		return (vfs_dirent *)-ENOTDIR;
	h = vfs_hash(name, length) & dir->hash_mask;
	if (dir->hash[h])
		for (p = dir->hash[h]; *p; p++)
			if ((*p)->length == length && (*p)->name[0] == name[0] && !memcmp((*p)->name, name, length))
				return *p;
	return (vfs_dirent *)-ENOENT;
}

vfs_dirent *vfs_find_dir(vfs_inode *dir, const char *name, int length)
{
	vfs_dirent **p;
	int h;

	if (!VFS_IS_DIR(dir->mode))
		return (vfs_dirent *)-ENOTDIR;
	h = vfs_hash(name, length) & dir->hash_mask;
	if (dir->hash[h])
		for (p = dir->hash[h]; *p; p++)
			if ((*p)->length == length && (*p)->name[0] == name[0] && !memcmp((*p)->name, name, length)
				&& VFS_IS_DIR((*p)->inode->mode))
				return *p;
	return (vfs_dirent *)-ENOENT;
}

vfs_inode *vfs_lookup(vfs_inode *dir, const char *path)
{
	if (*path == '/') {
		if (!VFS_IS_DIR(dir->mode))
			return (vfs_inode *)-ENOTDIR;
		path++;
		while (*path == '/')
			path++;
	}
	while (*path) {
		const char *end = path;
		vfs_dirent *(*find)(vfs_inode *, const char *, int);
		vfs_dirent *e;

		while (*end != '/' && *end)
			end++;
		if (*end == '/')
			find = vfs_find_dir;
		else
			find = vfs_find;
		e = find(dir, path, end - path);
		if (VFS_IS_ERR(e))
			return (vfs_inode *)e;
		dir = e->inode;
		path = end;
		while (*path == '/')
			path++;
	}
	return dir;
}

// Makes the directories of a path and the entry for its last part; the inode of that entry is left to the caller.
vfs_dirent *vfs_create_path(vfs_inode *dir, vfs_mount *m, const char *path, int order)
{
	vfs_dirent *e;

	do {
		const char *end = path;

		while (*end != '/' && *end)
			end++;
		if (*end == '/') {
			int length = end - path;

			e = vfs_find_dir(dir, path, length);
			if (VFS_IS_ERR(e)) {
				vfs_inode *n;
				vfs_dirent *up;

				e = vfs_new_dirent(path, length);
				if (VFS_IS_ERR(e))
					break;
				n = vfs_new_dir();
				n->parent = dir;
				up = vfs_new_dirent("..", 2);
				up->order = 0xffff;
				up->inode = dir;
				vfs_add_dirent(n, up);
				dir->refs++;
				e->inode = n;
				e->order = order;
				vfs_add_dirent(dir, e);
			}
			dir = e->inode;
			path = end;
			while (*path == '/')
				path++;
		} else {
			e = vfs_new_dirent(path, end - path);
			if (!VFS_IS_ERR(e))
				vfs_add_dirent(dir, e);
			break;
		}
	} while (*path);
	for (; dir; dir = dir->parent)
		vfs_mount_add_unique(m, dir);
	return e;
}

int vfs_register_type(vfs_ops *ops)
{
	int i = 0;

	while (fs_types[i])
		i++;
	fs_types = (vfs_ops **)mem_sys_realloc(fs_types, (i + 2) * sizeof(vfs_ops *));
	fs_types[i] = ops;
	fs_types[i + 1] = 0;
	return i;
}

vfs_mount *vfs_create_mount(const char *name)
{
	for (int i = 0; fs_types[i]; i++)
		if (!fs_types[i]->probe(name))
			return fs_types[i]->create(name);
	return (vfs_mount *)-EINVAL;
}

void vfs_init()
{
	vfs_dirent *e;

	_fmode = _O_BINARY;
	num_vfs_devices = 2;
	vfs_device_list = (vfs_mount **)mem_sys_alloc(2 * sizeof(vfs_mount *));
	vfs_root = vfs_new_dir();
	vfs_root->links = 1;
	e = vfs_new_dirent("..", 2);
	e->inode = vfs_root;
	e->order = 0x7fff;
	vfs_add_dirent(vfs_root, e);
	vfs_root->refs++;
	fs_types = (vfs_ops **)mem_sys_realloc(fs_types, sizeof(vfs_ops *));
	fs_types[0] = 0;
	vfs_register_type(&vfs_osfs_ops);
	vfs_register_pak();
	vfs_device_list[1] = vfs_osfs_ops.create("");
	vfs_device_list[1]->dir = vfs_root;
	vfs_device_list[1]->order = 0;
	vfs_device_list[1]->access = VFS_MODE_RDWR;
	vfs_mount_add(vfs_device_list[1], vfs_root);
	vfs_device_list[0] = 0;
	cmd_register_command(&mount_cmd);
	cmd_register_command(&umount_cmd);
	cmd_register_command(&vfs_drivers_cmd);
}

int vfs_unmount(int i);
void vfs_prune(vfs_inode *n, vfs_mount *m);

// The alignment padding in vfs_shutdown shows that these two were do-while(0) macros.
#define DELETE_DIRENT(e) \
	do { \
		(e)->inode->refs--; \
		vfs_free_dirent(e); \
	} while (0)
#define DEC_LINKS(n) \
	do { \
		(n)->links--; \
	} while (0)

void vfs_shutdown()
{
	vfs_dirent **p;

	if (vfs_device_list[1])
		vfs_unmount(1);
	if (vfs_device_list[0])
		vfs_unmount(0);
	p = vfs_root->hash[vfs_hash("..", 2) & vfs_root->hash_mask];
	for (;; p++)
		if ((*p)->length == 2 && !memcmp((*p)->name, "..", 2))
			break;
	DELETE_DIRENT(*p);
	for (; (*p = p[1]) != 0; p++)
		;
	DEC_LINKS(vfs_root);
	vfs_prune(vfs_root, 0);
	vfs_root->ops->release(vfs_root);
	vfs_root = 0;
	mem_sys_free(fs_types);
	fs_types = 0;
	mem_sys_free(vfs_device_list);
	vfs_device_list = 0;
}

int vfs_unmount_all()
{
	for (int i = 0; i < num_vfs_devices; i++)
		if (vfs_device_list[i] && vfs_unmount(i) < 0)
			return -1;
	return 0;
}

int vfs_mount_device(const char *path, const char *name, int order, int access)
{
	vfs_inode *n;
	vfs_mount *m;
	int r, i;

	n = vfs_lookup(vfs_root, path);
	if (VFS_IS_ERR(n)) {
		errno = -(int)n;
		return -1;
	}
	m = vfs_create_mount(name);
	if (VFS_IS_ERR(m)) {
		errno = -(int)m;
		return -1;
	}
	m->dir = n;
	m->order = order;
	m->access = access;
	r = m->ops->mount(n, m, order);
	if (r < 0) {
		m->ops->destroy(m);
		errno = -r;
		return -1;
	}
	do {
		vfs_mount_add(m, n);
		n = n->parent;
	} while (n);
	for (i = 2; i < num_vfs_devices && vfs_device_list[i]; i++)
		;
	if (i == num_vfs_devices) {
		num_vfs_devices++;
		vfs_device_list = (vfs_mount **)mem_sys_realloc(vfs_device_list, num_vfs_devices * sizeof(vfs_mount *));
	}
	vfs_device_list[i] = m;
	return i;
}

// Removes the entries whose inode no mounted device uses any more.
void vfs_prune(vfs_inode *n, vfs_mount *m)
{
	int links = n->links;

	if (links == -1)
		return;
	n->links = -1;
	for (int i = 0; i <= n->hash_mask; i++) {
		vfs_dirent **p = n->hash[i];

		if (p) {
			vfs_dirent **d = p;

			for (; *p; p++) {
				vfs_inode *c = (*p)->inode;

				if (VFS_IS_DIR(c->mode))
					vfs_prune(c, m);
				if (links && c->links)
					*d++ = *p;
				else {
					if (c->mount == m)
						c->mount = 0;
					vfs_put_inode(c, 1);
					vfs_free_dirent(*p);
				}
			}
			*d = 0;
		}
	}
	n->links = links;
}

int vfs_unmount(int i)
{
	vfs_mount *m = vfs_device_list[i];

	if (m->refs > 0) {
		errno = EBUSY;
		return -1;
	}
	for (int k = m->num_inodes - 1; k >= 0; k--) {
		vfs_inode *n = m->inodes[k];

		n->links--;
		vfs_put_inode(n, 1);
	}
	vfs_prune(vfs_root, m);
	m->ops->destroy(m);
	vfs_device_list[i] = 0;
	return 0;
}

int vfs_remount(int i)
{
	vfs_mount *m = vfs_device_list[i];
	vfs_inode *n;
	int r;

	for (n = m->dir; n; n = n->parent) {
		n->refs++;
		n->links++;
	}
	while (m->num_inodes > 0) {
		m->num_inodes--;
		n = m->inodes[m->num_inodes];
		n->links--;
		vfs_put_inode(n, 1);
	}
	vfs_prune(vfs_root, m);
	r = m->ops->mount(m->dir, m, m->order);
	if (r < 0) {
		errno = -r;
		return -1;
	}
	for (n = m->dir; n; n = n->parent) {
		vfs_mount_add(m, n);
		n->refs--;
		n->links--;
	}
	return r;
}

int vfs_mount_fallback(const char *name)
{
	if (vfs_device_list[0]) {
		errno = EEXIST;
		return -1;
	}
	vfs_device_list[0] = vfs_osfs_ops.create(name);
	vfs_device_list[0]->order = VFS_FALLBACK_ORDER;
	vfs_device_list[0]->access = VFS_MODE_RDWR;
	vfs_device_list[0]->dir = vfs_root;
	vfs_mount_add(vfs_device_list[0], vfs_root);
	return 0;
}

P3_EXPORT const char *vfs_get_fallback_device()
{
	return vfs_device_list[0]->name;
}

int vfs_inode_fstat(vfs_file *f, struct _stat *st)
{
	return f->inode->ops->stat(f->inode, st);
}

P3_EXPORT int vfs_mkdir(const char *path, unsigned short mode)
{
	char buf[512];
	char *p;

	if (!vfs_device_list[0]) {
		errno = ENOENT;
		return -1;
	}
	if (!*path) {
		errno = EINVAL;
		return -1;
	}
	if ((unsigned int)v_snprintf(buf, sizeof(buf), "%s%s", vfs_device_list[0]->name, path) >= sizeof(buf)) {
		errno = EINVAL;
		return -1;
	}
	if (_mkdir(buf) < 0)
		return -1;
	p = v_stpcpy(buf, path);
	if (p - buf >= (int)sizeof(buf) - 2) {
		errno = EINVAL;
		return -1;
	}
	if (p[-1] != '/') {
		*p = '/';
		p[1] = 0;
	}
	vfs_create_path(vfs_root, vfs_device_list[0], buf, VFS_FALLBACK_ORDER);
	return 0;
}

#define CAN_OPEN(flags, access) \
	((VFS_ACCESS(flags) == _O_RDONLY && (VFS_ACCESS(access) == _O_RDONLY || VFS_ACCESS(access) == _O_RDWR)) \
	|| (VFS_ACCESS(flags) == _O_WRONLY && (VFS_ACCESS(access) == _O_WRONLY || VFS_ACCESS(access) == _O_RDWR)) \
	|| (VFS_ACCESS(flags) == _O_RDWR && VFS_ACCESS(access) == _O_RDWR))

P3_EXPORT void *vfs_open(const char *path, int flags, unsigned short mode)
{
	vfs_inode *n;
	vfs_dirent *e;
	vfs_file *f;
	struct _stat st;
	char buf[512];
	int fd, err;

	while (*path == '/')
		path++;
	n = vfs_lookup(vfs_root, path);
	if (VFS_IS_ERR(n))
		errno = -(int)n;
	else if (flags & _O_EXCL)
		errno = -EEXIST;  // sic: negative
	else {
		int failed;
		if (!VFS_IS_DIR(n->mode) && !CAN_OPEN(flags, n->mount->access)) {
			f = (vfs_file *)-1;
			failed = 1;
		} else {
			f = n->ops->open(n, flags, mode);
			failed = VFS_IS_ERR(f);
		}
		if (failed)
			errno = -(int)f;
		else
			return f;
	}
	if (!VFS_IS_ERR(n) && VFS_IS_DIR(n->mode))
		return 0;
	if (!(flags & _O_CREAT))
		return 0;
	if (!vfs_device_list[0])
		return 0;
	err = errno;
	if ((unsigned int)v_snprintf(buf, sizeof(buf), "%s%s", vfs_device_list[0]->name, path) >= sizeof(buf)) {
		errno = EINVAL;
		return 0;
	}
	fd = _open(buf, flags & (_O_WRONLY | _O_RDWR | _O_APPEND | _O_CREAT | _O_TRUNC | _O_EXCL), mode);
	if (fd < 0) {
		if (errno == ENOENT || errno == ENOTDIR)
			errno = err;
		return 0;
	}
	if (_fstat(fd, &st) < 0 || VFS_IS_DIR(st.st_mode)) {
		_close(fd);
		return 0;
	}
	e = vfs_create_path(vfs_root, vfs_device_list[0], path, VFS_FALLBACK_ORDER);
	if (VFS_IS_ERR(e)) {
		errno = -(int)e;
		_close(fd);
		return 0;
	}
	n = vfs_new_os_inode(path);
	n->mode = st.st_mode;
	e->inode = n;
	vfs_mount_add(vfs_device_list[0], n);
	f = vfs_new_file(n);
	f->fd = fd;
	n->refs++;
	n->mount->refs++;
	return f;
}

P3_EXPORT int vfs_close(void *file)
{
	vfs_file *f = (vfs_file *)file;
	int r;

	if (--f->refs <= 0) {
		r = f->inode->ops->close(f);
		if (VFS_IS_ERR(r)) {
			errno = -r;
			return -1;
		}
	}
	return 0;
}

P3_EXPORT long vfs_read(void *file, void *buf, unsigned int size)
{
	vfs_file *f = (vfs_file *)file;
	long r = f->inode->ops->read(f, buf, size, &f->pos);

	if (VFS_IS_ERR(r)) {
		errno = -r;
		return -1;
	}
	return r;
}

P3_EXPORT long vfs_write(void *file, const void *buf, unsigned int size)
{
	vfs_file *f = (vfs_file *)file;
	long r = f->inode->ops->write(f, buf, size, &f->pos);

	if (VFS_IS_ERR(r)) {
		errno = -r;
		return -1;
	}
	return r;
}

P3_EXPORT long vfs_seek(void *file, long offset, int whence)
{
	vfs_file *f = (vfs_file *)file;
	long r;

	if (whence > SEEK_END) {
		errno = EINVAL;
		return -1;
	}
	r = f->inode->ops->seek(f, offset, whence);
	if (VFS_IS_ERR(r)) {
		errno = -r;
		return -1;
	}
	return r;
}

P3_EXPORT int vfs_stat(const char *path, struct _stat *st)
{
	vfs_inode *n = vfs_lookup(vfs_root, path);
	int r;

	if (VFS_IS_ERR(n)) {
		errno = -(int)n;
		return -1;
	}
	r = n->ops->stat(n, st);
	if (VFS_IS_ERR(r)) {
		errno = -r;
		return -1;
	}
	return 0;
}

P3_EXPORT int vfs_fstat(void *file, struct _stat *st)
{
	vfs_file *f = (vfs_file *)file;
	int r = f->inode->ops->fstat(f, st);

	if (VFS_IS_ERR(r)) {
		errno = -r;
		return -1;
	}
	return 0;
}

P3_EXPORT int vfs_unlink(const char *path)
{
	const char *last = strrchr(path, '/');
	vfs_inode *dir = vfs_root;
	vfs_dirent *e;
	int r;

	if (last)
		while (path <= last) {
			const char *end = strchr(path, '/');

			if (*path != '/') {
				e = vfs_find_dir(dir, path, end - path);
				if (VFS_IS_ERR(e)) {
					errno = -(int)e;
					return -1;
				}
				dir = e->inode;
			}
			path = end + 1;
		}
	e = vfs_find(dir, path, strlen(path));
	if (VFS_IS_ERR(e)) {
		errno = -(int)e;
		return -1;
	}
	r = e->inode->ops->unlink(e, dir);
	if (VFS_IS_ERR(r)) {
		errno = -r;
		return -1;
	}
	return 0;
}

P3_EXPORT const char *vfs_get_device_name(void *file)
{
	if (file)
		return ((vfs_file *)file)->inode->mount->name;
	return "";
}

static void mount_f()
{
	char device[512];
	char dir[512];
	bool remount = false;
	int access = VFS_MODE_RDWR;
	bool fallback = false;
	int prio = -1;
	int i;

	device[0] = '\0';
	dir[0] = '\0';
	for (i = 1; i < cmd_argc(); i++) {
		if (*cmd_argv()[i] == '-') {
			if (!strcmp(cmd_argv()[i], "-o")) {
				const char *p, *end;

				i++;
				if (i == cmd_argc()) {
					error("no arguments to -o");
					return;
				}
				for (p = cmd_argv()[i];; p = end + 1) {
					for (end = p; *end && *end != ','; end++)
						;
					if (end - p == 7 && !memcmp(p, "remount", 7))
						remount = true;
					else if (end - p == 2 && !memcmp(p, "fb", 2))
						fallback = true;
					else if (end - p == 2 && !memcmp(p, "rw", 2))
						access = _O_RDWR;
					else if (end - p == 2 && !memcmp(p, "ro", 2))
						access = _O_RDONLY;
					else if (!memcmp(p, "p", 1))
						prio = v_atoi(p + 1);
					else {
						error("unknown o-argument, type %s -h for usage", cmd_argv()[0]);
						return;
					}
					if (!*end)
						break;
				}
			} else if (!strcmp(cmd_argv()[i], "-h")) {
				message("mount [ -o options ] device mount_point");
				message(" options: comma separated list of following items:");
				message("          remount - remount mounted device");
				message("          fb      - set fallback device");
				message("          rw      - mount read/write");
				message("          ro      - mount read-only");
				message("          pNUM    - priority");
				return;
			} else {
				error("unknown option, type %s -h for usage", cmd_argv()[0]);
				return;
			}
		} else if (dir[0]) {
			error("too many arguments, type %s -h for usage", cmd_argv()[0]);
			return;
		} else if (device[0])
			v_strncpy0(dir, cmd_argv()[i], sizeof(dir));
		else
			v_strncpy0(device, cmd_argv()[i], sizeof(device));
	}

	if (!device[0]) {
		message("%-2.2s %-60.60s %-6.6s %-4.4s", "id", "device", "access", "prio");
		for (i = 0; i < num_vfs_devices; i++) {
			vfs_mount *m = vfs_device_list[i];

			if (m)
				message("%2d %-60.60s %-6.6s %4d", i, m->name,
					VFS_ACCESS(m->access) == _O_RDWR ? "rw" : VFS_ACCESS(m->access) == _O_RDONLY ? "ro" : "wr", m->order);
		}
	} else if (remount) {
		for (i = 0; i < num_vfs_devices; i++)
			if (!strcmp(device, vfs_device_list[i]->name)) {
				if (vfs_remount(i) < 0)
					error("remount failed: %s", strerror(errno));
				return;
			}
		error("device not found");
	} else if (fallback) {
		if (vfs_device_list[0]) {
			error("fallback device already exists");
			return;
		}
		if (access != VFS_MODE_RDWR) {
			error("fallback device must be mounted rdwr");
			return;
		}
		if (strcmp(dir, "/") && dir[0]) {
			error("fallback device must be mounted on root");
			return;
		}
		if (vfs_mount_fallback(device) < 0)
			error("mount failed: %s", strerror(errno));
	} else {
		if (!dir[0]) {
			error("too few arguments, type %s -h for usage", cmd_argv()[0]);
			return;
		}
		if (prio < 0) {
			error("priority not specified");
			return;
		}
		if (vfs_mount_device(dir, device, prio, access) < 0)
			error("mount failed: %s", strerror(errno));
	}
}

static void umount_f()
{
	if (cmd_argc() == 2 && strcmp(cmd_argv()[1], "-h")) {
		for (int i = 0; i < num_vfs_devices; i++)
			if (vfs_device_list[i] && !strcmp(cmd_argv()[1], vfs_device_list[i]->name)) {
				if (vfs_unmount(i) < 0)
					error("umount failed: %s", strerror(errno));
				return;
			}
		error("device not found");
		return;
	}
	message("usage: umount device_name");
}

static void vfs_drivers_f()
{
	message("available vfs-filesystem drivers:");
	for (vfs_ops **p = fs_types; *p; p++)
		message(" %s", (*p)->name);
}

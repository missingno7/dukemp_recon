// unit: src/prism3d/vfs_os.cpp
// replaces: static int os_scan(char *path, int left, vfs_inode *dir, vfs_mount *m, int order)
// Port: the names come from port_list instead of FindFirstFile; the body of the loop is that of the original.
struct os_scan_t {
	char *path;
	int left;
	vfs_inode *dir;
	vfs_mount *m;
	int order;
	int base;
};

static void os_scan_entry(void *user, const char *name)
{
	os_scan_t *s = (os_scan_t *)user;
	char *path = s->path;
	int left = s->left, base = s->base;
	vfs_inode *dir = s->dir;
	vfs_mount *m = s->m;
	struct _stat st;
	vfs_dirent *e, *up;
	int length = strlen(name);

	if (v_snprintf(path + base, left, "%s", name) >= left)
		return;
	if (_stat(path, &st) < 0)
		return;
	if (VFS_IS_DIR(st.st_mode)) {
		if (left < 2)
			return;
		strcpy(path + base + length, "/");
		e = vfs_find_dir(dir, name, length);
		if (VFS_IS_ERR(e)) {
			e = vfs_new_dirent(name, length);
			if (VFS_IS_ERR(e))
				return;
			e->inode = vfs_new_dir();
			if (VFS_IS_ERR(e->inode)) {
				vfs_free_dirent(e);
				return;
			}
			e->order = s->order;
			vfs_add_dirent(dir, e);
			e->inode->parent = dir;
			up = vfs_new_dirent("..", 2);
			up->order = 0xffff;
			up->inode = dir;
			dir->refs++;
			vfs_add_dirent(e->inode, up);
		}
		vfs_mount_add(m, e->inode);
		os_scan(path, left - length - 1, e->inode, m, s->order);
	} else {
		e = vfs_new_dirent(name, length);
		if (VFS_IS_ERR(e))
			return;
		e->inode = vfs_new_os_inode(path + strlen(m->name));
		if (VFS_IS_ERR(e->inode)) {
			vfs_free_dirent(e);
			return;
		}
		e->inode->mode = _S_IFREG;
		e->order = s->order;
		vfs_mount_add(m, e->inode);
		vfs_add_dirent(dir, e);
	}
}

static int os_scan(char *path, int left, vfs_inode *dir, vfs_mount *m, int order)
{
	os_scan_t s = { path, left, dir, m, order, (int)strlen(path) };
	char folder[512];

	strcpy(folder, path);
	return port_list(folder, os_scan_entry, &s) ? 0 : -ENOENT;
}

// A network connection of a world as a file (0x4980-0x4a39). File, type and function names: ours; 'netfs' is the name in the table.
#include "prism3d/vfs.h"
#include "prism3d/srv.h"

static int net_probe(const char *path);
static vfs_mount *net_create(const char *path);
static int net_mount(vfs_inode *dir, vfs_mount *m, int order);
static vfs_file *net_open(vfs_inode *n, int flags, unsigned short mode);
static int net_close(vfs_file *f);
static long net_read(vfs_file *f, void *buf, unsigned int size, long *pos);
static long net_write(vfs_file *f, const void *buf, unsigned int size, long *pos);
static long net_seek(vfs_file *f, long offset, int whence);
static int net_stat(vfs_inode *n, struct _stat *st);
static int net_unlink(vfs_dirent *e, vfs_inode *dir);

static vfs_ops netfs_ops = {
	"netfs",
	net_probe,
	net_create,
	vfs_free_mount,
	vfs_free_inode,
	net_mount,
	net_open,
	net_close,
	net_read,
	net_write,
	net_seek,
	net_stat,
	vfs_inode_fstat,
	net_unlink
};

static int net_probe(const char *path)
{
	return -ENOTTY;
}

static vfs_file *net_open(vfs_inode *n, int flags, unsigned short mode)
{
	return (vfs_file *)-ENOTTY;
}

static int net_close(vfs_file *f)
{
	return -ENOTTY;
}

static long net_seek(vfs_file *f, long offset, int whence)
{
	return -ENOTTY;
}

static int net_stat(vfs_inode *n, struct _stat *st)
{
	return -ENOTTY;
}

static int net_unlink(vfs_dirent *e, vfs_inode *dir)
{
	return -ENOTTY;
}

static long net_read(vfs_file *f, void *buf, unsigned int size, long *pos)
{
	entity_proc_t *w = f->world;

	return ((srv_proc_t *)w)->net_receive(buf, size);
}

static long net_write(vfs_file *f, const void *buf, unsigned int size, long *pos)
{
	entity_proc_t *w = f->world;

	return ((srv_proc_t *)w)->net_send(buf, size);
}

static int net_mount(vfs_inode *dir, vfs_mount *m, int order)
{
	return 0;
}

static vfs_mount *net_create(const char *path)
{
	return vfs_new_mount(path, 0, &netfs_ops);
}

vfs_file *vfs_open_net(entity_proc_t *world)
{
	vfs_inode *n = vfs_new_inode();
	vfs_file *f;

	n->ops = &netfs_ops;
	f = vfs_new_file(n);
	f->world = world;
	return f;
}

void vfs_close_net(vfs_file *f)
{
	f->inode->ops->release(f->inode);
	vfs_free_file(f);
}

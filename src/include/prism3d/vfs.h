#ifndef PRISM3D_VFS_H
#define PRISM3D_VFS_H
// Virtual file system. It follows the Linux VFS: inodes, directory entries, mounted super blocks, operation tables with
// negative errno values as results. Exported names: export table; all other names: inferred.
#include "prism3d/prism3d.h"
#include <fcntl.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>

struct vfs_ops;
struct vfs_dirent;
struct vfs_mount;
class entity_proc_t;
struct zip_stream_t;

struct vfs_inode {  // size 0x24
	int refs;
	vfs_mount *mount;       // 0x4
	int links;              // 0x8
	unsigned short mode;    // 0xc
	const vfs_ops *ops;     // 0x10
	vfs_inode *parent;      // 0x14
	vfs_dirent ***hash;     // 0x18: null-terminated lists
	int hash_mask;          // 0x1c
	void *priv;             // 0x20
};

struct vfs_dirent {
	vfs_inode *inode;
	int order;              // 0x4
	int length;             // 0x8
	int hash;               // 0xc
	char name[1];           // 0x10: not terminated
};

struct vfs_file {  // size 0x14
	int refs;
	vfs_inode *inode;       // 0x4
	long pos;               // 0x8
	int unk_c;
	union {  // 0x10: depends on the file system
		int fd;
		char *names;            // directory: zero-terminated names
		entity_proc_t *world;   // netfs
		zip_stream_t *stream;   // zipfs: compressed file
	};
};

struct vfs_mount {  // size 0x28
	int refs;
	char *name;             // 0x4
	vfs_inode *dir;         // 0x8
	int order;              // 0xc
	int access;             // 0x10
	vfs_inode **inodes;     // 0x14
	int num_inodes;         // 0x18
	const vfs_ops *ops;     // 0x1c
	int unk_20;
	void *priv;             // 0x24
};

struct vfs_ops {
	char name[0x40];
	int (*probe)(const char *path);                                     // 0x40
	vfs_mount *(*create)(const char *path);                             // 0x44
	void (*destroy)(vfs_mount *m);                                      // 0x48
	void (*release)(vfs_inode *n);                                      // 0x4c
	int (*mount)(vfs_inode *dir, vfs_mount *m, int order);              // 0x50
	vfs_file *(*open)(vfs_inode *n, int flags, unsigned short mode);    // 0x54
	int (*close)(vfs_file *f);                                          // 0x58
	long (*read)(vfs_file *f, void *buf, unsigned int size, long *pos);         // 0x5c
	long (*write)(vfs_file *f, const void *buf, unsigned int size, long *pos);  // 0x60
	long (*seek)(vfs_file *f, long offset, int whence);                 // 0x64
	int (*stat)(vfs_inode *n, struct _stat *st);                        // 0x68
	int (*fstat)(vfs_file *f, struct _stat *st);                        // 0x6c
	int (*unlink)(vfs_dirent *e, vfs_inode *dir);                       // 0x70
	void *unk_74;                                                       // 0x74  size PROVEN by the place of the string behind vfs_osfs_ops (0x3cb28); zero in all tables
};

#define VFS_IS_ERR(x) ((unsigned long)(x) > (unsigned long)-1024)
#define VFS_ACCESS(flags) ((flags) & (_O_RDONLY | _O_WRONLY | _O_RDWR))
#define VFS_IS_DIR(mode) (((mode) & _S_IFMT) == _S_IFDIR)

extern vfs_ops vfs_dir_ops;   // 'Directory_fs_operations'
extern vfs_ops vfs_osfs_ops;  // 'osfs_wrapper'

vfs_mount *vfs_new_mount(const char *name, vfs_inode *dir, const vfs_ops *ops);
vfs_inode *vfs_new_inode();
vfs_file *vfs_new_file(vfs_inode *n);
void vfs_make_dir(vfs_inode *n);
vfs_inode *vfs_new_dir();
vfs_dirent *vfs_new_dirent(const char *name, int length);
int vfs_hash(const char *name, int length);
void vfs_free_dirent(vfs_dirent *e);
void vfs_free_mount(vfs_mount *m);
void vfs_free_inode(vfs_inode *n);
void vfs_free_file(vfs_file *f);
int vfs_put_inode(vfs_inode *n, int count);
void vfs_add_dirent(vfs_inode *dir, vfs_dirent *e);
void vfs_mount_add(vfs_mount *m, vfs_inode *n);
void vfs_mount_add_unique(vfs_mount *m, vfs_inode *n);
vfs_dirent *vfs_find(vfs_inode *dir, const char *name, int length);
vfs_dirent *vfs_find_dir(vfs_inode *dir, const char *name, int length);
vfs_inode *vfs_lookup(vfs_inode *dir, const char *path);
int vfs_inode_fstat(vfs_file *f, struct _stat *st);
vfs_inode *vfs_new_os_inode(const char *path);
int vfs_register_type(vfs_ops *ops);
void vfs_register_pak();
vfs_dirent *vfs_create_path(vfs_inode *dir, vfs_mount *m, const char *path, int order);

P3_EXPORT const char *vfs_get_fallback_device();
P3_EXPORT int vfs_mkdir(const char *path, unsigned short mode);
P3_EXPORT void *vfs_open(const char *path, int flags, unsigned short mode);
P3_EXPORT int vfs_close(void *f);
P3_EXPORT long vfs_read(void *f, void *buf, unsigned int size);
P3_EXPORT long vfs_write(void *f, const void *buf, unsigned int size);
P3_EXPORT long vfs_seek(void *f, long offset, int whence);
P3_EXPORT int vfs_stat(const char *path, struct _stat *st);
P3_EXPORT int vfs_fstat(void *f, struct _stat *st);
P3_EXPORT int vfs_unlink(const char *path);

#endif

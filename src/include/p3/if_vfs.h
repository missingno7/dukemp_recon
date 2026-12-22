#ifndef IF_VFS_H
#define IF_VFS_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF(void *, vfs_open, (const char *, int, unsigned short));
P3_IF(long, vfs_read, (void *, void *, unsigned int));
P3_IF(long, vfs_write, (void *, const void *, unsigned int));
P3_IF(long, vfs_seek, (void *, long, int));
P3_IF(int, vfs_close, (void *));
P3_IF(int, vfs_stat, (const char *, struct _stat *));
P3_IF(int, vfs_fstat, (void *, struct _stat *));
P3_IF(int, vfs_unlink, (const char *));
P3_IF(int, vfs_mkdir, (const char *, unsigned short));
P3_IF(const char *, vfs_get_device_name, (void *));
P3_IF(const char *, vfs_get_fallback_device, ());

#endif

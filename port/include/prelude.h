// First header of every unit of src/ in the port (compiler option -include). It says in terms of a 64-bit compiler what Visual C++ 6 and
// its library gave without being asked, so that src/ compiles unmodified. Nothing here changes what the game does.
#ifndef PORT_PRELUDE_H
#define PORT_PRELUDE_H

#include <errno.h>
#include <fcntl.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <ctype.h>
#ifdef _WIN32
#include <direct.h>
#include <io.h>
#include <malloc.h>
inline int port_posix_flags(int flags) { return flags; }
#else
#include <alloca.h>
#include <strings.h>
#include <unistd.h>
#include "crt_posix.h"
#endif

// Files of the game go through port_path (port.h): the folder where the port writes, then the folder with the data.
#include "port.h"
inline FILE *port_fopen(const char *name, const char *mode)
{
	char buf[1024];
	return fopen(port_path(buf, sizeof(buf), name, strchr(mode, '+') || *mode == 'a' ? PORT_CHANGE : *mode == 'w' ? PORT_REPLACE : PORT_READ), mode);
}
inline int port_open(const char *name, int flags, int mode = 0)
{
	char buf[1024];
	return _open(port_path(buf, sizeof(buf), name, !(flags & (_O_WRONLY | _O_RDWR)) ? PORT_READ : flags & _O_TRUNC ? PORT_REPLACE : PORT_CHANGE), port_posix_flags(flags), mode);
}
inline int port_unlink(const char *name) { return _unlink(name); }
#define fopen port_fopen
#undef _open
inline int port_mkdir(const char *path)
{
	char buf[1024];
	return _mkdir(port_path(buf, sizeof(buf), path, PORT_REPLACE));
}
#define mkdir port_mkdir
#define _mkdir port_mkdir
#define _open port_open
// As in Visual C++ 6: the game writes st_size into its files.
inline time_t port_mtime(const struct stat &s) { return s.st_mtime; }
#undef st_mtime  // a macro in bionic
struct port_stat_t { int st_mode, st_size; time_t st_mtime; };
inline int port_stat_copy(struct port_stat_t *d, const struct stat &s, int r) { d->st_mode = s.st_mode; d->st_size = (int)s.st_size; d->st_mtime = port_mtime(s); return r; }
inline int port_stat_t(const char *name, struct port_stat_t *d)
{
	char buf[1024];
	struct stat s;
	int r = stat(port_path(buf, sizeof(buf), name, PORT_READ), &s);
	return r ? r : port_stat_copy(d, s, r);
}
inline int port_fstat(int fd, struct port_stat_t *d)
{
	struct stat s;
	int r = fstat(fd, &s);
	return r ? r : port_stat_copy(d, s, r);
}
#undef _stat
#undef _fstat
#define _fstat port_fstat
#define _stat port_stat_t

#ifndef __min
#define __min(a, b) (((a) < (b)) ? (a) : (b))
#define __max(a, b) (((a) > (b)) ? (a) : (b))
#endif
// A word of the compiler with -fms-extensions; the headers of MinGW make a macro of it, which the next definition would break.
#undef __int64

// The engine has a function of this name, and so has the C library of Android, for which the compiler replaces a pair of sin and cos by a call of it.
#define sincos port_sincos

// All modules are one program: nothing is imported from a library. Units of p3shared and prism3d define P3_API themselves.
#ifndef P3_API
#define P3_API
#endif
#undef __declspec
#define __declspec(x)

// Visual C++ 6 has one operator new for objects and arrays: the module's own.
inline void *operator new[](size_t size) { return operator new(size); }
inline void operator delete[](void *p) { operator delete(p); }

// A number with a point by way of 64 bits, as Visual C++ 6 converts it: the x86 gives -2^63 for infinity, for what is too large and for no number, of which
// the callers keep the lower half, 0. ARM gives 2^63 - 1 for the first two, so -1. port/tools/overlay.py writes it for (__int64).
struct port_int64 {
	long long value;
	port_int64(double v) : value(v >= -9223372036854775808.0 && v < 9223372036854775808.0 ? (long long)v : -9223372036854775807LL - 1) {}
	operator long long() const { return value; }
};

// 32 bits, as with Visual C++. After the headers of the system, which must see the real type.
#define long int

// p3_types.h declares this enumeration without its enumerators, which are unknown.
enum room_type_t { room_type_t_port_first = 0, room_type_t_port_last = 0x7fffffff };

#endif

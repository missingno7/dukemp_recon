// Functions of Microsoft's C library that src/ calls and a POSIX system has under another name.
#ifndef PORT_CRT_POSIX_H
#define PORT_CRT_POSIX_H

#include "long_format.h"

#define _stat stat
#define _fstat fstat
#define _open open
#define _close close
#define _read read
#define _write write
#define _lseek lseek
#define _unlink unlink
#define _getcwd getcwd
#define _chdir chdir
inline int _mkdir(const char *path) { return mkdir(path, 0777); }
#define _alloca alloca
// Microsoft's numbers, because src/ also has them as numbers (vfs_open(path, 0x101, 0666)); port_posix_flags makes those of the system of them.
#define _O_RDONLY 0
#define _O_WRONLY 1
#define _O_RDWR 2
#define _O_APPEND 8
#define _O_CREAT 0x100
#define _O_TRUNC 0x200
#define _O_EXCL 0x400
#define _O_BINARY 0x8000
inline int port_posix_flags(int f)
{
	return (f & _O_RDWR ? O_RDWR : f & _O_WRONLY ? O_WRONLY : O_RDONLY) | (f & _O_APPEND ? O_APPEND : 0) | (f & _O_CREAT ? O_CREAT : 0) | (f & _O_TRUNC ? O_TRUNC : 0) |
		(f & _O_EXCL ? O_EXCL : 0);
}
#define _S_IFMT S_IFMT
#define _S_IFDIR S_IFDIR
#define _S_IFREG S_IFREG
#if defined(__ANDROID__) || defined(__APPLE__) || defined(__SWITCH__)
#define _iobuf __sFILE  // struct behind FILE: C libraries that come from BSD
#else
#define _iobuf _IO_FILE
#endif
#define _isnan __builtin_isnan  // the macro of macOS has a `long double' in it
#define _copysign copysign
#define _stricmp strcasecmp
#define stricmp strcasecmp
#define strcmpi strcasecmp
#define _strnicmp strncasecmp
#define strnicmp strncasecmp
#define _vsnprintf port_vsnprintf
#define _strlwr port_strlwr
#define strlwr port_strlwr
#define strupr port_strupr
#define _strrev port_strrev
#define _itoa port_itoa
#define itoa port_itoa

inline char *port_strlwr(char *s) { for (char *p = s; *p; p++) if (*p >= 'A' && *p <= 'Z') *p += 32; return s; }
inline char *port_strupr(char *s) { for (char *p = s; *p; p++) if (*p >= 'a' && *p <= 'z') *p -= 32; return s; }
inline char *port_strrev(char *s) { size_t n = strlen(s); for (size_t i = 0; i < n / 2; i++) { char c = s[i]; s[i] = s[n - 1 - i]; s[n - 1 - i] = c; } return s; }
// Microsoft's function does not close a text that was cut and gives -1 for it.
inline int port_vsnprintf(char *d, size_t size, const char *format, va_list args)
{
	char buf[4096];
	format = long_format(buf, sizeof(buf), format);
	va_list copy;
	va_copy(copy, args);
	int n = vsnprintf(0, 0, format, copy);
	va_end(copy);
	if (n < 0)
		return -1;
	if ((size_t)n < size)
		return vsnprintf(d, size, format, args);
	char *whole = (char *)malloc(n + 1);
	vsnprintf(whole, n + 1, format, args);
	memcpy(d, whole, size);
	free(whole);
	return (size_t)n == size ? n : -1;
}
inline int filelength(int fd) { struct stat st; return fstat(fd, &st) ? -1 : (int)st.st_size; }
static int _fmode;  // Windows changes line ends in text files; here every file is binary
inline char *port_itoa(int value, char *d, int base)
{
	char t[40];
	int n = 0, i = 0;
	unsigned int v = base == 10 && value < 0 ? 0u - (unsigned int)value : (unsigned int)value;
	do t[n++] = "0123456789abcdefghijklmnopqrstuvwxyz"[v % base]; while (v /= base);
	if (base == 10 && value < 0) t[n++] = '-';
	while (n) d[i++] = t[--n];
	d[i] = 0;
	return d;
}
inline int port_sscanf(const char *text, const char *format, ...)
{
	char buf[256];
	va_list args;
	va_start(args, format);
	int n = vsscanf(text, long_format(buf, sizeof(buf), format), args);
	va_end(args);
	return n;
}
#define sscanf port_sscanf

#endif

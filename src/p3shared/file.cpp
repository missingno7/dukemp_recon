#define P3_API __declspec(dllexport)
#include "p3/p3_system.h"
#include "p3/if_mm.h"
#include <direct.h>
#include <io.h>

FILE *v_fopen(const char *name, const char *mode)
{
	return fopen(name, mode);
}

int v_fclose(FILE *f)
{
	return fclose(f);
}

unsigned int v_fread(char *buf, unsigned int size, unsigned int n, FILE *f)
{
	return fread(buf, size, n, f);
}

unsigned int v_fwrite(const char *buf, unsigned int size, unsigned int n, FILE *f)
{
	return fwrite(buf, size, n, f);
}

int v_fputs(const char *s, FILE *f)
{
	return fputs(s, f);
}

bool v_file_copy(FILE *dst, FILE *src)
{
	char buf[0x1000];
	if (!src || !dst)
		return false;
	unsigned int n = fread(buf, 1, sizeof(buf), src);
	while (n) {
		fwrite(buf, 1, n, dst);
		n = fread(buf, 1, sizeof(buf), src);
	}
	return true;
}

bool v_file_copy(const char *dst_name, const char *src_name)
{
	char buf[0x1000];
	FILE *src = fopen(src_name, "rb");
	FILE *dst = fopen(dst_name, "wb");
	if (!src || !dst)
		return false;
	unsigned int n = fread(buf, 1, sizeof(buf), src);
	while (n) {
		fwrite(buf, 1, n, dst);
		n = fread(buf, 1, sizeof(buf), src);
	}
	fclose(src);
	fclose(dst);
	return true;
}

void v_remove(const char *name)
{
	remove(name);
}

bool v_file_append(const char *dst_name, const char *src_name)
{
	char buf[0x1000];
	FILE *src = fopen(src_name, "rb");
	FILE *dst = fopen(dst_name, "ab");
	if (!src || !dst)
		return false;
	unsigned int n = fread(buf, 1, sizeof(buf), src);
	while (n) {
		fwrite(buf, 1, n, dst);
		n = fread(buf, 1, sizeof(buf), src);
	}
	fclose(src);
	fclose(dst);
	return true;
}

void v_dos2unix_path(char *s)
{
	if (*s)
		for (; *s; s++)
			if (*s == '\\')
				*s = '/';
}

void v_unix2dos_path(char *s)
{
	if (*s)
		for (; *s; s++)
			if (*s == '/')
				*s = '\\';
}

void v_fnsplit(const char *path, char *dir, char *name)
{
	const char *slash = strrchr(path, '/');
	if (name)
		strcpy(name, slash + 1);
	if (dir) {
		unsigned int n = slash - path;
		v_strncpy(dir, path, n);
		dir[n] = '\0';
	}
}

void v_fnsplit(const char *path, char *dir, char *name, char *ext)
{
	const char *slash = strrchr(path, '/');
	const char *dot = strrchr(path, '.');
	unsigned int n;
	if (ext) {
		if (dot)
			strcpy(ext, dot + 1);
		else
			*ext = '\0';
	}
	if (name) {
		if (slash) {
			if (dot) {
				n = dot - slash - 1;
				v_strncpy(name, slash + 1, n);
				name[n] = '\0';
			} else
				strcpy(name, slash);
		} else if (dot) {
			n = dot - path;
			v_strncpy(name, path, n);
			name[n] = '\0';
		} else
			strcpy(name, path);
	}
	if (dir) {
		if (slash) {
			n = slash - path;
			v_strncpy(dir, path, n);
			dir[n] = '\0';
		} else
			*dir = '\0';
	}
}

bool v_mkdir(const char *path)
{
	char buf[0x100];
	v_strncpy(buf, path, sizeof(buf) - 1);
	_strlwr(buf);
	return _mkdir(buf) != 0;
}

bool v_rmdir(const char *path)
{
	return _rmdir(path) != 0;
}

char *v_get_token(const char *s, char *token, char separator)
{
	if (!*s)
		return NULL;
	while (*s && *s != separator)
		*token++ = *s++;
	*token = '\0';
	if (*s == ' ')
		s++;
	return (char *)s;
}

unsigned int v_filesize(FILE *f)
{
	return filelength(fileno(f));
}

// Creates the directories of a file.
bool v_filedir(const char *name)
{
	char buf[0x100];
	const char *p = name;
	while (*p) {
		if (*p == '/') {
			v_strncpy(buf, name, p - name);
			buf[p - name + 1] = '\0';
			v_mkdir(buf);
		}
		p++;
	}
	return true;
}

// Removes a file and its directories.
bool v_removedir(const char *name)
{
	char buf[0x100];
	v_remove(name);
	strcpy(buf, name);
	char *p = buf + strlen(buf) - 1;
	while (p >= buf) {
		if (*p == '/') {
			*p = '\0';
			v_rmdir(buf);
		}
		p--;
	}
	return true;
}

void v_remove_slash(char *s)
{
	unsigned int n = strlen(s);
	if (n && (s[n - 1] == '/' || s[n - 1] == '\\'))
		s[n - 1] = '\0';
}

void *v_readfile(const char *name, int *size)
{
	FILE *f = fopen(name, "rb");
	if (!f)
		return NULL;
	int n = v_filesize(f);
	void *data = mem_sys_alloc(n);
	if (!data)
		return NULL;
	fread(data, 1, n, f);
	fclose(f);
	if (size)
		*size = n;
	return data;
}

void v_freefile(void *data)
{
	mem_sys_free(data);
}

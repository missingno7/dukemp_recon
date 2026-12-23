#ifndef P3_SYSTEM_H
#define P3_SYSTEM_H
#include "p3_types.h"
#include <string.h>

// Features of the processor. The names are ours, after the texts in get_cpuflag_caps.
enum p3_cpu_flag_t {
    CPU_CPUID = 1,
    CPU_FPU = 2,
    CPU_MMX = 4,
    CPU_CMOV = 8,
    CPU_3DNOW = 0x10,
    CPU_3DNOWEXT = 0x20,
    CPU_SSE = 0x40,
    CPU_SSE2 = 0x80,
    CPU_CXMMX = 0x100,
    CPU_MMXEXT = 0x200,
};

P3_API int bit_count(unsigned int);
P3_API int bit_size(unsigned int);
P3_API void p3d_init_cpu_trampoline(unsigned int, bool, bool);
P3_API void p3d_init_cpu_trampoline_pre();
P3_API void p3shared_init(void *);
P3_API void p3shared_shutdown();
P3_API float v_atof(const char *);
P3_API int v_atoi(const char *);
P3_API void v_dos2unix_path(char *);
P3_API int v_fclose(_iobuf *);
P3_API bool v_file_append(const char *, const char *);
P3_API bool v_file_copy(_iobuf *, _iobuf *);
P3_API bool v_file_copy(const char *, const char *);
P3_API bool v_filedir(const char *);
P3_API unsigned int v_filesize(_iobuf *);
P3_API void v_fnsplit(const char *, char *, char *, char *);
P3_API void v_fnsplit(const char *, char *, char *);
P3_API _iobuf *v_fopen(const char *, const char *);
P3_API int v_fputs(const char *, _iobuf *);
P3_API unsigned int v_fread(char *, unsigned int, unsigned int, _iobuf *);
P3_API void v_freefile(void *);
P3_API unsigned int v_fwrite(const char *, unsigned int, unsigned int, _iobuf *);
P3_API char *v_get_token(const char *, char *, char);
P3_API void *v_mempat(void *, const void *, unsigned int, unsigned int);
P3_API void v_memset32(void *, int, int);
P3_API void *v_mepcpy4_1(void *, unsigned int, const void *, unsigned int);
P3_API void *v_mepcpy4_2(void *, unsigned int, const void *, unsigned int);
P3_API void *v_mepcpy4_3(void *, unsigned int, const void *, unsigned int);
P3_API void *v_mepcpys(void *, unsigned int, const void *, unsigned int, unsigned int, unsigned int);
P3_API void *v_mepfill4_1(void *, unsigned int, const void *, unsigned int);
P3_API bool v_mkdir(const char *);
P3_API void *v_readfile(const char *, int *);
P3_API void v_remove(const char *);
P3_API void v_remove_slash(char *);
P3_API bool v_removedir(const char *);
P3_API bool v_rmdir(const char *);
P3_API char *v_skip_wspace(const char *);
P3_API int v_snprintf0(char *, unsigned int, const char *, ...);
P3_API int v_snprintf(char *, unsigned int, const char *, ...);
P3_API char *v_stpcat(char *, const char *);
P3_API char *v_stpcpy(char *, const char *);
P3_API char *v_stpncpy(char *, const char *, unsigned int);
P3_API void v_strclr(char *);
P3_API char *v_strdup(const char *);
P3_API unsigned int v_strhash(const char *);
P3_API void v_strncpy(char *, const char *, unsigned int);
P3_API void v_unix2dos_path(char *);
P3_API int v_vsnprintf(char *, unsigned int, const char *, va_list);

// Inline helpers seen in the unoptimized p3builder.exe; names are ours.
inline void *v_mempcpy(void *d, const void *s, unsigned int n) { memcpy(d, s, n); return (char *)d + n; }
inline char *v_strncpy0(char *d, const char *s, unsigned int size) { d = v_stpncpy(d, s, --size); *d = '\0'; return d; }
inline int v_vsnprintf0(char *buf, unsigned int size, const char *format, va_list args)
{
    int n = v_vsnprintf(buf, size, format, args);
    if ((unsigned int)n >= size)
        buf[size - 1] = '\0';
    return n;
}
template<class T> inline T v_min(T a, T b) { return a < b ? a : b; }
template<class T> inline T v_max(T a, T b) { return a > b ? a : b; }
template<class T> inline T v_clamp(T v, T min, T max) { return v < min ? min : v > max ? max : v; }
template<class T> inline void v_swap(T &a, T &b) { T t = b; b = a; a = t; }
inline unsigned short v_le16(unsigned short x) { return x; }  // byte order of stored data
inline unsigned long v_le32(unsigned long x) { return x; }

extern "C" P3_API const char *get_cpuflag_caps(unsigned int);
extern "C" P3_API void (__fastcall *memcpy32b)(void *, const void *, int);  // signature: default_memcpy32b
extern "C" P3_API void (__fastcall *memset32b)(void *, int, int);  // signature: default_memset32b
extern "C" P3_API void *(__cdecl *mm_memcpy)(void *, const void *, unsigned int);  // codeview
extern "C" P3_API const char *(__cdecl *p3d_get_cpu_name)();  // signature: printed by p3shared_init
extern "C" P3_API unsigned int (__cdecl *p3d_get_cpu_speed)();  // signature: prism3d.exe 0x2cb0
extern "C" P3_API const char *(__cdecl *p3d_get_cpu_vendor)();  // signature: printed by p3shared_init
extern "C" P3_API unsigned int (__cdecl *p3d_identify_cpu)();  // returns p3_cpu_flag_t
extern "C" P3_API bool (__cdecl *p3d_trig_init_tables)();  // signature: default_trig_init_tables
#endif

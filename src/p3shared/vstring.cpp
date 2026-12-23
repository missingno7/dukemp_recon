// String and memory helpers. "stp" functions return the end of the written text, "mep" functions the end of the written memory.
#define P3_API __declspec(dllexport)
#include "p3/p3_system.h"
#include "p3/if_mm.h"
#include <ctype.h>

// Copies n lines of size bytes between areas of different pitch.
void *v_mepcpys(void *d, unsigned int dpitch, const void *s, unsigned int spitch, unsigned int size, unsigned int n)
{
	while (n--) {
		memcpy(d, s, size);
		d = (char *)d + dpitch;
		s = (const char *)s + spitch;
	}
	return d;
}

void *v_mepfill4_1(void *d, unsigned int pitch, const void *s, unsigned int n)
{
	int *dp = (int *)d;
	const int *sp = (const int *)s;
	unsigned int step = pitch >> 2;
	while (n--) {
		dp[0] = sp[0];
		dp += step;
	}
	return dp;
}

// The first of three copies of 4, 8 and 12 bytes per step; the original has only this one in inline assembler.
void *v_mepcpy4_1(void *d, unsigned int pitch, const void *s, unsigned int n)
{
	void *end;
	__asm {
		mov ebx, pitch
		mov edi, d
		sub ebx, 4
		mov esi, s
		sub edi, ebx
		mov ecx, n
		test ecx, ecx
		je done
next:	add edi, ebx
		dec ecx
		movsd
		jne next
done:	lea edi, [edi + ebx]
		mov end, edi
	}
	return end;
}

void *v_mepcpy4_2(void *d, unsigned int pitch, const void *s, unsigned int n)
{
	int *dp = (int *)d;
	const int *sp = (const int *)s;
	unsigned int step = pitch >> 2;
	while (n--) {
		dp[0] = sp[0];
		dp[1] = sp[1];
		sp += 2;
		dp += step;
	}
	return dp;
}

void *v_mepcpy4_3(void *d, unsigned int pitch, const void *s, unsigned int n)
{
	int *dp = (int *)d;
	const int *sp = (const int *)s;
	unsigned int step = pitch >> 2;
	while (n--) {
		dp[0] = sp[0];
		dp[1] = sp[1];
		dp[2] = sp[2];
		sp += 3;
		dp += step;
	}
	return dp;
}

// Unlike strncpy() does not fill the rest of the buffer.
void v_strncpy(char *d, const char *s, unsigned int n)
{
	while (*s && n--)
		*d++ = *s++;
	if (n)
		*d++ = '\0';
}

char *v_stpcat(char *d, const char *s)
{
	d += strlen(d);
	return v_stpcpy(d, s);
}

int v_snprintf(char *buf, unsigned int size, const char *format, ...)
{
	va_list args;
	va_start(args, format);
	int n = v_vsnprintf(buf, size, format, args);
	if (n < 0)
		n = size;
	return n;
}

int v_snprintf0(char *buf, unsigned int size, const char *format, ...)
{
	va_list args;
	va_start(args, format);
	int n = v_vsnprintf0(buf, size, format, args);
	return n;
}

int v_vsnprintf(char *buf, unsigned int size, const char *format, va_list args)
{
	int n = _vsnprintf(buf, size, format, args);
	if (n < 0)
		n = size;
	return n;
}

char *v_stpcpy(char *d, const char *s)
{
	while (*d++ = *s++)
		;
	return d - 1;
}

char *v_stpncpy(char *d, const char *s, unsigned int n)
{
	while (n--)
		if (!(*d++ = *s++))
			return d - 1;
	return d;
}

unsigned int v_strhash(const char *s)
{
	unsigned int hash = 0;
	for (; *s; s++) {
		hash = hash * 29 + *s;
		hash += hash >> 16;
	}
	return (unsigned short)hash;
}

void v_memset32(void *d, int value, int n)
{
	int *p = (int *)d;
	while (n--)
		*p++ = value;
}

// The two number readers are those of Quake (common.c).
int v_atoi(const char *s)
{
	int val;
	int sign;
	int c;
	if (*s == '-') {
		sign = -1;
		s++;
	} else
		sign = 1;
	val = 0;
	if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
		s += 2;
		while (1) {
			c = *s++;
			if (c >= '0' && c <= '9')
				val = (val << 4) + c - '0';
			else if (c >= 'a' && c <= 'f')
				val = (val << 4) + c - 'a' + 10;
			else if (c >= 'A' && c <= 'F')
				val = (val << 4) + c - 'A' + 10;
			else
				return val * sign;
		}
	}
	if (s[0] == '\'')
		return sign * s[1];
	while (1) {
		c = *s++;
		if (c < '0' || c > '9')
			return val * sign;
		val = val * 10 + c - '0';
	}
	return 0;
}

float v_atof(const char *s)
{
	float val;
	int sign;
	int c;
	int decimal, total;
	if (*s == '-') {
		sign = -1;
		s++;
	} else
		sign = 1;
	val = 0;
	if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
		s += 2;
		while (1) {
			c = *s++;
			if (c >= '0' && c <= '9')
				val = (val * 16) + c - '0';
			else if (c >= 'a' && c <= 'f')
				val = (val * 16) + c - 'a' + 10;
			else if (c >= 'A' && c <= 'F')
				val = (val * 16) + c - 'A' + 10;
			else
				return val * sign;
		}
	}
	if (s[0] == '\'')
		return sign * s[1];
	decimal = -1;
	total = 0;
	while (1) {
		c = *s++;
		if (c == '.') {
			decimal = total;
			continue;
		}
		if (c < '0' || c > '9')
			break;
		val = val * 10 + c - '0';
		total++;
	}
	if (decimal == -1)
		return val * sign;
	while (total > decimal) {
		val /= 10;
		total--;
	}
	return val * sign;
}

void v_strclr(char *s)
{
	while (*s) {
		if (*s == '\r' || *s == '\n') {
			*s = '\0';
			break;
		}
		s++;
	}
}

char *v_skip_wspace(const char *s)
{
	while (*s && isspace(*s))
		s++;
	return (char *)s;
}

// Fills n bytes with a pattern.
void *v_mempat(void *d, const void *s, unsigned int n, unsigned int size)
{
	if (size == 1) {
		memset(d, *(const char *)s, n);
		d = (char *)d + n;
	} else {
		unsigned int count = n / size;
		unsigned int rest = n % size;
		while (count--)
			d = v_mempcpy(d, s, size);
		d = v_mempcpy(d, s, rest);
	}
	return d;
}

char *v_strdup(const char *s)
{
	unsigned int size = strlen(s) + 1;
	char *d = (char *)mem_sys_alloc(size);
	v_mempcpy(d, s, size);
	return d;
}

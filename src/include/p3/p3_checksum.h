#ifndef P3_CHECKSUM_H
#define P3_CHECKSUM_H
#include "p3_types.h"

P3_API void adler32_add(unsigned long *, const void *, unsigned int);
P3_API unsigned long adler32_finish(unsigned long);
P3_API void adler32_reset(unsigned long *);
P3_API unsigned long crc10(const void *, unsigned int);
P3_API unsigned long crc12(const void *, unsigned int);
P3_API unsigned long crc14(const void *, unsigned int);
P3_API unsigned long crc16(const void *, unsigned int);
P3_API void crc32_add(unsigned long *, const void *, unsigned int);
P3_API unsigned long crc32_finish(unsigned long);
P3_API void crc32_reset(unsigned long *);
P3_API unsigned long crc4(const void *, unsigned int);
P3_API unsigned long crc6(const void *, unsigned int);
P3_API unsigned long crc8(const void *, unsigned int);
#endif

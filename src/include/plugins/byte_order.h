// Byte order of the values in data files; name of the file and of the macros ours.
// The files are little endian, so on this machine every conversion is an assignment of a value to itself. PROVEN that the loaders have them:
// - psm_mem_load keeps two empty loops over the indices and surfaces of a part (0x7a86, 0x7ac0); this compiler leaves an empty loop only for
//   `a[i] = a[i]`, all other forms without effect disappear as a whole;
// - the debug line records of pmd_mem_load have eight lines without code before the check of the version, one for each member of the file header;
// - pmd_mem_load and psm_mem_load get the operand order of the original only if such statements are counted.
// Outside of loops they leave no code, so the list of the converted members is ours.
#ifndef BYTE_ORDER_H
#define BYTE_ORDER_H

#define LITTLE_SHORT(x) (x)
#define LITTLE_LONG(x) (x)

#endif

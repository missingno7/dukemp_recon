// The features of a processor as text, and the pointers to the routines of cpuid.cpp. File name and all names of file scope are ours.
// Three files (PROVEN): this one, cpuid.cpp and cpu_init.cpp follow each other in .text (0x9240, 0x93c0, 0x9b50), the data of cpuid.cpp (0x46478) stands between
// the strings of this file and those of cpu_init.cpp (0x466e0), and the four pointers (0x4aa90) stand in front of the variables of cpuid.cpp.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#define P3_API __declspec(dllexport)
#include <string.h>
#include "p3/p3_cpu.h"
#include "p3/if_message.h"

// The routines that p3d_init_cpu_trampoline_pre sets. Exported names; their .bss block (0x4aa90) belongs to this file.
extern "C" {
P3_API const char *(*p3d_get_cpu_name)();
P3_API unsigned int (*p3d_get_cpu_speed)();
P3_API const char *(*p3d_get_cpu_vendor)();
P3_API unsigned int (*p3d_identify_cpu)();
}

// Nothing refers to it. The bytes (0x46428) stand in front of the strings of this file; not static, as the compiler would have dropped it. Name ours.
const char *cpu_unknown = "unknown";

static char cap_text[512];

// Appends a word to the list.
#define CAP(flag, text) \
	if (flags & flag) { \
		if (p != cap_text) \
			p = v_stpcat(p, " "); \
		p = v_stpcat(p, text); \
	}

const char *get_cpuflag_caps(unsigned int flags)
{
	memset(cap_text, 0, sizeof(cap_text));
	char *p = cap_text;
	CAP(CPU_FPU, "fpu")
	CAP(CPU_CMOV, "cmov")
	CAP(CPU_MMX, "mmx")
	CAP(CPU_MMXEXT, "mmxext")
	CAP(CPU_CXMMX, "cxmmx")
	CAP(CPU_3DNOW, "3dnow")
	CAP(CPU_3DNOWEXT, "3dnowext")
	CAP(CPU_SSE, "sse")
	CAP(CPU_SSE2, "sse2")
	return cap_text;
}

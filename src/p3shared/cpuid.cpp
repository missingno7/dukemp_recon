// Asks the processor for its name and features. File name and all names of file scope are ours.
#define P3_API __declspec(dllexport)
#include <string.h>
#include "p3/p3_system.h"
#include "p3/p3_cpuid.h"
#include "p3/if_message.h"
#include "p3/if_tmr.h"

static char cpu_vendor[16];
static unsigned int cpu_speed;
static char cpu_name[49] = "unknown";

inline void cpuid(unsigned long op, unsigned long *ra, unsigned long *rb, unsigned long *rc, unsigned long *rd)
{
	__asm {
		mov eax, op
		cpuid
		mov edi, ra
		mov [edi], eax
		mov edi, rb
		mov [edi], ebx
		mov edi, rc
		mov [edi], ecx
		mov edi, rd
		mov [edi], edx
	}
}

inline unsigned long cpuid_eax(unsigned long op)
{
	unsigned long r;
	__asm {
		mov eax, op
		cpuid
		mov r, eax
	}
	return r;
}

inline unsigned long cpuid_edx(unsigned long op)
{
	unsigned long r;
	__asm {
		mov eax, op
		cpuid
		mov r, edx
	}
	return r;
}

inline unsigned long get_mxcsr()
{
	unsigned long r;
	__asm stmxcsr r
	return r;
}

inline void set_mxcsr(unsigned long r)
{
	__asm ldmxcsr r
}

inline unsigned __int64 read_tsc()
{
	unsigned long tsc_high, tsc_low;
	__asm {
		rdtsc
		mov tsc_high, edx
		mov tsc_low, eax
	}
	return ((unsigned __int64)tsc_high << 32) | tsc_low;
}

static bool have_cpuid();
static bool have_instructions(unsigned long feature);
static void identify_name();

// Bits of cpuid functions 1 and 0x80000001
enum {
	CPUID_FPU = 1,
	CPUID_TSC = 0x10,
	CPUID_CMOV = 0x8000,
	CPUID_MMX = 0x800000,
	CPUID_SSE = 0x2000000,
	CPUID_SSE2 = 0x4000000,
	CPUID_AMD_MMXEXT = 0x400000,
	CPUID_AMD_3DNOWEXT = 0x40000000,
	CPUID_AMD_3DNOW = 0x80000000
};

unsigned int identify_cpu()
{
	unsigned long cpuid_max, max_level, caps, amd_flags, cap_bits;
	int i;
	unsigned __int64 time0, start_tsc, last_tsc;
	caps = 0;
	if (have_cpuid()) {
		caps |= CPU_CPUID;
		cpuid(0, &cpuid_max, (unsigned long *)&cpu_vendor[0], (unsigned long *)&cpu_vendor[8], (unsigned long *)&cpu_vendor[4]);
		cpu_vendor[12] = 0;
		if (cpuid_max > 0) {
			cap_bits = cpuid_edx(1);
			if (cap_bits & CPUID_FPU)
				caps |= CPU_FPU;
			if (cap_bits & CPUID_MMX) {
				if (have_instructions(CPUID_MMX))
					caps |= CPU_MMX;
			}
			if (cap_bits & CPUID_CMOV)
				caps |= CPU_CMOV;
			if (cap_bits & CPUID_SSE) {
				if (have_instructions(CPUID_SSE)) {
					caps |= CPU_SSE;
					set_mxcsr(get_mxcsr() | 0x8000);
				}
			}
			if (cap_bits & CPUID_SSE2) {
				if (have_instructions(CPUID_SSE2))
					caps |= CPU_SSE2;
			}
			identify_name();
			max_level = cpuid_eax(0x80000000);
			if (max_level > 0x80000000) {
				if (max_level >= 0x80000001) {
					amd_flags = cpuid_edx(0x80000001);
					if (caps & CPU_MMX) {
						if (amd_flags & CPUID_AMD_3DNOW)
							caps |= CPU_3DNOW;
						if (amd_flags & CPUID_AMD_3DNOWEXT)
							caps |= CPU_3DNOWEXT;
						if (amd_flags & CPUID_AMD_MMXEXT)
							caps |= CPU_MMXEXT;
					}
				}
				if (max_level >= 0x80000002) {
					for (i = 0; i < 3; i++)
						cpuid(0x80000002 + i, (unsigned long *)(cpu_name + i * 16), (unsigned long *)(cpu_name + i * 16 + 4),
							(unsigned long *)(cpu_name + i * 16 + 8), (unsigned long *)(cpu_name + i * 16 + 12));
					cpu_name[48] = 0;
				}
			}
			if (cap_bits & CPUID_TSC) {
				time0 = tmr_read();
				while (tmr_read() == time0)
					;
				start_tsc = read_tsc();
				time0 += 1000000;
				while (tmr_read() < time0)
					;
				last_tsc = read_tsc();
				cpu_speed = (unsigned int)((last_tsc - start_tsc) / 1000000);
			}
		} else
			warning("cpu features not detected");
	} else
		warning("unable to identify cpu");
	return caps;
}

// Bit 21 of the flags can be changed if there is a cpuid instruction. A 486 may have it all the same.
static bool have_cpuid()
{
	int found;
	__asm {
		pushfd
		pop eax
		mov edx, eax
		xor eax, 0x200000
		push eax
		popfd
		pushfd
		pop eax
		xor eax, edx
		setne al
		and eax, 0xff
		mov found, eax
	}
	if (!found) {
		try {
			__asm {
				xor eax, eax
				cpuid
			}
			found = 1;
		} catch (...) {
		}
	}
	return found ? true : false;
}

// Tries an instruction that the system may not support.
static bool have_instructions(unsigned long feature)
{
	try {
		switch (feature) {
		case CPUID_MMX:
			__asm {
				pxor mm0, mm0
				emms
			}
			break;
		case CPUID_SSE:
			__asm xorps xmm0, xmm0
			break;
		case CPUID_SSE2:
			__asm xorpd xmm0, xmm0
			break;
		default:
			return false;
		}
	} catch (...) {
		return false;
	}
	return true;
}

#define FAMILY(id) ((id >> 8) & 15)
#define MODEL(id) ((id >> 4) & 15)

static void identify_name()
{
	unsigned long version = cpuid_eax(1);
	const char *name = "unknown";
	if (!strcmp(cpu_vendor, "GenuineIntel")) {
		switch (FAMILY(version)) {
		case 3:
			name = "386";
			break;
		case 4:
			name = "486";
			break;
		case 5:
			name = "Pentium";
			break;
		case 6:
			switch (MODEL(version)) {
			case 1:
				name = "Pentium Pro";
				break;
			case 3:
				name = "Pentium II (Klamath)";
				break;
			case 5:
				name = "Pentium II (Deschutes)";
				break;
			case 6:
				name = "Celeron A (Mendocino)";
				break;
			case 7:
				name = "Pentium III (Katmai)";
				break;
			case 8:
				name = "Pentium III (Coppermine)";
				break;
			case 10:
				name = "Pentium III Xeon (Cascades)";
				break;
			}
			break;
		case 15:
			name = "Pentium IV (Willamette)";
			break;
		}
	} else if (!strcmp(cpu_vendor, "AuthenticAMD")) {
		switch (FAMILY(version)) {
		case 3:
			name = "386";
			break;
		case 4:
			name = "486";
			break;
		case 5:
			switch (MODEL(version)) {
			case 6:
			case 7:
				name = "K6";
				break;
			case 8:
				name = "K6-2";
				break;
			case 9:
				name = "K6-3";
				break;
			case 13:
				name = "K6-2+/K6-3+";
				break;
			}
			break;
		case 6:
			name = "Athlon/Duron";
			break;
		}
	} else if (!strcmp(cpu_vendor, "CyrixInstead")) {
		switch (FAMILY(version)) {
		case 5:
			switch (MODEL(version)) {
			case 2:
				name = "Cx6x86";
				break;
			case 4:
				name = "CxGXm";
				break;
			}
			break;
		case 6:
			switch (MODEL(version)) {
			case 0:
				name = "Cx6x86MX, MII";
				break;
			case 5:
				name = "VIA Cyrix III (Joshua)";
				break;
			}
			break;
		}
	} else if (!strcmp(cpu_vendor, "CentaurHauls")) {
		switch (FAMILY(version)) {
		case 5:
			switch (MODEL(version)) {
			case 4:
				name = "IDT C6 (WinChip)";
				break;
			case 8:
				name = "IDT C6-2 (WinChip2)";
				break;
			case 9:
				name = "IDT C6-3 (WinChip3)";
				break;
			}
			break;
		case 6:
			switch (MODEL(version)) {
			case 6:
				name = "VIA Cyrix III (Samuel)";
				break;
			}
			break;
		}
	} else if (!strcmp(cpu_vendor, "GenuineTMx86")) {
		switch (FAMILY(version)) {
		case 5:
			name = "Transmeta Crusoe x86";
			break;
		}
	}
	v_strncpy0(cpu_name, name, sizeof(cpu_name));
}

const char *get_cpu_vendor() { return cpu_vendor; }
const char *get_cpu_name() { return cpu_name; }
unsigned int get_cpu_speed() { return cpu_speed; }


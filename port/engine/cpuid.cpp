// Takes the place of src/p3shared/cpuid.cpp, which asks the processor with CPUID and times it with RDTSC. No feature is reported: see port/functions/cpu.cpp.
#include "p3/p3_cpuid.h"
#include "port.h"

unsigned int identify_cpu() { return 0; }
const char *get_cpu_vendor() { return "port"; }
const char *get_cpu_name() { return "unknown"; }
unsigned int get_cpu_speed() { return port_counts_per_us(); }  // the unit of tmr_get_cycles

// Questions to the processor (cpuid.cpp). File name and names are ours.
#ifndef P3_CPUID_H
#define P3_CPUID_H

unsigned int identify_cpu();
const char *get_cpu_vendor();
const char *get_cpu_name();
unsigned int get_cpu_speed();

#endif

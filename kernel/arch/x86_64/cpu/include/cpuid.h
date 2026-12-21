
#pragma once

#include <stdint.h>

typedef struct {
    uint32_t eax;
    uint32_t ebx;
    uint32_t ecx;
    uint32_t edx;

} cpuid_regs_t;


#define CPUID_INFO_VENDOR 0
#define CPUID_INFO_HYPERVISOR 4
#define CPUID_INFO_EXTENDED 7


extern uint32_t cpuidDetectSupport(void);

bool cpuidIsHypervisor(void);
bool cpuidSupportsMsr(void);
bool cpuidSupportsPat(void);
bool cpuidSupports1gbPages(void);
char *cpuidGetCpuBrandString(void);
char *cpuidGetHypervisorString(void);
void cpuidInit(void);

#pragma once

#include <stdint.h>

typedef struct {
    uint32_t eax;
    uint32_t ebx;
    uint32_t ecx;
    uint32_t edx;

} cpuid_regs_t;


enum cpuVendor {
    CPU_VENDOR_INTEL,
    CPU_VENDOR_AMD,
    CPU_VENDOR_ZHAOXIN,
    CPU_VENDOR_UMC
};

enum hypervisorVendor {
    CPU_HYPERVISOR_LINUX_KVM,
    CPU_HYPERVISOR_QEMU,
    CPU_HYPERVISOR_VIRTUALBOX,
    CPU_HYPERVISOR_VMWARE,
    CPU_HYPERVISOR_XEN,
    CPU_HYPERVISOR_NETBSD_NVMM
};



bool cpuidIsHypervisor(void);
bool cpuidSupportsMsr(void);
bool cpuidSupportsPat(void);
bool cpuidSupports1gbPages(void);
char *cpuidGetCpuBrandString(void);
char *cpuidGetHypervisorString(void);
void cpuidInit(void);
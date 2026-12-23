
#include <stdint.h>

#include <arch/x86_64/cpu/include/cpuid.h>

#include <include/utils.h>
#include <include/string.h>
#include <include/assert.h>

#include <graphics/include/print.h>


static uint32_t cpuidStandardLeafMax;
static uint32_t cpuidExtendedLeafMax;

static struct {
    uint32_t eax01, ebx01, ecx01, edx01;

    uint32_t edxExt01;

} cpuidBits;


enum cpuVendor cpuVendor;
enum hypervisorVendor hypervisorVendor;
bool extFeaturesSupport = false;

static char vendorId[13] = {0};
static char hypervisorId[13] = {0};
static char brandString[49] = {0};


extern uint32_t cpuidDetectSupport(void);


// The input value in eax is called "leaf", the one in ecx "subleaf"
static inline cpuid_regs_t cpuid(const uint32_t leaf, const uint32_t subleaf) {
    cpuid_regs_t regs;

    asm volatile(
        "cpuid"
        : "=a" (regs.eax),
          "=b" (regs.ebx),
          "=c" (regs.ecx),
          "=d" (regs.edx)
        : "a" (leaf), "c" (subleaf)
    );

    return regs;
}



bool cpuidIsHypervisor(void) {
    return (cpuidBits.ecx01 & (1 << 31)); 
}

bool cpuidSupportsMsr(void) {
    return (cpuidBits.edx01 & (1 << 5));
}

bool cpuidSupportsPat(void) {
    return (cpuidBits.edx01 & (1 << 16));
}

bool cpuidSupports1gbPages(void) {
    return (cpuidBits.edxExt01 & (1 << 26)); 
}

char *cpuidGetCpuBrandString(void) {
    return &brandString[0];
}

char *cpuidGetHypervisorString(void) {
    return &hypervisorId[0];
}


static void getVendorInfo(void) {
    if (!strcmp(vendorId, "GenuineIntel") || !strcmp(vendorId, "GenuineIotel")) {
        cpuVendor = CPU_VENDOR_INTEL;

    } else if (!strcmp(vendorId, "AuthenticAMD")) {
        cpuVendor = CPU_VENDOR_AMD;

    } else if (!strcmp(vendorId, "  Shanghai  ")) {
        cpuVendor = CPU_VENDOR_ZHAOXIN;

    } else if (!strcmp(vendorId, "UMC UMC UMC ")) {
        cpuVendor = CPU_VENDOR_UMC;

    } else {
        return;
    }
}


static void getHypervisorInfo(void) {
    if (!strcmp(hypervisorId, "KVMKVMKVM\0\0\0") || !strcmp(hypervisorId, "Linux KVM Hv")) {
        hypervisorVendor = CPU_HYPERVISOR_LINUX_KVM;

    } else if (!strcmp(hypervisorId, "TCGTCGTCGTCG")) {
        hypervisorVendor = CPU_HYPERVISOR_QEMU;

        ((uint32_t *)hypervisorId)[0] = 0x554D4551;
        hypervisorId[4] = '\0';

    } else if (!strcmp(hypervisorId, "VBoxVBoxVBox")) {
        hypervisorVendor = CPU_HYPERVISOR_VIRTUALBOX;

    } else if (!strcmp(hypervisorId, "VMwareVMware")) {
        hypervisorVendor = CPU_HYPERVISOR_VMWARE;

    } else if (!strcmp(hypervisorId, "XenVMMXenVMM")) {
        hypervisorVendor = CPU_HYPERVISOR_XEN;

    } else if (!strcmp(hypervisorId, "___ NVMM ___")) {
        hypervisorVendor = CPU_HYPERVISOR_NETBSD_NVMM;

    } else {
        return;
    }
}


static void getCpuBrandString(void) {
    uint32_t *stringPtr = (uint32_t *)brandString;

    for (uint32_t i = 0x8000'0002; i <= 0x8000'0004; i++) {
        cpuid_regs_t regs = cpuid(i, 0);

        *stringPtr++ = regs.eax;
        *stringPtr++ = regs.ebx;
        *stringPtr++ = regs.ecx;
        *stringPtr++ = regs.edx;
    }

    brandString[48] = '\0';
}


static void cpuidSetup(void) {
    // Get maximum leaf values
    cpuid_regs_t regs = cpuid(0, 0);
    cpuidStandardLeafMax = regs.eax;

    regs = cpuid(0x8000'0000, 0);
    cpuidExtendedLeafMax = regs.eax;
    if (regs.eax >= 0x8000'0004) extFeaturesSupport = true;
}


void cpuidInit(void) {
    ASSERT(UNLIKELY(cpuidDetectSupport()));

    cpuidSetup();

    // Get Vendor and Hypervisor Id
    cpuid_regs_t regs = cpuid(0, 0);
    ((uint32_t *)vendorId)[0] = regs.ebx;
    ((uint32_t *)vendorId)[1] = regs.edx;
    ((uint32_t *)vendorId)[2] = regs.ecx;
    vendorId[12] = '\0';

    // Processor info and feature bits
    regs = cpuid(1, 0);
    cpuidBits.eax01 = regs.eax;
    cpuidBits.ebx01 = regs.ebx;
    cpuidBits.ecx01 = regs.ecx;
    cpuidBits.edx01 = regs.edx;

    // Hypervisor bit is bit 31 in ecx(always 0 in physical CPUs)
    if (regs.ecx & (1 << 31)) {
        regs = cpuid(0x4000'0000, 0);

        ((uint32_t *)hypervisorId)[0] = regs.ebx;
        ((uint32_t *)hypervisorId)[1] = regs.ecx;
        ((uint32_t *)hypervisorId)[2] = regs.edx;
        hypervisorId[12] = '\0';
    }

    // Extended processor info and feature bits
    regs = cpuid(0x8000'0001, 0);
    cpuidBits.edxExt01 = regs.edx;
    
    getVendorInfo();
    getHypervisorInfo();
    getCpuBrandString();
}

#include <stdint.h>
#include <stddef.h>
#include <arch/x86_64/cpu/include/cpuid.h>
#include <include/string.h>
#include <include/assert.h>
#include <graphics/include/print.h>
#include <include/utils.h>


static uint32_t cpuidStandardLeafMax;
static uint32_t cpuidExtendedLeafMax;

static struct {
    uint32_t eax01, ebx01, ecx01, edx01;

    uint32_t edx01Ext;

} cpuidBits;

static char vendorId[13] = {0};
static char hypervisorId[13] = {0};
static char brandString[49] = {0};

/* This variable holds information about the CPU
processor vendor       [bits 0-3]: 000 = Intel, 001 = AMD, 010 = Zhaoxin, 011 = UMC, 111 = other
hypervisor vendor      [bits 4-6]: 000 = Linux KVM, 001 = QEMU, 010 = VirtualBox, 011 = VMware, 100 = Xen, 101 = NetBSD NVMM, 111 = other
extended features support [bit 7]: 0 = no, 1 = yes
*/
static uint64_t cpuidInfo = 0;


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
    return (cpuidBits.edx01Ext & (1 << 26)); 
}

char *cpuidGetCpuBrandString(void) {
    return &brandString[0];
}

char *cpuidGetHypervisorString(void) {
    return &hypervisorId[0];
}


static void getVendorInfo(void) {
    if (!strcmp(vendorId, "GenuineIntel") || !strcmp(vendorId, "GenuineIotel")) {
        cpuidInfo &= ~1ULL;

    } else if (!strcmp(vendorId, "AuthenticAMD")) {
        cpuidInfo |= 1 << CPUID_INFO_VENDOR;

    } else if (!strcmp(vendorId, "  Shanghai  ")) {
        cpuidInfo |= 1 << (CPUID_INFO_VENDOR + 1);

    } else if (!strcmp(vendorId, "UMC UMC UMC ")) {
        cpuidInfo |= 2 << CPUID_INFO_VENDOR;

    } else {
        cpuidInfo |= 7 << CPUID_INFO_VENDOR;
    }
}


static void getHypervisorInfo(void) {
    if (!strcmp(hypervisorId, "KVMKVMKVM\0\0\0") || !strcmp(hypervisorId, "Linux KVM Hv")) {
        cpuidInfo &= ~(1ULL << CPUID_INFO_HYPERVISOR);

    } else if (!strcmp(hypervisorId, "TCGTCGTCGTCG")) {
        cpuidInfo |= 1 << CPUID_INFO_HYPERVISOR;

        ((uint32_t *)hypervisorId)[0] = 0x554D4551;
        hypervisorId[4] = '\0';

    } else if (!strcmp(hypervisorId, "VBoxVBoxVBox")) {
        cpuidInfo |= 1 << (CPUID_INFO_HYPERVISOR + 1);

    } else if (!strcmp(hypervisorId, "VMwareVMware")) {
        cpuidInfo |= 2 << CPUID_INFO_HYPERVISOR;

    } else if (!strcmp(hypervisorId, "XenVMMXenVMM")) {
        cpuidInfo |= 1 << (CPUID_INFO_HYPERVISOR + 2);

    } else if (!strcmp(hypervisorId, "___ NVMM ___")) {
        cpuidInfo |= 5 << CPUID_INFO_HYPERVISOR;

    } else {
        cpuidInfo |= 7 << CPUID_INFO_HYPERVISOR;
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
    if (regs.eax >= 0x8000'0004) cpuidInfo |= 1 << CPUID_INFO_EXTENDED;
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
    cpuidBits.edx01Ext = regs.edx;
    
    getVendorInfo();
    getHypervisorInfo();
    getCpuBrandString();
}
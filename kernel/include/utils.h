
#pragma once

#include <stdint.h>



// -- General purpose macros --



#define SIZE_1KB  0x400ULL
#define SIZE_2KB  0x800ULL
#define SIZE_4KB  0x1000ULL
#define SIZE_8KB  0x2000ULL
#define SIZE_16KB 0x4000ULL
#define SIZE_1MB  0x100000ULL
#define SIZE_2MB  0x200000ULL
#define SIZE_4MB  0x400000ULL
#define SIZE_8MB  0x800000ULL
#define SIZE_16MB 0x1000000ULL
#define SIZE_1GB  0x40000000ULL
#define SIZE_2GB  0x80000000ULL
#define SIZE_4GB  0x100000000ULL
#define SIZE_8GB  0x200000000ULL
#define SIZE_16GB 0x400000000ULL
#define SIZE_1TB  0x10000000000ULL

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define ABS(a) (((a) < 0) ? (-(a)) : (a))

#define ALIGN_UP(x, y) ((x) + ((y) - 1)) & ~(((y) - 1))
#define ALIGN_DOWN(x, y) (x) & ~(((y) - 1))
#define IS_ALIGNED(x, alignment) (((x) & ((alignment) - 1)) == 0)

#define IS_POW2(x) ((!!(x)) && (((x) & ((x) - 1)) == 0))
#define LOG2(x) ((unsigned)(63 - __builtin_clzll((x))))

#define HHDM_OFFSET 0xFFFF'8000'0000'0000ULL
#define HHDM_TO_VIRT(address) ((uintptr_t)(address) + HHDM_OFFSET)
#define HHDM_TO_PHYS(address) ((uintptr_t)(address) - HHDM_OFFSET)



// -- Compiler macros --



#define LIKELY(x) __builtin_expect(!!(x), 1)
#define UNLIKELY(x) __builtin_expect(!!(x), 0)
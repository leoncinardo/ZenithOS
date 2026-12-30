
#pragma once

#define GDT_ENTRIES 6

#define KERNEL_CODE_SEG 0x10
#define KERNEL_DATA_SEG 0x20
#define USER_CODE_SEG 0x30
#define USER_DATA_SEG 0x40
#define KERNEL_TSS_SEG 0x50
#define TSS_SEG 0x60


void gdtInit(void);
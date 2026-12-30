
#pragma once

#include <limine.h>

#define K_LIMINE_BASE_REVISION 6

extern volatile uint64_t limineBaseRevision[];

extern volatile struct limine_executable_address_request limineExecAddrRequest;
extern volatile struct limine_paging_mode_request liminePagingRequest;
extern volatile struct limine_memmap_request limineMemmapRequest;
extern volatile struct limine_hhdm_request limineHhdmRequest;

extern volatile struct limine_framebuffer_request limineFramebufferRequest;

extern volatile struct limine_rsdp_request limineRsdpRequest;

void bootloaderValidate(void);
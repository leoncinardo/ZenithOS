
#include <stdint.h>

#include <limine/bootloader.h>
#include <x86_64/specifics.h>
#include <assert.h>


[[gnu::section (".limine_requests_start"), gnu::used]] static volatile uint64_t limineRequestsStartMarker[] = LIMINE_REQUESTS_START_MARKER;
[[gnu::section (".limine_requests"), gnu::used]] volatile uint64_t limineBaseRevision[] = LIMINE_BASE_REVISION(K_LIMINE_BASE_REVISION);
[[gnu::section (".limine_requests_end"), gnu::used]] static volatile uint64_t limineRequestsEndMarker[] = LIMINE_REQUESTS_END_MARKER;

[[gnu::section (".limine_requests"), gnu::used]]
volatile struct limine_paging_mode_request liminePagingRequest = {
    .id = LIMINE_PAGING_MODE_REQUEST_ID,
    .revision = 0,

    .mode = LIMINE_PAGING_MODE_X86_64_4LVL,
    .max_mode = LIMINE_PAGING_MODE_X86_64_5LVL,
    .min_mode = LIMINE_PAGING_MODE_X86_64_MIN
};

[[gnu::section (".limine_requests"), gnu::used]]
volatile struct limine_memmap_request limineMemmapRequest = {
    .id = LIMINE_MEMMAP_REQUEST_ID,
    .revision = 0
};

[[gnu::section (".limine_requests"), gnu::used]]
volatile struct limine_hhdm_request limineHhdmRequest = {
    .id = LIMINE_HHDM_REQUEST_ID,
    .revision = 0
};

[[gnu::section (".limine_requests"), gnu::used]]
volatile struct limine_executable_address_request limineExecAddrRequest = {
    .id = LIMINE_EXECUTABLE_ADDRESS_REQUEST_ID,
    .revision = 0
};

[[gnu::section (".limine_requests"), gnu::used]]
volatile struct limine_framebuffer_request limineFramebufferRequest = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0
};

[[gnu::section (".limine_requests"), gnu::used]]
volatile struct limine_rsdp_request limineRsdpRequest = {
    .id = LIMINE_RSDP_REQUEST_ID,
    .revision = 0
};


void bootloaderValidate(void) {
    // If Limine revisions don't match we have quite a problem
    ASSERT(LIMINE_BASE_REVISION_SUPPORTED(limineBaseRevision) == true);

    ASSERT(liminePagingRequest.response && limineMemmapRequest.response && limineHhdmRequest.response && limineExecAddrRequest.response);
    ASSERT(limineFramebufferRequest.response && limineFramebufferRequest.response->framebuffer_count);
    ASSERT(limineRsdpRequest.response);
}

#include <stdint.h>

#include <uacpi/types.h>
#include <uacpi/status.h>
#include <uacpi/platform/arch_helpers.h>
#include <uacpi/kernel_api.h>

#include <limine/bootloader.h>
#include <graphics/print.h>
#include <utils.h>

extern uint64_t bootHhdmOffset;


uacpi_status uacpi_kernel_get_rsdp(uacpi_phys_addr *out_rsdp_address) {
    if (!limineRsdpRequest.response) {
        kPrintf(KLOG_ERROR "ACPI not avaiable!\n");

        return UACPI_STATUS_UNIMPLEMENTED;
    }

    const uacpi_phys_addr rsdpAddr = (uacpi_phys_addr)limineRsdpRequest.response->address - bootHhdmOffset;
    *out_rsdp_address = rsdpAddr;

    return UACPI_STATUS_OK;
}


// void *uacpi_kernel_map(uacpi_phys_addr addr, uacpi_size len) {
//     const uintptr_t addrAligned = ALIGN_DOWN(addr, SIZE_4KB);
//     size_t lenAligned = ALIGN_UP(addrAligned + len, SIZE_4KB);

//     // TODO: continue
// }


#ifdef UACPI_FORMATTED_LOGGING
extern void drawChar(int charToDraw, [[gnu::unused]] void *context);
void uacpi_kernel_log(uacpi_log_level logLevel, const uacpi_char* format, ...) {
    va_list argList;
    va_start(argList, format);

    const int status = npf_vpprintf(drawChar, NULL, format, argList);

    va_end(argList);
}
#endif
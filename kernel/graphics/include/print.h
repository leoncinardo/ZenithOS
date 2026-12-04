
#pragma once


// -- Nanoprintf configuration --


#define NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS 1
#define NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS 1

#define NANOPRINTF_USE_FLOAT_FORMAT_SPECIFIERS 0
#define NANOPRINTF_USE_FLOAT_HEX_FORMAT_SPECIFIER 0
#define NANOPRINTF_USE_FLOAT_SCI_FORMAT_SPECIFIER 0
#define NANOPRINTF_USE_FLOAT_SHORTEST_FORMAT_SPECIFIER 0

#define NANOPRINTF_USE_LARGE_FORMAT_SPECIFIERS 1
#define NANOPRINTF_USE_SMALL_FORMAT_SPECIFIERS 1
#define NANOPRINTF_USE_BINARY_FORMAT_SPECIFIERS 1
#define NANOPRINTF_USE_WRITEBACK_FORMAT_SPECIFIERS 1
#define NANOPRINTF_USE_ALT_FORM_FLAG 1

#define NANOPRINTF_USE_DIVISION_FREE_CONVERSION 0

#include <stdint.h>
#include <graphics/include/nanoprintf.h>


// -- Colours and other definitions --


#define DEF_BACKGROUND_COLOUR 0x1A1B25
#define DEF_ACCENT_COLOUR 0x67E544
#define DEF_TEXT_COLOUR 0xF7F7F7
#define DEF_TEXT_ERROR_COLOUR 0xED2139
#define DEF_TEXT_INFO_COLOUR 0x00DFBF

#define ANSI_BLACK_COLOUR 0x000000
#define ANSI_RED_COLOUR 0xED2139
#define ANSI_GREEN_COLOUR 0x25BC26
#define ANSI_YELLOW_COLOUR 0xFFC706
#define ANSI_BLUE_COLOUR 0x0037DA
#define ANSI_PURPLE_COLOUR 0xBB00BB
#define ANSI_CYAN_COLOUR 0x00DFBF
#define ANSI_WHITE_COLOUR 0xF7F7F7

#define KLOG_ERROR "\x1b[31mError\x1b[37m > "
#define KLOG_INFO "\x1b[36mInfo\x1b[37m > "

int __kPrintf(const char *format, ...);

/* When NANOPRINTF_USE_FLOAT_SINGLE_PRECISION isn't defined or 0 NPF_MAP_ARGS is defined as: #define NPF_MAP_ARGS(...) __VA_ARGS__
 so if the following macro has only 1 argument it expands to nothing, throwing an error */
#if defined(NANOPRINTF_USE_FLOAT_SINGLE_PRECISION) && (NANOPRINTF_USE_FLOAT_SINGLE_PRECISION == 1) 
    #define kPrintf(format, ...) \
    __kPrintf((format), NPF_MAP_ARGS(__VA_ARGS__)) 

#else
    #define kPrintf(format, ...) \
    __kPrintf((format), ##__VA_ARGS__) 

#endif

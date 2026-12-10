
#pragma once

#include <stdint.h>

void __assert(const char *cond, const char *file, uint32_t line);

#define ASSERT(cond) ((cond) ? (void)0 : __assert(#cond, __FILE__, __LINE__))


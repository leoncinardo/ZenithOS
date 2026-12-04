
#pragma once

#include <stdint.h>
#include <stddef.h>

void *memcpy(void *restrict dest, const void *restrict src, size_t n);
void *memset(void *s, int c, size_t n);
void *memmove(void *dest, const void *src, size_t n);
int memcmp(const void *vl, const void *vr, size_t n);

// Make uses of these functions go through the compiler builtins, which the
// compiler can optimise (e.g. inline) even when building freestanding code,
// falling back to calling the implementations in string.c otherwise.
#define memcpy __builtin_memcpy
#define memset __builtin_memset
#define memmove __builtin_memmove
#define memcmp __builtin_memcmp

size_t strlen(const char *stringPtr);
int strcmp(const char *l, const char *r);
char *intToString(int num, char *strBufferBase, const size_t bufferSize);
char *uintToString(uint32_t num, char *strBufferBase, const size_t bufferSize);
char *hexToString(uint64_t num, char *strBufferBase, const size_t bufferSize);
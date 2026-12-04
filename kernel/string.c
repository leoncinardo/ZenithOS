
#include <stdint.h>
#include <stddef.h>
#include <include/string.h>

// For a faster to string algoritm see: https://medium.com/data-science/34-faster-integer-to-string-conversion-algorithm-c72453d25352


#ifdef memcpy
#  undef memcpy
#endif
void *memcpy(void *restrict dest, const void *restrict src, size_t n) {
    void *restrict ptr = dest;

    asm volatile(
        "rep movsb"
        : "+D" (ptr), "+S" (src), "+c" (n)
        :
        : "memory"
    );

    return dest;
}


#ifdef memset
#  undef memset
#endif
void *memset(void *s, int c, size_t n) {
    // void *ptr = start;
    // const uint64_t src = 0x0101010101010101ULL * c;
    // size_t n = len >> 3;

    // // The idea is to set 64 bit words first and then the remaining bytes if c % 8 is not 0
    // asm volatile(
    //     "rep stosq\n\t"
    //     "mov rcx, %[x]\n\t"
    //     "rep stosb"

    //     : "+D" (ptr), "+c" (n)
    //     : "a" (src), [x] "r" (len & 7)
    //     : "memory"
    // );

    // return start;
    uint8_t *p = s;

    for (size_t i = 0; i < n; i++) {
        p[i] = (uint8_t)c;
    }

    return s;
}


#ifdef memmove
#  undef memmove
#endif
void *memmove(void *dest, const void *src, size_t n) {
    uint8_t *pdest = dest;
    const uint8_t *psrc = src;

    if (pdest == psrc) return pdest;
    if ((uintptr_t)src > (uintptr_t)dest) {
        for (size_t i = 0; i < n; i++) {
            pdest[i] = psrc[i];
        }
    } else if ((uintptr_t)src < (uintptr_t)dest) {
        for (size_t i = n; i > 0; i--) {
            pdest[i-1] = psrc[i-1];
        }
    }

    return dest;
}


#ifdef memcmp
#  undef memcmp
#endif
int memcmp(const void *vl, const void *vr, size_t n) {
	const uint8_t *l = vl, *r = vr;
	for (; n && *l == *r; n--, l++, r++);
	return n ? *l - *r : 0;
}


// ---------------


size_t strlen(const char *stringPtr) {
    const char *stringBase = stringPtr;

    for (; *stringBase; stringBase++);
    return stringPtr - stringBase;
}

int strcmp(const char *l, const char *r) {
	for (; *l == *r && *l; l++, r++);
	return *(uint8_t *)l - *(uint8_t *)r;
}

char *intToString(int num, char *strBufferBase, const size_t bufferSize) {
    if (!strBufferBase || bufferSize < 2) return NULL;

    bool isNeg = 0;
    char *strPtr = strBufferBase + bufferSize - 1;
    *strPtr = '\0';

    if (!num) {
        if (bufferSize < 2) return NULL;
        *--strPtr = '0';

        return strPtr;
    }

    if (num < 0) {
        isNeg = 1;
        num = -num;
    }

    while (num && strPtr > strBufferBase) {
        *--strPtr = num % 10 + '0';
        num /= 10;
    }

    if (isNeg && strPtr > strBufferBase) *--strPtr = '-';

    return strPtr;
}

char *uintToString(uint32_t num, char *strBufferBase, const size_t bufferSize) {
    if (!strBufferBase || bufferSize < 2) return NULL;

    char *strPtr = strBufferBase + bufferSize - 1;
    *strPtr = '\0';

    if (!num) {
        if (bufferSize < 2) return NULL;
        *--strPtr = '0';

        return strPtr;
    }

    while (num && strPtr > strBufferBase) {
        *--strPtr = num % 10 + '0';
        num /= 10;
    }

    return strPtr;
}

char *hexToString(uint64_t num, char *strBufferBase, const size_t bufferSize) {
    if (!strBufferBase || bufferSize < 2) return NULL;

    static const char hexLookupChars[] = "0123456789ABCDEF";
    char *strPtr = strBufferBase + bufferSize - 1;
    *strPtr = '\0';

    if (!num) {
        if (bufferSize < 2) return NULL;
        *--strPtr = '0';

        return strPtr;
    }
    
    while (num && strPtr > strBufferBase) {
        *--strPtr = hexLookupChars[num % 16];
        num >>= 4;
    }

    return strPtr;    
}

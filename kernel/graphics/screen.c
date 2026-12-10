
#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>

#include <graphics/include/screen.h>
#include <graphics/include/print.h>
#include <graphics/include/font.h>
#include <arch/x86_64/include/specifics.h>
#include <limine/include/limineRequests.h>
#include <include/string.h>

#define NANOPRINTF_IMPLEMENTATION
#include <graphics/include/nanoprintf.h>

extern const struct fontStruct font8x16;

struct {
    struct limine_framebuffer *framebuffer;
    uint32_t *bufferPtr;
    uint32_t bpp;
    uint64_t width;
    uint64_t height;
    uint64_t pitch;
	
} bufferCtx;

struct fontStruct fontInfo;

static uint32_t textPosX = 0;
static uint32_t textPosY = 0;
static uint32_t backgroundColour, foregroundColour, accentColour;

static bool isAnsi = false;
static uint16_t ansiCode = 0;

static const uint8_t textLogo[] = "\n ░▀▀█░█▀▀░█▀█░▀█▀░▀█▀░█░█░█▀█░█▀▀\n ░▄▀░░█▀▀░█░█░░█░░░█░░█▀█░█░█░▀▀█\n ░▀▀▀░▀▀▀░▀░▀░▀▀▀░░▀░░▀░▀░▀▀▀░▀▀▀\n\n";


// https://gist.github.com/JBlond/2fea43a3049b38287e5e9cefc87b2124
static void getColourFromAnsiCode(void) {
    switch (ansiCode) {
        case 30: foregroundColour = ANSI_BLACK_COLOUR; break;
        case 31: foregroundColour = ANSI_RED_COLOUR; break;
        case 32: foregroundColour = ANSI_GREEN_COLOUR; break;
        case 33: foregroundColour = ANSI_YELLOW_COLOUR; break;
        case 34: foregroundColour = ANSI_BLUE_COLOUR; break;
        case 35: foregroundColour = ANSI_PURPLE_COLOUR; break;
        case 36: foregroundColour = ANSI_CYAN_COLOUR; break;
        case 37: foregroundColour = ANSI_WHITE_COLOUR; break;

        default: foregroundColour = DEF_TEXT_COLOUR; break;
    }
}

void screenDrawLogo(void) {
    const uint8_t *logo = textLogo;
    const uint8_t fontWidth = fontInfo.width;
    const uint8_t fontHeight = fontInfo.height;
    const uint32_t pitch = bufferCtx.pitch;
    const uint32_t width = bufferCtx.width;
    const uint32_t colour = ANSI_CYAN_COLOUR;
    
    for (size_t i = 0; logo[i]; i++) {
        const uint8_t c = logo[i];

        if (c == '\n') {
            textPosY += fontHeight;
            textPosX = 0;
            continue;

        }

        if (textPosX + fontWidth > width) {
            textPosY += fontHeight;
            textPosX = 0;
        }

        const uint8_t *glyph = fontInfo.bitmap + c * fontHeight;
        uint32_t *restrict framebufferPos = bufferCtx.bufferPtr + textPosX + textPosY * pitch;

        for (uint32_t pixelRow = 0; pixelRow < fontHeight; pixelRow++) {
             uint8_t glyphRow = glyph[pixelRow];

            for (uint32_t pixelCol = 0; pixelCol < fontWidth; pixelCol++) {
                const uint32_t mask = (glyphRow & (1 << 7)) ? UINT32_MAX : 0;

                // If pixel needs to be drawn then just put colour, otherwise set the same colour there was
                framebufferPos[pixelCol] = (mask & colour) | (framebufferPos[pixelCol] & ~mask);

                glyphRow <<= 1;
            }

            framebufferPos += pitch;
        }

        textPosX += fontWidth;
    }
}

// Nanoprintf doesn't provide a way to draw characters, we need to do it ourselves
// I don't really know what to do with the second attribute
static void drawChar(int charToDraw, [[gnu::unused]] void *context) {
    const uint8_t c = (uint8_t)charToDraw;
    const uint8_t fontWidth = fontInfo.width;
    const uint8_t fontHeight = fontInfo.height;
    const uint32_t width = bufferCtx.width;
    const uint32_t pitch = bufferCtx.pitch;

    if (c == ' ') {
        textPosX += fontWidth;
        return;
        
    } else if (c == '\n') {
        textPosY += fontHeight;
        textPosX = 0;
        return;

    } else if (c == '\t') {
        textPosX += fontWidth << 2;
        if (textPosX >= width) {
            textPosY += fontHeight;
            textPosX = 0;
            return;
        }

        return;
    
    } else if (c == '\x1b') {
        // Escape character for ANSI
        isAnsi = true;
        return;

    } else if (isAnsi) {
        if (c == '[') return;
        if (c >= '0' && c <= '9') {
            ansiCode = (c - '0') + ansiCode * 10;

            return;
        }

        if (c == 'm') getColourFromAnsiCode();

        isAnsi = false;
        ansiCode = 0;
        return;
    }

    // If we are here we need to draw the character
    if (textPosX + fontWidth > width) {
        textPosY += fontHeight;
        textPosX = 0;
    }

    const uint32_t colour = foregroundColour;
    const uint8_t *glyph = fontInfo.bitmap + charToDraw * fontHeight;
    uint32_t *restrict framebufferPos = bufferCtx.bufferPtr + textPosX + textPosY * pitch;

    for (uint32_t pixelRow = 0; pixelRow < fontHeight; pixelRow++) {
        uint8_t glyphRow = glyph[pixelRow];

        for (uint32_t pixelCol = 0; pixelCol < fontWidth; pixelCol++) {
            const uint32_t mask = (glyphRow & (1 << 7)) ? UINT32_MAX : 0;

            // If pixel needs to be drawn then just put colour, otherwise set the same colour there was
            framebufferPos[pixelCol] = (mask & colour) | (framebufferPos[pixelCol] & ~mask);

            glyphRow <<= 1;
        }

        framebufferPos += pitch;
    }

    textPosX += fontWidth;
}

int __kPrintf(const char *format, ...) {
    va_list argList;
    va_start(argList, format);

    const int status = npf_vpprintf(drawChar, NULL, format, argList);

    va_end(argList);
    return status;
}



// -- Functions to manage framebuffers --



void screenDrawRectangle(const uint32_t posX, const uint32_t posY, const uint32_t width, const uint32_t height, const uint32_t colour) {
    if (posX + width > bufferCtx.width || posY + height > bufferCtx.height) return;

    const uint64_t wordColour = ((uint64_t)colour << 32) | colour;

    for (size_t y = 0; y < height; y++) {
        uint64_t *start = (uint64_t *)(bufferCtx.bufferPtr + (posY + y) * bufferCtx.pitch + posX * bufferCtx.bpp);
        size_t words = width >> 1;

        while (words--) *start++ = wordColour;

        if (width & 1) *(uint32_t *)start = colour;
    }
}

void screenPaintBackground(const uint32_t colour) {
    const uint64_t wordColour = ((uint64_t)colour << 32) | colour;

    for (size_t y = 0; y < bufferCtx.height; y++) {
        uint64_t *start = (uint64_t *)(bufferCtx.bufferPtr + y * bufferCtx.pitch);
        size_t words = bufferCtx.width >> 1;

        while (words--) *start++ = wordColour;
    }
}

void screenInit(void) {
    if (!limineFramebufferRequest.response ||
        limineFramebufferRequest.response->framebuffer_count < 1) archHalt();

    // We want a framebuffer with 32 bpp
    for (size_t i = 0; i < limineFramebufferRequest.response->framebuffer_count; i++) {
        if (limineFramebufferRequest.response->framebuffers[i]->bpp != 32) continue;

        bufferCtx.framebuffer = limineFramebufferRequest.response->framebuffers[i];
        bufferCtx.bufferPtr = bufferCtx.framebuffer->address;
        bufferCtx.width = bufferCtx.framebuffer->width;
        bufferCtx.height = bufferCtx.framebuffer->height;
        bufferCtx.bpp = bufferCtx.framebuffer->bpp / 32;
        bufferCtx.pitch = bufferCtx.framebuffer->pitch / sizeof(uint32_t);
        
        break;
    }

    if (!bufferCtx.framebuffer) archHalt();

    fontInfo.bitmap = font8x16.bitmap;
    fontInfo.width = font8x16.width;
    fontInfo.height = font8x16.height;
    backgroundColour = DEF_BACKGROUND_COLOUR;
    foregroundColour = DEF_TEXT_COLOUR;
    accentColour = DEF_ACCENT_COLOUR;
}
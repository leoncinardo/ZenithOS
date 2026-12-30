
#pragma once

#include <stdint.h>

void screenDrawLogo(void);
void screenDrawRectangle(const uint32_t posX, const uint32_t posY, const uint32_t width, const uint32_t height, const uint32_t colour);
void screenPaintBackground(const uint32_t colour);
void screenScroll(void);
void screenInit(void);
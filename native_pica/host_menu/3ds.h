/* Minimal host shim for testing menu rasterization, not a console SDK. */
#pragma once
#include <stdint.h>
#include <stdbool.h>
enum { GFX_TOP, GFX_BOTTOM, GFX_LEFT, GFX_RIGHT };
uint8_t *gfxGetFramebuffer(int screen,int side,void *width,void *height);
void gfxFlushBuffers(void);
void gfxScreenSwapBuffers(int screen,bool stereo);
void gspWaitForVBlank(void);

void gfxSet3D(bool enable);
float osGet3DSliderState(void);
bool aptMainLoop(void);

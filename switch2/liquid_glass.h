/* SPDX-License-Identifier: ISC */
#pragma once
#include <stdbool.h>

#include <stdint.h>
const char *glassPaletteName(void);
uint32_t glassAccent(void);
void glassSetPalette(int index);
void glassPaletteLoad(void);
void glassPaletteCycle(void);
// Coordinates are the upstream menu's 1280 × 720 logical layout.
void glassBackdrop(void);
void glassHeaderFooter(void);
void glassFooter(void);
void glassDetails(void);
void glassTile(int x, int y, int width, int height, bool selected);
void glassIconRim(int x, int y, int width, int height, bool selected);
void glassDialog(int x, int y, int width, int height, int separator, bool show_progress, float progress);
void glassGridDetails(void);
void glassGridScroll(int top, int total, int visible);
void glassTabDock(int x,int y,int width,int height);
void glassDockFocus(int x,int y,int width,int height);
void glassStartHints(void);
void glassBrandMark(int x,int y,int size);

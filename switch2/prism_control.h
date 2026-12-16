/* SPDX-License-Identifier: ISC */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    PRISM_CONTROL_USB,
    PRISM_CONTROL_FTP,
    PRISM_CONTROL_FILE_MANAGER,
    PRISM_CONTROL_HOMEBREW_STORE,
    PRISM_CONTROL_STORAGE,
    PRISM_CONTROL_SYSTEM,
    PRISM_CONTROL_SETTINGS,
    PRISM_CONTROL_THEME,
    PRISM_CONTROL_COUNT,
    PRISM_CONTROL_NONE = -1
} PrismControlAction;

typedef struct { int x,y,w,h; } PrismControlRect;
typedef struct { const char *title, *subtitle; } PrismControlTile;
typedef enum { PRISM_CONTROL_TITLE, PRISM_CONTROL_LABEL, PRISM_CONTROL_NOTE } PrismControlTextStyle;

typedef struct {
    bool storage_valid;
    uint64_t total_bytes, free_bytes; /* Free means available to this process. */
    bool battery_valid, charging;
    unsigned battery_percent;
    bool temperature_valid;
    int temperature_celsius;
    const char *runtime_label; /* Existing display name, no runtime probing. */
} PrismControlInfo;

typedef struct {
    void *user;
    void (*panel)(void *,PrismControlRect);
    void (*tile)(void *,PrismControlRect,bool);
    void (*text)(void *,int,int,int,PrismControlTextStyle,const char *);
} PrismControlPaint;

PrismControlRect prismControlPanel(int offset);
PrismControlRect prismControlBounds(PrismControlAction action,int offset);
PrismControlTile prismControlTile(PrismControlAction action);
PrismControlAction prismControlHit(int x,int y,int offset);
PrismControlAction prismControlMove(PrismControlAction selected,int dx,int dy);
bool prismControlContains(PrismControlRect r,int x,int y);
/* Match only a FILE already validated by the root menu scanner. Never pass a user-entered path. */
bool prismControlMatchesInstalled(PrismControlAction action,const char *scanner_path,bool is_file);
/* Call once opening the Storage view. Read-only; no background scans or writes. */
bool prismControlProbeStorage(const char *mounted_root,PrismControlInfo *info);
/* Read-only short detail panel text; returns the bytes written excluding the terminator. */
size_t prismControlDetail(PrismControlAction action,const PrismControlInfo *info,char *out,size_t cap);
/* SDK-agnostic 1280x720 drawing callbacks. Detail pages use prismControlDetail(). */
void prismControlRender(const PrismControlPaint *paint,PrismControlAction selected,int offset);

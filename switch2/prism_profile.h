/* SPDX-License-Identifier: ISC */
#ifndef PRISM_PROFILE_H
#define PRISM_PROFILE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PRISM_APP_PATH_CAP 768
#define PRISM_APP_CAP 128
#define PRISM_CATEGORY_CAP 12
#define PRISM_CATEGORY_NAME_CAP 40

typedef enum {
    PRISM_THEME_PRISM, PRISM_THEME_OLED, PRISM_THEME_TITANIUM, PRISM_THEME_MIDNIGHT,
    PRISM_THEME_EMERALD, PRISM_THEME_AMBER, PRISM_THEME_CYBERPUNK, PRISM_THEME_ARCTIC,
    PRISM_THEME_COUNT
} PrismTheme;
typedef enum { PRISM_LAYOUT_GRID, PRISM_LAYOUT_COVER_FLOW, PRISM_LAYOUT_SHOWCASE, PRISM_LAYOUT_COMPACT_LIST,
    PRISM_LAYOUT_APP_LIBRARY, PRISM_LAYOUT_BOOKSHELF, PRISM_LAYOUT_COUNT } PrismProfileLayout;
typedef enum { PRISM_ICON_SMALL, PRISM_ICON_MEDIUM, PRISM_ICON_LARGE, PRISM_ICON_COUNT } PrismIconSize;
typedef enum {
    PRISM_SORT_NAME_ASC, PRISM_SORT_NAME_DESC, PRISM_SORT_RECENT, PRISM_SORT_FAVORITES,
    PRISM_SORT_COUNT
} PrismSort;
typedef enum {
    PRISM_PROFILE_OK, PRISM_PROFILE_MISSING, PRISM_PROFILE_CORRUPT,
    PRISM_PROFILE_UNSUPPORTED, PRISM_PROFILE_IO, PRISM_PROFILE_NO_MEMORY,
    PRISM_PROFILE_INVALID
} PrismProfileStatus;
typedef enum { PRISM_APP_FAVORITE=1, PRISM_APP_PINNED=2 } PrismAppFlags;
typedef struct { char path[PRISM_APP_PATH_CAP]; unsigned flags, category; uint64_t last_launch; } PrismApp;

typedef struct {
    PrismTheme theme;
    PrismProfileLayout layout;
    PrismIconSize icon_size;
    PrismSort sort;
    unsigned glass_opacity, glass_blur, depth, motion_speed; /* percentages 0..100 */
    uint32_t custom_accent; /* 0xRRGGBB */
    char wallpaper[PRISM_APP_PATH_CAP]; /* optional SD path; empty is built-in */
    bool music_enabled, clicks_enabled;
    unsigned music_volume, click_volume;
    char categories[PRISM_CATEGORY_CAP][PRISM_CATEGORY_NAME_CAP];
    size_t app_count;
    uint64_t launch_clock; /* ordinal, independent of clock/console time */
    PrismApp apps[PRISM_APP_CAP];
} PrismProfile;

void prism_profile_defaults(PrismProfile *p);
void prism_profile_legacy_theme(PrismProfile *p, unsigned old_index);
/* MISSING, CORRUPT, UNSUPPORTED or IO preserve the supplied profile exactly. */
PrismProfileStatus prism_profile_load(PrismProfile *p, const char *path);
/* Treat path as basename with two alternating slots: path.0 and path.1.
 * Refuses unsupported formats, keeps the newest verified bank through failed writes. */
PrismProfileStatus prism_profile_save(const PrismProfile *p, const char *path);
unsigned prism_profile_app_flags(const PrismProfile *p, const char *path);
bool prism_profile_set_app_flags(PrismProfile *p, const char *path, unsigned mask, bool enabled);
bool prism_profile_record_launch(PrismProfile *p, const char *path);
uint64_t prism_profile_last_launch(const PrismProfile *p, const char *path);
int prism_profile_compare_apps(const PrismProfile *p, const char *path_a, const char *name_a,
                              const char *path_b, const char *name_b);
/* IDs are stable 1..PRISM_CATEGORY_CAP; 0 means no category or failed creation. */
unsigned prism_profile_add_category(PrismProfile *p, const char *name);
bool prism_profile_rename_category(PrismProfile *p, unsigned id, const char *name);
bool prism_profile_remove_category(PrismProfile *p, unsigned id);
const char *prism_profile_category_name(const PrismProfile *p, unsigned id);
bool prism_profile_set_app_category(PrismProfile *p, const char *path, unsigned id);
unsigned prism_profile_app_category(const PrismProfile *p, const char *path);
#endif

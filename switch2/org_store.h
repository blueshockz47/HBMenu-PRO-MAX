/* SPDX-License-Identifier: ISC */
#pragma once
#include <stdbool.h>
#include <stdint.h>
enum { ORG_NONE, ORG_TOOLS, ORG_EMULATORS, ORG_LAUNCHERS, ORG_GAMES, ORG_MEDIA, ORG_GROUPS };
enum { ORG_LIMIT=96, ORG_PATH=640 };
typedef struct { uint8_t group; char path[ORG_PATH]; } OrgAssignment;
const char *orgName(int group);
bool orgValidPath(const char *path);
bool orgLoad(const char *base);
bool orgHidden(void);
int orgFind(const char *path);
const OrgAssignment *orgAt(int slot);
/* Both operations persist before making a change visible. */
bool orgSetHidden(const char *base,bool hide);
bool orgSetGroup(const char *base,const char *path,int group);

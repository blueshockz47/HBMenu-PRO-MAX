/* SPDX-License-Identifier: ISC */
#pragma once
#include "prism_layout.h"
#include "prism_profile.h"
#include "prism_library.h"
enum { PRISM_INPUT_UP, PRISM_INPUT_DOWN, PRISM_INPUT_LEFT, PRISM_INPUT_RIGHT, PRISM_INPUT_OK, PRISM_INPUT_BACK };
void prismUiInit(void);
void prismUiShutdown(void);
void prismUiTick(bool suspended);
const PrismProfile *prismUiProfile(void);
PrismLayout prismUiLayout(void);
bool prismUiModal(void);
void prismUiEnter(bool appearance);
void prismUiOpenApp(menu_s *m);
void prismUiCycleLayout(menu_s *m);
void prismUiCycleTheme(void);
void prismUiFind(menu_s *m);
void prismUiClose(void);
void prismUiDraw(void);
void prismUiInput(menu_s *m,int command);
void prismUiTap(menu_s *m,int x,int y);
bool prismUiAllows(const menuEntry_s *e);
int prismUiCompare(const menuEntry_s *a,const menuEntry_s *b);
bool prismUiPinned(const menuEntry_s *e);
void prismUiRecordLaunch(const menuEntry_s *e);
void prismUiAudioClick(bool confirm);
const char *prismUiQuery(void);
const char *prismUiViewLabel(void);
uint32_t prismUiAccent(const menuEntry_s *e);
void prismUiResetAccents(void);

/* SPDX-License-Identifier: ISC */
#pragma once
#include "org_store.h"
enum { ORG_UP, ORG_DOWN, ORG_ACCEPT, ORG_CANCEL };
void menuOrgInit(void);
void menuOrgSuspendForTransfer(void);
void menuOrgReturnFromTransfer(void);
void menuOrgInvalidate(void);
void menuOrgCloseView(menu_s *m);
void menuOrgToggleFolders(menu_s *m);
void menuOrgOpenPicker(menu_s *m);
bool menuOrgPickerOpen(void);
void menuOrgPickerInput(menu_s *m,int command);
void menuOrgDrawPicker(void);
void menuOrgDrawShelf(menu_s *m);
bool menuOrgShelfTap(menu_s *m,int x,int y);
void menuOrgPickerTap(menu_s *m,int x,int y);
int menuOrgActiveGroup(void);
void menuOrgTabStep(menu_s *m,int direction);
void menuOrgDrawTabs(void);
bool menuOrgOpenGroup(menu_s *m,int group);
int menuGridCount(menu_s *m);
menuEntry_s *menuGridEntry(menu_s *m,int i);

enum { START_UP, START_DOWN, START_LEFT, START_RIGHT, START_ACCEPT, START_CANCEL };
bool menuStartIsOpen(void);
void menuStartToggle(void);
void menuStartInput(menu_s *m,int command);
void menuStartTouch(menu_s *m,int x,int y);
void menuStartDraw(menu_s *m);

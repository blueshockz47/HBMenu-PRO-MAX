#!/usr/bin/env python3
"""Exercise the actual Switch 2 button and panel-opening code without Horizon."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
import os,re

root=Path(__file__).resolve().parents[1]
def extract(path,name):
    text=(root/path).read_text()
    m=re.search(r"^(?:bool|void) "+name+r"\([^\n]*\)\s*\{",text,re.M)
    assert m, name
    start=m.start()
    depth=1
    i=m.end()
    while depth:
        depth+=(text[i]=="{")-(text[i]=="}")
        i+=1
    return text[start:i]

h=r'''
#include <stdbool.h>
#include <stdint.h>
#include <stdatomic.h>
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include "switch2/glass_grid.h"
enum { HB_TRANSFER_USB=1,HB_TRANSFER_FTP=2,HB_TRANSFER_ACTIVATE,HB_TRANSFER_BACK,HB_TRANSFER_CANCEL,FTP_OFF };
enum { HBMENU_DEFAULT, HBMENU_NETLOADER_ACTIVE, HBMENU_THEME_MENU };
enum { START_CANCEL,START_ACCEPT,START_UP,START_DOWN,START_LEFT,START_RIGHT,ORG_CANCEL,ORG_ACCEPT,ORG_UP,ORG_DOWN };
enum { HidNpadButton_A=1, HidNpadButton_B=2, HidNpadButton_Y=4,HidNpadButton_X=8,HidNpadButton_Plus=16,
       HidNpadButton_Minus=32,HidNpadButton_ZL=64,HidNpadButton_ZR=128,HidNpadButton_L=256,HidNpadButton_R=512,
       HidNpadButton_StickL=1024,HidNpadButton_StickR=2048,HidNpadButton_AnyUp=4096,HidNpadButton_AnyDown=8192,
       HidNpadButton_AnyLeft=16384,HidNpadButton_AnyRight=32768,ThemeLayoutId_MenuListTiles=0 };
typedef uint64_t u64;
typedef struct {int nEntries,curEntry,gridTop;} menu_s;
typedef struct {int posEnd[1];} ThemeLayoutObject;
static struct {ThemeLayoutObject layoutObjects[1];} themeCurrent;
static int hbmenu_state,page,usb_started,g_pad,launches,ftp_activations;
static atomic_int ftp_phase;
static const char *notice;
static bool start_open,modal,picker,idle=true;
static menu_s menu;
static volatile u64 keys;
static bool held_only;
static menu_s *menuGetCurrent(void){return &menu;}
static u64 menuGetKeysDown(void){return keys;}
static bool menuTransportIdle(void){return idle;}
static void menuOrgSuspendForTransfer(void){}
static bool hbTransferShowing(void){return page!=0;}
static bool menuIsMsgBoxOpen(void){return modal;}
static bool menuIsConfirmMsgBoxOpen(void){return modal;}
static bool menuUseGlassGrid(void){return hbmenu_state==HBMENU_DEFAULT;}
static bool menuOrgPickerOpen(void){return picker;}
static bool menuStartIsOpen(void){return start_open;}
static void menuStartInput(menu_s *m,int cmd){if(cmd==START_CANCEL)start_open=false;}
static void menuStartToggle(void){start_open=!start_open;}
static void hbTransferInput(int x){if(page==HB_TRANSFER_FTP&&x==HB_TRANSFER_ACTIVATE)ftp_activations++;}
static u64 padGetButtons(int *p){return 0;}
static u64 padGetButtonsDown(int *p){return held_only?0:keys;}
static void menuOrgPickerInput(menu_s *m,int action){}
static void handleTouch(menu_s *m){}
static void glassPaletteCycle(void){}
static void menuOrgToggleFolders(menu_s *m){}
static void menuOrgOpenPicker(menu_s *m){}
static void menuOrgTabStep(menu_s *m,int x){}
static void menuHandleAButton(void){launches++;}
static void launchMenuBackTask(void){}
static void launchMenuNetloaderTask(void){}
static void menuHandleXButton(void){}
static void themeMenuStartup(void){}
static int menuGridCount(menu_s *m){return m->nEntries;}
'''
tests=r'''
int main(void){
    keys=HidNpadButton_Plus;
    held_only=true;
    assert(!menuUpdate()&&!page);
    held_only=false;
    assert(!menuUpdate()&&page==HB_TRANSFER_FTP&&!ftp_activations);
    assert(!menuUpdate()&&page==HB_TRANSFER_FTP&&!ftp_activations);
    keys=HidNpadButton_A;
    assert(!menuUpdate()&&ftp_activations==1);
    keys=HidNpadButton_Plus|HidNpadButton_A;
    page=0;start_open=true;
    assert(!menuUpdate()&&page==HB_TRANSFER_FTP&&!start_open&&!launches&&ftp_activations==1);
    keys=HidNpadButton_Plus;
    page=HB_TRANSFER_USB;
    assert(!menuUpdate()&&page==HB_TRANSFER_USB);
    page=0;idle=false;start_open=true;
    assert(!menuUpdate()&&!page&&start_open);
    idle=true;start_open=false;modal=true;
    assert(!menuUpdate()&&!page&&modal);
    modal=false;picker=true;
    assert(!menuUpdate()&&!page&&picker);
    picker=false;hbmenu_state=HBMENU_THEME_MENU;
    assert(!menuUpdate()&&!page);
    hbmenu_state=HBMENU_NETLOADER_ACTIVE;
    assert(!menuUpdate()&&!page);
    assert(!menuUpdateErrorScreen());
    keys=HidNpadButton_B;
    assert(menuUpdateErrorScreen());
    puts("PASS: Plus opens FTP without starting it or exiting; modal, NetLoader and USB guardrails hold");
}
'''
with TemporaryDirectory() as work:
    src=Path(work)/'fixture.c'
    exe=Path(work)/'fixture'
    src.write_text('\n'.join([h,extract('switch2/transfer.c','hbTransferOpen'),
        extract('common/menu.c','menuOpenFtpShortcut'),extract('nx_main/main.c','menuUpdate'),
        extract('nx_main/main.c','menuUpdateErrorScreen'),tests]))
    run(['cc','-D__SWITCH2__','-std=c11','-O1','-fsanitize=address,undefined','-fno-pie','-no-pie',
        '-I',str(root),str(src),'-o',str(exe)],check=True)
    run([str(exe)],check=True,env={**os.environ,'ASAN_OPTIONS':'detect_leaks=0'})

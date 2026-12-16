#!/usr/bin/env python3
"""Exercise the compiled v2 menuUpdate/FTP shortcut blocks using controller doubles."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
import re, os

root = Path(__file__).resolve().parents[1]
legacy = (root / "tests/ftp_shortcut_test.py").read_text()
section = re.search(r"h=r'''(.*?)'''\ntests=r'''(.*?)'''", legacy, re.S)
assert section
header, old_tests = section.groups()
header = header.replace("static bool held_only;", "static bool held_only;static u64 held;")
header = header.replace("static u64 padGetButtons(int *p){return 0;}", "static u64 padGetButtons(int *p){return held;}")
header += r'''
#include "switch2/prism_layout.h"
#include <string.h>
enum {PRISM_INPUT_BACK,PRISM_INPUT_OK,PRISM_INPUT_UP,PRISM_INPUT_DOWN,PRISM_INPUT_LEFT,PRISM_INPUT_RIGHT};
static bool refresh_busy,ui_modal;
static char launch_path[16];
static int layouts,searches,app_options,modal_action=-1,nav_clicks,theme_changes,loading=0;
static bool menuPrismFrame(void){return loading;}
static bool menuPrismInputPending(void){return refresh_busy||launch_path[0];}
static bool prismUiModal(void){return ui_modal;}
static bool menuRefreshBusy(void){return refresh_busy;}
static void prismUiTick(bool suspend){(void)suspend;}
static void prismUiInput(menu_s *m,int cmd){(void)m;modal_action=cmd;}
static void prismUiCycleTheme(void){theme_changes++;}
static void prismUiCycleLayout(menu_s *m){(void)m;layouts++;}
static void prismUiFind(menu_s *m){(void)m;searches++;}
static void prismUiOpenApp(menu_s *m){(void)m;app_options++;}
static void prismUiAudioClick(bool confirm){(void)confirm;nav_clicks++;}
static PrismLayout prismUiLayout(void){return prismLayoutBuild(PrismCompactList,100,(PrismRect){20,50,780,550});}
'''
tests = old_tests.replace("    puts(\"PASS:", r'''
    hbmenu_state=HBMENU_DEFAULT;
    keys=HidNpadButton_StickR;
    assert(!menuUpdate()&&layouts==1);
    loading=1;
    assert(!menuUpdate()&&layouts==1);
    loading=0;
    keys=HidNpadButton_Minus;
    assert(!menuUpdate()&&searches==1);
    keys=HidNpadButton_X;
    held=HidNpadButton_ZL|HidNpadButton_X;
    assert(!menuUpdate()&&app_options==1);
    held=0;
    keys=HidNpadButton_AnyDown;
    menu.nEntries=6;
    assert(!menuUpdate()&&menu.curEntry==1&&nav_clicks==1);
    ui_modal=true;keys=HidNpadButton_A;
    assert(!menuUpdate()&&modal_action==PRISM_INPUT_OK&&!launches);
    keys=HidNpadButton_Plus;
    assert(!menuUpdate()&&!page);
    ui_modal=false;
    refresh_busy=true;
    assert(!menuUpdate()&&!page);
    refresh_busy=false;
    strcpy(launch_path,"armed");
    assert(!menuUpdate()&&!page);
    launch_path[0]=0;
    assert(!menuUpdate()&&page==HB_TRANSFER_FTP&&ftp_activations==1);
    puts("PASS: Prism mappings, modal ownership, scan/launch transfer guard and list navigation");
    puts("PASS:''')

def extract(path,name):
    text=(root/path).read_text()
    m=re.search(r"^(?:bool|void) "+name+r"\([^\n]*\)\s*\{",text,re.M)
    assert m, name
    depth,i=1,m.end()
    while depth:
        depth+=(text[i]=="{")-(text[i]=="}")
        i+=1
    return text[m.start():i]
with TemporaryDirectory() as work:
    src=Path(work)/'fixture.c'
    exe=Path(work)/'fixture'
    src.write_text('\n'.join([header,extract('switch2/transfer.c','hbTransferOpen'),
        extract('common/menu.c','menuOpenFtpShortcut'),extract('nx_main/main.c','menuUpdate'),
        extract('nx_main/main.c','menuUpdateErrorScreen'),tests]))
    run(['cc','-D__SWITCH2__','-DHB_PRISM_V2','-std=c11','-O1','-fsanitize=address,undefined',
         '-fno-pie','-no-pie','-I',str(root),str(src),'-o',str(exe)],check=True)
    run([str(exe)],check=True,env={**os.environ,'ASAN_OPTIONS':'detect_leaks=0'})

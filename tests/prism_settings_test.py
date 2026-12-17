#!/usr/bin/env python3
"""Exercise the actual App Settings rows and action dispatcher on host."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
import os

ui=Path("switch2/prism_ui.c").read_text()
assert 'openPage(CATEGORIES)' not in ui and 'PRISM_VIEW_CATEGORY' not in ui
def section(begin,end):
    a=ui.index(begin)
    return ui[a:ui.index(end,a+len(begin))]
views=section("static const char *const views[]","static const char *const sorts[]")
rows=section("enum AppSetting","static const char *const app_actions[]")
logic=section("static unsigned stepPercent","static void updateSetting")
update=ui[ui.index("static void updateSetting"):]
i=update.index("    if(page==APPLICATION){")
j=update.index("    if(page==APP_ACTIONS",i)
header=r'''
#include <assert.h>
#include <stdbool.h>
#include <string.h>
enum {APPLICATION=2,PRISM_SORT_COUNT=4};
typedef int PrismSort;
typedef struct { int unused; } menu_s;
static struct { int sort; bool music_enabled,clicks_enabled; unsigned music_volume,click_volume; } profile;
static int page=APPLICATION,focus,view,find,reset_count,folder,refresh,close_calls,timing,saves;
static const char *notice;
static void prismUiFind(menu_s *m){assert(m);++find;}
static void reset(menu_s *m){assert(m);++reset_count;}
static void menuOrgToggleFolders(menu_s *m){assert(m);++folder;}
bool menuPrismRefresh(void){++refresh;return true;}
static void prismUiClose(void){++close_calls;}
static void perfOverlayToggle(void){++timing;}
static void store(void){++saves;}
'''
tests=r'''
int main(void){
    menu_s m={0};
    assert(APP_SETTING_COUNT==10&&sizeof(views)/sizeof(*views)==4);
    for(int k=0;k<APP_SETTING_COUNT;++k)assert(application[k]&&!strstr(application[k],"Categor"));
    assert(!strcmp(application[3],"Show folders")&&!strcmp(application[4],"Refresh apps"));
    focus=APP_VIEW;
    for(int k=0;k<20;++k){updateSetting(&m,1,true);assert(view==(k+1)%4);}
    updateSetting(&m,-1,false);assert(view==3&&reset_count==21);
    focus=APP_SEARCH;updateSetting(&m,1,true);assert(find==1);
    focus=APP_SORT;updateSetting(&m,1,true);assert(profile.sort==1);
    focus=APP_FOLDERS;updateSetting(&m,1,false);assert(!folder);
    updateSetting(&m,1,true);assert(folder==1);
    focus=APP_REFRESH;updateSetting(&m,1,true);assert(refresh==1&&close_calls==1);
    focus=APP_MUSIC;updateSetting(&m,1,true);assert(profile.music_enabled);
    focus=APP_MUSIC_VOLUME;updateSetting(&m,1,false);assert(profile.music_volume==10);
    focus=APP_CLICKS;updateSetting(&m,1,true);assert(profile.clicks_enabled);
    focus=APP_CLICKS_VOLUME;updateSetting(&m,1,false);assert(profile.click_volume==10);
    focus=APP_TIMING;updateSetting(&m,1,true);assert(timing==1&&close_calls==2);
    assert(saves==5&&!notice);
    return 0;
}
'''
with TemporaryDirectory() as d:
    src=Path(d)/"settings.c"
    exe=Path(d)/"settings"
    src.write_text(header+views+rows+logic+"static void updateSetting(menu_s *m,int dx,bool accept){\n"+update[i:j]+"}\n"+tests)
    run(["cc","-std=c11","-Wall","-Wextra","-Werror","-fno-pie","-no-pie",
         "-fsanitize=address,undefined",str(src),"-o",str(exe)],check=True)
    run([str(exe)],check=True,env={**os.environ,"ASAN_OPTIONS":"detect_leaks=0"})
print("App Settings ten-row dispatch, four views and no Categories filter: PASS")

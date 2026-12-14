/* SPDX-License-Identifier: ISC */
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../switch2/transfer.h"
#include "../switch2/org_store.h"
typedef struct Menu Menu;
typedef struct Entry Entry;
typedef Menu menu_s;
typedef Entry menuEntry_s;
struct Entry {int type; char name[256],path[ORG_PATH]; Entry *next; Menu *menu;};
struct Menu {int nEntries,curEntry,gridTop,slideSpeed; char dirname[128]; Entry *firstEntry;};
enum { ENTRY_TYPE_FOLDER=1,ENTRY_TYPE_FILE=2,interuimedium30=30,interuimedium20=20,interuiregular18=18,interuiregular14=14 };
static char *menuGetRootPath(void){return "sdmc:/switch";}
static bool fileExists(const char *p){struct stat st;return !stat(p,&st)&&S_ISREG(st.st_mode);}
static Entry *menuCreateEntry(int type){Entry *e=calloc(1,sizeof(*e));if(e)e->type=type;return e;}
static void menuDeleteEntry(Entry *e,bool keep){(void)keep;free(e);}
static bool menuEntryLoad(Entry *e,const char *label,bool s,bool check){(void)s;snprintf(e->name,sizeof(e->name),"%s",label);return !check||fileExists(e->path);}
static void menuCreateMsgBox(int w,int h,const char *m){(void)w;(void)h;fprintf(stderr,"%s\n",m);abort();}
static int menuScan(const char *dir){assert(!strcmp(dir,"sdmc:/switch"));return 0;}
#define MakeColor(...) (0)
#define DrawText(...) ((void)0)
static void DrawTextTruncate(int font,int x,int y,int col,const char *msg,int w,const char *suffix){(void)font;(void)x;(void)y;(void)col;(void)msg;(void)w;(void)suffix;}
static int GetTextXCoordinate(int font,int x,const char *text,char how){(void)font;(void)text;(void)how;return x;}
void glassDialog(int x,int y,int w,int h,int sep,bool p,float f){(void)x;(void)y;(void)w;(void)h;(void)sep;(void)p;(void)f;}
void glassTile(int x,int y,int w,int h,bool s){(void)x;(void)y;(void)w;(void)h;(void)s;}
void glassTabDock(int x,int y,int w,int h){(void)x;(void)y;(void)w;(void)h;}
void glassDockFocus(int x,int y,int w,int h){(void)x;(void)y;(void)w;(void)h;}
const char *glassPaletteName(void){return "Violet";}
uint32_t glassAccent(void){return 0xffebe1ff;}
void glassPaletteCycle(void){}
void glassBrandMark(int x,int y,int size){(void)x;(void)y;(void)size;}
void renderRect(int x0,int y0,int x1,int y1,uint32_t color){(void)x0;(void)y0;(void)x1;(void)y1;(void)color;}
void renderRoundQuad(int x,int y,int w,int h,float r,uint32_t c){(void)x;(void)y;(void)w;(void)h;(void)r;(void)c;}
static int opened_service;
static Menu *scan_menu;
static Menu *menuGetCurrent(void){return scan_menu;}
bool hbTransferOpen(int kind){assert(kind==HB_TRANSFER_USB||kind==HB_TRANSFER_FTP);opened_service=kind;return true;}
#define ORG_MENU_HOST_TEST 1
#include "../switch2/org_menu.c"
static void file(const char *p){FILE *f=fopen(p,"wb");assert(f&&fputs("test",f)>0&&!fclose(f));}
int main(int argc,char **argv){
    assert(argc==2&&!chdir(argv[1]));
    assert(!mkdir("sdmc:",0700)&&!mkdir("sdmc:/switch",0700)&&!mkdir("sdmc:/switch/tools",0700)&&!mkdir("sdmc:/switch/tools/nested",0700));
    assert(!mkdir("sdmc:/config",0700)&&!mkdir("sdmc:/config/nx-hbmenu",0700));
    file("sdmc:/switch/one.nro");file("sdmc:/switch/tools/nested/two.nro");file("sdmc:/switch/tools/nested/data.txt");
    assert(!symlink(".", "sdmc:/switch/loop"));
    assert(orgValidPath("sdmc:/switch/My Apps/tool.NRO"));
    assert(!orgValidPath("sdmc:/switch/../escape.nro")&&!orgValidPath("sdmc:/switch//bin.nro")&&!orgValidPath("sdmc:/other/bin.nro"));
    Entry fol={.type=ENTRY_TYPE_FOLDER,.name="tools",.path="sdmc:/switch/tools"};
    Entry app={.type=ENTRY_TYPE_FILE,.name="one",.path="sdmc:/switch/one.nro",.next=&fol};
    Menu m={.nEntries=2,.dirname="sdmc:/switch",.firstEntry=&app};
    scan_menu=&m;
    orgLoad(legacy_cfg);
    assert(orgSetGroup(legacy_cfg,"sdmc:/switch/one.nro",ORG_TOOLS));
    menuOrgInit();
    assert(orgFind("sdmc:/switch/one.nro")==ORG_TOOLS);
    assert(menuGridCount(&m)==2&&!menuGridEntry(&m,2)); // Nested fixture not recursively discovered.
    assert(!menuOrgShelfTap(&m,950,26)&&!menuOrgShelfTap(&m,450,26));
    assert(!menuOrgShelfTap(&m,START_X+6,FOOTER_BTN_Y+8)&&!menuOrgPickerOpen());
    menuStartToggle();
    menuStartTouch(&m,START_TILE_X+8,START_TILE_Y+START_TILE_DY+startOffset(0)+8);
    assert(orgHidden()&&menuGridCount(&m)==1);
    m.curEntry=0;menuOrgOpenPicker(&m);assert(menuOrgPickerOpen());
    menuOrgPickerTap(&m,400,PICK_Y+3*PICK_STEP+8);
    menuOrgPickerInput(&m,ORG_ACCEPT);
    assert(orgFind("sdmc:/switch/one.nro")==ORG_GAMES);
    assert(menuOrgShelfTap(&m,TAB_X+3*TAB_STEP+9,TAB_Y+10)&&menuOrgActiveGroup()==ORG_GAMES&&menuGridCount(&m)==1);
    menuOrgOpenPicker(&m);menuOrgPickerInput(&m,ORG_DOWN);menuOrgPickerInput(&m,ORG_ACCEPT);
    assert(!menuGridCount(&m)&&orgFind("sdmc:/switch/one.nro")==ORG_MEDIA);
    menuOrgTabStep(&m,1);assert(menuOrgActiveGroup()==ORG_MEDIA&&menuGridCount(&m)==1);
    menuOrgCloseView(&m);assert(menuGridCount(&m)==1);
    assert(orgLoad(legacy_cfg)&&orgFind("sdmc:/switch/one.nro")==ORG_TOOLS);
    assert(orgLoad(cfg)&&orgHidden()&&orgFind("sdmc:/switch/one.nro")==ORG_MEDIA);
    assert(!menuOrgShelfTap(&m,START_X-1,START_Y));
    assert(menuOrgShelfTap(&m,START_X+2,START_Y+10)&&menuStartIsOpen());
    for(int f=0;f<START_FRAMES;f++)menuStartDraw(&m);
    assert(startOffset(0)>0&&startOffset(START_FRAMES)==0);
    assert(startHit(START_TILE_X+START_TILE_W,START_TILE_Y+8,0)==-1);
    menuStartTouch(&m,START_TILE_X+8,START_TILE_Y+8);
    assert(!menuStartIsOpen()&&opened_service==HB_TRANSFER_USB);
    menuStartToggle();
    menuStartInput(&m,START_RIGHT);menuStartInput(&m,START_ACCEPT);
    assert(!menuStartIsOpen()&&opened_service==HB_TRANSFER_FTP);
    menuStartToggle();menuStartTouch(&m,1000,250);assert(!menuStartIsOpen());
    menuStartToggle();menuStartInput(&m,START_CANCEL);assert(!menuStartIsOpen());
    menuOrgSuspendForTransfer();menuOrgReturnFromTransfer();
    assert(fileExists("sdmc:/switch/one.nro")&&fileExists("sdmc:/switch/tools/nested/two.nro"));
    puts("PASS: transfer page selection, compact Start, category assignment, folder visibility, no recursive NRO discovery, and preserved SD files");
}

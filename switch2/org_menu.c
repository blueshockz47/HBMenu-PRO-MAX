/* SPDX-License-Identifier: ISC */
#ifndef ORG_MENU_HOST_TEST
#include "../common/common.h"
#endif
#include "org_menu.h"
#include "transfer.h"
#include "glass_grid.h"
#include "liquid_glass.h"
#include "start_layout.h"
#include "footer_layout.h"
#ifdef HB_PRISM_V2
#include "prism_ui.h"
#include "prism_chrome.h"
#include "prism_control.h"
#include "../common/menu-refresh.h"
#endif

static const char cfg[]="sdmc:/config/nx-hbmenu/ns2x-organize-v2";
static const char legacy_cfg[]="sdmc:/config/nx-hbmenu/ns2x-organize";
static const int tab_order[ORG_GROUPS]={ORG_NONE,ORG_EMULATORS,ORG_LAUNCHERS,
#ifdef HB_PRISM_V2
    ORG_TOOLS,ORG_GAMES,ORG_MEDIA
#else
    ORG_GAMES,ORG_MEDIA,ORG_TOOLS
#endif
};
enum { TAB_X=190, TAB_STEP=173, TAB_WIDTH=160, TAB_Y=661, TAB_HEIGHT=49,
       PICK_Y=216, PICK_STEP=47, PICK_H=40, PICK_FOOTER_Y=506 };
static menuEntry_s *stack[ORG_LIMIT];
static size_t stack_count;
static menuEntry_s **visible;
static size_t visible_cap;
static int visible_count, active_group;
static menu_s *cached_menu;
static menuEntry_s *cached_first;
static bool dirty=true, picker, start_open;
static int start_phase,start_choice;
static int choice;
static char selected_path[ORG_PATH];
static int cached_n=-1;

void menuOrgInit(void){
    if(!orgLoad(cfg))orgLoad(legacy_cfg);
}
void menuOrgInvalidate(void){dirty=true;}
int menuOrgActiveGroup(void){return active_group;}
static bool isRoot(const menu_s *m){
    size_t n=strlen(menuGetRootPath()), d=strlen(m->dirname);
    return (d==n||(d==n+1&&m->dirname[n]=='/'))&&!strncasecmp(m->dirname,menuGetRootPath(),n);
}
static void resetSelection(menu_s *m){m->curEntry=0;m->gridTop=0;m->slideSpeed=0;dirty=true;}
static void dropStack(void){
    for(size_t i=0;i<stack_count;i++)menuDeleteEntry(stack[i],false);
    stack_count=0;active_group=0;
}
void menuOrgCloseView(menu_s *m){
    start_open=false;
    if(active_group){dropStack();resetSelection(m);}
    picker=false;
}
bool menuOrgOpenGroup(menu_s *m,int group){
    if(group<1||group>=ORG_GROUPS)return false;
    dropStack();
    for(int i=0;i<ORG_LIMIT;i++){
        const OrgAssignment *a=orgAt(i);
        if(!a||a->group!=group||!fileExists(a->path))continue;
        menuEntry_s *entry=menuCreateEntry(ENTRY_TYPE_FILE);
        if(!entry)break;
        snprintf(entry->path,sizeof(entry->path),"%s",a->path);
        const char *name=strrchr(a->path,'/')+1;
        if(menuEntryLoad(entry,name,false,true)){entry->menu=m;stack[stack_count++]=entry;}
        else menuDeleteEntry(entry,false);
    }
    active_group=group;resetSelection(m);return true;
}
void menuOrgSuspendForTransfer(void){ dirty=true; }
void menuOrgReturnFromTransfer(void){
    menu_s *m=menuGetCurrent();
    int group=active_group;
    char path[PATH_MAX+1];
    snprintf(path,sizeof(path),"%s",m->dirname);
    dropStack();
    if(menuScan(path))menuScan(menuGetRootPath());
    m=menuGetCurrent();
    resetSelection(m);
    if(group)menuOrgOpenGroup(m,group);
}
#ifdef HB_PRISM_V2
static int compareVisible(const void *pa,const void *pb){
    const menuEntry_s *const *a=pa,*const *b=pb;
    return prismUiCompare(*a,*b);
}
#endif
static void prepare(menu_s *m){
    if(!dirty&&m==cached_menu&&m->firstEntry==cached_first&&m->nEntries==cached_n)return;
    #ifdef HB_PRISM_V2
    prismUiResetAccents();
#endif
    cached_menu=m;cached_first=m->firstEntry;cached_n=m->nEntries;visible_count=0;dirty=false;
    const size_t need=active_group?stack_count:(size_t)m->nEntries;
    if(visible_cap<need){
        menuEntry_s **more=realloc(visible,need*sizeof(*visible));
        if(!more){dirty=true;return;}
        visible=more;visible_cap=need;
    }
    if(active_group){
        for(size_t i=0;i<stack_count;i++){
#ifdef HB_PRISM_V2
            if(!prismUiAllows(stack[i]))continue;
#endif
            visible[visible_count++]=stack[i];
        }
#ifdef HB_PRISM_V2
        if(visible_count>1)qsort(visible,(size_t)visible_count,sizeof(*visible),compareVisible);
#endif
        return;
    }
    for(menuEntry_s *e=m->firstEntry;e;e=e->next){
        if(e->type==ENTRY_TYPE_FOLDER&&orgHidden())continue;
#ifdef HB_PRISM_V2
        if(!prismUiAllows(e))continue;
#endif
        visible[visible_count++]=e;
    }
#ifdef HB_PRISM_V2
    if(visible_count>1)qsort(visible,(size_t)visible_count,sizeof(*visible),compareVisible);
#endif
}
int menuGridCount(menu_s *m){prepare(m);return visible_count;}
menuEntry_s *menuGridEntry(menu_s *m,int i){
    prepare(m);return i>=0&&i<visible_count?visible[i]:NULL;
}
void menuOrgToggleFolders(menu_s *m){
    if(orgSetHidden(cfg,!orgHidden())){
        if(!active_group)resetSelection(m);
    }else menuCreateMsgBox(680,240,"Could not save folder visibility.");
}
void menuOrgOpenPicker(menu_s *m){
    menuEntry_s *me=menuGridEntry(m,m->curEntry);
    if(!me||me->type!=ENTRY_TYPE_FILE||!orgValidPath(me->path)){
        menuCreateMsgBox(680,240,"Select an app to organize.");
        return;
    }
    memcpy(selected_path,me->path,strlen(me->path)+1);
    int group=orgFind(selected_path);
    choice=0;
    while(choice<ORG_GROUPS-1&&tab_order[choice]!=group)choice++;
    picker=true;
}
bool menuOrgPickerOpen(void){return picker;}
void menuOrgPickerInput(menu_s *m,int command){
    if(!picker)return;
    if(command==ORG_CANCEL){picker=false;return;}
    if(command==ORG_UP){choice=(choice+ORG_GROUPS-1)%ORG_GROUPS;return;}
    if(command==ORG_DOWN){choice=(choice+1)%ORG_GROUPS;return;}
    if(command!=ORG_ACCEPT)return;
    picker=false;
    if(!orgSetGroup(cfg,selected_path,tab_order[choice])){
        menuCreateMsgBox(700,240,"Could not save the stack. Check SD space or stack capacity.");
    } else if(active_group){
        menuOrgOpenGroup(m,active_group);
    } else {
        dirty=true;
    }
}
void menuOrgPickerTap(menu_s *m,int x,int y){
    if(!picker)return;
    if(x>=368&&x<912&&y>=PICK_Y&&y<PICK_Y+ORG_GROUPS*PICK_STEP){
        int i=(y-PICK_Y)/PICK_STEP;
        if((y-PICK_Y)%PICK_STEP>=PICK_H)return;
        if(choice==i)menuOrgPickerInput(m,ORG_ACCEPT);
        else choice=i;
    }else if(x>=368&&x<912&&y>=PICK_FOOTER_Y&&y<549){
        menuOrgPickerInput(m,(x<640)?ORG_ACCEPT:ORG_CANCEL);
    }
}
void menuOrgDrawPicker(void){
    if(!picker)return;
    glassDialog(330,126,620,441,376,false,0);
    DrawText(interuimedium30,366,174,MakeColor(241,249,255,255),"Organize app");
    const char *leaf=strrchr(selected_path,'/');
    DrawTextTruncate(interuiregular18,367,201,MakeColor(179,210,231,255),leaf?leaf+1:selected_path,535,"...");
    for(int i=0;i<ORG_GROUPS;i++){
        const int y=PICK_Y+i*PICK_STEP;
        glassTile(368,y,544,PICK_H,i==choice);
        DrawText(interuimedium20,386,y+27,MakeColor(241,249,255,255),orgName(tab_order[i]));
    }
    DrawText(interuiregular18,385,532,MakeColor(179,210,231,255),"A  Save");
    DrawText(interuiregular18,743,532,MakeColor(179,210,231,255),"B  Cancel");
}
void menuOrgDrawShelf(menu_s *m){
#ifdef HB_PRISM_V2
    const PrismRect r=prismSearchBounds;
    const char *search="− Search";
    glassTile(r.x,r.y,r.w,r.h,false);
    DrawText(interuiregular14,START_X,FOOTER_BASELINE,MakeColor(219,240,251,255),"R3 Layout");
    const int x=GetTextXCoordinate(interuiregular14,r.x+r.w/2,search,'c');
    DrawPrismLabel(interuiregular14,x,FOOTER_BASELINE,MakeColor(219,240,251,255),search,r.x+r.w-6-x);
#else
    const char *label="R3  Organize";
    int x=GetTextXCoordinate(interuiregular14,START_X+START_W/2,label,'c');
    DrawText(interuiregular14,x,FOOTER_BASELINE,MakeColor(219,240,251,255),label);
#endif
    (void)m;
}
static void selectTab(menu_s *m,int group){
    if(group){
        if(active_group!=group)menuOrgOpenGroup(m,group);
    }else{
        menuOrgCloseView(m);
        if(!isRoot(m))menuScan(menuGetRootPath());
    }
}
void menuOrgTabStep(menu_s *m,int direction){
    int i=0;
    while(i<ORG_GROUPS-1&&tab_order[i]!=active_group)i++;
    selectTab(m,tab_order[(i+direction+ORG_GROUPS)%ORG_GROUPS]);
}
void menuOrgDrawTabs(void){
    glassTabDock(22,656,1236,59);
    glassDockFocus(START_X,START_Y,START_W,START_H);
#ifdef HB_PRISM_V2
    glassBrandMark(START_X+(START_W-PRISM_DOCK_LOGO_SIZE)/2,
                   START_Y+(START_H-PRISM_DOCK_LOGO_SIZE)/2,PRISM_DOCK_LOGO_SIZE);
#else
    glassBrandMark(START_X+12,START_Y+9,31);
    DrawText(interuimedium20,START_X+52,START_Y+31,MakeColor(241,249,255,255),"Start");
#endif
    for(int i=0;i<ORG_GROUPS;i++){
        int x=TAB_X+i*TAB_STEP;
        const char *title=i?orgName(tab_order[i]):"Apps";
        if(tab_order[i]==active_group)glassDockFocus(x,TAB_Y,TAB_WIDTH,TAB_HEIGHT);
        int label=GetTextXCoordinate(interuimedium20,x+TAB_WIDTH/2,title,'c');
        DrawText(interuimedium20,label,TAB_Y+31,MakeColor(241,249,255,255),title);
    }
    const int key_x[2]={163,1217};
    const char *keys[2]={"L","R"};
    for(int i=0;i<2;i++){
        renderRoundQuad(key_x[i],670,25,30,7,glassAccent());
        renderRoundQuad(key_x[i]+1,671,23,28,6,0xff262033u);
        int x=GetTextXCoordinate(interuimedium20,key_x[i]+12,keys[i],'c');
        DrawText(interuimedium20,x,692,MakeColor(255,255,255,255),keys[i]);
    }
}
bool menuOrgShelfTap(menu_s *m,int x,int y){
    if(startButtonHit(x,y)){menuStartToggle();return true;}
    if(y>=TAB_Y&&y<TAB_Y+TAB_HEIGHT){
        for(int i=0;i<ORG_GROUPS;i++){
            int left=TAB_X+i*TAB_STEP;
            if(x>=left&&x<left+TAB_WIDTH){selectTab(m,tab_order[i]);return true;}
        }
        return false;
    }
    return false;
}
bool menuStartIsOpen(void){return start_open;}
void menuStartToggle(void){
    if(start_open){start_open=false;return;}
    start_open=true;start_phase=0;start_choice=0;
}
#ifdef HB_PRISM_V2
static int prismStartOffset(void){return start_phase<12 ? 12-start_phase:0;}
static void controlPanel(void *none,PrismControlRect r){
    (void)none;
    renderRect(0,0,1280,655,0x51090604u);
    glassTabDock(r.x,r.y,r.w,r.h);
    glassBrandMark(r.x+22,r.y+15,34);
}
static void controlTile(void *none,PrismControlRect r,bool selected){
    (void)none;
    if(selected)glassDockFocus(r.x,r.y,r.w,r.h);
    else glassTile(r.x,r.y,r.w,r.h,false);
}
static void controlText(void *none,int x,int y,int w,PrismControlTextStyle style,const char *label){
    (void)none;
    const unsigned font=style==PRISM_CONTROL_LABEL?interuimedium20:interuiregular14;
    DrawPrismLabel(font,x,y,style==PRISM_CONTROL_NOTE?MakeColor(187,218,237,255):MakeColor(243,248,255,255),label,w);
}
#endif
static void startActivate(menu_s *m,int choice){
    start_open=false;
#ifdef HB_PRISM_V2
    if(menuIsMsgBoxOpen()||!menuTransportIdle()||hbTransferShowing()||menuRefreshBusy())return;
    if(choice==PRISM_CONTROL_USB||choice==PRISM_CONTROL_FTP){
        prismUiTick(true);
        if(!hbTransferOpen(choice==PRISM_CONTROL_USB?HB_TRANSFER_USB:HB_TRANSFER_FTP))
            menuCreateMsgBox(700,240,"Finish the current NetLoader session before opening another transfer panel.");
    }else if(choice==PRISM_CONTROL_THEME||choice==PRISM_CONTROL_SETTINGS){
        prismUiEnter(choice==PRISM_CONTROL_THEME);
    }else if(choice==PRISM_CONTROL_NETLOADER){
        launchMenuNetloaderTask();
    }else if(choice==PRISM_CONTROL_FILE_MANAGER){
        menuEntry_s *match=NULL;
        int n=0;
        for(menuEntry_s *e=m->firstEntry;e;e=e->next)
            if(prismControlMatchesInstalled((PrismControlAction)choice,e->path,e->type==ENTRY_TYPE_FILE)){match=e;n++;}
        if(n==1)launchMenuEntryTask(match);
        else menuCreateMsgBox(730,245,n?"Multiple matching apps. Choose one from the Apps library.":"No matching app in this folder. From Apps, install or browse to NS2xZilla under /switch.");
    }else if(choice==PRISM_CONTROL_STORAGE||choice==PRISM_CONTROL_SYSTEM){
        PrismControlInfo info={0};
        char text[512];
        if(choice==PRISM_CONTROL_STORAGE)prismControlProbeStorage("sdmc:/",&info);
        else {
            info.battery_valid=powerGetDetails(&info.battery_percent,&info.charging);
            info.temperature_valid=thermalstatusGetDetails(&info.temperature_celsius);
            info.runtime_label=appletGetOperationMode()==AppletOperationMode_Console?"Docked • Prism Glass":"Handheld • Prism Glass";
        }
        prismControlDetail((PrismControlAction)choice,&info,text,sizeof(text));
        menuCreateMsgBox(760,350,text);
    }
#else
    switch(choice){
        case 0:
        case 1:
            if(!hbTransferOpen(choice==0?HB_TRANSFER_USB:HB_TRANSFER_FTP))
                menuCreateMsgBox(700,240,"Finish the current NetLoader session before starting a transfer service.");
            break;
        case 2:menuOrgToggleFolders(m);break;
        case 3:glassPaletteCycle();break;
        default:break;
    }
#endif
}
void menuStartInput(menu_s *m,int cmd){
    if(!start_open)return;
#ifdef HB_PRISM_V2
    switch(cmd){
        case START_UP:start_choice=prismControlMove((PrismControlAction)start_choice,0,-1);break;
        case START_DOWN:start_choice=prismControlMove((PrismControlAction)start_choice,0,1);break;
        case START_LEFT:start_choice=prismControlMove((PrismControlAction)start_choice,-1,0);break;
        case START_RIGHT:start_choice=prismControlMove((PrismControlAction)start_choice,1,0);break;
        case START_ACCEPT:startActivate(m,start_choice);break;
        case START_CANCEL:start_open=false;break;
    }
#else
    switch(cmd){
        case START_UP:start_choice=startMove(start_choice,0,-1);break;
        case START_DOWN:start_choice=startMove(start_choice,0,1);break;
        case START_LEFT:start_choice=startMove(start_choice,-1,0);break;
        case START_RIGHT:start_choice=startMove(start_choice,1,0);break;
        case START_ACCEPT:startActivate(m,start_choice);break;
        case START_CANCEL:start_open=false;break;
    }
#endif
}
void menuStartTouch(menu_s *m,int x,int y){
    if(!start_open)return;
    if(startButtonHit(x,y)){start_open=false;return;}
#ifdef HB_PRISM_V2
    const int p=prismStartOffset();
    const PrismControlAction hit=prismControlHit(x,y,p);
    if(hit!=PRISM_CONTROL_NONE){startActivate(m,hit);return;}
    if(!prismControlContains(prismControlPanel(p),x,y))start_open=false;
#else
    const int offset=startOffset(start_phase);
    const int i=startHit(x,y,offset);
    if(i>=0){startActivate(m,i);return;}
    if(!startContains(x,y,START_PANEL_X,START_PANEL_Y+offset,START_PANEL_W,START_PANEL_H))
        start_open=false;
#endif
}
void menuStartDraw(menu_s *m){
    if(!start_open)return;
#ifdef HB_PRISM_V2
    (void)m;
    if(start_phase<12)start_phase+=prismUiProfile()->motion_speed?2:12;
    const PrismControlPaint paint={.panel=controlPanel,.tile=controlTile,.text=controlText};
    prismControlRender(&paint,(PrismControlAction)start_choice,prismStartOffset());
#else
    if(start_phase<START_FRAMES)++start_phase;
    int offset=startOffset(start_phase);
    const int y=START_PANEL_Y+offset;
    renderRect(0,0,1280,655,0x51090604u);
    glassTabDock(START_PANEL_X,y,START_PANEL_W,START_PANEL_H);
    glassBrandMark(48,y+19,40);
    DrawText(interuimedium30,99,y+43,MakeColor(242,246,255,255),"Start");
    DrawTextTruncate(interuiregular14,100,y+66,MakeColor(199,210,234,255),m->dirname,397,"...");
    char paletteShortcut[48];
    snprintf(paletteShortcut,sizeof(paletteShortcut),"Theme: %s",glassPaletteName());
    for(int i=0;i<START_ITEMS;i++){
        const int x=START_TILE_X+i%START_COLS*START_TILE_DX;
        const int top=START_TILE_Y+offset+i/START_COLS*START_TILE_DY;
        const char *title;
        if(i==0)title="USBDirect";
        else if(i==1)title="Zilla FTP";
        else if(i==2)title=orgHidden()?"Show folders":"Hide folders";
        else title=paletteShortcut;
        if(i==start_choice)glassDockFocus(x,top,START_TILE_W,START_TILE_H);
        else glassTile(x,top,START_TILE_W,START_TILE_H,false);
        DrawTextTruncate(interuiregular18,x+12,top+28,MakeColor(241,249,255,255),title,START_TILE_W-24,"...");
    }
#endif
}

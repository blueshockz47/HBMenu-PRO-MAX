/* SPDX-License-Identifier: ISC */
#include "../switch2/prism_control.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

typedef struct { int panels, tiles, focus, texts; } Counts;

static void paint_panel(void *user,PrismControlRect r){
    Counts *n=user;n->panels++;
    assert(r.x>=0&&r.y>=0&&r.x+r.w<=1280&&r.y+r.h<=655);
}

static void paint_tile(void *user,PrismControlRect r,bool on){
    Counts *n=user;n->tiles++;n->focus+=on;
    assert(prismControlHit(r.x,r.y,5)==(PrismControlAction)(n->tiles-1));
}

static void paint_text(void *user,int x,int y,int width,PrismControlTextStyle style,const char *label){
    Counts *n=user;n->texts++;
    assert(x>=0&&y>=0&&x+width<=1280&&y<655&&width>0);
    assert(style>=PRISM_CONTROL_LABEL&&style<=PRISM_CONTROL_NOTE);
    assert(label&&*label&&strcmp(label,"Control Center")!=0);
}

int main(void){
    for(int i=0;i<PRISM_CONTROL_COUNT;++i){
        PrismControlRect r=prismControlBounds(i,5);
        assert(prismControlHit(r.x,r.y,5)==i);
        assert(prismControlHit(r.x+r.w-1,r.y+r.h-1,5)==i);
        assert(prismControlHit(r.x+r.w,r.y,5)==PRISM_CONTROL_NONE);
        assert(prismControlHit(r.x,r.y+r.h,5)==PRISM_CONTROL_NONE);
        PrismControlTile tile=prismControlTile(i);
        assert(tile.title&&tile.subtitle);
    }
    assert(prismControlHit(INT_MIN,INT_MAX,INT_MAX)==PRISM_CONTROL_NONE);
    assert(prismControlPanel(INT_MAX).y==prismControlPanel(12).y);
    assert(prismControlPanel(INT_MIN).y==prismControlPanel(0).y);
    assert(prismControlMove(PRISM_CONTROL_USB,1,1)==PRISM_CONTROL_NETLOADER);
    assert(prismControlMove(PRISM_CONTROL_USB,-1,-1)==PRISM_CONTROL_USB);
    assert(prismControlMove(PRISM_CONTROL_THEME,INT_MAX,INT_MAX)==PRISM_CONTROL_THEME);
    assert(prismControlMove(PRISM_CONTROL_NONE,1,1)==PRISM_CONTROL_USB);
    const PrismControlRect net=prismControlBounds(PRISM_CONTROL_NETLOADER,5);
    assert(prismControlHit(net.x+net.w/2,net.y+net.h/2,5)==PRISM_CONTROL_NETLOADER);
    assert(!strcmp(prismControlTile(PRISM_CONTROL_NETLOADER).title,"NetLoader"));
    Counts counts={0};
    PrismControlPaint paint={&counts,paint_panel,paint_tile,paint_text};
    prismControlRender(&paint,PRISM_CONTROL_SYSTEM,5);
    assert(counts.panels==1&&counts.tiles==8&&counts.focus==1&&counts.texts==18);

    assert(prismControlMatchesInstalled(PRISM_CONTROL_FILE_MANAGER,"sdmc:/switch/NS2xZilla.nro",true));
    assert(prismControlMatchesInstalled(PRISM_CONTROL_FILE_MANAGER,"SDMC:/Switch/NS2xZilla-SMB5/NS2xZilla.NRO",true));
    assert(!prismControlMatchesInstalled(PRISM_CONTROL_NETLOADER,"sdmc:/switch/NS2xNasBrewStore/NS2xNasBrewStore.nro",true));
    assert(!prismControlMatchesInstalled(PRISM_CONTROL_NETLOADER,"sdmc:/switch/NS2xNasBrewStore.nro",true));
    assert(!prismControlMatchesInstalled(PRISM_CONTROL_USB,"sdmc:/switch/NS2xZilla.nro",true));
    assert(!prismControlMatchesInstalled(PRISM_CONTROL_FILE_MANAGER,"sdmc:/switch/NS2xZilla.nro",false));
    assert(!prismControlMatchesInstalled(PRISM_CONTROL_FILE_MANAGER,"sdmc:/switch/NS2xNasBrewStore.nro",true));
    assert(!prismControlMatchesInstalled(PRISM_CONTROL_NETLOADER,"sdmc:/switch/NS2xZilla.nro",true));
    assert(!prismControlMatchesInstalled(PRISM_CONTROL_FILE_MANAGER,"sdmc:/switch/NS2xZilla/not-this-app.nro",true));
    assert(!prismControlMatchesInstalled(PRISM_CONTROL_FILE_MANAGER,"sdmc:/switch/another/NS2xZilla.nro",true));
    const char *rejected[]={
        "https://example.org/NS2xZilla.nro","sdmc:/NS2xZilla.nro","sdmc:/switch/../NS2xZilla.nro",
        "sdmc:/switch//NS2xZilla.nro","sdmc:/switch/NS2xZilla/old/NS2xZilla.nro",
        "sdmc:/switch/NS2xZilla/../NS2xZilla.nro","sdmc:/switch/NS2xZilla.nro.old",
        "sdmc:","sdmc:/switch/","sdmc:/switch/NS2xZilla.nro?x=1",
        "sdmc:/switch/.NS2xZilla.nro","sdmc:/switch/NS2xZilla-SMB5/NS2xZilla",
        "sdmc:/switch/NS2xZilla\\NS2xZilla.nro","sdmc:/switch/NS2xZilla.nro:",
        "sdmc:/switch/malicious-NS2xZilla.nro",NULL
    };
    for(int i=0;rejected[i];i++)
        assert(!prismControlMatchesInstalled(PRISM_CONTROL_FILE_MANAGER,rejected[i],true));
    assert(!prismControlMatchesInstalled(PRISM_CONTROL_FILE_MANAGER,NULL,true));

    PrismControlInfo info={0};
    char details[256];
    assert(!prismControlProbeStorage(NULL,&info)&&!info.storage_valid);
    assert(!prismControlProbeStorage(".",NULL));
    assert(prismControlDetail(PRISM_CONTROL_STORAGE,&info,details,sizeof(details))>0);
    assert(strstr(details,"unavailable"));
#if !defined(_WIN32)
    assert(prismControlProbeStorage(".",&info)&&info.storage_valid);
    assert(info.total_bytes>=info.free_bytes&&info.total_bytes>0);
#endif
    info.total_bytes=UINT64_C(256)*1024*1024*1024;
    info.free_bytes=UINT64_C(128)*1024*1024*1024+UINT64_C(512)*1024*1024;
    info.storage_valid=true;
    prismControlDetail(PRISM_CONTROL_STORAGE,&info,details,sizeof(details));
    assert(strstr(details,"128.5 GiB")&&strstr(details,"256.0 GiB"));
    info.battery_valid=true;info.battery_percent=43;info.charging=true;
    info.temperature_valid=true;info.temperature_celsius=33;
    info.runtime_label="HBmenu-PRO MAX";
    prismControlDetail(PRISM_CONTROL_SYSTEM,&info,details,sizeof(details));
    assert(strstr(details,"HBmenu-PRO MAX")&&strstr(details,"43% (charging)")&&strstr(details,"33 C"));
    info.battery_percent=150;
    const size_t n=prismControlDetail(PRISM_CONTROL_SYSTEM,&info,details,sizeof(details));
    assert(strstr(details,"Unavailable")&&n==strlen(details));
    assert(prismControlDetail(PRISM_CONTROL_STORAGE,&info,details,1)==0&&details[0]==0);
    puts("Prism Control Center layout, launch discovery, device details: PASS");
    return 0;
}

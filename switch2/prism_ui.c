/* SPDX-License-Identifier: ISC */
#include "../common/common.h"
#include "prism_ui.h"
#include "prism_audio.h"
#include "liquid_glass.h"
#include "org_menu.h"
#include "glass_grid.h"
#include "perf.h"
#include <ctype.h>

static PrismProfile profile;
typedef struct { const menuEntry_s *entry; const uint8_t *pixels; uint32_t color; } PrismAccentCache;
static PrismAccentCache icon_accents[48];
static unsigned accent_slot;
void prismUiResetAccents(void){memset(icon_accents,0,sizeof(icon_accents));accent_slot=0;}
uint32_t prismUiAccent(const menuEntry_s *e){
    const uint32_t custom=profile.custom_accent;
    if(custom)return 0xff000000u|((custom&255u)<<16)|(custom&0xff00u)|((custom>>16)&255u);
    if(!e||!e->icon_gfx)return glassAccent();
    for(unsigned i=0;i<48;i++)
        if(icon_accents[i].entry==e&&icon_accents[i].pixels==e->icon_gfx)
            return icon_accents[i].color ? icon_accents[i].color : glassAccent();
    const uint32_t color=prismAccentRgb(e->icon_gfx,256,256,e->icon_mode==IMAGE_MODE_RGB24?3:4,0);
    icon_accents[accent_slot++%48]=(PrismAccentCache){e,e->icon_gfx,color};
    return color?color:glassAccent();
}
static const char settings[]="sdmc:/config/nx-hbmenu/prism-v2";
static const char legacy[]="sdmc:/config/nx-hbmenu/ns2x-glass-palette";
static char query[96], app[PRISM_APP_PATH_CAP], app_title[96];
static const char *notice;
static unsigned category;
static int view;
static int page, focus, top, search_return, search_key;
enum { APPEARANCE=1, APPLICATION, APP_ACTIONS, CATEGORIES, ASSIGN, SEARCH };
enum { ROW_Y=191, ROW_H=44, ROWS_SHOWN=8 };
static const char *const views[]={"All apps","Favorites","Pinned apps","Recently launched","Custom category"};
static const char *const sorts[]={"Name A–Z","Name Z–A","Recently launched","Favorites first"};
static const char *const sizes[]={"Small","Medium","Large"};
static const char *const appearance[]={"Theme","Layout","Icon size","Transparency","Blur","Depth","Animation speed","Custom accent","Custom wallpaper"};
static const char *const application[]={"Search","Library view","Sort","Categories","Show folders","Refresh apps","Background music","Music volume","UI sounds","UI volume","Frame timing (session)"};
static const char *const app_actions[]={"Pin app","Custom category","Built-in categories"};
static void apply(void) {
    const bool rich=profile.depth>0 && profile.glass_blur>0;
    prismGlassApply(profile.theme,(int)profile.glass_opacity,(int)profile.glass_blur,(int)profile.motion_speed,rich);
    const uint32_t custom=profile.custom_accent;
    prismGlassSetAccent(custom?(0xff000000u|((custom&255u)<<16)|(custom&0xff00u)|((custom>>16)&255u)):0);
}
static bool store(void) {
    const PrismProfileStatus result=prism_profile_save(&profile,settings);
    notice=result==PRISM_PROFILE_OK ? NULL : "Kept for this session. Could not safely save settings to the SD card.";
    return result==PRISM_PROFILE_OK;
}
static bool keyboard(const char *title,const char *initial,char *out,size_t cap) {
    SwkbdConfig k;
    if(cap<2||R_FAILED(swkbdCreate(&k,0)))return false;
    swkbdConfigMakePresetDefault(&k);
    swkbdConfigSetHeaderText(&k,title);
    swkbdConfigSetInitialText(&k,initial);
    swkbdConfigSetStringLenMax(&k,(u32)cap-1);
    const Result rc=swkbdShow(&k,out,cap);
    swkbdClose(&k);
    out[cap-1]=0;
    return R_SUCCEEDED(rc);
}
static bool loadWallpaper(const char *path) {
    if(!path[0]){prismGlassClearWallpaper();return true;}
    if(strncmp(path,"sdmc:/",6)||strstr(path,"..")||strchr(path,'\\'))return false;
    struct stat s;
    if(stat(path,&s)||!S_ISREG(s.st_mode)||s.st_size<=0||s.st_size>2*1024*1024)return false;
    FILE *f=fopen(path,"rb");
    if(!f)return false;
    const size_t size=(size_t)s.st_size;
    unsigned char *jpeg=malloc(size),*rgb=NULL;
    const bool read=jpeg&&fread(jpeg,1,size,f)==size;
    fclose(f);
    tjhandle decoder=read?tjInitDecompress():NULL;
    int w=0,h=0,chroma=0,space=0,dw=0,dh=0;
    bool ok=false;
    if(!decoder||tjDecompressHeader3(decoder,jpeg,(unsigned long)size,&w,&h,&chroma,&space)||
       w<=0||h<=0||w>4096||h>4096)goto done;
    int n=0;
    const tjscalingfactor *factors=tjGetScalingFactors(&n);
    for(int i=0;i<n;i++) {
        const int sw=TJSCALED(w,factors[i]),sh=TJSCALED(h,factors[i]);
        if(sw<=768&&sh<=432&&sw*sh>dw*dh){dw=sw;dh=sh;}
    }
    if(dw<1||dh<1)goto done;
    rgb=malloc((size_t)dw*(size_t)dh*3u);
    if(rgb&&!tjDecompress2(decoder,jpeg,(unsigned long)size,rgb,dw,0,dh,TJPF_RGB,TJFLAG_FASTDCT))
        ok=prismGlassSetWallpaperRgb(rgb,dw,dh,dw*3);
done:
    if(decoder)tjDestroy(decoder);
    free(rgb);free(jpeg);
    return ok;
}
void prismUiInit(void) {
    prism_profile_defaults(&profile);
    const PrismProfileStatus r=prism_profile_load(&profile,settings);
    if(r==PRISM_PROFILE_MISSING){
        FILE *f=fopen(legacy,"rb");
        if(f){int c=fgetc(f);if(c>='0'&&c<='3'&&fgetc(f)==EOF)prism_profile_legacy_theme(&profile,(unsigned)(c-'0'));fclose(f);}
    }else if(r!=PRISM_PROFILE_OK)notice="Prism settings could not be read. Existing files were retained.";
    apply();
    if(profile.wallpaper[0]&&!loadWallpaper(profile.wallpaper))notice="Wallpaper unavailable. Using the built-in background.";
}
void prismUiShutdown(void) {prismAudioShutdown();}
void prismUiTick(bool suspended) {
    prismGlassSetFrameTime(armTicksToNs(armGetSystemTick())/1000000u);
    prismAudioUpdate(suspended,profile.music_enabled,profile.music_volume,profile.clicks_enabled,profile.click_volume);
}
void prismUiAudioClick(bool confirm) {prismAudioClick(confirm);}
const PrismProfile *prismUiProfile(void){return &profile;}
PrismLayout prismUiLayout(void) {
    const int scale[]={85,100,122};
    return prismLayoutBuild(profile.layout,scale[profile.icon_size],(PrismRect){GRID_X,GRID_Y,815,GRID_BOTTOM-GRID_Y});
}
static void reset(menu_s *m){m->curEntry=0;m->gridTop=0;menuOrgInvalidate();}
bool prismUiModal(void){return page!=0;}
void prismUiClose(void){page=0;focus=top=0;}
static void openPage(int value){page=value;focus=top=0;notice=NULL;}
void prismUiEnter(bool appearance_page){openPage(appearance_page?APPEARANCE:APPLICATION);}
void prismUiCycleLayout(menu_s *m) {
    profile.layout=(PrismProfileLayout)((profile.layout+1)%PRISM_LAYOUT_COUNT);
    m->gridTop=0;store();prismUiAudioClick(false);
}
void prismUiCycleTheme(void) {
    profile.theme=(PrismTheme)((profile.theme+1)%PRISM_THEME_COUNT);
    apply();store();prismUiAudioClick(false);
}
void prismUiFind(menu_s *m) {
    (void)m;
    search_return=page;
    search_key=0;
    openPage(SEARCH);
}
static const char search_chars[]="abcdefghijklmnopqrstuvwxyz0123456789-_. ";
static const char *searchLabel(int i,char out[2]) {
    if(i<40){
        if(search_chars[i]==' ')return "Space";
        out[0]=search_chars[i];out[1]=0;return out;
    }
    return i==40?"Delete":i==41?"Clear":i==42?"Keyboard…":"Done";
}
static PrismRect searchBounds(int i) {
    if(i<40)return (PrismRect){246+(i%10)*79,267+(i/10)*51,73,43};
    return (PrismRect){246+(i-40)*197,488,188,47};
}
static void searchAccept(menu_s *m) {
    size_t n=strlen(query);
    if(search_key<40){
        if(n+1<sizeof(query)){query[n]=search_chars[search_key];query[n+1]=0;}
    } else if(search_key==40){
        if(n){do {--n;}while(n&&((unsigned char)query[n]&0xc0u)==0x80u);query[n]=0;}
    } else if(search_key==41)query[0]=0;
    else if(search_key==42){
        char text[sizeof(query)]={0};
        if(keyboard("Search names, authors or filenames",query,text,sizeof(text)))memcpy(query,text,sizeof(query));
        else notice="System keyboard unavailable or cancelled. The on-screen keys still work.";
    } else {openPage(search_return);return;}
    reset(m);
}
static void searchDraw(void) {
    glassDialog(222,108,836,480,0,false,0);
    glassBrandMark(247,131,31);
    DrawText(interuimedium30,288,158,MakeColor(240,249,255,255),"Find an app");
    glassTile(246,180,787,65,true);
    DrawTextTruncate(interuimedium20,265,215,MakeColor(239,247,255,255),query[0]?query:"Type to filter the library",744,"…");
    for(int i=0;i<44;i++){
        const PrismRect r=searchBounds(i);
        glassTile(r.x,r.y,r.w,r.h,search_key==i);
        char key[2];
        const char *label=searchLabel(i,key);
        const int x=GetTextXCoordinate(interuiregular18,r.x+r.w/2,label,'c');
        DrawText(interuiregular18,x,r.y+28,MakeColor(239,247,255,255),label);
    }
    DrawTextTruncate(interuiregular14,250,562,MakeColor(207,227,249,255),notice?notice:"Updates as you type  •  A Key  ·  B Back",760,"…");
}
const char *prismUiQuery(void){return query;}
const char *prismUiViewLabel(void){return views[view];}
bool prismUiPinned(const menuEntry_s *e) {
    return e&&e->type==ENTRY_TYPE_FILE&&(prism_profile_app_flags(&profile,e->path)&PRISM_APP_PINNED)!=0;
}
bool prismUiAllows(const menuEntry_s *e) {
    if(!e)return false;
    const char *leaf=strrchr(e->path,'/');
    if(!prismSearchMatches(query,e->name,e->author,leaf?leaf+1:e->path))return false;
    if(view==PRISM_VIEW_ALL)return true;
    if(e->type!=ENTRY_TYPE_FILE)return false;
    switch(view) {
        case PRISM_VIEW_FAVORITES:return e->starred;
        case PRISM_VIEW_PINNED:return prismUiPinned(e);
        case PRISM_VIEW_RECENT:return prism_profile_last_launch(&profile,e->path)>0;
        case PRISM_VIEW_CATEGORY:return category&&prism_profile_app_category(&profile,e->path)==category;
        default:return true;
    }
}
int prismUiCompare(const menuEntry_s *a,const menuEntry_s *b) {
    const bool pa=prismUiPinned(a),pb=prismUiPinned(b);
    if(pa!=pb)return pa?-1:1;
    if(view==PRISM_VIEW_RECENT||profile.sort==PRISM_SORT_RECENT){
        const uint64_t ta=prism_profile_last_launch(&profile,a->path),tb=prism_profile_last_launch(&profile,b->path);
        if(ta!=tb)return ta>tb?-1:1;
    }
    if(profile.sort==PRISM_SORT_FAVORITES&&a->starred!=b->starred)return a->starred?-1:1;
    if(a->type!=b->type&&(a->type==ENTRY_TYPE_FOLDER||b->type==ENTRY_TYPE_FOLDER))
        return a->type==ENTRY_TYPE_FOLDER?-1:1;
    return prism_profile_compare_apps(&profile,a->path,a->name,b->path,b->name);
}
void prismUiRecordLaunch(const menuEntry_s *e) {
    if(e&&e->type==ENTRY_TYPE_FILE&&prism_profile_record_launch(&profile,e->path)){store();menuOrgInvalidate();}
}
void prismUiOpenApp(menu_s *m) {
    menuEntry_s *e=menuGridEntry(m,m->curEntry);
    if(!e||e->type!=ENTRY_TYPE_FILE||strlen(e->path)>=sizeof(app)){
        menuCreateMsgBox(700,240,"Select an installed app.");return;
    }
    snprintf(app,sizeof(app),"%s",e->path);
    snprintf(app_title,sizeof(app_title),"%.92s",e->name);
    openPage(APP_ACTIONS);
}
static int countRows(void) {
    switch(page){
        case APPEARANCE:return (int)(sizeof(appearance)/sizeof(*appearance));
        case APPLICATION:return (int)(sizeof(application)/sizeof(*application));
        case APP_ACTIONS:return (int)(sizeof(app_actions)/sizeof(*app_actions));
        case CATEGORIES:case ASSIGN:return 1+PRISM_CATEGORY_CAP;
        default:return 0;
    }
}
static const char *title(void) {
    switch(page){
        case APPEARANCE:return "Appearance";
        case APPLICATION:return "Application settings";
        case APP_ACTIONS:return app_title;
        case CATEGORIES:return "Custom categories";
        case ASSIGN:return "Assign to custom category";
        default:return "";
    }
}
static const char *rowLabel(int i) {
    if(page==APPEARANCE)return appearance[i];
    if(page==APPLICATION)return application[i];
    if(page==APP_ACTIONS)return app_actions[i];
    if(!i)return page==ASSIGN?"Unassigned":"New category…";
    const char *cat=prism_profile_category_name(&profile,(unsigned)i);
    return cat?cat:"—";
}
static void rowValue(int i,char *out,size_t n) {
    const char *text="";
    int v=-1;
    if(page==APPEARANCE){
        switch(i){
            case 0:text=glassPaletteName();break;
            case 1:text=prismLayoutName(profile.layout);break;
            case 2:text=sizes[profile.icon_size];break;
            case 3:v=100-(int)profile.glass_opacity;break;
            case 4:v=(int)profile.glass_blur;break;
            case 5:v=(int)profile.depth;break;
            case 6:v=(int)profile.motion_speed;break;
            case 7:if(profile.custom_accent){snprintf(out,n,"#%06lx",(unsigned long)profile.custom_accent);return;}text="Automatic from icon";break;
            case 8:text=profile.wallpaper[0]?"Custom JPEG":"Built-in";break;
        }
    }else if(page==APPLICATION){
        switch(i){
            case 0:text=query[0]?query:"Find apps";break;
            case 1:text=view==PRISM_VIEW_CATEGORY?prism_profile_category_name(&profile,category):views[view];break;
            case 2:text=sorts[profile.sort];break;
            case 4:text=orgHidden()?"Off":"On";break;
            case 5:text="SD card";break;
            case 6:text=profile.music_enabled?"On":"Off";break;
            case 7:v=(int)profile.music_volume;break;
            case 8:text=profile.clicks_enabled?"On":"Off";break;
            case 9:v=(int)profile.click_volume;break;
            case 10:text=perfOverlayVisible()?"On":"Off";break;
        }
    }else if(page==APP_ACTIONS&&i==0)
        text=prism_profile_app_flags(&profile,app)&PRISM_APP_PINNED?"Pinned":"Not pinned";
    else if(page==CATEGORIES&&i&&prism_profile_category_name(&profile,(unsigned)i))
        text=category==(unsigned)i&&view==PRISM_VIEW_CATEGORY?"Viewing":"View";
    else if(page==ASSIGN&&prism_profile_app_category(&profile,app)==(unsigned)i)text="Current";
    if(v>=0)snprintf(out,n,"%d%%",v);else snprintf(out,n,"%s",text?text:"");
}
void prismUiDraw(void) {
    if(page==SEARCH){searchDraw();return;}
    if(!page){if(notice)DrawTextTruncate(interuiregular14,26,642,MakeColor(255,215,146,255),notice,700,"...");return;}
    glassDialog(222,108,836,480,0,false,0);
    glassBrandMark(247,131,31);
    DrawTextTruncate(interuimedium30,288,158,MakeColor(240,249,255,255),title(),700,"...");
    for(int i=top;i<top+ROWS_SHOWN&&i<countRows();i++){
        const int y=ROW_Y+(i-top)*ROW_H;
        glassTile(246,y,788,39,i==focus);
        DrawTextTruncate(interuiregular18,263,y+26,MakeColor(239,247,255,255),rowLabel(i),391,"…");
        char value[192];rowValue(i,value,sizeof(value));
        DrawTextTruncate(interuiregular18,684,y+26,MakeColor(193,219,239,255),value,329,"…");
    }
    const char *hint=notice?notice:page==CATEGORIES?"A  View / Create     ›  Rename     ‹  Remove (name confirmation)     B  Back":"A  Select     ‹ / ›  Adjust     B  Back";
    DrawTextTruncate(interuiregular14,251,565,MakeColor(215,228,246,255),hint,775,"...");
}
static unsigned stepPercent(unsigned v,int step){
    const int x=(int)v+step*10;
    return (unsigned)(x<0?0:x>100?100:x);
}
static int cycle(int v,int max,int dx){return (v+max+(dx<0?-1:1))%max;}
static void updateSetting(menu_s *m,int dx,bool accept) {
    if(page==APPEARANCE){
        switch(focus){
            case 0:profile.theme=(PrismTheme)cycle(profile.theme,PRISM_THEME_COUNT,dx);break;
            case 1:profile.layout=(PrismProfileLayout)cycle(profile.layout,PRISM_LAYOUT_COUNT,dx);m->gridTop=0;break;
            case 2:profile.icon_size=(PrismIconSize)cycle(profile.icon_size,PRISM_ICON_COUNT,dx);m->gridTop=0;break;
            case 3:{const unsigned next=stepPercent(profile.glass_opacity,-dx);if(next==profile.glass_opacity)return;profile.glass_opacity=next;}break;
            case 4:profile.glass_blur=stepPercent(profile.glass_blur,dx);break;
            case 5:profile.depth=stepPercent(profile.depth,dx);break;
            case 6:profile.motion_speed=stepPercent(profile.motion_speed,dx);break;
            case 7:{
                if(!accept)return;
                char initial[8]={0},text[9]={0};
                if(profile.custom_accent)snprintf(initial,sizeof(initial),"%06lx",(unsigned long)(profile.custom_accent&0xffffffu));
                if(!keyboard("Accent: RRGGBB, blank for automatic",initial,text,sizeof(text)))return;
                const char *hex=text[0]=='#'?text+1:text;
                bool valid=strlen(hex)==6;
                for(size_t i=0;i<strlen(hex);i++)valid&=isxdigit((unsigned char)hex[i])!=0;
                if(*hex&&!valid){notice="Use six hexadecimal digits.";return;}
                profile.custom_accent=(uint32_t)strtoul(hex,NULL,16);break;
            }
            case 8:{
                if(!accept)return;
                char path[PRISM_APP_PATH_CAP]={0};
                if(!keyboard("Wallpaper JPEG SD path (blank to reset)",profile.wallpaper,path,sizeof(path)))return;
                if(!loadWallpaper(path)){notice="Wallpaper must be a readable SD JPEG up to 2 MiB.";return;}
                snprintf(profile.wallpaper,sizeof(profile.wallpaper),"%s",path);break;
            }
            default:return;
        }
        apply();store();return;
    }
    if(page==APPLICATION){
        switch(focus){
            case 0:if(accept)prismUiFind(m);return;
            case 1: view=cycle(view,category?5:4,dx);reset(m);return;
            case 2: profile.sort=(PrismSort)cycle(profile.sort,PRISM_SORT_COUNT,dx);reset(m);break;
            case 3:if(accept)openPage(CATEGORIES);return;
            case 4:if(accept)menuOrgToggleFolders(m);return;
            case 5:if(accept){
                extern bool menuPrismRefresh(void);
                if(menuPrismRefresh()){prismUiClose();}
                else notice="Cannot refresh during another operation.";
            }return;
            case 6:profile.music_enabled=!profile.music_enabled;break;
            case 7:profile.music_volume=stepPercent(profile.music_volume,dx);break;
            case 8:profile.clicks_enabled=!profile.clicks_enabled;break;
            case 9:profile.click_volume=stepPercent(profile.click_volume,dx);break;
            case 10:if(accept){perfOverlayToggle();prismUiClose();}return;
            default:return;
        }
        store();return;
    }
    if(page==APP_ACTIONS&&accept) {
        if(focus==0) {
            const bool pinned=(prism_profile_app_flags(&profile,app)&PRISM_APP_PINNED)!=0;
            if(prism_profile_set_app_flags(&profile,app,PRISM_APP_PINNED,!pinned)){store();menuOrgInvalidate();}
            else notice="Unable to update app pin.";
        } else if(focus==1)openPage(ASSIGN);
        else {prismUiClose();menuOrgOpenPicker(m);}
        return;
    }
    if(page==ASSIGN&&accept) {
        if(prism_profile_set_app_category(&profile,app,(unsigned)focus)){store();reset(m);openPage(APP_ACTIONS);}
        else notice="Choose an existing category.";
        return;
    }
    if(page==CATEGORIES) {
        if(!focus&&accept){
            char label[PRISM_CATEGORY_NAME_CAP]={0};
            if(keyboard("New category name","",label,sizeof(label))){
                category=prism_profile_add_category(&profile,label);
                if(category){view=PRISM_VIEW_CATEGORY;store();reset(m);}
                else notice="Category is invalid, already used, or slots are full.";
            }
        }else if(focus>0){
            const char *name=prism_profile_category_name(&profile,(unsigned)focus);
            if(!name)return;
            if(accept){category=(unsigned)focus;view=PRISM_VIEW_CATEGORY;reset(m);prismUiClose();}
            else {
                char label[PRISM_CATEGORY_NAME_CAP]={0};
                if(dx>0&&keyboard("Rename custom category",name,label,sizeof(label))){
                    if(prism_profile_rename_category(&profile,(unsigned)focus,label))store();
                    else notice="Choose a unique, valid category name.";
                } else if(dx<0&&keyboard("Remove category: type its exact name","",label,sizeof(label))&&!strcmp(label,name)){
                    if(prism_profile_remove_category(&profile,(unsigned)focus)){
                        if(category==(unsigned)focus){category=0;view=PRISM_VIEW_ALL;reset(m);}
                        store();
                    }
                }
            }
        }
    }
}
void prismUiInput(menu_s *m,int cmd) {
    if(!page)return;
    if(page==SEARCH){
        if(cmd==PRISM_INPUT_BACK){openPage(search_return);return;}
        if(cmd==PRISM_INPUT_OK){searchAccept(m);prismUiAudioClick(true);return;}
        if(cmd==PRISM_INPUT_LEFT||cmd==PRISM_INPUT_RIGHT){
            const int origin=search_key>=40?40:search_key/10*10;
            const int n=origin==40?4:10;
            search_key=origin+cycle(search_key-origin,n,cmd==PRISM_INPUT_LEFT?-1:1);
        }else if(cmd==PRISM_INPUT_UP){
            search_key=search_key>=40?30+(search_key-40)*2:search_key>=10?search_key-10:40+(search_key%10)*4/10;
        }else if(cmd==PRISM_INPUT_DOWN){
            search_key=search_key>=40?(search_key-40)*2:search_key>=30?40+(search_key%10)*4/10:search_key+10;
        }
        prismUiAudioClick(false);return;
    }
    if(cmd==PRISM_INPUT_BACK){if(page==ASSIGN)openPage(APP_ACTIONS);else if(page==CATEGORIES)openPage(APPLICATION);else prismUiClose();return;}
    if(cmd==PRISM_INPUT_UP||cmd==PRISM_INPUT_DOWN) {
        focus=cycle(focus,countRows(),cmd==PRISM_INPUT_UP?-1:1);
        top=prismLayoutReveal(&(PrismLayout){.columns=1,.rows=ROWS_SHOWN},countRows(),focus,top);
        prismUiAudioClick(false);return;
    }
    prismUiAudioClick(cmd==PRISM_INPUT_OK);
    updateSetting(m,cmd==PRISM_INPUT_LEFT?-1:1,cmd==PRISM_INPUT_OK);
}
void prismUiTap(menu_s *m,int x,int y) {
    if(!page)return;
    if(page==SEARCH){
        if(x<222||x>=1058||y<108||y>=588){openPage(search_return);return;}
        for(int i=0;i<44;i++)if(prismContains(searchBounds(i),x,y)){search_key=i;searchAccept(m);prismUiAudioClick(true);break;}
        return;
    }
    if(x<222||x>=1058||y<108||y>=588){prismUiInput(m,PRISM_INPUT_BACK);return;}
    if(y>=544&&y<588){prismUiInput(m,PRISM_INPUT_BACK);return;}
    if(x>=246&&x<1034&&y>=ROW_Y&&y<ROW_Y+ROWS_SHOWN*ROW_H){
        const int r=top+(y-ROW_Y)/ROW_H;
        if(r<countRows()&&(y-ROW_Y)%ROW_H<39){focus=r;prismUiInput(m,PRISM_INPUT_OK);}
    }
}

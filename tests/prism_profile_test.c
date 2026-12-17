/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "../switch2/prism_profile.h"
#include "../switch2/prism_layout.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

static PrismProfile p,q,guard;
static unsigned checks;
#define CHECK(e) do { ++checks; assert(e); } while(0)

static void text_file(const char *path,const char *data)
{
    FILE *f=fopen(path,"wb");
    CHECK(f);
    CHECK(fputs(data,f)!=EOF);
    CHECK(fclose(f)==0);
}

int main(void)
{
    char dir[]="/tmp/prism-profile-test.XXXXXX";
    CHECK(mkdtemp(dir));
    char base[120], slots[2][125], legacy[130];
    snprintf(base,sizeof(base),"%s/prism",dir);
    for(int i=0;i<2;++i) snprintf(slots[i],sizeof(slots[i]),"%s.%c",base,(int)('0'+i));
    snprintf(legacy,sizeof(legacy),"%s/theme",dir);
    text_file(legacy,"1");
    prism_profile_defaults(&p);
    CHECK(p.theme==PRISM_THEME_ARCTIC && p.layout==PRISM_LAYOUT_GRID && p.icon_size==PRISM_ICON_MEDIUM);
    CHECK(!p.music_enabled && !p.clicks_enabled && p.music_volume==12 && p.click_volume==22);
    CHECK(prism_profile_load(&p,base)==PRISM_PROFILE_MISSING);
    CHECK(access(slots[0],F_OK)<0 && access(slots[1],F_OK)<0);

    /* Real schema-2 fixture bytes emitted by the v2.0.1 profile writer. */
    static const char *old_profiles[]={
        "HBMENU_PRISM_PROFILE 2\n"
        "serial 1\n"
        "settings 5 4 1 0 74 40 56 55 0 0 0 39 22 0\n"
        "wall 73646d633a2f7468656d65732f707269736d2e6a7067\n"
        "category 1 546f6f6c73\n"
        "app 2 1 0 73646d633a2f7377697463682f73616d706c652e6e726f\n"
        "end\n"
        "checksum 1402785832\n",
        "HBMENU_PRISM_PROFILE 2\n"
        "serial 1\n"
        "settings 5 5 1 0 74 40 56 55 0 0 0 39 22 0\n"
        "wall 73646d633a2f7468656d65732f707269736d2e6a7067\n"
        "category 1 546f6f6c73\n"
        "app 2 1 0 73646d633a2f7377697463682f73616d706c652e6e726f\n"
        "end\n"
        "checksum 2891643495\n"
    };
    for(unsigned i=0;i<sizeof(old_profiles)/sizeof(old_profiles[0]);++i){
        text_file(slots[0],old_profiles[i]);
        CHECK(prism_profile_load(&q,base)==PRISM_PROFILE_OK);
        CHECK(q.layout==PRISM_LAYOUT_GRID && q.theme==PRISM_THEME_AMBER && q.music_volume==39);
        CHECK(!strcmp(q.wallpaper,"sdmc:/themes/prism.jpg"));
        CHECK(!strcmp(prism_profile_category_name(&q,1),"Tools"));
        CHECK(prism_profile_app_flags(&q,"sdmc:/switch/sample.nro")==PRISM_APP_PINNED);
        CHECK(prism_profile_app_category(&q,"sdmc:/switch/sample.nro")==1);
        FILE *old=fopen(slots[0],"rb");
        char bytes[512]={0};
        CHECK(old && fread(bytes,1,sizeof(bytes)-1,old)==strlen(old_profiles[i]) && fclose(old)==0);
        CHECK(!strcmp(bytes,old_profiles[i])); /* Boot does not rewrite either old profile. */
        CHECK(remove(slots[0])==0);
    }
    for(unsigned i=0;i<4;++i) {
        const PrismTheme legacy_themes[]={PRISM_THEME_PRISM,PRISM_THEME_MIDNIGHT,PRISM_THEME_OLED,PRISM_THEME_AMBER};
        prism_profile_legacy_theme(&p,i); CHECK(p.theme==legacy_themes[i]);
    }
    CHECK((int)PRISM_LAYOUT_COUNT==(int)PrismLayoutModeCount && (int)PRISM_LAYOUT_COMPACT_LIST==(int)PrismCompactList && PRISM_LAYOUT_COUNT==4);
    p.theme=PRISM_THEME_CYBERPUNK; p.layout=PRISM_LAYOUT_COMPACT_LIST;
    p.icon_size=PRISM_ICON_LARGE; p.custom_accent=0x1870a3;
    strcpy(p.wallpaper,"SDMC://themes/Prism Night.png");
    p.music_enabled=true; p.clicks_enabled=true; p.music_volume=33;p.click_volume=85;
    p.glass_opacity=30;p.glass_blur=0;p.depth=60;p.motion_speed=0;
    const char *a="/switch/Rime/Tool.nro",*as="SDMC://switch/./rime/tool.NRO",*b="sdmc:/switch/Basin/Tool.nro";
    CHECK(prism_profile_set_app_flags(&p,a,PRISM_APP_FAVORITE,true));
    CHECK(prism_profile_app_flags(&p,as)==PRISM_APP_FAVORITE);
    CHECK(prism_profile_set_app_flags(&p,a,PRISM_APP_PINNED,true));
    CHECK(!prism_profile_set_app_flags(&p,a,8,true));
    CHECK(!prism_profile_record_launch(&p,"sdmc:/switch/../escape.nro"));
    CHECK(!prism_profile_record_launch(&p,"http:/switch/remote.nro"));
    CHECK(!prism_profile_record_launch(&p,"sdmc:/switch/bad\nname.nro"));
    CHECK(prism_profile_record_launch(&p,a));
    CHECK(prism_profile_record_launch(&p,b));
    CHECK(prism_profile_last_launch(&p,b)>prism_profile_last_launch(&p,as));
    p.sort=PRISM_SORT_RECENT;
    CHECK(prism_profile_compare_apps(&p,a,"Tool",b,"Tool")<0); /* Pin precedes most recent. */
    CHECK(prism_profile_set_app_flags(&p,a,PRISM_APP_PINNED,false));
    CHECK(prism_profile_compare_apps(&p,a,"Tool",b,"Tool")>0);
    p.sort=PRISM_SORT_FAVORITES;
    CHECK(prism_profile_compare_apps(&p,a,"Tool",b,"Tool")<0);
    p.sort=PRISM_SORT_NAME_ASC;
    CHECK(prism_profile_compare_apps(&p,a,"Tool",b,"Tool")>0); /* path, not display name, tiebreak. */
    CHECK(prism_profile_add_category(&p,"Tool chest")==1);
    CHECK(prism_profile_add_category(&p,"Emerald café")==2);
    CHECK(prism_profile_add_category(&p,"tool chest")==0);
    CHECK(prism_profile_set_app_category(&p,a,2) && prism_profile_app_category(&p,as)==2);
    CHECK(prism_profile_app_category(&p,b)==0);
    CHECK(prism_profile_rename_category(&p,2,"Photo tools"));
    CHECK(!prism_profile_set_app_category(&p,b,12));
    CHECK(p.app_count==2);
    CHECK(prism_profile_save(&p,base)==PRISM_PROFILE_OK);
    CHECK(access(slots[0],F_OK)==0 && access(slots[1],F_OK)<0);
    CHECK(prism_profile_load(&q,base)==PRISM_PROFILE_OK);
    CHECK(!strcmp(q.wallpaper,"sdmc:/themes/Prism Night.png"));
    CHECK(q.theme==p.theme && q.layout==p.layout && q.icon_size==p.icon_size && q.custom_accent==p.custom_accent);
    CHECK(q.glass_opacity==30 && q.glass_blur==0 && q.depth==60 && q.motion_speed==0);
    CHECK(q.music_enabled && q.clicks_enabled && q.music_volume==33 && q.click_volume==85);
    CHECK(q.app_count==2 && prism_profile_app_flags(&q,as)==PRISM_APP_FAVORITE);
    CHECK(prism_profile_last_launch(&q,b)==2 && prism_profile_app_category(&q,as)==2);
    CHECK(!strcmp(prism_profile_category_name(&q,2),"Photo tools"));
    CHECK(prism_profile_remove_category(&p,2) && prism_profile_app_category(&p,as)==0);
    CHECK(prism_profile_add_category(&p,"Other")==2);
    CHECK(prism_profile_app_category(&p,as)==0);
    CHECK(prism_profile_save(&p,base)==PRISM_PROFILE_OK);
    CHECK(prism_profile_load(&q,base)==PRISM_PROFILE_OK && !strcmp(prism_profile_category_name(&q,2),"Other"));
    /* Change one valid, in-range settings byte without truncating file: reject on checksum. */
    FILE *f=fopen(slots[1],"r+b"); CHECK(f);
    char line[256]; CHECK(fgets(line,sizeof(line),f) && fgets(line,sizeof(line),f));
    long off=ftell(f); CHECK(off>=0);
    CHECK(fseek(f,off+9,SEEK_SET)==0 && fputc('1',f)!=EOF && fclose(f)==0);
    CHECK(prism_profile_load(&q,base)==PRISM_PROFILE_OK && !strcmp(prism_profile_category_name(&q,2),"Photo tools"));
    /* Simulate interrupted write to inactive bank: older slot remains valid after failed save. */
    CHECK(remove(slots[1])==0 && mkdir(slots[1],0700)==0);
    CHECK(prism_profile_save(&p,base)==PRISM_PROFILE_IO);
    CHECK(prism_profile_load(&q,base)==PRISM_PROFILE_OK && !strcmp(prism_profile_category_name(&q,2),"Photo tools"));
    CHECK(rmdir(slots[1])==0);
    CHECK(prism_profile_save(&p,base)==PRISM_PROFILE_OK);
    guard=q;
    text_file(slots[0],"HBMENU_PRISM_PROFILE 3\n");
    CHECK(prism_profile_load(&q,base)==PRISM_PROFILE_UNSUPPORTED && !memcmp(&q,&guard,sizeof(q)));
    CHECK(prism_profile_save(&p,base)==PRISM_PROFILE_UNSUPPORTED);
    text_file(slots[0],"HBMENU_PRISM_PROFILE 2\nserial 99\n");
    text_file(slots[1],"truncated");
    CHECK(prism_profile_load(&q,base)==PRISM_PROFILE_CORRUPT && !memcmp(&q,&guard,sizeof(q)));
    CHECK(prism_profile_save(&p,base)==PRISM_PROFILE_CORRUPT);
    f=fopen(legacy,"r"); CHECK(f && fgetc(f)=='1' && fclose(f)==0);
    prism_profile_defaults(&p);
    CHECK(prism_profile_set_app_flags(&p,a,PRISM_APP_PINNED,true));
    CHECK(prism_profile_add_category(&p,"archive")==1);
    CHECK(prism_profile_set_app_category(&p,b,1));
    for(unsigned i=0;i<PRISM_APP_CAP+25;++i) {
        char c[40]; snprintf(c,sizeof(c),"/switch/Recent%u.nro",i);
        CHECK(prism_profile_record_launch(&p,c));
    }
    CHECK(p.app_count==PRISM_APP_CAP && prism_profile_app_flags(&p,as)==PRISM_APP_PINNED);
    CHECK(prism_profile_app_category(&p,b)==1);
    CHECK(prism_profile_last_launch(&p,"/switch/Recent0.nro")==0);
    p.launch_clock=UINT64_MAX; CHECK(prism_profile_record_launch(&p,b) && p.launch_clock<UINT64_MAX);
    CHECK(remove(slots[0])==0 && remove(slots[1])==0 && remove(legacy)==0 && rmdir(dir)==0);
    printf("Prism profile: %u checks passed\n",checks);
    return 0;
}

/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "prism_profile.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define APP_BITS (PRISM_APP_FAVORITE | PRISM_APP_PINNED)
#define LINE_CAP (PRISM_APP_PATH_CAP * 2 + 96)
#define MAGIC "HBMENU_PRISM_PROFILE "
#define PRISM_SETTINGS_VERSION 2U

static unsigned fold(unsigned c) { return c >= 'A' && c <= 'Z' ? c + ('a'-'A') : c; }
static int fold_cmp(const char *a, const char *b)
{
    while (*a && fold((unsigned char)*a)==fold((unsigned char)*b)) { ++a; ++b; }
    return (int)fold((unsigned char)*a)-(int)fold((unsigned char)*b);
}

/* FAT SD identity: remove redundant separators / '.', reject '..', normalize root spelling.
   Preserve stored component case to avoid changing spelling intended by the user. */
static bool normalize(const char *input, char out[PRISM_APP_PATH_CAP])
{
    if (!input) return false;
    size_t n = 0;
    if (*input != '/') {
        if (strlen(input) < 6 || fold(input[0])!='s' || fold(input[1])!='d' ||
            fold(input[2])!='m' || fold(input[3])!='c' || input[4]!=':' || input[5]!='/') return false;
        input += 5;
    }
    memcpy(out, "sdmc:", 5);
    n = 5;
    while (*input) {
        while (*input=='/') ++input;
        if (!*input) break;
        const char *start=input;
        while (*input && *input!='/') {
            unsigned c = (unsigned char)*input;
            if (c<32 || c==127 || c=='\\' || c==':') return false;
            ++input;
        }
        size_t len=(size_t)(input-start);
        if (len==1 && start[0]=='.') continue;
        if (len==2 && start[0]=='.' && start[1]=='.') return false;
        if (n+1+len>=PRISM_APP_PATH_CAP) return false;
        out[n++]='/';
        memcpy(out+n,start,len); n+=len;
    }
    out[n]='\0';
    return n>5;
}

void prism_profile_defaults(PrismProfile *p)
{
    if (!p) return;
    memset(p,0,sizeof(*p));
    p->theme=PRISM_THEME_ARCTIC; p->layout=PRISM_LAYOUT_GRID; p->icon_size=PRISM_ICON_MEDIUM;
    p->glass_opacity=74; p->glass_blur=40; p->depth=56; p->motion_speed=55;
    p->custom_accent=0; p->music_volume=12; p->click_volume=22;
}
void prism_profile_legacy_theme(PrismProfile *p, unsigned old_index)
{
    static const PrismTheme theme[] = { PRISM_THEME_PRISM, PRISM_THEME_MIDNIGHT, PRISM_THEME_OLED, PRISM_THEME_AMBER };
    if (p && old_index<sizeof(theme)/sizeof(theme[0])) p->theme=theme[old_index];
}
static size_t lookup(const PrismProfile *p,const char *normalized)
{
    for(size_t i=0;i<p->app_count;++i) {
        if(!fold_cmp(normalized,p->apps[i].path)) return i;
    }
    return p->app_count;
}
static size_t find(const PrismProfile *p,const char *path)
{
    char normalized[PRISM_APP_PATH_CAP];
    return normalize(path,normalized) ? lookup(p,normalized) : p->app_count;
}
static size_t make_entry(PrismProfile *p,const char *normalized)
{
    size_t i=lookup(p,normalized);
    if(i<p->app_count) return i;
    if(p->app_count<PRISM_APP_CAP) ++p->app_count;
    else {
        /* Recent-only entries may be evicted; don't displace favorites or pins. */
        for(size_t j=0;j<p->app_count;++j)
            if(!p->apps[j].flags && !p->apps[j].category && (i==p->app_count || p->apps[j].last_launch<p->apps[i].last_launch)) i=j;
        if(i==p->app_count) return i;
    }
    memset(&p->apps[i],0,sizeof(p->apps[i]));
    memcpy(p->apps[i].path,normalized,strlen(normalized)+1);
    return i;
}
unsigned prism_profile_app_flags(const PrismProfile *p,const char *path)
{
    if (!p) return 0;
    size_t i=find(p,path);
    return i<p->app_count ? p->apps[i].flags : 0;
}
uint64_t prism_profile_last_launch(const PrismProfile *p,const char *path)
{
    if (!p) return 0;
    size_t i=find(p,path);
    return i<p->app_count ? p->apps[i].last_launch : 0;
}
bool prism_profile_set_app_flags(PrismProfile *p,const char *path,unsigned mask,bool enabled)
{
    char normalized[PRISM_APP_PATH_CAP];
    if(!p || !mask || (mask & ~APP_BITS) || !normalize(path,normalized)) return false;
    size_t i=enabled ? make_entry(p,normalized) : lookup(p,normalized);
    if(i==p->app_count) return !enabled;
    if(enabled) p->apps[i].flags |= mask;
    else {
        p->apps[i].flags &= ~mask;
        if(!p->apps[i].flags && !p->apps[i].category && !p->apps[i].last_launch) {
            --p->app_count;
            if(i<p->app_count) p->apps[i]=p->apps[p->app_count];
            memset(&p->apps[p->app_count],0,sizeof(p->apps[0]));
        }
    }
    return true;
}
bool prism_profile_record_launch(PrismProfile *p,const char *path)
{
    char normalized[PRISM_APP_PATH_CAP];
    if(!p || !normalize(path,normalized)) return false;
    size_t i=make_entry(p,normalized);
    if(i==p->app_count) return false;
    if(p->launch_clock==UINT64_MAX) {
        /* Preserve order across an exhausted version counter. */
        uint64_t ranks[PRISM_APP_CAP]={0};
        for(size_t a=0;a<p->app_count;++a) if(p->apps[a].last_launch) {
            ranks[a]=1;
            for(size_t b=0;b<p->app_count;++b)
                if(p->apps[b].last_launch && p->apps[b].last_launch<p->apps[a].last_launch) ++ranks[a];
        }
        for(size_t a=0;a<p->app_count;++a) p->apps[a].last_launch=ranks[a];
        p->launch_clock=p->app_count;
    }
    p->apps[i].last_launch=++p->launch_clock;
    return true;
}

int prism_profile_compare_apps(const PrismProfile *p,const char *pa,const char *na,const char *pb,const char *nb)
{
    const unsigned fa=prism_profile_app_flags(p,pa),fb=prism_profile_app_flags(p,pb);
    if((fa & PRISM_APP_PINNED)!=(fb & PRISM_APP_PINNED)) return (fa & PRISM_APP_PINNED) ? -1 : 1;
    if(p && p->sort==PRISM_SORT_FAVORITES && (fa&PRISM_APP_FAVORITE)!=(fb&PRISM_APP_FAVORITE))
        return (fa&PRISM_APP_FAVORITE) ? -1 : 1;
    if(p && p->sort==PRISM_SORT_RECENT) {
        uint64_t a=prism_profile_last_launch(p,pa), b=prism_profile_last_launch(p,pb);
        if(a!=b) return a>b ? -1 : 1;
    }
    int order=fold_cmp(na?na:"",nb?nb:"");
    if(order) return p && p->sort==PRISM_SORT_NAME_DESC ? -order : order;
    char a[PRISM_APP_PATH_CAP],b[PRISM_APP_PATH_CAP];
    const char *ka=normalize(pa,a) ? a : (pa?pa:"");
    const char *kb=normalize(pb,b) ? b : (pb?pb:"");
    order=fold_cmp(ka,kb);
    return order ? order : strcmp(ka,kb);
}

static bool valid_name(const char *s)
{
    if(!s || !*s || strlen(s)>=PRISM_CATEGORY_NAME_CAP) return false;
    bool visible=false;
    for (;*s;++s) {
        if((unsigned char)*s<32 || *s==127) return false;
        if(*s!=' ') visible=true;
    }
    return visible;
}
const char *prism_profile_category_name(const PrismProfile *p,unsigned id)
{
    return p && id && id<=PRISM_CATEGORY_CAP ? p->categories[id-1] : "";
}
bool prism_profile_rename_category(PrismProfile *p,unsigned id,const char *name)
{
    if(!p || !id || id>PRISM_CATEGORY_CAP || !valid_name(name)) return false;
    for(unsigned i=1;i<=PRISM_CATEGORY_CAP;++i)
        if(i!=id && !fold_cmp(p->categories[i-1],name)) return false;
    memmove(p->categories[id-1],name,strlen(name)+1);
    return true;
}
unsigned prism_profile_add_category(PrismProfile *p,const char *name)
{
    if(!p) return 0;
    for(unsigned i=1;i<=PRISM_CATEGORY_CAP;++i)
        if(!p->categories[i-1][0]) return prism_profile_rename_category(p,i,name) ? i : 0;
    return 0;
}
bool prism_profile_remove_category(PrismProfile *p,unsigned id)
{
    if(!*prism_profile_category_name(p,id)) return false;
    p->categories[id-1][0]='\0';
    for(size_t i=0;i<p->app_count;++i) {
        if(p->apps[i].category==id) p->apps[i].category=0;
        if(!p->apps[i].category && !p->apps[i].flags && !p->apps[i].last_launch) {
            --p->app_count;
            if(i<p->app_count) p->apps[i]=p->apps[p->app_count];
            memset(&p->apps[p->app_count],0,sizeof(p->apps[0]));
            --i;
        }
    }
    return true;
}
unsigned prism_profile_app_category(const PrismProfile *p,const char *path)
{
    if(!p) return 0;
    size_t i=find(p,path);
    return i<p->app_count ? p->apps[i].category : 0;
}
bool prism_profile_set_app_category(PrismProfile *p,const char *path,unsigned id)
{
    char normalized[PRISM_APP_PATH_CAP];
    if(!p || (id && !*prism_profile_category_name(p,id)) || !normalize(path,normalized)) return false;
    size_t i=id ? make_entry(p,normalized) : lookup(p,normalized);
    if(i==p->app_count) return id==0;
    p->apps[i].category=id;
    if(!id && !p->apps[i].flags && !p->apps[i].last_launch) {
        --p->app_count;
        if(i<p->app_count) p->apps[i]=p->apps[p->app_count];
        memset(&p->apps[p->app_count],0,sizeof(p->apps[0]));
    }
    return true;
}

/* ASCII envelope and hex text fields keep literal tabs, delimiters, and locale out of parsing. */
static bool integer(const char *s,uint64_t limit,uint64_t *v)
{
    if(!*s) return false;
    uint64_t n=0;
    for(;*s;++s) {
        const unsigned d=(unsigned char)*s-'0';
        if(d>9 || d>limit || n>(limit-d)/10) return false;
        n=n*10+d;
    }
    *v=n;
    return true;
}
static int nibble(unsigned c)
{
    c=fold(c);
    return c>='0' && c<='9' ? (int)c-'0' : c>='a' && c<='f' ? (int)c-'a'+10 : -1;
}
static bool unhex(const char *s,char *d,size_t cap)
{
    size_t n=strlen(s);
    if(n%2 || n/2>=cap) return false;
    for(size_t i=0;i<n;i+=2) {
        int a=nibble((unsigned char)s[i]),b=nibble((unsigned char)s[i+1]);
        if(a<0 || b<0 || (!a && !b)) return false;
        d[i/2]=(char)(a*16+b);
    }
    d[n/2]='\0';
    return true;
}
static bool write_hex(FILE *f,const char *s)
{
    const char digits[]="0123456789abcdef";
    for(;*s;++s) {
        unsigned c=(unsigned char)*s;
        if(fputc(digits[c>>4],f)==EOF || fputc(digits[c&15],f)==EOF) return false;
    }
    return fputc('\n',f)!=EOF;
}
static char *split(char *s)
{
    char *end=strchr(s,' ');
    if(!end) return NULL;
    *end='\0';
    return end+1;
}
static bool valid_values(const PrismProfile *p)
{
    return (unsigned)p->theme<PRISM_THEME_COUNT && (unsigned)p->layout<PRISM_LAYOUT_COUNT &&
        (unsigned)p->icon_size<PRISM_ICON_COUNT && (unsigned)p->sort<PRISM_SORT_COUNT &&
        p->glass_opacity<=100 && p->glass_blur<=100 && p->depth<=100 && p->motion_speed<=100 &&
        p->music_volume<=100 && p->click_volume<=100 && p->custom_accent<=0xffffff &&
        p->app_count<=PRISM_APP_CAP;
}
static bool parse_settings(char *s, PrismProfile *p)
{
    /* Schema 2 encoded App Library and Bookshelf as 4 and 5. Accept them
     * so old profiles keep all other settings, then show Glass Grid. */
    static const uint64_t limit[]={PRISM_THEME_COUNT-1,5,PRISM_ICON_COUNT-1,PRISM_SORT_COUNT-1,
        100,100,100,100,0xffffff,1,1,100,100,UINT64_MAX};
    uint64_t a[sizeof(limit)/sizeof(limit[0])];
    for(size_t i=0;i<sizeof(a)/sizeof(a[0]);++i) {
        char *rest=split(s);
        if((rest!=NULL)!=(i+1<sizeof(a)/sizeof(a[0])) || !integer(s,limit[i],&a[i])) return false;
        s=rest;
    }
    p->theme=(PrismTheme)a[0]; p->layout=a[1]<PRISM_LAYOUT_COUNT?(PrismProfileLayout)a[1]:PRISM_LAYOUT_GRID; p->icon_size=(PrismIconSize)a[2];
    p->sort=(PrismSort)a[3]; p->glass_opacity=(unsigned)a[4]; p->glass_blur=(unsigned)a[5];
    p->depth=(unsigned)a[6]; p->motion_speed=(unsigned)a[7]; p->custom_accent=(uint32_t)a[8];
    p->music_enabled=a[9]!=0; p->clicks_enabled=a[10]!=0;
    p->music_volume=(unsigned)a[11]; p->click_volume=(unsigned)a[12]; p->launch_clock=a[13];
    return true;
}
/* Returns 1 for a complete line, 0 at EOF, and -1 for a malformed/oversized line. */
static int get_line(FILE *f,char line[LINE_CAP])
{
    size_t pos=0;
    int c;
    while((c=fgetc(f))!=EOF && c!='\n') {
        if(!c || pos+1>=LINE_CAP) return -1;
        line[pos++]=(char)c;
    }
    if(c==EOF) return pos ? -1 : 0;
    line[pos]='\0';
    return 1;
}
/* Accidental corruption detection only; not an authentication mechanism. */
static uint32_t hash_byte(uint32_t hash,unsigned byte)
{
    return (hash ^ byte)*UINT32_C(16777619);
}
static uint32_t hash_line(uint32_t hash,const char *s)
{
    while(*s) hash=hash_byte(hash,(unsigned char)*s++);
    return hash_byte(hash,'\n');
}
static PrismProfileStatus read_profile(PrismProfile *p,const char *path,uint64_t *serial)
{
    FILE *f=fopen(path,"rb");
    if(!f) return errno==ENOENT ? PRISM_PROFILE_MISSING : PRISM_PROFILE_IO;
    PrismProfileStatus result=PRISM_PROFILE_CORRUPT;
    char line[LINE_CAP];
    uint64_t version;
    bool settings=false,wallpaper=false,done=false;
    if(get_line(f,line)!=1 || strncmp(line,MAGIC,sizeof(MAGIC)-1) ||
       !integer(line+sizeof(MAGIC)-1,UINT64_MAX,&version)) goto end;
    if(version!=PRISM_SETTINGS_VERSION) { result=PRISM_PROFILE_UNSUPPORTED; goto end; }
    uint32_t hash=hash_line(UINT32_C(2166136261),line);
    if(get_line(f,line)!=1 || strncmp(line,"serial ",7) ||
       !integer(line+7,UINT64_MAX,serial) || !*serial) goto end;
    hash=hash_line(hash,line);
    while(get_line(f,line)==1) {
        hash=hash_line(hash,line);
        char *rest=split(line);
        if(!strcmp(line,"end") && !rest) { done=true; break; }
        if(!rest) goto end;
        if(!strcmp(line,"settings") && !settings) {
            if(!parse_settings(rest,p)) goto end;
            settings=true;
        } else if(!strcmp(line,"wall") && !wallpaper) {
            char raw[PRISM_APP_PATH_CAP];
            if(!unhex(rest,raw,sizeof(raw)) || (*raw && !normalize(raw,p->wallpaper))) goto end;
            wallpaper=true;
        } else if(!strcmp(line,"category")) {
            char *name=split(rest);
            uint64_t id;
            char label[PRISM_CATEGORY_NAME_CAP];
            if(!name || !integer(rest,PRISM_CATEGORY_CAP,&id) || !id ||
               p->categories[id-1][0] || !unhex(name,label,sizeof(label)) ||
               !prism_profile_rename_category(p,(unsigned)id,label)) goto end;
        } else if(!strcmp(line,"app")) {
            char *category=split(rest);
            char *stamp=category?split(category):NULL;
            char *path_hex=stamp?split(stamp):NULL;
            uint64_t flags,id,last;
            char raw[PRISM_APP_PATH_CAP],normalized[PRISM_APP_PATH_CAP];
            if(!path_hex || !settings || !integer(rest,APP_BITS,&flags) ||
               !integer(category,PRISM_CATEGORY_CAP,&id) || !integer(stamp,p->launch_clock,&last) ||
               (!flags && !id && !last) || (id && !p->categories[id-1][0]) ||
               !unhex(path_hex,raw,sizeof(raw)) || !normalize(raw,normalized) ||
               p->app_count==PRISM_APP_CAP || lookup(p,normalized)!=p->app_count) goto end;
            size_t i=p->app_count++;
            memcpy(p->apps[i].path,normalized,strlen(normalized)+1);
            p->apps[i].flags=(unsigned)flags; p->apps[i].category=(unsigned)id; p->apps[i].last_launch=last;
        } else goto end;
    }
    uint64_t expected;
    if(done && settings && wallpaper && get_line(f,line)==1 && !strncmp(line,"checksum ",9) &&
       integer(line+9,UINT32_MAX,&expected) && expected==hash && fgetc(f)==EOF) result=PRISM_PROFILE_OK;
end:
    if(ferror(f)) result=PRISM_PROFILE_IO;
    if(fclose(f)) result=PRISM_PROFILE_IO;
    return result;
}
/* Bank files live beside the old non-v2 configuration. libnx rename need not
 * overwrite FAT entries and a failed write cannot damage the other bank. */
static char *bank_path(const char *base)
{
    size_t n=strnlen(base,4097);
    if(!n || n>4096) return NULL;
    char *p=malloc(n+3);
    if(p) { memcpy(p,base,n); memcpy(p+n,".0",3); }
    return p;
}
static PrismProfileStatus select_bank(PrismProfile *a,PrismProfile *b,char *name,uint64_t *serial,int *bank)
{
    size_t end=strlen(name)-1;
    uint64_t sa=0,sb=0;
    prism_profile_defaults(a);
    prism_profile_defaults(b);
    name[end]='0'; PrismProfileStatus ra=read_profile(a,name,&sa);
    name[end]='1'; PrismProfileStatus rb=read_profile(b,name,&sb);
    name[end]='0';
    if(ra==PRISM_PROFILE_UNSUPPORTED || rb==PRISM_PROFILE_UNSUPPORTED) return PRISM_PROFILE_UNSUPPORTED;
    if(ra==PRISM_PROFILE_OK && (rb!=PRISM_PROFILE_OK || sa>=sb)) { *serial=sa;*bank=0;return PRISM_PROFILE_OK; }
    if(rb==PRISM_PROFILE_OK) { *serial=sb;*bank=1;return PRISM_PROFILE_OK; }
    if(ra==PRISM_PROFILE_IO || rb==PRISM_PROFILE_IO) return PRISM_PROFILE_IO;
    if(ra==PRISM_PROFILE_CORRUPT || rb==PRISM_PROFILE_CORRUPT) return PRISM_PROFILE_CORRUPT;
    return PRISM_PROFILE_MISSING;
}
PrismProfileStatus prism_profile_load(PrismProfile *p,const char *path)
{
    if(!p || !path || !*path) return PRISM_PROFILE_INVALID;
    char *name=bank_path(path);
    PrismProfile *candidate=malloc(2*sizeof(*candidate));
    if(!name || !candidate) { free(name);free(candidate);return PRISM_PROFILE_NO_MEMORY; }
    int winner=0;
    uint64_t serial=0;
    PrismProfileStatus status=select_bank(candidate,candidate+1,name,&serial,&winner);
    if(status==PRISM_PROFILE_OK) *p=candidate[winner];
    free(candidate);free(name);
    return status;
}
static bool write_profile(const PrismProfile *p,FILE *f,uint64_t serial)
{
    if(fprintf(f,MAGIC "%u\nserial %" PRIu64 "\nsettings %u %u %u %u %u %u %u %u %" PRIu32
        " %u %u %u %u %" PRIu64 "\nwall ",
        PRISM_SETTINGS_VERSION,serial,(unsigned)p->theme,(unsigned)p->layout,(unsigned)p->icon_size,(unsigned)p->sort,
        p->glass_opacity,p->glass_blur,p->depth,p->motion_speed,p->custom_accent,
        (unsigned)p->music_enabled,(unsigned)p->clicks_enabled,p->music_volume,p->click_volume,p->launch_clock)<0 ||
        !write_hex(f,p->wallpaper)) return false;
    for(unsigned i=0;i<PRISM_CATEGORY_CAP;++i) if(p->categories[i][0])
        if(fprintf(f,"category %u ",i+1)<0 || !write_hex(f,p->categories[i])) return false;
    for(size_t i=0;i<p->app_count;++i) {
        const PrismApp *app=&p->apps[i];
        if(fprintf(f,"app %u %u %" PRIu64 " ",app->flags,app->category,app->last_launch)<0 ||
           !write_hex(f,app->path)) return false;
    }
    if(fputs("end\n",f)==EOF || fflush(f)!=0 || fseek(f,0,SEEK_SET)!=0) return false;
    uint32_t hash=UINT32_C(2166136261);
    int c;
    while((c=fgetc(f))!=EOF) hash=hash_byte(hash,(unsigned)c);
    if(ferror(f) || fseek(f,0,SEEK_END)!=0) return false;
    return fprintf(f,"checksum %" PRIu32 "\n",hash)>=0;
}

PrismProfileStatus prism_profile_save(const PrismProfile *p,const char *path)
{
    if(!p || !path || !*path || !valid_values(p)) return PRISM_PROFILE_INVALID;
    char normalized[PRISM_APP_PATH_CAP];
    if(!memchr(p->wallpaper,0,sizeof(p->wallpaper)) || (*p->wallpaper && !normalize(p->wallpaper,normalized)))
        return PRISM_PROFILE_INVALID;
    for(unsigned i=0;i<PRISM_CATEGORY_CAP;++i)
        if(!memchr(p->categories[i],0,PRISM_CATEGORY_NAME_CAP)) return PRISM_PROFILE_INVALID;
    for(size_t i=0;i<p->app_count;++i)
        if(!memchr(p->apps[i].path,0,PRISM_APP_PATH_CAP)) return PRISM_PROFILE_INVALID;

    char *name=bank_path(path);
    PrismProfile *candidate=malloc(2*sizeof(*candidate));
    if(!name || !candidate) { free(name);free(candidate);return PRISM_PROFILE_NO_MEMORY; }
    int winner=-1;
    uint64_t serial=0;
    PrismProfileStatus status=select_bank(candidate,candidate+1,name,&serial,&winner);
    if(status!=PRISM_PROFILE_OK && status!=PRISM_PROFILE_MISSING) goto out;
    status=PRISM_PROFILE_INVALID;
    if(serial==UINT64_MAX) goto out;

    /* Validate in-memory records before opening either bank. */
    prism_profile_defaults(candidate);
    for(unsigned i=0;i<PRISM_CATEGORY_CAP;++i)
        if(p->categories[i][0] && !prism_profile_rename_category(candidate,i+1,p->categories[i])) goto out;
    for(size_t i=0;i<p->app_count;++i) {
        const PrismApp *app=&p->apps[i];
        if(!normalize(app->path,normalized) || (app->flags & ~APP_BITS) ||
           (app->category && !*prism_profile_category_name(candidate,app->category)) ||
           (!app->flags && !app->last_launch && !app->category) ||
           app->last_launch>p->launch_clock || lookup(candidate,normalized)!=candidate->app_count) goto out;
        make_entry(candidate,normalized);
    }
    name[strlen(name)-1] = winner==0 ? '1' : '0';
    status=PRISM_PROFILE_IO;
    FILE *f=fopen(name,"w+b");
    if(!f) goto out;
    bool ok=write_profile(p,f,serial+1);
    if(fflush(f)!=0) ok=false;
    if(ok && fsync(fileno(f))!=0) ok=false;
    if(fclose(f)!=0) ok=false;
    if(ok) {
        uint64_t written=0;
        prism_profile_defaults(candidate);
        if(read_profile(candidate,name,&written)==PRISM_PROFILE_OK && written==serial+1) status=PRISM_PROFILE_OK;
    }
out:
    free(name);free(candidate);
    return status;
}

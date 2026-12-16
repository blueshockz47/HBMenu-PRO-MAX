/* SPDX-License-Identifier: ISC */
#include "prism_control.h"
#include <stdio.h>
#include <string.h>
#if !defined(_WIN32)
#include <sys/statvfs.h>
#endif

static const PrismControlTile tiles[PRISM_CONTROL_COUNT] = {
    {"USBDirect","Local USB transfer"}, {"Zilla FTP","Trusted local network"},
    {"File Manager","Open installed NS2xZilla"}, {"Homebrew Store","Open installed store"},
    {"Storage","microSD capacity"}, {"System","Battery and temperature"},
    {"App Settings","Manage browser preferences"}, {"Appearance","Change glass palette"}
};

static bool valid(PrismControlAction a) { return a>=0 && a<PRISM_CONTROL_COUNT; }

static int visual_offset(int offset) {
    return offset<0 ? 0 : (offset>12 ? 12 : offset);
}

PrismControlRect prismControlPanel(int offset) {
    return (PrismControlRect){25,252+visual_offset(offset),558,393};
}

PrismControlRect prismControlBounds(PrismControlAction a,int offset) {
    if(!valid(a)) return (PrismControlRect){0,0,0,0};
    return (PrismControlRect){49+(a%2)*260,330+visual_offset(offset)+(a/2)*67,251,59};
}

PrismControlTile prismControlTile(PrismControlAction a) {
    return valid(a) ? tiles[a] : (PrismControlTile){NULL,NULL};
}

bool prismControlContains(PrismControlRect r,int x,int y) {
    /* Use 64-bit differences so pathological inputs never overflow. */
    int64_t dx=(int64_t)x-r.x, dy=(int64_t)y-r.y;
    return dx>=0 && dy>=0 && dx<r.w && dy<r.h;
}

PrismControlAction prismControlHit(int x,int y,int offset) {
    for(int i=0;i<PRISM_CONTROL_COUNT;++i)
        if(prismControlContains(prismControlBounds(i,offset),x,y))return (PrismControlAction)i;
    return PRISM_CONTROL_NONE;
}

PrismControlAction prismControlMove(PrismControlAction a,int dx,int dy) {
    if(!valid(a)) return PRISM_CONTROL_USB;
    int col=a%2+(dx>0)-(dx<0),row=a/2+(dy>0)-(dy<0);
    if(col<0) col=0; else if(col>1) col=1;
    if(row<0) row=0; else if(row>3) row=3;
    return (PrismControlAction)(row*2+col);
}

static unsigned char lower_ascii(unsigned char c) {
    return c>='A'&&c<='Z' ? (unsigned char)(c-'A'+'a') : c;
}

static bool same_ascii(const char *a,size_t na,const char *b,size_t nb) {
    if(na!=nb)return false;
    for(size_t i=0;i<na;++i)
        if(lower_ascii((unsigned char)a[i])!=lower_ascii((unsigned char)b[i]))return false;
    return true;
}

static bool safe_segment(const char *s,size_t n) {
    if(!n || n>127 || s[0]=='.') return false;
    for(size_t i=0;i<n;++i){
        unsigned char c=(unsigned char)s[i];
        if(!((c>='0'&&c<='9')||(c>='A'&&c<='Z')||(c>='a'&&c<='z')||c=='-'||c=='_'||c=='.'||c==' '))return false;
    }
    return true;
}

static size_t canonical_stem(PrismControlAction a,const char *s,size_t n) {
    static const char *const zilla[]={"ns2xzilla","ns2xzilla smb","ns2xzilla-smb"};
    static const char *const store[]={"ns2xnasbrewstore","ns2xnasbrewstore-release"};
    const char *const *names=a==PRISM_CONTROL_FILE_MANAGER?zilla:store;
    size_t count=a==PRISM_CONTROL_FILE_MANAGER?sizeof(zilla)/sizeof(*zilla):sizeof(store)/sizeof(*store);
    for(size_t i=0;i<count;++i){
        size_t len=strlen(names[i]);
        if(same_ascii(s,n,names[i],len))return len;
        /* Known published Zilla variant e.g. NS2xZilla-SMB5. No broad name matching. */
        if(a==PRISM_CONTROL_FILE_MANAGER && i!=0 && n==len+1 && s[len]>='1'&&s[len]<='9' &&
           same_ascii(s,len,names[i],len))return len;
    }
    return 0;
}

bool prismControlMatchesInstalled(PrismControlAction a,const char *path,bool is_file) {
    if(!is_file || !path || (a!=PRISM_CONTROL_FILE_MANAGER && a!=PRISM_CONTROL_HOMEBREW_STORE)) return false;
    static const char root[]="sdmc:/switch/";
    for(size_t i=0;i<sizeof(root)-1;++i){
        if(!path[i] || lower_ascii((unsigned char)path[i])!=(unsigned char)root[i])return false;
    }
    const char *first=path+sizeof(root)-1;
    const char *slash=strchr(first,'/');
    const char *leaf=slash?slash+1:first;
    size_t len=strlen(leaf);
    if(!safe_segment(leaf,len)||len<=4||!same_ascii(leaf+len-4,4,".nro",4) ||
       !canonical_stem(a,leaf,len-4)) return false;
    if(!slash)return true;
    size_t first_len=(size_t)(slash-first);
    /* Restrict to direct app folders emitted by the existing root scanner. */
    return safe_segment(first,first_len) && canonical_stem(a,first,first_len)!=0;
}

#if !defined(_WIN32)
static uint64_t capacity_bytes(uint64_t blocks,uint64_t block_size) {
    if(block_size && blocks>UINT64_MAX/block_size)return UINT64_MAX;
    return blocks*block_size;
}
#endif

bool prismControlProbeStorage(const char *root,PrismControlInfo *info) {
    if(!info)return false;
    info->storage_valid=false;
    info->total_bytes=info->free_bytes=0;
#if !defined(_WIN32)
    struct statvfs vfs={0};
    if(!root || !*root || statvfs(root,&vfs)!=0)return false;
    uint64_t size=vfs.f_frsize?vfs.f_frsize:vfs.f_bsize;
    if(!size || !vfs.f_blocks)return false;
    info->total_bytes=capacity_bytes(vfs.f_blocks,size);
    info->free_bytes=capacity_bytes(vfs.f_bavail,size);
    if(info->free_bytes>info->total_bytes) info->free_bytes=info->total_bytes;
    info->storage_valid=true;
#else
    (void)root;
#endif
    return info->storage_valid;
}

static void format_bytes(uint64_t bytes,char *out,size_t cap) {
    static const char *const units[]={"B","KiB","MiB","GiB","TiB","PiB","EiB"};
    unsigned u=0;
    uint64_t scale=1;
    while(u<6 && bytes/scale>=1024){ ++u; scale*=1024; }
    unsigned long long major=(unsigned long long)(bytes/scale);
    if(!u)snprintf(out,cap,"%llu %s",major,units[u]);
    else {
        unsigned long long tenth=(unsigned long long)(((bytes%scale)*10)/scale);
        snprintf(out,cap,"%llu.%llu %s",major,tenth,units[u]);
    }
}

size_t prismControlDetail(PrismControlAction a,const PrismControlInfo *data,char *out,size_t cap) {
    if(!out || !cap)return 0;
    out[0]=0;
    if(a==PRISM_CONTROL_STORAGE){
        if(!data || !data->storage_valid) snprintf(out,cap,"microSD capacity unavailable.");
        else{
            char free[32],total[32];
            format_bytes(data->free_bytes,free,sizeof(free));
            format_bytes(data->total_bytes,total,sizeof(total));
            snprintf(out,cap,"microSD storage\nAvailable: %s\nCapacity: %s",free,total);
        }
    }else if(a==PRISM_CONTROL_SYSTEM){
        char battery[48]="Unavailable",temperature[32]="Unavailable";
        if(data && data->battery_valid && data->battery_percent<=100)
            snprintf(battery,sizeof(battery),"%u%%%s",data->battery_percent,data->charging?" (charging)":"");
        if(data && data->temperature_valid)
            snprintf(temperature,sizeof(temperature),"%d C",data->temperature_celsius);
        const char *runtime=data && data->runtime_label && *data->runtime_label?data->runtime_label:"HBMenu";
        snprintf(out,cap,"%.64s\nBattery: %s\nTemperature: %s",runtime,battery,temperature);
    }
    return strlen(out);
}

void prismControlRender(const PrismControlPaint *p,PrismControlAction selected,int offset) {
    if(!p||!p->panel||!p->tile||!p->text)return;
    PrismControlRect r=prismControlPanel(offset);
    p->panel(p->user,r);
    p->text(p->user,r.x+25,r.y+38,r.w-50,PRISM_CONTROL_TITLE,"Control Center");
    p->text(p->user,r.x+25,r.y+61,r.w-50,PRISM_CONTROL_NOTE,"Transfer, installed apps and device information");
    for(int i=0;i<PRISM_CONTROL_COUNT;++i){
        PrismControlRect b=prismControlBounds(i,offset);
        p->tile(p->user,b,i==(int)selected);
        p->text(p->user,b.x+12,b.y+24,b.w-24,PRISM_CONTROL_LABEL,tiles[i].title);
        p->text(p->user,b.x+12,b.y+46,b.w-24,PRISM_CONTROL_NOTE,tiles[i].subtitle);
    }
    p->text(p->user,r.x+25,r.y+r.h-17,r.w-50,PRISM_CONTROL_NOTE,"A Select  /  B Close");
}

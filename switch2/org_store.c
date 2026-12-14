/* SPDX-License-Identifier: ISC */
#include "org_store.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

typedef struct {
    uint32_t version, serial, hide;
    OrgAssignment assignments[ORG_LIMIT];
    uint32_t checksum;
} OrgState;
static OrgState current,next;
static int bank=-1;
const char *orgName(int group){
    static const char *names[]={"Unstacked","Tools","Emulators","Launchers","Games","Media"};
    return group>=0&&group<ORG_GROUPS?names[group]:names[0];
}
bool orgValidPath(const char *p){
    if(!p||strnlen(p,ORG_PATH)>=ORG_PATH||strncmp(p,"sdmc:/switch/",13))return false;
    const char *q=p+13;size_t len=strlen(q);
    if(len<5||strcasecmp(q+len-4,".nro"))return false;
    while(*q){
        const char *e=strchr(q,'/');
        size_t n=e?(size_t)(e-q):strlen(q);
        if(n==0||n>255||q[0]=='.')return false;
        for(size_t i=0;i<n;i++){
            unsigned char c=q[i];
            if(c<32||c==127||c=='\\'||c==':'||c=='*'||c=='?'||c=='<'||c=='>'||c=='|'||c=='"')return false;
        }
        if(!e)break;
        q=e+1;if(!*q)return false;
    }
    return true;
}
static uint32_t checksum(const OrgState *s){
    const unsigned char *p=(const unsigned char *)s;
    uint32_t v=2166136261u;
    for(size_t i=0;i<offsetof(OrgState,checksum);i++)v=(v^p[i])*16777619u;
    return v;
}
static bool fileName(char *out,size_t cap,const char *base,int i){
    int n=snprintf(out,cap,"%s.%d",base,i);
    return n>0&&(size_t)n<cap;
}
bool orgLoad(const char *base){
    memset(&current,0,sizeof(current));bank=-1;
    for(int i=0;i<2;i++){
        char path[800];
        if(!fileName(path,sizeof(path),base,i))continue;
        FILE *f=fopen(path,"rb");if(!f)continue;
        bool ok=fread(&next,sizeof(next),1,f)==1&&fgetc(f)==EOF&&!ferror(f);
        fclose(f);
        if(!ok||next.version!=1||next.hide>1||next.checksum!=checksum(&next)||
           (bank>=0&&(int32_t)(next.serial-current.serial)<=0))continue;
        for(int j=0;j<ORG_LIMIT;j++){
            const OrgAssignment *a=&next.assignments[j];
            if(a->group && (a->group>=ORG_GROUPS||!memchr(a->path,0,sizeof(a->path))||
                            !orgValidPath(a->path))){ok=false;break;}
        }
        if(ok){current=next;bank=i;}
    }
    return bank>=0;
}
bool orgHidden(void){return current.hide!=0;}
const OrgAssignment *orgAt(int slot){
    if(slot<0||slot>=ORG_LIMIT||!current.assignments[slot].group)return NULL;
    return &current.assignments[slot];
}
int orgFind(const char *p){
    for(int i=0;i<ORG_LIMIT;i++){
        const OrgAssignment *a=orgAt(i);
        if(a&&!strcasecmp(a->path,p))return a->group;
    }
    return ORG_NONE;
}
static bool save(const char *base){
    int idx=bank==0?1:0;
    char path[800];
    if(!fileName(path,sizeof(path),base,idx))return false;
    FILE *f=fopen(path,"wb");if(!f)return false;
    next.version=1;next.serial=current.serial+1;next.checksum=checksum(&next);
    bool ok=fwrite(&next,sizeof(next),1,f)==1&&!fflush(f)&&!fsync(fileno(f));
    if(fclose(f))ok=false;
    if(!ok){unlink(path);return false;}
    current=next;bank=idx;return true;
}
bool orgSetHidden(const char *base,bool hide){
    if(orgHidden()==hide)return true;
    next=current;next.hide=hide;return save(base);
}
bool orgSetGroup(const char *base,const char *p,int group){
    if(!orgValidPath(p)||group<0||group>=ORG_GROUPS)return false;
    int found=-1,empty=-1;
    for(int i=0;i<ORG_LIMIT;i++){
        const OrgAssignment *a=orgAt(i);
        if(!a){if(empty<0)empty=i;}
        else if(!strcasecmp(a->path,p)){found=i;break;}
    }
    if(found<0&&group==ORG_NONE)return true;
    if(found<0&&empty<0)return false;
    int i=found>=0?found:empty;
    next=current;
    OrgAssignment *a=&next.assignments[i];
    memset(a,0,sizeof(*a));
    if(group){a->group=(uint8_t)group;strcpy(a->path,p);}
    return save(base);
}

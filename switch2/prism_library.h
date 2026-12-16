/* SPDX-License-Identifier: ISC */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { PRISM_VIEW_ALL, PRISM_VIEW_FAVORITES, PRISM_VIEW_PINNED, PRISM_VIEW_RECENT, PRISM_VIEW_CATEGORY };
static inline unsigned prismFoldAscii(unsigned c) {
    return c>='A'&&c<='Z' ? c+('a'-'A') : c;
}
/* Each non-empty space-delimited term must occur in a visible metadata field.
 * Non-ASCII UTF-8 bytes compare literally; no locale or heap work. */
static inline bool prismContainsTerm(const char *text, const char *term, size_t n) {
    if(!text)return false;
    for(const unsigned char *t=(const unsigned char*)text;*t;t++){
        size_t i=0;
        while(i<n && t[i] && prismFoldAscii(t[i])==prismFoldAscii((unsigned char)term[i]))i++;
        if(i==n)return true;
    }
    return false;
}
static inline bool prismSearchMatches(const char *query,const char *name,const char *author,const char *leaf) {
    for(const char *q=query; q&&*q;) {
        while(*q==' '||*q=='\t')q++;
        const char *start=q;
        while(*q&&*q!=' '&&*q!='\t')q++;
        const size_t n=(size_t)(q-start);
        if(n && !prismContainsTerm(name,start,n) && !prismContainsTerm(author,start,n) && !prismContainsTerm(leaf,start,n))return false;
    }
    return true;
}
static inline uint32_t prismAccentRgb(const uint8_t *rgb,int w,int h,int channels,uint32_t fallback) {
    if(!rgb||w<8||h<8||w>1024||h>1024||(channels!=3&&channels!=4))return fallback;
    unsigned votes[6]={0}, sum[6][3]={{0}};
    for(int row=0; row<8; row++)for(int col=0; col<8; col++){
        const int x=(2*col+1)*w/16,y=(2*row+1)*h/16;
        const uint8_t *p=rgb+((size_t)y*(size_t)w+(size_t)x)*(size_t)channels;
        int r=p[0],g=p[1],b=p[2];
        int max=r>g?(r>b?r:b):(g>b?g:b), min=r<g?(r<b?r:b):(g<b?g:b);
        const int c=max-min;
        if(c<25||max<75||(channels==4&&p[3]<180))continue;
        int bucket=max==r?(g>=b?0:5):max==g?(b>=r?2:1):(r>=g?4:3);
        votes[bucket]+=(unsigned)c;
        for(int i=0;i<3;i++)sum[bucket][i]+=(unsigned)c*p[i];
    }
    int winner=0;
    for(int i=1;i<6;i++)if(votes[i]>votes[winner])winner=i;
    if(!votes[winner])return fallback;
    uint32_t result=0xff000000u;
    for(unsigned i=0;i<3;i++){
        const unsigned c=sum[winner][i]/votes[winner];
        result|=(c+(255-c)*29/100)<<(8u*i);
    }
    return result;
}

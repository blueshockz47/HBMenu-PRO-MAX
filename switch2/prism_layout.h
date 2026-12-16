/* SPDX-License-Identifier: ISC */
#ifndef HBMENU_PRISM_LAYOUT_H
#define HBMENU_PRISM_LAYOUT_H

/* Pure geometry. All coordinates are logical pixels; viewport scaling and hit
 * tests use these same rectangles. No framebuffers, fonts or menu globals. */
#include <stdbool.h>

typedef enum {
    PrismGlassGrid = 0, PrismCoverFlow, PrismShowcase, PrismCompactList,
    PrismAppLibrary, PrismBookshelf, PrismLayoutModeCount
} PrismLayoutMode;
typedef struct { int x,y,w,h; } PrismRect;
typedef struct {
    PrismRect area;
    PrismLayoutMode mode;
    int columns,rows,gap,font;
    bool covers;
} PrismLayout;
typedef struct { PrismRect slot,glass,icon,title; } PrismCell;

static inline int prismMin(int a,int b) { return a < b ? a : b; }
static inline int prismMax(int a,int b) { return a > b ? a : b; }
static inline int prismClamp(int a,int lo,int hi) { return prismMin(prismMax(a,lo),hi); }
static inline bool prismContains(PrismRect r,int x,int y) {
    return x >= r.x && y >= r.y && x-r.x < r.w && y-r.y < r.h;
}
static inline PrismLayout prismLayoutBuild(int mode,int scale,PrismRect area) {
    static const int preferred_w[] = {148,160,282,398,111,125};
    static const int preferred_h[] = {122,248,206,49,94,134};
    static const int max_columns[] = {6,6,3,1,7,7};
    static const int max_rows[] = {6,1,2,12,7,5};
    PrismLayout out={0};
    mode=prismClamp(mode,0,PrismLayoutModeCount-1);
    /* 100 is the handheld baseline. No enlargement of the logical canvas. */
    scale=prismClamp(scale,80,140);
    area.w=prismMax(area.w,1);
    area.h=prismMax(area.h,1);
    out.area=area;
    out.mode=(PrismLayoutMode)mode;
    out.gap=prismClamp(9*scale/100,6,15);
    out.font=prismClamp(16*scale/100,13,22);
    out.columns=prismClamp((area.w+out.gap)/(preferred_w[mode]*scale/100+out.gap),1,max_columns[mode]);
    out.rows=prismClamp((area.h+out.gap)/(preferred_h[mode]*scale/100+out.gap),1,max_rows[mode]);
    out.covers=mode==PrismCoverFlow || mode==PrismShowcase || mode==PrismBookshelf;
    return out;
}
static inline PrismCell prismLayoutCell(const PrismLayout *p,int row,int column,bool selected) {
    PrismCell out={0};
    if (!p || row<0 || row>=p->rows || column<0 || column>=p->columns) return out;
    /* Partition first, then inset internal gaps only. This avoids accumulating
     * per-cell rounding errors at the right/bottom and keeps hit regions stable. */
    const int x0=p->area.w*column/p->columns;
    const int y0=p->area.h*row/p->rows;
    const int x1=p->area.w*(column+1)/p->columns;
    const int y1=p->area.h*(row+1)/p->rows;
    out.slot=(PrismRect){p->area.x+x0,p->area.y+y0,x1-x0,y1-y0};
    const int spacing=prismMin(p->gap,prismMin(out.slot.w-1,out.slot.h-1));
    out.glass=(PrismRect){out.slot.x+spacing/2,out.slot.y+spacing/2,
        out.slot.w-spacing,out.slot.h-spacing};
    if(p->mode==PrismCoverFlow) {
        const int height=prismMax(1,prismMin(out.glass.h,295));
        out.glass.y+=(out.glass.h-height)/2;
        out.glass.h=height;
        const int lift=prismMin(18,out.glass.h/9);
        if (!selected) {
            const int indent=prismMin(9,out.glass.w/12);
            out.glass.x+=indent;
            out.glass.w-=indent*2;
            out.glass.y+=lift;
            out.glass.h-=lift*2;
        }
    }
    const PrismRect g=out.glass;
    const int pad=prismMin(prismMax(spacing,5),prismMin(g.w/8,g.h/8));
    const int label_h=prismMin(p->font+6,prismMax(g.h/4,1));
    if(p->mode==PrismCompactList) {
        const int wh=prismMax(1,prismMin(g.h-2*pad,g.w/4));
        out.icon=(PrismRect){g.x+pad,g.y+(g.h-wh)/2,wh,wh};
        const int title_x=g.x+prismMin(g.w-1,2*pad+wh);
        out.title=(PrismRect){title_x,g.y+(g.h-label_h)/2,
            prismMax(g.x+g.w-pad-title_x,1),label_h};
    } else {
        const int lead=prismMax(1,g.h-label_h-3*pad);
        const int wh=prismMax(1,prismMin(lead,g.w-2*pad));
        out.icon=(PrismRect){g.x+(g.w-wh)/2,g.y+pad+(lead-wh)/2,wh,wh};
        out.title=(PrismRect){g.x+pad,g.y+g.h-pad-label_h,g.w-2*pad,label_h};
    }
    return out;
}
static inline const char *prismLayoutName(int mode) {
    static const char *const names[]={"Glass Grid","Cover Flow","Showcase","Compact List","App Library","Bookshelf"};
    return names[prismClamp(mode,0,PrismLayoutModeCount-1)];
}
static inline int prismLayoutRows(const PrismLayout *p,int n) {
    return n>0 ? (n-1)/p->columns+1 : 0;
}
static inline int prismLayoutReveal(const PrismLayout *p,int n,int focus,int top) {
    if(n<=0) return 0;
    int rows=prismLayoutRows(p,n), row=prismClamp(focus,0,n-1)/p->columns;
    top=prismClamp(top,0,prismMax(rows-p->rows,0));
    if(row<top)return row;
    if(row>=top+p->rows)return row-p->rows+1;
    return top;
}
static inline int prismLayoutMove(const PrismLayout *p,int n,int focus,int dx,int dy) {
    if(n<=0)return 0;
    focus=prismClamp(focus,0,n-1);
    if(!dy)return prismClamp(focus+dx,0,n-1);
    int row=focus/p->columns, col=focus%p->columns;
    int target=prismClamp(row+dy,0,prismLayoutRows(p,n)-1);
    return prismClamp(target*p->columns+col,0,n-1);
}
static inline void prismLayoutScroll(const PrismLayout *p,int n,int rows,int *focus,int *top) {
    if(n<=0){*focus=*top=0;return;}
    *top=prismClamp(*top+rows,0,prismMax(prismLayoutRows(p,n)-p->rows,0));
    int first=*top*p->columns,last=first+p->columns*p->rows-1;
    *focus=prismClamp(*focus,first,prismMin(last,n-1));
}
static inline int prismLayoutHit(const PrismLayout *p,int n,int top,int x,int y) {
    if(!prismContains(p->area,x,y))return -1;
    for(int row=0;row<p->rows;row++)for(int col=0;col<p->columns;col++){
        int i=(top+row)*p->columns+col;
        if(i>=n)return -1;
        /* Stable target includes the maximum focused Cover Flow bounds. */
        PrismCell cell=prismLayoutCell(p,row,col,true);
        if(prismContains(cell.glass,x,y))return i;
    }
    return -1;
}
#endif

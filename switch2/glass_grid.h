/* SPDX-License-Identifier: ISC */
#pragma once
#include <stdbool.h>

// Logical coordinates shared by drawing, controller navigation and touch.
enum { GRID_COLS=5, GRID_ROWS=4, GRID_PAGE=GRID_COLS*GRID_ROWS, GRID_X=29, GRID_Y=59,
       GRID_W=150, GRID_H=131, GRID_DX=166, GRID_DY=140,
       GRID_BOTTOM=GRID_Y+(GRID_ROWS-1)*GRID_DY+GRID_H };
static inline int gridColumnCenter(int col){return GRID_X+col*GRID_DX+GRID_W/2;}
static inline int gridClamp(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
static inline int gridRows(int n){return n>0?(n-1)/GRID_COLS+1:0;}
static inline int gridMaxTop(int n){return gridRows(n)>GRID_ROWS?gridRows(n)-GRID_ROWS:0;}
static inline int gridReveal(int n,int focus,int top){
    if(n<=0)return 0;
    int row=gridClamp(focus,0,n-1)/GRID_COLS;
    top=gridClamp(top,0,gridMaxTop(n));
    if(row<top)return row;
    if(row>=top+GRID_ROWS)return row-GRID_ROWS+1;
    return top;
}
static inline int gridMove(int n,int focus,int dx,int dy){
    if(n<=0)return 0;
    focus=gridClamp(focus,0,n-1);
    if(dy){
        int row=focus/GRID_COLS,column=focus%GRID_COLS;
        int target=gridClamp(row+dy,0,gridRows(n)-1);
        return target==row?focus:gridClamp(target*GRID_COLS+column,0,n-1);
    }
    return gridClamp(focus+dx,0,n-1);
}
static inline bool gridInBounds(int x,int y){
    return x>=GRID_X&&x<GRID_X+(GRID_COLS-1)*GRID_DX+GRID_W&&
           y>=GRID_Y&&y<GRID_Y+(GRID_ROWS-1)*GRID_DY+GRID_H;
}
static inline int gridHit(int n,int top,int x,int y){
    if(!gridInBounds(x,y))return -1;
    x-=GRID_X;y-=GRID_Y;
    if(x%GRID_DX>=GRID_W || y%GRID_DY>=GRID_H)return -1;
    int i=(gridClamp(top,0,gridMaxTop(n))+y/GRID_DY)*GRID_COLS+x/GRID_DX;
    return i<n?i:-1;
}
static inline void gridScroll(int n,int rows,int *focus,int *top){
    if(n<=0){*focus=*top=0;return;}
    *top=gridClamp(*top+rows,0,gridMaxTop(n));
    int first=*top*GRID_COLS,last=first+GRID_PAGE-1;
    *focus=gridClamp(*focus,first,last<n?last:n-1);
}

// Positive rows scroll downward. Checked substantially above the tap noise
// threshold; diagonal/horizontal gestures from the grid never launch apps.
static inline int gridSwipeRows(int dx,int dy){
    int ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
    if(ay<=36||ay<=ax)return 0;
    int rows=(ay+GRID_DY/2)/GRID_DY;
    if(rows<1)rows=1;
    return dy>0?rows:-rows;
}

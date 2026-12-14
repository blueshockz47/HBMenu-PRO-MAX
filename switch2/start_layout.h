/* SPDX-License-Identifier: ISC */
#pragma once
#include <stdbool.h>
enum {
    START_X=36, START_Y=661, START_W=124, START_H=49,
    START_PANEL_X=25, START_PANEL_Y=421, START_PANEL_W=461, START_PANEL_H=228,
    START_TILE_X=48, START_TILE_Y=505, START_TILE_W=192, START_TILE_H=43,
    START_TILE_DX=220, START_TILE_DY=49, START_COLS=2, START_ROWS=2,
    START_ITEMS=START_COLS*START_ROWS, START_FRAMES=8
};
static inline bool startContains(int x,int y,int left,int top,int width,int height){
    return x>=left&&x<left+width&&y>=top&&y<top+height;
}
static inline bool startButtonHit(int x,int y){
    return startContains(x,y,START_X,START_Y,START_W,START_H);
}
static inline int startOffset(int phase){
    if(phase<0)phase=0;else if(phase>START_FRAMES)phase=START_FRAMES;
    const int left=START_FRAMES-phase;
    return (28*left*left)/(START_FRAMES*START_FRAMES);
}
static inline int startHit(int x,int y,int offset){
    for(int i=0;i<START_ITEMS;i++){
        int col=i%START_COLS,row=i/START_COLS;
        if(startContains(x,y,START_TILE_X+col*START_TILE_DX,
                         START_TILE_Y+offset+row*START_TILE_DY,START_TILE_W,START_TILE_H))
            return i;
    }
    return -1;
}
static inline int startMove(int choice,int dx,int dy){
    int x=choice%START_COLS+dx,y=choice/START_COLS+dy;
    if(x<0)x=0;else if(x>=START_COLS)x=START_COLS-1;
    if(y<0)y=0;else if(y>=START_ROWS)y=START_ROWS-1;
    return y*START_COLS+x;
}

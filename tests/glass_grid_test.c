#include "../switch2/footer_layout.h"
/* SPDX-License-Identifier: ISC */
#include "../switch2/glass_grid.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    assert(gridColumnCenter(GRID_COLS-1)==768);
    assert(gridColumnCenter(4)-GRID_W/2==GRID_X+4*GRID_DX);
    assert(footerButtonX(1)-footerButtonX(0)==FOOTER_BTN_STEP);
    assert(footerButtonX(0)-FOOTER_X==FOOTER_X+FOOTER_W-footerButtonX(1)-FOOTER_BTN_W);
    assert(footerXHit(footerButtonX(0)+4,FOOTER_BTN_Y+7));
    assert(!footerXHit(footerButtonX(0)-1,FOOTER_BTN_Y+7));
    assert(!footerXHit(footerButtonX(1)+4,FOOTER_BTN_Y+7));
    assert(!footerXHit(footerButtonX(0)+4,FOOTER_BTN_Y-1));
    assert(gridRows(0)==0&&gridRows(1)==1&&gridRows(5)==1&&gridRows(6)==2);
    assert(gridMove(33,8,0,1)==13&&gridMove(33,13,0,-1)==8);
    assert(gridMove(16,11,0,1)==15&&gridMove(16,15,0,1)==15);
    assert(gridMove(33,4,0,3)==19&&gridMove(33,27,0,-3)==12);
    assert(gridHit(23,1,GRID_X+1,GRID_Y+1)==5);
    assert(gridHit(23,1,GRID_X+GRID_W,GRID_Y+1)==-1);
    assert(gridHit(23,1,GRID_X,GRID_Y+GRID_H)==-1);
    assert(gridHit(23,1,GRID_X+4*GRID_DX+1,GRID_Y+3*GRID_DY+1)==-1);
    assert(gridSwipeRows(30,34)==0&&gridSwipeRows(180,75)==0);
    assert(gridSwipeRows(13,111)==1&&gridSwipeRows(0,-340)==-2);
    for(int count=0;count<=107;count++){
        for(int focus=0;focus<count;focus++){
            for(int start=0;start<=gridMaxTop(count);start++){
                int top=gridReveal(count,focus,start);
                assert(top>=0&&top<=gridMaxTop(count));
                assert(focus>=top*GRID_COLS&&focus<(top+GRID_ROWS)*GRID_COLS);
                int selected=focus;
                gridScroll(count,4,&selected,&top);
                assert(selected>=top*GRID_COLS&&selected<count);
                assert(gridReveal(count,selected,top)==top);
                gridScroll(count,-100,&selected,&top);
                assert(top==0&&selected>=0&&selected<GRID_PAGE&&selected<count);
            }
            int target=gridMove(count,focus,0,1);
            assert(target>=0&&target<count);
        }
    }
    puts("PASS: scroll/reveal, row and page navigation, taps/gaps/partial row, swipe thresholds, and focus clamping.");
}

/* SPDX-License-Identifier: ISC */
#include "../switch2/prism_layout.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static bool encloses(PrismRect outer,PrismRect inner){
    return inner.w>0 && inner.h>0 && prismContains(outer,inner.x,inner.y)
        && prismContains(outer,inner.x+inner.w-1,inner.y+inner.h-1);
}
int main(void){
    PrismRect area={29,59,815,548};
    PrismLayout base=prismLayoutBuild(PrismGlassGrid,100,area);
    assert(base.columns==5&&base.rows==4);
    int checks=0;
    for(int mode=0;mode<PrismLayoutModeCount;mode++){
        for(int scale=80;scale<=140;scale+=4){
            PrismLayout plan=prismLayoutBuild(mode,scale,area);
            assert(plan.columns>=1&&plan.columns<=7&&plan.rows>=1&&plan.rows<=12);
            for(int r=0;r<plan.rows;r++)for(int col=0;col<plan.columns;col++){
                PrismCell off=prismLayoutCell(&plan,r,col,false);
                PrismCell on=prismLayoutCell(&plan,r,col,true);
                assert(encloses(area,on.slot)&&encloses(on.slot,on.glass));
                assert(encloses(on.glass,on.icon)&&encloses(on.glass,on.title));
                assert(encloses(off.glass,off.icon)&&encloses(off.glass,off.title));
                if(mode==PrismCompactList)assert(on.title.x>on.icon.x);
                else assert(on.title.y>=on.icon.y+on.icon.h);
                int expect=(r+2)*plan.columns+col;
                assert(prismLayoutHit(&plan,500,2,off.glass.x+off.glass.w/2,off.glass.y+off.glass.h/2)==expect);
                checks+=7;
            }
            assert(prismLayoutHit(&plan,500,0,area.x+area.w,area.y)==-1);
            assert(prismLayoutHit(&plan,0,0,area.x+50,area.y+50)==-1);
            for(int n=1;n<87;n++)for(int focus=0;focus<n;focus++){
                int top=prismLayoutReveal(&plan,n,focus,400);
                assert(focus>=top*plan.columns && focus<(top+plan.rows)*plan.columns);
                int down=prismLayoutMove(&plan,n,focus,0,1);
                assert(down>=focus&&down<n);
                int up=prismLayoutMove(&plan,n,focus,0,-1);
                assert(up<=focus&&up>=0);
                int test=focus;
                prismLayoutScroll(&plan,n,2,&test,&top);
                assert(prismLayoutReveal(&plan,n,test,top)==top);
                checks+=4;
            }
        }
        assert(strlen(prismLayoutName(mode))>3);
        PrismLayout normal=prismLayoutBuild(mode,100,area), large=prismLayoutBuild(mode,140,area);
        assert(large.columns<=normal.columns&&large.rows<=normal.rows&&large.font>normal.font);
    }
    PrismLayout flow=prismLayoutBuild(PrismCoverFlow,100,area);
    PrismCell prominent=prismLayoutCell(&flow,0,0,true),rest=prismLayoutCell(&flow,0,0,false);
    assert(prominent.glass.h>rest.glass.h&&prominent.icon.h>rest.icon.h);
    assert(prismLayoutBuild(PrismCompactList,100,area).columns==1);
    printf("PASS: %d layout/bounds/hit/scroll assertions across four modes and 80%%–140%% scales.\n",checks);
    return 0;
}

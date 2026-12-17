#!/usr/bin/env python3
"""Exercise the actual fitted-label routine and shared chrome positions on host."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
import os

font = Path("common/font.c").read_text()
impl = font[font.index("static int prismGlyphEnd("):font.index("\n#endif\n\nvoid GetTextDimensions")]
org = Path('switch2/org_menu.c').read_text()
start = org.index('static const int tab_order[')
tabs = org[start:org.index('};', start)+2]
header=r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "switch2/prism_chrome.h"
#include "switch2/glass_grid.h"
#include "switch2/org_store.h"
typedef unsigned u32, color_t;
typedef struct {int posX,width,advance; uint32_t cp;} glyph_t;
static int s_font_faces_total=1,s_font_lastusedface,s_font_faces[1],scale=1;
static bool FontSetType(u32 f){return f==0;}
#define HBMENU_SCALE_COORD(v) ((v)*scale)
static bool FontLoadGlyph(glyph_t *g,u32 font,uint32_t cp){
    (void)font;
    const int w=(cp==0x2026?8:cp=='W'?12:5)*scale;
    *g=(glyph_t){0,w,w,cp};
    return true;
}
static uint32_t DecodeUTF8(const char **s){
    const unsigned char *p=(const unsigned char *)*s;
    if(*p<128){++*s;return *p;}
    assert(p[0]==0xe2 && p[1]==0x98 && p[2]==0x85);
    *s+=3;
    return 0x2605;
}
static uint32_t out[32];
static int n,end_x;
static void DrawGlyph(uint32_t x,uint32_t y,color_t c,glyph_t *g){
    (void)y;(void)c;
    assert(n<32&&x+g->width<=(unsigned)end_x);
    out[n++]=g->cp;
}
'''
tests=r'''
int main(void){
    assert(tab_order[2]==ORG_LAUNCHERS&&tab_order[3]==ORG_TOOLS&&tab_order[4]==ORG_GAMES);
    for(scale=1;scale<=3;++scale){
        end_x=20*scale;n=0;
        DrawPrismLabel(0,5,20,0,"abc",15);
        assert(n==3&&out[2]=='c');
        n=0;
        DrawPrismLabel(0,5,20,0,"★bcW",15);
        assert(n==2&&out[0]==0x2605&&out[1]==0x2026);
        n=0;
        DrawPrismLabel(0,5,20,0,"ab\nsecond",15);
        assert(n==2&&out[1]==0x2026);
        n=0;
        DrawPrismLabel(0,5,20,0,"W",7);
        assert(n==0);
    }
    const PrismRect area={29,59,815,548};
    for(int pct=80;pct<=140;++pct){
        const PrismLayout plan=prismLayoutBuild(PrismGlassGrid,pct,area);
        const int col=prismMin(4,plan.columns-1);
        const PrismCell tile=prismLayoutCell(&plan,0,col,false);
        assert(prismGridCountCenter(&plan)==tile.glass.x+tile.glass.w/2 ||
               prismGridCountCenter(&plan)==tile.glass.x+tile.glass.w/2+1);
    }
    const PrismLayout medium=prismLayoutBuild(PrismGlassGrid,100,area);
    assert(medium.columns==5&&prismGridCountCenter(&medium)==762);
    const PrismRect o=prismAppOptionsBounds,s=prismSearchBounds,star=prismStarBounds;
    assert(star.x+star.w<o.x&&star.y==o.y&&star.h==o.h);
    assert(star.x>prismGridCountCenter(&medium)+110&&prismContains(star,930,34));
    assert(!prismContains(star,950,630));
    assert(o.y+o.h<GRID_Y&&o.x+o.w<=1280&&prismContains(o,1100,34));
    assert(s.y>GRID_BOTTOM&&s.y+s.h<START_Y&&prismContains(s,175,639));
    assert(!prismContains(o,950,570)&&!prismContains(s,1100,570));
    assert((int)START_W>=PRISM_DOCK_LOGO_SIZE&&(int)START_H>=PRISM_DOCK_LOGO_SIZE);
    return 0;
}
'''
with TemporaryDirectory() as d:
    src=Path(d)/"chrome.c"
    exe=Path(d)/"chrome"
    src.write_text(header+tabs+"\n"+impl+tests)
    run(["cc","-I.","-DHB_PRISM_V2","-std=c11","-Wall","-Wextra","-Werror","-fno-pie","-no-pie",
         "-fsanitize=address,undefined",str(src),"-o",str(exe)],check=True)
    run([str(exe)],check=True,env={**os.environ,"ASAN_OPTIONS":"detect_leaks=0"})
print("Prism fitted labels, header/footer hit regions and logo bounds: PASS")

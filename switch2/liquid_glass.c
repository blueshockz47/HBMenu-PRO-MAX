/* SPDX-License-Identifier: ISC */
#include "liquid_glass.h"
#include "render.h"
#include "brand_mark.h"
#include "glass_grid.h"
#include "footer_layout.h"
#include <math.h>
#include <stdio.h>
#include <unistd.h>

#define RGBA(r,g,b,a) ((uint32_t)(r)|((uint32_t)(g)<<8)|((uint32_t)(b)<<16)|((uint32_t)(a)<<24))
enum { BW=384, BH=216, PALETTES=4 };
typedef struct {
    const char *name;
    int base[3], left[3], right[3], ribbon[3];
    uint32_t panel, dock, focus, accent;
} GlassPaint;
static const GlassPaint paints[PALETTES]={
    {"Violet",{7,11,24},{17,16,48},{7,45,62},{11,31,45},RGBA(27,39,68,135),RGBA(72,40,130,165),RGBA(110,83,195,150),RGBA(193,173,255,255)},
    {"Glacier Blue",{5,13,26},{10,44,74},{19,67,86},{19,44,62},RGBA(23,51,79,140),RGBA(29,70,114,170),RGBA(53,115,169,150),RGBA(149,230,255,255)},
    {"OLED Black",{0,0,0},{2,2,3},{2,3,4},{3,5,7},RGBA(12,13,16,160),RGBA(19,20,25,180),RGBA(48,50,59,160),RGBA(203,210,226,255)},
    {"Amber",{16,9,12},{42,15,12},{58,31,11},{67,24,7},RGBA(56,37,29,150),RGBA(100,59,29,172),RGBA(151,93,35,150),RGBA(255,215,146,255)},
};
static uint8_t backdrop[PALETTES][BH][BW][3];
static bool backdrop_ready[PALETTES];
static int palette=3; /* Amber for new setups; retain a saved selection. */
static const char settings[]="sdmc:/config/nx-hbmenu/ns2x-glass-palette";
const char *glassPaletteName(void){return paints[palette].name;}
uint32_t glassAccent(void){return paints[palette].accent;}
void glassSetPalette(int index){if(index>=0&&index<PALETTES)palette=index;}
void glassPaletteLoad(void){
    FILE *f=fopen(settings,"rb");if(!f)return;
    const int c=fgetc(f);if(c>='0'&&c<'0'+PALETTES&&fgetc(f)==EOF)glassSetPalette(c-'0');
    fclose(f);
}
void glassPaletteCycle(void){
    palette=(palette+1)%PALETTES;
    FILE *f=fopen(settings,"wb");
    if(f){if(fputc('0'+palette,f)!=EOF&&!fflush(f))fsync(fileno(f));fclose(f);}
}
static float halo(float x,float y,float a,float b,float w,float h){
    x=(x-a)/w;y=(y-b)/h;return expf(-(x*x+y*y));
}
static int channel(float x){return x<0?0:x>255?255:(int)(x+.5f);}
static const void *backdropPixels(void)
{
    if(!backdrop_ready[palette]){
        const GlassPaint *p=&paints[palette];
        for(int j=0;j<BH;j++)for(int i=0;i<BW;i++){
            const float x=(float)i/(BW-1),y=(float)j/(BH-1);
            const float l=halo(x,y,.10f,.26f,.39f,.48f), r=halo(x,y,.77f,.43f,.40f,.35f);
            float t=(y-(.82f-.54f*x+.12f*sinf(3.2f*x)))/.038f;
            const float band=expf(-t*t)*halo(x,y,.68f,.55f,.52f,.47f);
            const float fade=1.f-.35f*y;
            const float grain=palette==2?0.f:(float)((i*97+j*29+i*j*17)&7)/7.f-.5f;
            for(int c=0;c<3;c++){
                const float v=(p->base[c]+p->left[c]*l+p->right[c]*r+p->ribbon[c]*band)*fade+grain;
                backdrop[palette][j][i][c]=(palette==2&&v<2.f)?0:channel(v);
            }
        }
        backdrop_ready[palette]=true;
    }
    return backdrop[palette];
}

void glassBackdrop(void)
{
    renderImageScaled(backdropPixels(),BW,BH,0,0,1280,720,RenderImageFormat_Rgb24,0xffffffffu);
}
static void panel(int x,int y,int w,int h,float radius,bool focus,bool dock)
{
    const GlassPaint *p=&paints[palette];
    renderRoundQuad(x,y+3,w,h,radius,RGBA(0,4,12,120));
    renderGlassQuad(backdropPixels(),BW,BH,x,y,w,h,radius,
                    focus?p->focus:dock?p->dock:p->panel,focus);
}
void glassFooter(void){panel(22,651,1236,62,18,false,false);}
void glassHeaderFooter(void){panel(22,12,1236,82,18,false,false);glassFooter();}
void glassDetails(void){
    panel(64,101,1152,286,19,false,false);
    renderRoundQuad(450,132,5,208,2,glassAccent()&0x70ffffffu);
    glassIconRim(117,110,256,256,true);
}
void glassGridDetails(void){
    panel(887,GRID_Y,364,GRID_BOTTOM-GRID_Y,18,false,false);
    glassIconRim(941,115,256,256,true);
}
void glassGridScroll(int top,int total,int visible){
    if(total<=visible)return;
    const int rail=GRID_BOTTOM-GRID_Y;
    int thumb=rail*visible/total;
    if(thumb<24)thumb=24;
    int y=GRID_Y+(rail-thumb)*top/(total-visible);
    renderRoundQuad(860,GRID_Y,6,rail,3,RGBA(129,153,191,85));
    renderRoundQuad(860,y,6,thumb,3,glassAccent());
}
void glassTile(int x,int y,int width,int height,bool selected){
    panel(x,y,width,height,11,selected,false);
}
void glassIconRim(int x,int y,int width,int height,bool selected){
    const int m=selected?4:2;
    const uint32_t accent=glassAccent()&(selected?0xa4ffffffu:0x50ffffffu);
    renderRoundQuad(x-m,y-m,width+m*2,height+m*2,selected?5:3,accent);
}
void glassDialog(int x,int y,int w,int h,int separator,bool show_progress,float progress){
    renderRect(0,0,1280,720,RGBA(0,4,13,150));
    panel(x,y,w,h,18,true,false);
    if(separator<15||separator>h-15)return;
    renderRect(x+22,y+separator,x+w-22,y+separator+1,RGBA(190,205,244,110));
    if(show_progress&&w>64){
        if(!isfinite(progress)||progress<0)progress=0;
        if(progress>1)progress=1;
        int filled=(int)((w-60)*progress);
        renderRoundQuad(x+30,y+separator+13,w-60,6,3,RGBA(40,55,82,255));
        if(filled>0)renderRoundQuad(x+30,y+separator+13,filled,6,3,glassAccent());
    }
}
void glassTabDock(int x,int y,int w,int h){panel(x,y,w,h,15,false,true);}
void glassDockFocus(int x,int y,int w,int h){panel(x,y,w,h,10,true,true);}
void glassBrandMark(int x,int y,int size){
    renderRoundQuad(x,y,size,size,size*.24f,RGBA(11,14,29,235));
    renderImageScaled(brand_mark_rgba,BRAND_MARK_SIZE,BRAND_MARK_SIZE,
                      x+2,y+2,size-4,size-4,RenderImageFormat_Rgba32,0xffffffffu);
}
void glassStartHints(void){panel(FOOTER_X,FOOTER_Y,FOOTER_W,FOOTER_H,13,false,false);}

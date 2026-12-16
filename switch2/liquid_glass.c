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
enum { BW=384, BH=216, LEGACY_PALETTES=4, PALETTES=8 };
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
    {"Emerald Glass",{7,16,24},{8,47,45},{12,32,55},{15,57,51},RGBA(26,60,65,136),RGBA(40,108,97,160),RGBA(54,130,113,152),RGBA(139,255,215,255)},
    {"Cyberpunk",{15,9,24},{58,7,51},{1,47,69},{77,12,43},RGBA(62,23,71,146),RGBA(99,28,107,170),RGBA(147,39,130,155),RGBA(255,144,238,255)},
    {"Arctic White",{31,45,65},{48,66,79},{26,51,59},{47,65,78},RGBA(34,54,72,177),RGBA(39,70,95,190),RGBA(63,102,128,176),RGBA(217,243,255,255)},
    {"Titanium",{12,17,26},{35,38,47},{25,37,48},{50,43,48},RGBA(43,54,67,151),RGBA(61,74,92,178),RGBA(76,92,112,159),RGBA(229,240,255,255)},

};
static uint8_t backdrop[BH][BW][3];
static bool backdrop_ready;
static int palette=3; /* Amber for new setups; retain a saved selection. */
/* Wallpaper storage never owns or retains the caller's decoded buffer. */
static uint8_t wallpaper[BH][BW][3];
static bool has_wallpaper;
static int prism_palette=-1;
static int prism_opacity=55,prism_blur=35,prism_speed=0;
static bool prism_rich=true;
static uint64_t prism_time_ms;
static uint32_t prism_accent_override;
void prismGlassSetAccent(uint32_t abgr){prism_accent_override=abgr;}
static int clamp_pct(int x){return x<0?0:x>100?100:x;}
static void invalidate(void){
    if(backdrop_ready){renderForgetImage(backdrop);backdrop_ready=false;}
}
void prismGlassApply(int choice,int opacity,int blur,int speed,bool rich){
    static const int map[PALETTES]={0,2,7,1,4,3,5,6};
    if(choice>=0&&choice<PALETTES){
        glassSetPalette(map[choice]);
        prism_palette=choice;
    }
    const int next_blur=clamp_pct(blur);
    if(next_blur!=prism_blur)invalidate();
    prism_blur=next_blur;
    prism_opacity=clamp_pct(opacity);
    prism_speed=clamp_pct(speed);
    prism_rich=rich;
}
void prismGlassSetFrameTime(uint64_t ms){prism_time_ms=ms;}
bool prismGlassSetWallpaperRgb(const uint8_t *rgb,int width,int height,int stride){
    if(!rgb||width<1||width>4096||height<1||height>4096||stride<width*3||stride>32768)return false;
    int use_w=width,use_h=height;
    if(width*BH>height*BW)use_w=height*BW/BH;
    else if(width*BH<height*BW)use_h=width*BH/BW;
    if(use_w<1)use_w=1;
    if(use_h<1)use_h=1;
    int x0=(width-use_w)/2,y0=(height-use_h)/2;
    for(int y=0;y<BH;y++)for(int x=0;x<BW;x++){
        const int xx=x0+x*use_w/BW,yy=y0+y*use_h/BH;
        const int ax=xx<width-1?xx+1:xx,ay=yy<height-1?yy+1:yy;
        for(int c=0;c<3;c++)
            wallpaper[y][x][c]=(uint8_t)((rgb[yy*stride+xx*3+c]+rgb[yy*stride+ax*3+c]+
                rgb[ay*stride+xx*3+c]+rgb[ay*stride+ax*3+c]+2)/4);
    }
    has_wallpaper=true;
    invalidate();
    return true;
}
void prismGlassClearWallpaper(void){if(has_wallpaper){has_wallpaper=false;invalidate();}}
static const char settings[]="sdmc:/config/nx-hbmenu/ns2x-glass-palette";
const char *glassPaletteName(void){
    static const char *const names[PALETTES]={"Prism Glass","OLED Black","Titanium","Midnight Blue","Emerald Glass","Amber Glass","Cyberpunk","Arctic White"};
    return prism_palette<0?paints[palette].name:names[prism_palette];
}
uint32_t glassAccent(void){return prism_accent_override?prism_accent_override:paints[palette].accent;}
void glassSetPalette(int index){
    if(index>=0&&index<PALETTES){
        if(palette!=index){invalidate();palette=index;}
        prism_palette=-1;
    }
}
void glassPaletteLoad(void){
    FILE *f=fopen(settings,"rb");if(!f)return;
    const int c=fgetc(f);if(c>='0'&&c<'0'+LEGACY_PALETTES&&fgetc(f)==EOF)glassSetPalette(c-'0');
    fclose(f);
}
void glassPaletteCycle(void){
    glassSetPalette((palette+1)%LEGACY_PALETTES);
    FILE *f=fopen(settings,"wb");
    if(f){if(fputc('0'+palette,f)!=EOF&&!fflush(f))fsync(fileno(f));fclose(f);}
}
static float halo(float x,float y,float a,float b,float w,float h){
    x=(x-a)/w;y=(y-b)/h;return expf(-(x*x+y*y));
}
static int channel(float x){return x<0?0:x>255?255:(int)(x+.5f);}
static float wallpaperTint(int x,int y,int c){
    const int spread=prism_blur*8/100;
    if(!spread)return wallpaper[y][x][c];
    const int l=x<spread?0:x-spread,r=x+spread>=BW?BW-1:x+spread;
    const int t=y<spread?0:y-spread,b=y+spread>=BH?BH-1:y+spread;
    return (4*wallpaper[y][x][c]+wallpaper[y][l][c]+wallpaper[y][r][c]+
        wallpaper[t][x][c]+wallpaper[b][x][c])/8.f;
}
static const void *backdropPixels(void)
{
    if(!backdrop_ready){
        const GlassPaint *p=&paints[palette];
        for(int j=0;j<BH;j++)for(int i=0;i<BW;i++){
            const float x=(float)i/(BW-1),y=(float)j/(BH-1);
            const float l=halo(x,y,.10f,.26f,.39f,.48f), r=halo(x,y,.77f,.43f,.40f,.35f);
            float t=(y-(.82f-.54f*x+.12f*sinf(3.2f*x)))/.038f;
            const float band=expf(-t*t)*halo(x,y,.68f,.55f,.52f,.47f);
            const float fade=1.f-.35f*y;
            const float grain=palette==2?0.f:(float)((i*97+j*29+i*j*17)&7)/7.f-.5f;
            for(int c=0;c<3;c++){
                float v=(p->base[c]+p->left[c]*l+p->right[c]*r+p->ribbon[c]*band)*fade+grain;
                if(has_wallpaper){
                    const float mix=palette==2?.38f:.60f;
                    v=v*(1.f-mix)+wallpaperTint(i,j,c)*mix*fade;
                }
                backdrop[j][i][c]=(palette==2&&v<2.f)?0:channel(v);
            }
        }
        backdrop_ready=true;
    }
    return backdrop;
}

void glassBackdrop(void)
{
    renderImageScaled(backdropPixels(),BW,BH,0,0,1280,720,RenderImageFormat_Rgb24,0xffffffffu);
}
static void panel(int x,int y,int w,int h,float radius,bool focus,bool dock)
{
    const GlassPaint *p=&paints[palette];
    renderRoundQuad(x,y+3,w,h,radius,RGBA(0,4,12,120));
    uint32_t paint=focus?p->focus:dock?p->dock:p->panel;
    int alpha=(int)(paint>>24)+(prism_opacity-55)*2;
    if(alpha<55)alpha=55;
    if(alpha>246)alpha=246;
    if(!prism_rich){
        if(alpha<208)alpha=208;
        renderRoundQuad(x,y,w,h,radius,(paint&0xffffffu)|((uint32_t)alpha<<24));
        return;
    }
    renderGlassQuad(backdropPixels(),BW,BH,x,y,w,h,radius,
                    (paint&0xffffffu)|((uint32_t)alpha<<24),focus);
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

/* These additions stay inside the tile and don't build secondary buffers or
 * sample screen output. Premium refraction uses the existing cached backdrop. */
void glassPrismTile(int x,int y,int w,int h,int layout,bool selected,bool rich)
{
    if(w<8||h<8)return;
    const GlassPaint *paint=&paints[palette];
    const uint32_t accent=glassAccent()&0xffffffu;
    const float radius=layout==3?8.f:layout==5?9.f:layout==4?15.f:12.f;
    if(rich&&prism_rich&&(selected||layout!=3)){
        panel(x,y,w,h,radius,selected,false);
    }else{
        uint32_t solid=selected?paint->focus:paint->panel;
        renderRoundQuad(x,y,w,h,radius,(solid&0xffffffu)|0xe2000000u);
    }
    const int inset=w/13>16?16:w/13;
    if(w>16&&h>15){
        if(layout==5){
            renderRoundQuad(x+4,y+h-5,w-8,3,1.5f,accent|(selected?0xe0000000u:0x5b000000u));
        }else if(layout==1||layout==2){
            const int height=h>96?25:14;
            renderRoundQuad(x+inset,y+h-height-2,w-inset*2,height,6,RGBA(3,8,18,selected?133:85));
        }
        if(selected){
            /* Light bevel and contact stripe remain visible with reduced effects. */
            renderRoundQuad(x+inset,y+3,w-inset*2,2,1.0f,accent|0xca000000u);
            renderRoundQuad(x+3,y+inset,2,h-inset*2,1.0f,accent|0x92000000u);
            if(prism_rich&&rich&&prism_speed>0&&w>54){
                /* One bounded highlight on the selected panel, no redraw loop. */
                unsigned phase=(unsigned)((prism_time_ms*(uint64_t)prism_speed/100u)%1800u);
                if(phase>900)phase=1800-phase;
                int sweep=(w-2*inset-18)*(int)phase/900;
                renderRoundQuad(x+inset+sweep,y+3,18,2,1.0f,RGBA(249,250,255,150));
            }
        }
    }
}

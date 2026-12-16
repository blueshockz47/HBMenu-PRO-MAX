/* SPDX-License-Identifier: ISC
 * Host CPU reference for the glass draw calls. The Vulkan shader is compiled
 * separately. This sink models its SDF, backdrop refraction and rim at 720p.
 */
#include "../switch2/liquid_glass.h"
#include "../switch2/render.h"
#include "../switch2/glass_grid.h"
#include "../switch2/prism_layout.h"
#include "../switch2/start_layout.h"
#include "../switch2/footer_layout.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

enum { W=1280,H=720 };
static uint8_t frame[H][W][3], first[H][W][3];
static unsigned calls, glass_count, invalidations;
void renderForgetImage(const void *p){assert(p);invalidations++;}
static float sat(float x){return fmaxf(0.f,fminf(1.f,x));}
static float sm(float a,float b,float x){float q=sat((x-a)/(b-a));return q*q*(3-2*q);}
static float sample(const uint8_t *rgb,int w,int h,float x,float y,int c){
    int sx=(int)(sat(x)*(w-1)+.5f),sy=(int)(sat(y)*(h-1)+.5f);
    return rgb[3*(sy*w+sx)+c]/255.f;
}
void renderImageScaled(const void *p,int sw,int sh,int x,int y,int w,int h,
                       enum RenderImageFormat format,uint32_t tint)
{
    if(format==RenderImageFormat_Rgba32){
        assert(p&&sw==48&&sh==48&&x>=0&&y>=0&&x+w<=W&&y+h<=H&&w==h);
        const uint8_t *rgba=p;
        calls++;
        for(int row=0;row<h;row++)for(int col=0;col<w;col++){
            const uint8_t *src=&rgba[4*((row*sh/h)*sw+col*sw/w)];
            const float alpha=src[3]/255.f;
            for(int c=0;c<3;c++)
                frame[y+row][x+col][c]=(uint8_t)(src[c]*alpha+frame[y+row][x+col][c]*(1-alpha)+.5f);
        }
        return;
    }
    assert(p&&sw==384&&sh==216&&x==0&&y==0&&w==W&&h==H);
    assert(format==RenderImageFormat_Rgb24&&tint==0xffffffffu);
    for(int row=0;row<h;row++)for(int col=0;col<w;col++)for(int c=0;c<3;c++)
        frame[row][col][c]=(uint8_t)(255*sample(p,sw,sh,(float)col/w,(float)row/h,c)+.5f);
}
static void blend(int x,int y,int c,float val,float alpha){
    frame[y][x][c]=(uint8_t)(255*sat(val)*alpha+frame[y][x][c]*(1-alpha)+.5f);
}
void renderRect(int x0,int y0,int x1,int y1,uint32_t color)
{
    assert(x0<x1&&y0<y1);calls++;
    const float alpha=(color>>24)/255.f;
    for(int y=y0<0?0:y0;y<y1&&y<H;y++)for(int x=x0<0?0:x0;x<x1&&x<W;x++)
        for(int c=0;c<3;c++)blend(x,y,c,((color>>(c*8))&255)/255.f,alpha);
}
static void drawShape(const void *bg,int bw,int bh,int rx,int ry,int w,int h,float radius,uint32_t color,bool focus){
    assert(w>0&&h>0);calls++;
    radius=fminf(radius,fminf(w,h)*.5f);
    for(int y=ry<0?0:ry;y<ry+h&&y<H;y++)for(int x=rx<0?0:rx;x<rx+w&&x<W;x++){
        float px=x-rx+.5f-w*.5f,py=y-ry+.5f-h*.5f;
        float qx=fabsf(px)-w*.5f+radius,qy=fabsf(py)-h*.5f+radius;
        float cx=fmaxf(qx,0.f),cy=fmaxf(qy,0.f),cl=sqrtf(cx*cx+cy*cy);
        float sd=cl+fminf(fmaxf(qx,qy),0.f)-radius;
        float aa=1.f-sm(-.65f,.65f,sd);
        if(aa<=0)continue;
        float nx=px>=0?1.f:-1.f,ny=py>=0?1.f:-1.f;
        if(cl>0.f){nx*=cx/cl;ny*=cy/cl;}else if(qx>qy)ny=0;else nx=0;
        float ghost=(color>>24)/255.f;
        float depth=fmaxf(-sd,0.f), lens=1.f-sm(0.f,20.f,depth);
        float bend=5.f+26.f*lens*lens, sx=(x-nx*bend)/W, sy=(y-ny*bend)/H;
        float rim=1.f-sm(.45f,1.7f,depth),top=.5f+.5f*fmaxf(-ny,0.f);
        for(int c=0;c<3;c++){
            float v=((color>>(c*8))&255)/255.f;
            if(bg){
                float key=sample(bg,bw,bh,sx,sy,c);
                float soft=(sample(bg,bw,bh,sx+7.f/W,sy-5.f/H,c)+sample(bg,bw,bh,sx-7.f/W,sy+5.f/H,c))*.5f;
                float mix=(key*.6f+soft*.4f)*(1.f-ghost)+v*ghost;
                float edge=v*.38f+(.91f+.045f*c)*.62f;
                mix+=edge*(lens*.14f*top+fmaxf(0.f,1.f-(y-ry)*4.1f/h)*.09f);
                float weight=rim*top*(focus?1.f:.46f);
                v=mix*(1.f-weight)+edge*weight;
            }
            blend(x,y,c,v,aa*(bg?1.f:ghost));
        }
    }
}
void renderRoundQuad(int x,int y,int w,int h,float r,uint32_t color){
    drawShape(NULL,0,0,x,y,w,h,r,color,false);
}
void renderGlassQuad(const void *bg,int bw,int bh,int x,int y,int w,int h,float r,uint32_t c,bool active){
    assert(bg&&bw==384&&bh==216);
    glass_count++;drawShape(bg,bw,bh,x,y,w,h,r,c,active);
}
static void grid(void)
{
    glassBackdrop();glassStartHints();glassGridDetails();glassBrandMark(GRID_X,13,31);
    for(int i=0;i<19;i++){
        int x=GRID_X+(i%GRID_COLS)*GRID_DX,y=GRID_Y+(i/GRID_COLS)*GRID_DY;
        glassTile(x,y,GRID_W,GRID_H,i==0);glassIconRim(x+31,y+11,88,88,i==0);
    }
    glassTile(footerButtonX(0),FOOTER_BTN_Y,FOOTER_BTN_W,FOOTER_BTN_H,false);
    glassTile(footerButtonX(1),FOOTER_BTN_Y,FOOTER_BTN_W,FOOTER_BTN_H,false);
    glassTabDock(22,656,1236,59);glassDockFocus(START_X,START_Y,START_W,START_H);glassDockFocus(190,661,160,49);
    glassBrandMark(START_X+12,START_Y+9,31);
}
static void ppm(const char *file)
{
    FILE *f=fopen(file,"wb"); assert(f);
    fprintf(f,"P6\n%d %d\n255\n",W,H);
    assert(fwrite(frame,sizeof(frame),1,f)==1&&fclose(f)==0);
}
static unsigned signature(void){
    unsigned hash=2166136261u;
    for(int y=0;y<H;y+=7)for(int x=0;x<W;x+=7)for(int c=0;c<3;c++)
        hash=(hash^frame[y][x][c])*16777619u;
    return hash;
}
static void prism_style(void){
    const char *names[]={"Prism Glass","OLED Black","Titanium","Midnight Blue","Emerald Glass","Amber Glass","Cyberpunk","Arctic White"};
    unsigned paint[8];
    for(int k=0;k<8;k++){
        prismGlassApply(k,55,35,0,true);
        assert(!strcmp(glassPaletteName(),names[k]));
        glassBackdrop();
        paint[k]=signature();
        for(int j=0;j<k;j++)assert(paint[k]!=paint[j]);
    }
    unsigned wait=invalidations;
    static uint8_t rgb[72][108][3];
    for(int y=0;y<72;y++)for(int x=0;x<108;x++){
        rgb[y][x][0]=x%3==0?250:17;
        rgb[y][x][1]=(3*x+y)%255;
        rgb[y][x][2]=y%4==0?221:22;
    }
    assert(!prismGlassSetWallpaperRgb(&rgb[0][0][0],108,72,17));
    assert(prismGlassSetWallpaperRgb(&rgb[0][0][0],108,72,108*3));
    assert(invalidations>wait);
    glassBackdrop();
    unsigned with_wallpaper=signature();
    assert(paint[7]!=with_wallpaper);
    memset(rgb,0,sizeof(rgb));
    glassBackdrop();
    assert(with_wallpaper==signature());  /* caller memory isn't retained */
    prismGlassApply(7,55,90,0,true);
    glassBackdrop();
    assert(with_wallpaper!=signature());
    prismGlassClearWallpaper();
    glassBackdrop();
    assert(paint[7]==signature());
    for(int mode=0;mode<PrismLayoutModeCount;mode++){
        PrismLayout layout=prismLayoutBuild(mode,100,(PrismRect){29,59,815,548});
        prismGlassApply(0,55,35,0,true);
        calls=glass_count=0;
        glassBackdrop();
        for(int y=0;y<layout.rows;y++)for(int x=0;x<layout.columns;x++){
            PrismRect p=prismLayoutCell(&layout,y,x,x==0&&y==0).glass;
            glassPrismTile(p.x,p.y,p.w,p.h,mode,x==0&&y==0,true);
        }
        assert(calls<135&&glass_count>0);
        prismGlassApply(0,55,35,0,false);
        glass_count=0;
        PrismRect p=prismLayoutCell(&layout,0,0,true).glass;
        glassPrismTile(p.x,p.y,p.w,p.h,mode,true,true);
        assert(glass_count==0); /* global fallback cannot call refraction */
    }
    prismGlassApply(0,32,35,100,true);
    glassBackdrop();
    prismGlassSetFrameTime(0);
    glassPrismTile(55,55,130,100,0,true,true);
    memcpy(first,frame,sizeof(first));
    glassBackdrop();
    prismGlassSetFrameTime(300);
    glassPrismTile(55,55,130,100,0,true,true);
    assert(memcmp(first,frame,sizeof(first)));
    puts("PASS: eight Prism palettes, constrained wallpaper cache, blur, fallback and timed bevel.");
}
static void prism_previews(const char *output){
    prismGlassApply(0,55,35,0,true);
    for(int mode=0;mode<PrismLayoutModeCount;mode++){
        PrismLayout layout=prismLayoutBuild(mode,100,(PrismRect){29,59,815,548});
        glassBackdrop();
        glassGridDetails();
        glassBrandMark(29,13,31);
        glassTabDock(22,651,1236,62);
        for(int y=0;y<layout.rows;y++)for(int x=0;x<layout.columns;x++){
            bool active=x==0&&y==0;
            PrismCell item=prismLayoutCell(&layout,y,x,active);
            PrismRect p=item.glass, art=item.icon, caption=item.title;
            glassPrismTile(p.x,p.y,p.w,p.h,mode,active,true);
            if(art.w>=20){
                glassIconRim(art.x,art.y,art.w,art.h,active);
                renderRoundQuad(art.x,art.y,art.w,art.h,6.f,0xe0302020u|(uint32_t)((x+2)*12));
                glassBrandMark(art.x+art.w/4,art.y+art.h/4,art.w/2);
            }
            renderRoundQuad(caption.x+3,caption.y+caption.h/2,caption.w*2/3,2,1.0f,0x806dc5e9u);
        }
        char path[512];
        int n=snprintf(path,sizeof(path),"%s/prism-layout-%d.ppm",output,mode);
        assert(n>0&&n<(int)sizeof(path));ppm(path);
    }
}
int main(int argc,char **argv)
{
    assert(argc==4||argc==5);
    assert(!strcmp(glassPaletteName(),"Amber"));
    grid();
    assert(calls<96&&glass_count>=20);
    assert(frame[GRID_Y][GRID_X+75][2]>frame[GRID_Y][GRID_X][2]); // smooth masked corner
    assert(frame[GRID_Y][GRID_X+75][2]>frame[GRID_Y][GRID_X+GRID_DX+75][2]); // focus rim
    memcpy(first,frame,sizeof(frame));
    grid();assert(!memcmp(first,frame,sizeof(first)));
    ppm(argv[1]);
    glassDialog(250,210,780,300,220,true,1.5f);
    assert(frame[445][980][2]>frame[425][980][2]);
    for(int i=0;i<3;i++){glassSetPalette(i);grid();assert(memcmp(first,frame,sizeof(first)));}
    glassSetPalette(2);glassBackdrop();assert(frame[0][0][0]==0&&frame[H-1][0][2]<=3);
    grid();ppm(argv[2]);
    glassSetPalette(3);grid();
    renderRect(0,0,1280,655,0x51090604u);glassTabDock(START_PANEL_X,START_PANEL_Y,START_PANEL_W,START_PANEL_H);
    glassBrandMark(48,START_PANEL_Y+19,40);
    for(int i=0;i<START_ITEMS;i++){
        int x=START_TILE_X+i%START_COLS*START_TILE_DX, y=START_TILE_Y+i/START_COLS*START_TILE_DY;
        if(!i)glassDockFocus(x,y,START_TILE_W,START_TILE_H);else glassTile(x,y,START_TILE_W,START_TILE_H,false);
    }
    ppm(argv[3]);
    glassDialog(520,240,240,240,160,true,NAN);
    prism_style();
    if(argc==5)prism_previews(argv[4]);
    puts("PASS: layered glass geometry, smooth corners, focus, OLED blacks, palette differences, determinism and bounded draw count");
}

#!/usr/bin/env python3
"""Exercise the actual shared transfer button geometry, fit and touch dispatch."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
import os

transfer=Path("switch2/transfer.c").read_text()
body=transfer[transfer.index("enum { TRANSFER_PRIMARY_X"):transfer.index("static void line(")]
header=r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

enum { interuimedium20=20, interuiregular18=18, HB_TRANSFER_ACTIVATE, HB_TRANSFER_BACK };
static struct {unsigned textColor;} themeCurrent;
static int x0,w0,action=-1;
static bool shrink;
static void glassDockFocus(int x,int y,int w,int h){
    assert(y==525&&h==51);x0=x;w0=w;
}
static void glassTile(int x,int y,int w,int h,bool focus){assert(!focus);glassDockFocus(x,y,w,h);}
static void hbTransferInput(int a){ action=a; }
static void GetTextDimensions(unsigned f,const char *label,uint32_t *w,uint32_t *h){
    (void)label;(void)h;*w=(f==20&&shrink)?280:242;
}
static void DrawPrismLabel(unsigned f,int x,int y,unsigned color,const char *label,int avail){
    (void)color;(void)label;
    assert(f==(shrink?18:20));
    assert(y==558&&x==x0+(w0-242)/2&&avail>=242&&x+avail==x0+w0-14);
}
'''
tests=r'''
int main(void){
    shrink=true;
    drawTransferButton(TRANSFER_PRIMARY_X,TRANSFER_PRIMARY_W,"A   Enable USBDirect",true);
    shrink=false;
    drawTransferButton(TRANSFER_SECONDARY_X,TRANSFER_SECONDARY_W,"B   Back / Stop",false);
    hbTransferTouch(306,525);assert(action==HB_TRANSFER_ACTIVATE);
    hbTransferTouch(974,575);assert(action==HB_TRANSFER_BACK);
    action=-1;
    hbTransferTouch(590,525);hbTransferTouch(306,576);hbTransferTouch(975,575);assert(action==-1);
    return 0;
}
'''
with TemporaryDirectory() as d:
    src=Path(d)/"transfer.c"
    exe=Path(d)/"transfer"
    src.write_text(header+body+tests)
    run(["cc","-DHB_PRISM_V2","-std=c11","-Wall","-Wextra","-Werror","-fno-pie","-no-pie",
         "-fsanitize=address,undefined",str(src),"-o",str(exe)],check=True)
    run([str(exe)],check=True,env={**os.environ,"ASAN_OPTIONS":"detect_leaks=0"})
print("Transfer action labels center and fit without changing touch targets: PASS")

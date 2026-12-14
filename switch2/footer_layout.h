/* SPDX-License-Identifier: ISC */
#pragma once
#include <stdbool.h>
// Same geometry for drawing and the existing X touch action.
enum {
    FOOTER_X=887, FOOTER_W=364, FOOTER_Y=612, FOOTER_H=40,
    FOOTER_BTN_X=899, FOOTER_BTN_Y=618, FOOTER_BTN_W=164, FOOTER_BTN_H=29,
    FOOTER_BTN_STEP=176, FOOTER_BASELINE=639
};
static inline int footerButtonX(int i){return FOOTER_BTN_X+i*FOOTER_BTN_STEP;}
static inline bool footerXHit(int x,int y){
    return x>=FOOTER_BTN_X&&x<FOOTER_BTN_X+FOOTER_BTN_W&&
           y>=FOOTER_BTN_Y&&y<FOOTER_BTN_Y+FOOTER_BTN_H;
}

/* SPDX-License-Identifier: ISC */
#include "../switch2/prism_library.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    assert(prismSearchMatches("  tOOl\t  mario ","Mario","Toolmaker","example.nro"));
    assert(prismSearchMatches("Finder NRO","File Finder","","finder.nro"));
    assert(!prismSearchMatches("mario tool","Mario",NULL,"demo.nro"));
    assert(!prismSearchMatches("xx","",NULL,NULL));
    assert(prismSearchMatches("","",NULL,NULL));
    assert(prismSearchMatches("Oï","Oïche",NULL,NULL));
    assert(!prismSearchMatches("Oï","Oñche",NULL,NULL));
    uint8_t rgb[12*12*4]={0};
    const uint32_t amber=0xff123456;
    assert(prismAccentRgb(NULL,12,12,4,amber)==amber);
    assert(prismAccentRgb(rgb,12,12,4,amber)==amber);
    assert(prismAccentRgb(rgb,3,300,4,amber)==amber);
    for(size_t i=0;i<sizeof(rgb);i+=4){rgb[i]=12;rgb[i+1]=205;rgb[i+2]=92;rgb[i+3]=255;}
    const uint32_t color=prismAccentRgb(rgb,12,12,4,amber);
    assert((color>>24)==255);
    assert(((color>>8)&255) > (color&255));
    assert(((color>>8)&255) > ((color>>16)&255));
    puts("Prism library matching and accent: 13/13");
}

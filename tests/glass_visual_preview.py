#!/usr/bin/env python3
"""Composite representative app artwork and text over the host skin draw."""
from pathlib import Path
import sys
from PIL import Image, ImageDraw, ImageFont
im=Image.open(sys.argv[1]).convert("RGB")
d=ImageDraw.Draw(im)
normal="/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf"
strong="/usr/share/fonts/truetype/noto/NotoSans-Bold.ttf"
def t(x,y,v,s=18,c="#f1f9ff",bold=False,anchor="lt"):
    d.text((x,y),v,font=ImageFont.truetype(strong if bold else normal,s),fill=c,anchor=anchor)
def app(x,y,s,tag,a,b):
    box=Image.new("RGB",(s,s))
    target=box.load()
    for j in range(s):
        for i in range(s):
            glow=max(0,1-((i/s-.23)**2+(j/s-.15)**2))*.45
            f=min(1,(i+j)/(s*2)+glow)
            target[i,j]=tuple(round(k+(m-k)*f) for k,m in zip(a,b))
    im.paste(box,(x,y))
    t(x+s//2,y+s//2,tag, int(s*.31),"#f1faff",True,"mm")
t(42,33,"hbmenu",31,bold=True);t(184,51,"v3.6.1",15,"#a6c8dd")
t(42,72,"Nintendo Switch 2",13,"#abc9db")
t(1187,37,"13:20",20,anchor="rt")
d.rounded_rectangle((1199,40,1234,54),radius=4,outline="#cadeee",width=2)
d.rectangle((1202,43,1226,51),fill="#8ce5ee")
d.rectangle((1235,44,1237,50),fill="#cadeee")
t(490,130,"NS2x  /  LIQUID GLASS",18,"#7be0fa",True)
t(490,168,"NS2xZilla",32,bold=True);t(490,204,"Author: blueshockz47",14,"#d4e5f1")
t(490,227,"Version: 1.0.5-SMB5",14,"#d4e5f1")
t(30,434,"HOMEBREW APPS",18,"#b1d0e5",True)
items=[("NS2xZilla","Z",(9,30,66),(54,189,192)),("BrewStore","B",(21,46,87),(98,179,248)),("NS2xGBX","GX",(53,25,103),(156,104,235)),("NS2xPSP","P",(29,49,78),(105,156,242)),("NS2xN64","64",(58,34,120),(186,123,236)),("NS2xSNES","S",(34,24,79),(125,105,227)),("NS2xNES","N",(65,27,42),(229,101,135))]
app(117,110,256,*items[0][1:])
for i,(title,tag,a,b) in enumerate(items):
    x=29+i*170;t(x+12,488,title,17);app(x+14,519,112,tag,a,b)
t(40,676,"sdmc:/switch",18,"#d1e4f2")
for x,v in [(695,"X  Star"),(793,"-  Themes"),(932,"Y  NetLoader"),(1110,"A  Launch")]: t(x,676,v,17)
im.save(sys.argv[2],optimize=True)

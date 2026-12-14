#!/usr/bin/env python3
"""Add representative art and labels over the real host grid background."""
import sys
from PIL import Image,ImageDraw,ImageFont
im=Image.open(sys.argv[1]).convert("RGB")
d=ImageDraw.Draw(im)
normal="/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf"
strong="/usr/share/fonts/truetype/noto/NotoSans-Bold.ttf"
def text(x,y,s,px,fill="#f1f9ff",bold=False,anchor="lt"):
    d.text((x,y),s,font=ImageFont.truetype(strong if bold else normal,px),fill=fill,anchor=anchor)
def app(x,y,s,tag,a,b):
    box=Image.new("RGB",(s,s)); pix=box.load()
    for j in range(s):
        for i in range(s):
            f=min(1,(i+j)/s*.37+max(0,1-((i/s-.24)**2+(j/s-.15)**2))*.4)
            pix[i,j]=tuple(round(k+(m-k)*f) for k,m in zip(a,b))
    mask=Image.new("L",(s,s)); ImageDraw.Draw(mask).rounded_rectangle((0,0,s-1,s-1),radius=6,fill=255)
    im.paste(box,(x,y),mask);text(x+s//2,y+s//2,tag,int(s*(.23 if len(tag)>3 else .31)),bold=True,anchor="mm")
entries=[("N Launcher","N"),("NS2xPCSX2","P2"),("NS2x3DSPRO","3D"),("NS2xDolphin","D"),("NS2xEden","EDEN"),("NS2xGBX","GX"),("NS2xN64","64"),("NS2xNasBrew","B"),("NS2xNES","N"),("NS2xPCSX","PS"),("NS2xPCSX2","P2"),("NS2xPSP","P"),("NS2xSNES","S"),("NS2xUSBDirect","U"),("NS2xZilla","Z"),("Blacklist Tool","BT"),("Checkpoint","C"),("NS2xNetDiag","ND"),("NS2xVITA","V")]
colors=[((9,30,66),(54,189,192)),((21,46,87),(98,179,248)),((53,25,103),(156,104,235)),((29,49,78),(105,156,242)),((58,34,120),(186,123,236)),((34,24,79),(125,105,227)),((65,27,42),(229,101,135))]
text(70,20,"HBmenu-PRO MAX",20,bold=True);text(768,20,"APPS  /  19",18,"#dbf0fb",anchor="mt")
for i,title in enumerate(["Apps","Emulators","Launchers","Games","Media","Tools"]):
    text(270+i*173,687,title,20,bold=i==0,anchor="mm")
text(88,676,"Start",20)
for x,key in [(163,"L"),(1217,"R")]:
    d.rounded_rectangle((x,670,x+24,699),radius=7,fill="#262033",outline="#ffd792")
    text(x+12,684,key,20,bold=True,anchor="mm")
text(912,82,"NS2x  /  LIQUID GLASS",14,"#7be0fa",True)
app(941,115,256,"N",*colors[0]);text(910,399,"N Launcher",30,bold=True)
text(912,446,"Selected app details",18);text(912,473,"Version: 0.0.45",18)
for i,(title,tag) in enumerate(entries):
    x=29+(i%5)*166;y=59+(i//5)*140
    app(x+31,y+11,88,tag,*colors[i%len(colors)]);text(x+11,y+107,title,17)
text(98,624,"R3  Organize",15,anchor="mt")
for x,letter,title in [(899,"X","Unstar"),(1075,"Y","NetLoader")]:
    d.ellipse((x+7,622,x+28,643),fill="#2c1621",outline="#d5c6fd")
    text(x+17,633,letter,13,anchor="mm")
    text(x+36,626,title,16)
if len(sys.argv)>3 and sys.argv[3]=="drawer":
    # Replace the synthetic tile art with the real drawer layer where it is visible.
    overlay=Image.open(sys.argv[1]).convert("RGB")
    im.paste(overlay.crop((25,421,486,649)),(25,421))
    text(99,438,"Start",30,bold=True)
    text(100,471,"sdmc:/switch",14,"#c7d2ea")
    options=["USBDirect","Zilla FTP","Hide folders","Theme: Amber"]
    for i,option in enumerate(options):text(60+(i%2)*220,513+(i//2)*49,option,18)
im.save(sys.argv[2],optimize=True)

#!/usr/bin/env python3
"""Regenerate the NRO icon and 48 px transparent Start mark from the same SVG.
Run from the source root with Inkscape and ImageMagick installed."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
import re
svg=Path("switch2/vectors/app_icon.svg")
art=svg.read_text()
defs=re.search(r'<defs>.*?</defs>',art,re.S).group(0)
mark=re.search(r'<g transform="translate\(53 33\) scale\(6\.25\)"([^>]+)>.*?</g>',art,re.S).group(0)
mark=mark.replace(' transform="translate(53 33) scale(6.25)"','',1)
mark='<svg xmlns="http://www.w3.org/2000/svg" width="48" height="48" viewBox="0 -1 24 24">'+defs+mark+'</svg>'
def call(*args,**kw):
    return run(args,check=True,**kw)
with TemporaryDirectory() as work:
    app_png=Path(work)/"app.png"
    mark_svg=Path(work)/"prism.svg"
    mark_png=Path(work)/"prism.png"
    mark_svg.write_text(mark)
    call("inkscape",str(svg),"--export-filename="+str(app_png),"--export-width=512","--export-height=512")
    call("magick",str(app_png),"-resize","256x256","-strip","-sampling-factor","4:4:4","-quality","95","switch2/icon.jpg")
    call("inkscape",str(mark_svg),"--export-filename="+str(mark_png))
    rgba=call("magick",str(mark_png),"-depth","8","rgba:-",capture_output=True).stdout
assert len(rgba)==48*48*4
rows=["    "+", ".join(map(str,rgba[i:i+24]))+"," for i in range(0,len(rgba),24)]
Path("switch2/brand_mark.h").write_text("/* SPDX-License-Identifier: ISC */\n/* Generated from vectors/app_icon.svg by make_brand.py. */\n#pragma once\n#include <stdint.h>\nenum { BRAND_MARK_SIZE=48 };\nstatic const uint8_t brand_mark_rgba[48*48*4]={\n"+"\n".join(rows)+"\n};\n")

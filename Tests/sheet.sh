#!/bin/sh
# Lipeste mai multe capturi una langa alta: sheet.sh iesire.png nume...
o=$1; shift; python3 - "$o" "$@" <<'P'
import sys
from PIL import Image
ims=[Image.open(f'build/shots/{n}.png').convert('RGB') for n in sys.argv[2:]]
o=Image.new('RGB',(sum(i.width for i in ims),max(i.height for i in ims)));x=0
for i in ims:o.paste(i,(x,0));x+=i.width
o.save(sys.argv[1])
P

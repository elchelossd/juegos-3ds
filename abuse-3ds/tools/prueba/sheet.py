import sys,glob
from PIL import Image
fs=[f'/tmp/claude-0/s/871432339940/scratchpad/ab/r/{n}.ppm' for n in sys.argv[2:]]
ims=[Image.open(f) for f in fs]; c=min(4,len(ims)); r=(len(ims)+c-1)//c
o=Image.new('RGB',(c*408,r*488),(90,0,90))
for i,m in enumerate(ims): o.paste(m,((i%c)*408,(i//c)*488))
o.save(sys.argv[1])

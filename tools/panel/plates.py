"""The two renders as the plugin wants them: the dark panel whole; of the lit one only where it differs (the keys, the two-way
   knobs' names, the LEDs' names, the effects' rows - PanelLayout.h knows where), the rest black: it costs nothing."""
import re, sys
import cv2, numpy as np
off,on,res=sys.argv[1:4]
a=cv2.imread(off); b=cv2.imread(on); K=a.shape[1]/2200
L=open(__file__.replace("tools/panel/plates.py","src/PanelLayout.h") if "tools/panel" in __file__ else "../../src/PanelLayout.h").read()
nums=lambda name:[[float(x.strip().rstrip("f")) for x in re.findall(r"-?[\d.]+f",row)] for row in re.findall(r"\{([^{}]*)\}",L.split(name+"[] = {")[1].split("};")[0])]
rects=[(x-w/2-10,y-h/2-10,w+20,h+20) for x,y,w,h in nums("KEYS")]
rects+=[(x-w/2-6,y+r*1.17+2,w+12,58) for x,y,r,w in nums("KNOBS")]
rects+=[(x,y-16,w+6,32) for n in ("ROUTE","LFOMODE") for x,y,w in nums(n)]
rects+=[(1236,1078,858,212)]
m=np.zeros(b.shape[:2],bool)
for x,y,w,h in rects: m[int(y*K)//16*16:-(-int((y+h)*K)//16)*16, int(x*K)//16*16:-(-int((x+w)*K)//16)*16]=True
b[~m]=0
q=[cv2.IMWRITE_JPEG_QUALITY,90,cv2.IMWRITE_JPEG_SAMPLING_FACTOR,0x111111]
cv2.imwrite(res+"/panel-off.jpg",a,q); cv2.imwrite(res+"/panel-on.jpg",b,q)

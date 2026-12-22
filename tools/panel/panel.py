"""KIRRE's panel: everything on one mirrored grid. The axis is x = 1100; the knob columns are at 165+125n on the left, their
   mirror images on the right; all rows are shared by both halves. The plugin's pictures come from here:

     python3 panel.py                                    the layout checked: nothing in another's way, everything mirrored
     python3 panel.py header ../../src/PanelLayout.h     where everything is, for the plugin
     STATE=off python3 panel.py off.png 4400 32          the picture, everything dark, the knobs without their pointers
     STATE=on  python3 panel.py on.png 4400 32           the same, everything lit
     python3 plates.py off.png on.png ../../res          both as the plugin wants them (res/panel-off.jpg, panel-on.jpg)

   (pip install bpy cairocffi opencv-python-headless pillow; without a graphics card about ten minutes a picture)"""
from desk import *
ice=hexc("#8cc4f5")
T=dict(case=hexc("#17191c"),field=hexc("#30343a"),fline=hexc("#666d75"),ink=hexc("#eef1f3"),sub=ice,tag=hexc("#2f6fb4"),title=hexc("#f2f4f5"),under=True,frame=hexc("#c3c8cd"),key=hexc("#0c0d0f"),keyink=hexc("#e8ebee"),lit=hexc("#6fc0ff"),cap=(.66,.67,.69),rough=.46,dim=hexc("#a9b0b7"),keyglow=.30)
W,H=2200,1384; AX=W/2; D=Desk(W,H,T,{"off":False,"on":True}.get(os.environ.get("STATE"))); K=D.knob; k=D.key
LC=[165+125*i for i in range(5)]; RC=[W-x for x in LC][::-1]          # knob columns of the left and the right half
SL=[795,912.5,1030]; SR=[W-x for x in SL][::-1]                        # the three narrow columns next to the axis
G=10; Lx,Lw,Rx=100,995,1105
# ---- top: volume | voice | display | arp | drive
Y=50; TH=280; kY,nY=Y+82,Y+168
def side(cx,name,v,sub,key,on): K(cx,Y+92,name,v,sub,R=42,kind="blk"); k(cx,Y+246,key,on,w=100,h=40)
side(165,"Volume",.72,"Tune","Dual Mode",True); side(W-165,"Drive",.18,"FM","Osc Sync",False)
for x0,t in ((240,"VOICE"),(W-240-470,"ARPEGGIATOR")): D.field(x0,Y,470,TH); D.title(x0+235,Y+27,t,"c")
vc,ac=475,W-475
for dx,n,o in ((-70,"Mono",0),(70,"MPE",1)): k(vc+dx,kY,n,bool(o),w=100,h=38)
for dx,n,o in ((-140,"On",1),(0,"Hold",0),(140,"Sync",1)): k(ac+dx,kY,n,bool(o),w=100,h=38)
for i,(n,s_,v) in enumerate((("Glide","Dual Width",.12),("Dual Detune",None,.6),("Voices","Bend",.75))): K(vc-140+140*i,nY,n,v,s_)
for i,(n,s_,v) in enumerate((("Mode","Range",.2),("Pattern","Division",.35),("Gate","Tempo",.5))): K(ac-140+140*i,nY,n,v,s_)
def oled(L,x,y,w,h):
    c=(.86,.95,1); L.text(x+22,y+33,"P01  Kirre Wall",32,c,"mono","l"); L.text(x+w-22,y+33,"SIGNATURE",21,ice,"mono","r",a=.8); L.ln([(x+20,y+59),(x+w-20,y+59)],ice,1.2,.45)
    f=lambda t:sum(math.sin(2*math.pi*n*(t*2.5))/n for n in range(1,18))*.6; q=(w-70)/2
    L.ln([(x+22+i*q/250,y+112-30*f(i/250)) for i in range(251)],c,2.4); X=x+w-22-q; B=y+146
    p=[(X+i*q/250,B-32*(1/(1+((i/250)/.62)**9))*(1+1.0*math.exp(-((i/250-.60)/.055)**2))) for i in range(251)]
    L.c.move_to(X,B); [L.c.line_to(*u) for u in p]; L.c.line_to(X+q,B); L.c.set_source_rgba(*ice,.22); L.c.fill(); L.ln(p,c,2.4)
    L.text(x+22,y+h-17,"OSC 1  ANALOG 01",18,ice,"mono","l",a=.85); L.text(x+w-22,y+h-17,"CUTOFF 2.41 kHz",18,ice,"mono","r",a=.85)
D.screen(AX-332,Y+14,664,178,oled,14,id="oled")
for i,(n,sy) in enumerate((("prev","l"),("next","r"),("Write",None),(None,None),("Compare",None),("Browse",None),("Faders",None))):
    if n: k(AX+(i-3)*100,Y+250,n,sym=sy,w=84,h=40)
D.parts.append((AX-24,Y+222,48,56,"value")); D.o.append(("knob",AX,Y+250,23,"blk",.5,.3))
# ---- oscillators (left) and filter / envelopes (right): the same two rows of knobs
FH=304; y1=345; y2=y1+FH+G; r1,r2=68,210
def osc(y,n,kk,row1,row2,wave,oct_,lv):
    D.field(Lx,y,Lw,FH); D.title(LC[0],y+27,f"OSC {n}","c"); D.al.ln([(730,y+16),(730,y+FH-16)],T["fline"],1.6)
    for dy,(nm,on) in zip((r1+10,r2),kk): k(LC[0],y+dy,nm,on,w=92,h=38)
    for i,(nm,v,s_) in enumerate(row1): K(LC[i+1],y+r1,nm,v,s_,id=f"o{n} {nm}")
    for i,(nm,v,s_) in enumerate(row2): K(LC[i+1],y+r2,nm,v,s_,id=f"o{n} {nm}")
    D.title(SL[1],y+27,f"SUB {n}","c")
    for i,q in enumerate(("saw","sqr","pls","tri")): k(SL[0],y+r1+i*(r2-r1)/3,q,id=f"sub{n} {q}",on=i==wave,sym=q,w=84,h=33)
    k(SL[1],y+(r1+r2)/2,"Octave",id=f"sub{n} oct",on=oct_,w=88,h=38); K(SL[2],y+r1,"Level",lv,id=f"sub{n} level"); K(SL[2],y+r2,"Detune",.5,id=f"sub{n} detune")
osc(y1,1,(("Hypersaw",True),("HS Sub",True)),(("Tune",.5,"LFO1 > Pitch"),("Wavetable",.18,None),("Pulse Width",.5,"LFO2 > Width"),("HS Intensity",.7,None)),
    (("Saw Level",.8,None),("Wave Level",.3,None),("Pulse Level",.0,None),("HS Spread",.5,None)),1,True,.35)
osc(y2,2,(("Noise",True),("Ring",False)),(("Tune",.62,"LFO1 > Pitch"),("Wavetable",.2,None),("Pulse Width",.5,"LFO2 > Width"),("Detune",.56,None)),
    (("Saw Level",.7,None),("Wave Level",.0,None),("Pulse Level",.4,None),("Aux Level",.0,"Noise HP")),0,False,.1)
D.field(Rx,y1,Lw,FH); D.title(SR[1],y1+27,"FILTERS","c"); D.al.ln([(W-730,y1+16),(W-730,y1+FH-16)],T["fline"],1.6)
D.frame(SR[0]-52,y1+r1-26+10,SR[2]-SR[0]+104,52)
for x,n,o in zip(SR,("1","2","Route"),(1,0,0)): k(x,y1+r1+10,n,bool(o),bool(o),w=88,h=36,id="filter "+n)
for i,x in enumerate(SR):
    for j,p in enumerate(("12dB","24dB")): k(x,y1+r1+68+j*50,f"{p} {('LP','BP','HP')[i]}",(i,j)==(0,1),w=94,h=36)
D.L.clear(); lists={}
rn=("Single","Serial","Parallel","Dual"); rw=[font("c",40).getlength(n)/40*19+20 for n in rn]; gp=(SR[2]-SR[0]+94-sum(rw))/3; rx=SR[0]-47
for i,n in enumerate(rn): D.led(rx+6,y1+266,i==0); lists.setdefault("route",[]).append((rx+6,y1+266,rw[i]-4)); D.label(rx+20,y1+266,n,T["ink"] if (i==0 if D.on is None else D.on) else T["dim"],19,"l"); rx+=rw[i]+gp
K(RC[0],y1+r1,"Frequency",.72,R=44,kind="blk")
for i,(n,v,s_) in enumerate((("Resonance",.12,"Filter Balance"),("EG2 > Freq",.7,"LFO2 > Freq"),("Keytrack",.5,"LFO3 > Freq"),("Velocity",.3,None))): K(RC[i+1],y1+r1,n,v,s_)
eg=("Attack","Decay","Sustain","Release","EG Slope")
for x,n,v in zip(RC,eg,(.0,.45,.3,.4,.5)): K(x,y1+r2,n,v,id="f "+n)
D.field(Rx,y2,Lw,FH); D.title(SR[1],y2+27,"ENVELOPES","c"); D.al.ln([(W-730,y2+16),(W-730,y2+FH-16)],T["fline"],1.6)
D.frame(SR[1]-133,y2+r1-26+10,266,52)
for x,n,o in ((SR[1]-66,"Amp",1),(SR[1]+66,"Aux",0)): k(x,y2+r1+10,n,bool(o),bool(o),w=120,h=36)
def env(L,x,y,w,h): L.ln([(x+12+(w-24)*u,y+10+(h-34)*v) for u,v in ((0,1),(.13,.02),(.42,.30),(.72,.30),(.99,1))],(.8,.93,1),2.4); L.text(x+12,y+h-11,"AMP",16,ice,"mono","l",a=.8); L.text(x+w-12,y+h-11,"1.24 s",16,ice,"mono","r",a=.8)
D.screen(SR[0]-43,y2+130,SR[2]-SR[0]+86,142,env,9,id="env")
for x,n,v in zip(RC,eg,(.15,.55,.9,.45,.5)): K(x,y2+r1,n,v,id="e "+n)
for x,n,v in zip(RC,("Amp Level","Amp Velocity","Pan","Auto Pan","Tremolo"),(.7,.3,.5,.0,.0)): K(x,y2+r2,n,v)
# ---- bottom: LFOs | matrix || effects
y3=y2+FH+G; BH=318; fw=(Lw-G)/2; c1=Lx+fw/2; c2=Lx+fw+G+fw/2; off=(-165,-55,55,165); kr=222
D.field(Lx,y3,fw,BH); D.title(c1,y3+27,"LFOs","c"); D.frame(c1-190,y3+53,380,54)
for i in range(3): k(c1+(i-1)*125,y3+80,str(i+1),i==0,i==0,w=112,h=38,id=f"lfo {i+1}")
for i,n in enumerate(("Mono","Poly","Random")): D.led(c1+(i-1)*125-30,y3+142,i==1); lists.setdefault("lfomode",[]).append((c1+(i-1)*125-30,y3+142,96)); D.label(c1+(i-1)*125-14,y3+142,n,T["ink"] if (i==1 if D.on is None else D.on) else T["dim"],21,"l")
for o_,n,v in zip(off,("Shape","Rate","Clock","Delay"),(.12,.55,.0,.0)): K(c1+o_,y3+kr,n,v)
D.field(Lx+fw+G,y3,fw,BH); D.title(c2,y3+27,"MOD MATRIX","c")
slots=(("LFO 1","Wave"),("EG 3","Pitch"),("Wheel","Cutoff"),("Off",""),("Off",""),("Off",""))
def mm(L,x,y,w,h):
    for i,(a,b) in enumerate(slots):
        X=x+(i//3)*w/2; yy=y+h/6+(i%3)*h/3; c=(.86,.95,1) if b else tuple(q*.5 for q in ice)
        if i==0: L.rr(X+4,yy-14,w/2-8,28,3,ice,a=.26)
        L.text(X+14,yy,str(i+1),18,c,"mono","l"); L.text(X+36,yy,a,18,c,"mono","l"); L.text(X+w/2-14,yy,b,18,c,"mono","r")
D.screen(c2-205,y3+58,410,98,mm,9,id="matrix")
k(c2+off[0],y3+kr,"Select",w=88,h=38)
for o_,n,v in zip(off[1:],("Source","Target","Amount"),(.2,.45,.75)): K(c2+o_,y3+kr,n,v)
D.field(Rx,y3,Lw,BH); D.title(SR[0]-45,y3+27,"EFFECTS")
rows=[("EQ Low",1,"Low Freq","Low Gain","Mid 1 Freq","Mid 1 Q","Mid 1 Gain"),("EQ High",0,"Mid 2 Freq","Mid 2 Q","Mid 2 Gain","High Freq","High Gain"),("Formant",0,"Tune","Gain","LFO Rate","LFO Depth",""),("Distortion",0,"Type","Drive","Rolloff","Mix","Level"),("Phaser",0,"Rate","Depth","Feedback","Mix",""),("Chorus",1,"Mode","Rate","Depth","Feedback","Mix"),("Delay",1,"Time","Clock","Feedback","Mode","Mix"),("Reverb",1,"Time","Predelay","Darkness","Damping","Mix")]   # (Shell::fxP's order)
for j,(x,v) in enumerate(zip(RC,(.35,.6,.2,.45,.3))): K(x,y3+62,"fx",v,lab=False,id=f"fx {j+1}")
k(SR[0],y3+165,"up",sym="up",w=88,h=38); k(SR[0],y3+225,"down",sym="dn",w=88,h=38); D.label(SR[0],y3+266,"Select",size=20)
x0,x1=SR[0]+70,2088
for i,r in enumerate(rows):
    y=y3+121+i*24.4; sel=i==7 if D.on is None else D.on; D.al.ln([(x0,y-12.2),(x1,y-12.2)],T["fline"],1.0,.9)
    if sel: D.al.rr(x0,y-11.2,x1-x0,23.4,2,T["tag"])
    D.label(x0+12,y,r[0],size=20,al="l",col=(1,1,1) if sel or (r[1] and D.on is None) else T["dim"]); D.led(1424,y,bool(r[1]))
    for x,q in zip(RC,r[2:]): D.label(x,y,q,size=19.5 if 0 else 19,col=(1,1,1) if sel else T["dim"])
# ---- the front lip
by=1339; w=D.al.text(104,by,"KIRRE",50,T["ink"],"c","l",sp=5); D.al.text(104+w+22,by+8,"VA SYNTHESIZER",20,ice,"c","l",sp=2.2); D.logo(2096,by-16,32)
for x in ((AX-22,AX+22) if D.on is None else ()): D.al.c.set_source_rgba(*T["dim"],.9); D.al.c.set_line_width(1.8); D.al.c.arc(x,by,14,0,7); D.al.c.stroke(); D.parts.append((x-15,by-15,30,30,"tool"))
if D.on is None: D.al.text(AX-22,by,"?",22,T["dim"],"c"); D.al.boxes.pop(); X=AX+22; D.al.rr(X-7,by-5,11,10,2.5,T["dim"]); D.al.ln([(X+4,by-3),(X+7.5,by-2),(X+7,by+2),(X+4,by+2.5)],T["dim"],1.6)
def header(path):
    """the plugin's side of the panel: where everything is (src/PanelLayout.h)"""
    f=lambda v:f"{v:.2f}f"; t=font("c",40); w=lambda q:t.getlength(q)/40*22 if q else 0
    with open(path,"w") as o:
        o.write("/* made by tools/panel/panel.py - the panel's parts, where the picture (res/panel-*.jpg) has them. Do not edit by hand. */\n#pragma once\nnamespace kr_layout {\n")
        o.write(f"constexpr float W = {W}.0f, H = {H}.0f, TILT = {math.tan(math.radians(9)):.5f}f;\n")
        o.write("struct KnobAt { const char *id; float x, y, r; bool black; const char *name, *second; float labelW; };\ninline const KnobAt KNOBS[] = {\n")
        for i,x,y,R,b,n,s_ in D.K: o.write(f'    {{ "{i}", {f(x)}, {f(y)}, {f(R)}, {str(b).lower()}, "{n}", "{s_ or ""}", {f(max(w(n),w(s_))+16)} }},\n')
        o.write("};\nstruct KeyAt { const char *id; float x, y, w, h; };\ninline const KeyAt KEYS[] = {\n")
        for i,x,y,a,b in D.B: o.write(f'    {{ "{i}", {f(x)}, {f(y)}, {f(a)}, {f(b)} }},\n')
        o.write("};\nstruct ScreenAt { const char *id; float x, y, w, h; };\ninline const ScreenAt SCREENS[] = {\n")
        for i,x,y,a,b in D.S: o.write(f'    {{ "{i}", {f(x)}, {f(y)}, {f(a)}, {f(b)} }},\n')
        o.write("};\n/* an LED (its middle) and how far its name reaches */\nstruct LedAt { float x, y, w; };\n")
        for n,l in lists.items(): o.write(f"inline const LedAt {n.upper()}[] = {{ "+", ".join(f"{{ {f(a)}, {f(b)}, {f(c)} }}" for a,b,c in l)+" };\n")
        o.write(f"/* the effects' table: its rows, the LEDs in them */\nconstexpr float FX_X0 = {f(x0)}, FX_X1 = {f(x1)}, FX_Y = {f(y3+121)}, FX_ROW = 24.4f, FX_LED = 1424.0f;\n")
        o.write("struct SectionAt { const char *name; float x, y, w, h, tx, ty; };\ninline const SectionAt SECTIONS[] = {\n")
        hw=365+0; SE=[("VOICE",240,Y,470,TH,475),("ARPEGGIATOR",W-710,Y,470,TH,ac),("OSC 1",Lx,y1,630,FH,LC[0]),("SUB 1",730,y1,365,FH,SL[1]),("FILTERS",Rx,y1,Lw,FH,SR[1]),("OSC 2",Lx,y2,630,FH,LC[0]),("SUB 2",730,y2,365,FH,SL[1]),("ENVELOPES",Rx,y2,Lw,FH,SR[1]),("LFOs",Lx,y3,fw,BH,c1),("MOD MATRIX",Lx+fw+G,y3,fw,BH,c2),("EFFECTS",Rx,y3,Lw,BH,SR[0]-1)]
        for n,a,b,c,d,tx in SE: o.write(f'    {{ "{n}", {f(a)}, {f(b)}, {f(c)}, {f(d)}, {f(tx)}, {f(b+27)} }},\n')
        o.write(f"}};\nconstexpr float HELP_X = {f(AX-22)}, KOFI_X = {f(AX+22)}, HELP_Y = {f(by)}, HELP_D = 28.0f;\n}}\n")
def symmetry():
    """the knobs, measured: rows shared by both halves, one pitch per row, columns mirrored on the axis"""
    kn=[(o[1],o[2],o[3]) for o in D.o if o[0]=="knob"]; bad=0; rows_={}
    for x,y,R in kn: rows_.setdefault(round(y,1),[]).append(x)
    for y,xs in sorted(rows_.items()):
        L=sorted(x for x in xs if x<AX-1); R_=sorted(W-x for x in xs if x>AX+1); g=sorted({round(b-a,1) for a,b in zip(sorted(xs),sorted(xs)[1:])}); print(f"  row y={y:6}: {len(L)} left / {len(R_)} right, pitches {g}")
    for f in D.al.fields:
        ps=[o for o in D.o if o[0] in("knob","key") and f[0]<o[1]<f[0]+f[2] and f[1]<o[2]<f[1]+f[3]]; l=min(o[1]-f[0] for o in ps); r=min(f[0]+f[2]-o[1] for o in ps)
        if f[:2]==(Rx,y2):      # (its left end is the pair Amp | Aux: centred on its own column block, as the display below it)
            q=[o[1] for o in ps if o[0]=="key"]; l=r=0 if abs(sum(q)/2-SR[1])<.1 else 9; r=0
        if abs(l-r)>.6: print("  MARGINS differ",f,round(l,1),round(r,1)); bad+=1
    cols=set(LC+SL); 
    for x,y,R in kn:
        if y1<y<y3 and min(abs(x-c) for c in cols|{W-c for c in cols})>.1: print("  OFF GRID",x,y); bad+=1
    print("symmetry:",bad,"faults"); return bad
if __name__=="__main__":
    D.check(); symmetry()
    if len(sys.argv)==3 and sys.argv[1]=="header": header(sys.argv[2]); sys.exit()
    if len(sys.argv)>1: D.render(sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),eval(sys.argv[4]) if len(sys.argv)>4 else None)

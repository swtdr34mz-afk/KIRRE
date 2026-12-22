from desk import *
cop=hexc("#f0a368"); ink=hexc("#f0ece4")
T=dict(case=hexc("#1c4d54"),field=hexc("#121618"),fline=hexc("#2b3336"),ink=ink,sub=cop,tag=hexc("#8a4a22"),title=cop,tfont="b",tsize=22,tsp=2,frame=cop,key=hexc("#0a0b0c"),keyink=hexc("#ded9cf"),lit=hexc("#ff9a4a"),cap=(.66,.67,.69),rough=.40,dim=hexc("#9aa3a3"),ticks=True,lgap=20,collar=(.72,.36,.17),keyglow=.42,coat=(.36,.5),lsize=21)
W,H=2200,1330; D=Desk(W,H,T); K=D.knob; k=D.key; f=lambda *a,**q:D.field(*a,plate=True,r=7,**q)
D.al.text(96,110,"KIRRE",84,ink,"P","l",sp=7,maxw=300); D.al.text(99,172,"VIRTUAL ANALOG",20,cop,"b","l",sp=4.6)
def main(L,x,y,w,h):
    c=(1,.86,.72); L.text(x+18,y+30,"P01",32,c,"mono","l"); L.text(x+92,y+30,"Kirre Wall",32,c,"mono","l"); L.text(x+w-16,y+30,"SIGNATURE",20,cop,"mono","r",a=.85); L.ln([(x+16,y+54),(x+w-16,y+54)],cop,1.2,.5)
    fn=lambda t:sum(math.sin(2*math.pi*n*(t*2.5))/n for n in range(1,18))*.6
    for q,(a,b) in enumerate(((x+18,"OSC 1"),(x+18+(w-36)/2+6,"OSC 2"))):
        ww=(w-36)/2-12; L.ln([(a+i*ww/200,y+98-28*fn(i/200*(1 if q==0 else .7))) for i in range(201)],c,2.3); L.text(a,y+h-12,b,18,cop,"mono","l",a=.9)
f(412,40,560,240); D.screen(430,58,524,152,main,8)
for i,(n,sy) in enumerate((("prev","l"),("next","r"))): k(464+i*76,252,n,sym=sy)
for i,n in enumerate(("Browse","Write","Compare","Panel")): k(632+i*96,252,n,w=82)
f(984,40,444,240,title="VOICE"); 
for i,(n,o) in enumerate((("Dual",1),("Mono",0),("MPE",1))): k(1182+i*82,68,n,bool(o),w=72)
for i,(n,v,b) in enumerate((("Detune",.6,1),("Width",.7,0),("Glide",.0,0),("Bend",.2,0),("Voices",1,0))): K(1030+i*88,170,n,v,R=26,bi=b)
f(1440,40,470,240,title="ARPEGGIATOR")
for i,(n,o) in enumerate((("On",0),("Hold",0),("Sync",1))): k(1688+i*74,68,n,bool(o),w=64)
for i,(n,v) in enumerate((("Mode",.0),("Range",.33),("Pattern",.1),("Div",.4),("Gate",.5),("Tempo",.5))): K(1480+i*78,170,n,v,R=23)
f(1922,40,188,240,title="MASTER",ta="c"); K(2016,152,"Volume",.72,R=42,kind="collar")
y0=292
f(90,y0,470,316,title="OSC 1"); f(572,y0,570,316,title="OSC 2")
for j,ns in enumerate(([("Tune",.5),("Wavetable",.15),("Width",.5),("Vibrato",.5)],[("Saw",.8),("Wave",.35),("Pulse",.0),("PWM",.0)])):
    for i,(n,v) in enumerate(ns): K(150+i*116,y0+98+j*132,n,v)
for j,ns in enumerate(([("Tune",.72),("Detune",.56),("Wavetable",.18),("Width",.5),("Vibrato",.5)],[("Saw",.7),("Wave",.0),("Pulse",.4),("PWM",.0),("FM",.0)])):
    for i,(n,v) in enumerate(ns): K(632+i*112,y0+98+j*132,n,v)
f(1154,y0,420,316,title="SUBS")
for j in range(2):
    y=y0+98+j*132; 
    for i,q in enumerate(("saw","sqr","pls","tri")): k(1192+i*56,y-14,q,i==(1 if j==0 else 0),sym=q,w=48)
    D.label(1170,y+26,f"Sub {j+1}",al="l",col=cop); k(1360,y+26,"-1 Oct",j==0,w=66,h=28,size=18)
    K(1434,y,"Level",.45-.3*j,R=25); K(1520,y,"Detune",.5+.05*j,R=25)
f(1586,y0,230,316,title="HYPERSAW"); k(1644,y0+80,"On",True,w=74); k(1758,y0+80,"Sub",True,w=74); K(1644,y0+182,"Intensity",.75); K(1758,y0+182,"Spread",.5)
f(1828,y0,282,316,title="AUX"); k(1876,y0+80,"Sync",w=70); k(1968,y0+80,"Noise",True,w=74); k(2060,y0+80,"Ring",w=70)
for i,(n,v) in enumerate((("Drive",.2),("Level",.0),("Noise HP",.0))): K(1876+i*92,y0+190,n,v,R=26)
y0=620
for j in range(2):
    x=90+j*512; f(x,y0,500,330,title=f"FILTER {j+1}")
    for i,n in enumerate(("LP 12","LP 24","BP 12","BP 24","HP 12","HP 24")): k(x+58+76*(i%2),y0+76+50*(i//2),n,i==(1 if j==0 else 4),w=66)
    K(x+266,y0+108,"Cutoff",.72-.4*j,R=48,kind="collar"); K(x+425,y0+108,"Resonance",.12+.2*j)
    for i,(n,v) in enumerate((("Env",.7),("Key",.5),("Velocity",.3))): K(x+262+i*85 if 0 else x+96+i*164,y0+264,n,v-.1*j,R=26)
f(1114,y0,226,330,title="ROUTING"); D.leds(1136,y0+68,["Single","Serial","Parallel","Dual stereo"],1,28)
for i,(n,v) in enumerate((("Balance",.5),("LFO 2",.2),("LFO 3",.5))): K(1155+i*72,y0+264,n,v,R=20)
K(1296,y0+118,"Balance",.5,R=24) if 0 else None
f(1352,y0,758,330)
for j,(n,vs) in enumerate((("AMP ENV",(.15,.55,.9,.45,.5)),("FILTER ENV",(.0,.45,.3,.4,.5)),("AUX ENV",(.3,.6,.0,.3,.5)))):
    x=1352+j*252; D.title(x+134,y0+27,n,"c")
    if j: D.al.ln([(x+4,y0+22),(x+4,y0+308)],T["fline"],1.6)
    for i,v in enumerate(vs): D.fader(x+50+i*43,y0+66,204,v,"ADSRS"[i] if i<4 else "Sl",w=29)
y0=962
f(90,y0,606,308)
for j in range(3):
    x=90+j*202; D.title(x+101,y0+27,f"LFO {j+1}","c"); 
    if j: D.al.ln([(x,y0+22),(x,y0+286)],T["fline"],1.6)
    for i,(n,v) in enumerate((("Shape",.12+.1*j),("Rate",.55-.1*j),("Clock",.0),("Delay",.2*j))): K(x+55+(i%2)*92,y0+88+(i//2)*110,n,v,R=22)
    D.leds(x+18,y0+282,["Mono"],0 if j==1 else -1); D.leds(x+84,y0+282,["Poly"],-1 if j==1 else 0); D.leds(x+146,y0+282,["Rnd"],-1)
f(708,y0,300,308,title="AMP")
for i,(n,v) in enumerate((("Level",.7),("Velocity",.3),("Pan",.5),("Tremolo",.0),("Auto Pan",.0))): K(758+(i%3)*100,y0+92+(i//3)*122,n,v,R=26)
f(1020,y0,480,308,title="MOD MATRIX")
rows=[("LFO 1","Osc 1 Wave",.7),("EG Aux","Pitch",.6),("Wheel","Cutoff",.85),("LFO 3","Pan",.3),("Velocity","Drive",.6),("--","--",.5)]
def mm(L,x,y,w,h):
    for i,(a,b,v) in enumerate(rows):
        yy=y+h/12+i*h/6; c=(1,.86,.72) if a!="--" else tuple(q*.5 for q in cop); L.text(x+14,yy,str(i+1),19,cop,"mono","l"); L.text(x+44,yy,a,20,c,"mono","l"); L.ln([(x+152,yy),(x+176,yy)],cop,1.8,.8); L.ln([(x+170,yy-5),(x+176,yy),(x+170,yy+5)],cop,1.8,.8); L.text(x+194,yy,b,20,c,"mono","l")
        if i: L.ln([(x+8,yy-h/12),(x+w-8,yy-h/12)],cop,1,.18)
D.screen(1042,y0+52,340,234,mm,8)
for i,r_ in enumerate(rows): K(1442,y0+52+234/12+i*39+3,"Amount",r_[2],R=13,lab=False,bi=True) if 0 else D.o.append(("knob",1442,y0+73+i*39,14,"cap",r_[2],D.rnd.random()))
D.label(1442,y0+28,"Amount",size=19)
f(1512,y0,598,308,title="EFFECTS")
for i,(n,o,v) in enumerate((("EQ",1,.5),("Formant",0,0),("Dist",0,0),("Phaser",0,0),("Chorus",1,.35),("Delay",1,.2),("Reverb",1,.25))): k(1555+i*85,y0+76,n,bool(o),i==6,w=74); K(1555+i*85,y0+138,"Mix",v,R=18)
D.al.ln([(1530,y0+200),(2092,y0+200)],T["fline"],1.6)
D.label(1530,y0+246,"Reverb",cop,24,"l","b")
for i,(n,v) in enumerate((("Time",.55),("Predelay",.2),("Darkness",.3),("Damping",.4))): K(1700+i*112,y0+244,n,v,R=21)
D.logo(2106,1282,28); D.al.text(96,1300,"128 WAVES   |   UP TO 32 VOICES   |   MPE",18,hexc("#9cc0c0"),"m","l")
if __name__=="__main__":
    n=D.check()
    if len(sys.argv)>1: D.render(sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),eval(sys.argv[4]) if len(sys.argv)>4 else None)

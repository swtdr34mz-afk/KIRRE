from desk import *
lit=hexc("#ffd9a8"); ink=hexc("#efe6df"); ros=hexc("#d9a6b8")
T=dict(case=hexc("#35243a"),field=hexc("#1b131f"),fline=hexc("#46344c"),ink=ink,sub=ros,tag=ros,title=ros,tfont="b",tsize=20,tsp=2,frame=ros,key=hexc("#0e0a10"),keyink=hexc("#ded3cc"),lit=lit,cap=(.74,.75,.77),rough=.40,dim=hexc("#a596a6"),keyglow=.40,lsize=18,coat=(.34,.5),wood=((.012,.006,.004),(.045,.020,.012),(.085,.040,.024)),lgap=18)
W,H=2060,1362; D=Desk(W,H,T); k=D.key; X0,X1=78,1982; P=52
f=lambda *a,**q:D.field(*a,plate=True,r=7,**q)
def bank(x,y,ns,h=150,p=P):
    for i,(n,v) in enumerate(ns): D.fader(x+i*p,y+66,h,v,None,cap="blk",w=34,col=lit); D.label(x+i*p,y+66+h+32,n,size=17,maxw=p-3)
# head
D.al.text(X0+6,92,"KIRRE",78,ink,"P","l",sp=7,maxw=290); D.al.text(X0+9,152,"FADER DESK",20,ros,"b","l",sp=6)
def head(L,x,y,w,h):
    c=(1,.90,.78); L.text(x+22,y+34,"P01  Kirre Wall",32,c,"mono","l"); L.text(x+22,y+h-22,"SIGNATURE   32 VOICES",18,ros,"mono","l")
    fn=lambda t:sum(math.sin(2*math.pi*n*(t*2.5))/n for n in range(1,18))*.6
    for q,(n,t) in enumerate((("OSC 1",0),("FILTER 1",1),("ENV AMP",2))):
        a=x+400+q*206; ww=184; L.rr(a,y+14,ww,h-46,4,None,ros,1.1,.35); L.text(a,y+h-16,n,17,ros,"mono","l"); b,hh=y+14,h-46
        if t==0: L.ln([(a+10+i*(ww-20)/200,b+hh/2-hh*.40*fn(i/200)) for i in range(201)],c,2.3)
        if t==1: L.ln([(a+10+i*(ww-20)/200,b+hh-8-(hh-20)*(1/(1+((i/200)/.62)**9))*(.62+.4*math.exp(-((i/200-.60)/.055)**2))) for i in range(201)],c,2.3)
        if t==2: L.ln([(a+10+(ww-20)*u,b+8+(hh-16)*v) for u,v in ((0,1),(.14,.05),(.42,.4),(.72,.4),(.97,1))],c,2.3)
D.screen(420,42,1030,130,head,12)
for i,(n,sy) in enumerate((("prev","l"),("next","r"))): k(1512+i*78,74,n,sym=sy,w=68,h=38)
k(1512,138,"Write",w=68,h=38); k(1590,138,"Compare",w=68,h=38,size=18); k(1512+156,74,"Browse",w=68,h=38); k(1668,138,"Panel",w=68,h=38)
D.knob(1786,102,"Cutoff",.6,R=44,kind="blk"); D.knob(1914,102,"Volume",.72,R=44,kind="blk")
RH=272; G=10; ys=[196+i*(RH+G) for i in range(4)]
y=ys[0]; x=X0
f(x,y,440,RH,title="OSC 1"); bank(x+40,y,(("Tune",.5),("Wave",.2),("Width",.5),("Saw",.8),("Wave Lv",.35),("Pulse",.0),("Vibr",.5),("PWM",.0))); x+=450
f(x,y,492,RH,title="OSC 2"); bank(x+40,y,(("Tune",.72),("Detune",.56),("Wave",.2),("Width",.5),("Saw",.7),("Wave Lv",.0),("Pulse",.4),("Vibr",.5),("PWM",.0))); x+=502
for j in range(2):
    f(x,y,172,RH,title=f"SUB {j+1}"); bank(x+38,y,(("Level",.45-.3*j),("Detune",.5+.1*j)),p=46)
    for i,q in enumerate(("saw","sqr","pls","tri")): k(x+137,y+68+i*42,q,i==1-j,sym=q,w=42,h=30)
    k(x+137,y+244,"-1",j==0,w=42,h=30); x+=182
f(x,y,190,RH,title="HYPERSAW"); bank(x+44,y,(("Int",.75),("Spread",.5))); k(x+150,y+86,"On",True,w=50); k(x+150,y+136,"Sub",True,w=50); x+=200
f(x,y,X1-x,RH,title="COMMON"); bank(x+38,y,(("Drive",.2),("FM",.0),("Noise",.0),("N.HP",.0),("Glide",.0)),p=50); k(x+334,y+86,"Sync",w=58); k(x+334,y+136,"Ring",w=58); k(x+334,y+186,"Noise",True,w=58)
y=ys[1]; x=X0
for j in range(2):
    f(x,y,312,RH,title=f"FILTER {j+1}"); D.leds(x+26,y+76,["LP 12","LP 24","BP 12","BP 24","HP 12","HP 24"],1 if j==0 else 4,31); bank(x+128,y,(("Cutoff",.6-.3*j),("Reso",.15+.2*j),("Env",.7),("Key",.5))); x+=322
f(x,y,346,RH,title="FILTER MOD"); D.leds(x+26,y+76,["Single","Serial","Parallel","Dual"],0,40); bank(x+142,y,(("Bal",.5),("Velo",.3),("LFO 2",.2),("LFO 3",.5))); x+=356
w=(X1-x-20)/3
for n,vs in (("ENV  AMP",(.15,.55,.9,.45,.5)),("ENV  FILTER",(.0,.45,.3,.4,.5)),("ENV  AUX",(.3,.6,.0,.3,.5))): f(x,y,w,RH,title=n); bank(x+42,y,list(zip(("Attack","Decay","Sust","Rel","Slope"),vs))); x+=w+10
y=ys[2]; x=X0
for j in range(3):
    f(x,y,300,RH,title=f"LFO {j+1}"); bank(x+38,y,(("Shape",.12+.2*j),("Rate",.55-.1*j),("Clock",.0),("Delay",.1*j)),p=50); D.leds(x+226,y+92,["Mono","Poly","Rnd"],1,46); x+=310
f(x,y,284,RH,title="AMP"); bank(x+38,y,(("Level",.7),("Velo",.3),("Pan",.5),("Trem",.0),("A.Pan",.0))); x+=294
f(x,y,262,RH,title="VOICE"); bank(x+38,y,(("Detune",.6),("Width",.7),("Voices",1)),p=48); k(x+212,y+86,"Dual",True,w=62); k(x+212,y+136,"Mono",w=62); k(x+212,y+186,"MPE",True,w=62); x+=272
f(x,y,X1-x,RH,title="ARPEGGIATOR"); bank(x+38,y,(("Mode",.0),("Range",.33),("Pattern",.1),("Div",.4),("Gate",.5),("Tempo",.5)),p=49); k(x+352,y+86,"On",w=62); k(x+352,y+136,"Hold",w=62); k(x+352,y+186,"Sync",True,w=62)
y=ys[3]; x=X0
f(x,y,700,RH,title="MOD MATRIX")
rows=[("LFO 1","Osc Wave",.7),("EG Aux","Pitch",.6),("Wheel","Cutoff",.85),("LFO 3","Pan",.3),("Velocity","Drive",.6),("--","--",.5)]
for i,(a,b,v) in enumerate(rows):
    cx=x+62+i*115
    def m(L,X,Y,w,h,a=a,b=b): c=(1,.90,.78) if a!="--" else tuple(q*.5 for q in ros); L.text(X+w/2,Y+15,a,17,c,"mono","c",maxw=w-6); L.text(X+w/2,Y+38,b,17,ros if a!="--" else c,"mono","c",maxw=w-6)
    D.screen(cx-45,y+52,90,52,m,5); D.fader(cx,y+132,92,v,None,cap="blk",w=34,col=lit); D.label(cx,y+256,f"Slot {i+1}",size=18)
x+=710; f(x,y,X1-x,RH,title="EFFECTS")
for i,(n,o,v) in enumerate((("EQ",1,.5),("Formant",0,0),("Dist",0,0),("Phaser",0,0),("Chorus",1,.35),("Delay",1,.2),("Reverb",1,.25))): cx=x+58+i*92; k(cx,y+74,n,bool(o),i==6,w=80); D.fader(cx,y+116,108,v,None,cap="blk",w=34,col=lit); D.label(cx,y+256,"Mix",size=18)
D.al.ln([(x+668,y+22),(x+668,y+250)],T["fline"],1.6); D.title(x+690,y+27,"REVERB"); bank(x+718,y,(("Time",.55),("Predel",.2),("Dark",.3),("Damp",.4),("Mix",.25)),p=100)
D.al.text(X0+4,1338,"128 WAVES   |   UP TO 32 VOICES   |   MPE",17,T["dim"],"m","l"); D.logo(X1,1323,27)
if __name__=="__main__":
    n=D.check()
    if len(sys.argv)>1: D.render(sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),eval(sys.argv[4]) if len(sys.argv)>4 else None)

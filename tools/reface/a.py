from desk import *
ice=hexc("#8cc4f5")
T=dict(case=hexc("#17191c"),field=hexc("#30343a"),fline=hexc("#666d75"),ink=hexc("#eef1f3"),sub=ice,tag=hexc("#2f6fb4"),title=hexc("#f2f4f5"),under=True,frame=hexc("#c3c8cd"),key=hexc("#0c0d0f"),keyink=hexc("#e8ebee"),lit=hexc("#6fc0ff"),cap=(.66,.67,.69),rough=.46,dim=hexc("#a9b0b7"),keyglow=.30)
W,H=2200,1330; D=Desk(W,H,T); K=D.knob; k=D.key
def osc(L,x,y,w,h):
    L.text(x+22,y+34,"P01",34,(.86,.95,1),"mono","l"); L.text(x+100,y+34,"Kirre Wall",34,(.86,.95,1),"mono","l"); L.text(x+w-20,y+34,"SIGNATURE",22,ice,"mono","r",a=.8)
    L.ln([(x+20,y+62),(x+w-20,y+62)],ice,1.2,.45)
    f=lambda t:sum(math.sin(2*math.pi*n*(t*2.5))/n for n in range(1,18))*.6
    L.ln([(x+22+i*1.0,y+122-34*f(i/250)) for i in range(250)],(.8,.93,1),2.4)
    pts=[(300+i,(1/(1+((i/250)/.62)**9))*(1+1.1*math.exp(-((i/250-.60)/.055)**2))) for i in range(251)]
    L.c.move_to(x+300,y+158); [L.c.line_to(x+a,y+158-34*b) for a,b in pts]; L.c.line_to(x+551,y+158); L.c.set_source_rgba(*ice,.22); L.c.fill()
    L.ln([(x+a,y+158-34*b) for a,b in pts],(.8,.93,1),2.4)
    L.text(x+22,y+180,"OSC 1  ANALOG 01",19,ice,"mono","l",a=.85); L.text(x+300,y+180,"CUTOFF 2.41 kHz",19,ice,"mono","l",a=.85)
# top
K(165,120,"Volume",.72,"Tune",R=36,kind="blk"); 
D.field(100,232,130,98); k(165,281,"Dual Mode",True,w=92,h=40)
D.field(244,50,372,126); D.title(430,77,"PATCH","c"); 
for i,(n,sy) in enumerate((("prev","l"),("next","r"))): k(300+i*76,125,n,sym=sy)
k(476,125,"Write"); k(552,125,"Compare",size=18); D.label(338,162,"Program",size=20)
D.field(244,188,372,142); D.title(264,215,"VOICE"); k(292,276,"Mono"); k(368,276,"MPE",True)
K(462,232,"Glide",.12,"Width",R=26); K(558,232,"Voices",.75,"Bend",R=26)
D.screen(660,62,574,196,osc,14)
for i,(n,sy) in enumerate((("up","up"),("down","dn"),("minus","-"),("plus","+"))): k(700+i*84+(i>1)*46,307,n,sym=sy,w=64)
K(1190,307,"Value",.5,R=17,kind="blk",lab=False)
D.field(1290,50,580,280); D.title(1310,77,"ARP")
k(1338,142,"On",True,w=66); k(1338,204,"Hold",w=66); k(1338,266,"Sync",True,w=66)
for i,(n,sb,v) in enumerate((("Mode","Range",.2),("Pattern","Division",.35),("Gate","Tempo",.5))): K(1460+i*136,138,n,v,sb)
D.leds(1436,248,["Up","Down"],0); D.leds(1532,248,["Random","Chord"],-1); D.leds(1668,248,["1 Oct","2 Oct","3 Oct"],1,25); D.leds(1784,248,["1/8","1/16","1/32"],1,25)
D.al.text(1900,98,"KIRRE",62,T["ink"],"c","l",sp=6); D.al.ln([(1900,130),(2098,130)],T["ink"],1.5); D.al.text(1901,150,"VA SYNTHESIZER",22,ice,"c","l",sp=2.4)
K(2000,238,"Drive",.18,"FM",R=30)
# osc groups
D.field(100,345,910,560); D.title(120,372,"OSC GROUP 1"); D.title(120,656,"OSC GROUP 2"); D.al.ln([(300,625),(720,625)],T["frame"],3); D.al.ln([(724,360),(724,890)],T["fline"],1.6)
k(160,430,"Sync",w=74); D.frame(112,486,96,92); k(160,512,"Wave",True,w=74); k(160,554,"Hypersaw",True,w=74,size=18); k(160,712,"HS Sub",w=74,size=18); k(160,768,"Ring",w=74); k(160,824,"Noise",True,w=74)
X=(290,400,510,630)
K(X[0],412,"Tune",.5); K(X[1],412,"Wavetable",.18); K(X[2],412,"Pulse Width",.5); K(X[3],412,"HS Intensity",.7)
K(X[0],530,"Saw Level",.8,"LFO1 > Pitch"); K(X[1],530,"Wave Level",.0,"Wave 2 FM"); K(X[2],530,"Pulse Level",.0,"LFO2 > Width"); K(X[3],530,"HS Spread",.5)
K(X[0],690,"Tune",.62); K(X[1],690,"Detune",.56); K(X[2],690,"Pulse Width",.5); K(X[3],690,"Wavetable",.2)
K(X[0],804,"Saw Level",.7,"LFO1 > Pitch"); K(X[1],804,"Wave Level",.0); K(X[2],804,"Pulse Level",.0,"LFO2 > Width"); K(X[3],804,"Aux Level",.0,"Noise HP")
for j,(y,sel) in enumerate(((345,1),(625,0))):
    D.title(935,y+27,f"SUB {j+1}","c")
    for i,q in enumerate(("saw","sqr","pls","tri")): k(790,y+60+i*54,q,i==sel,sym=q,w=74)
    K(935,y+100,"Sub Level",.35-.3*j,"Sub Detune"); k(935,y+222,"Octave",j==0,w=78)
# filters
D.field(1025,345,850,335); D.title(1045,372,"FILTERS"); D.frame(1040,398,274,52); k(1084,424,"1",True,True,w=70); k(1177,424,"2",w=70); k(1270,424,"Route",w=70)
for i,n in enumerate(("12dB LP","24dB LP","12dB BP","24dB BP","12dB HP","24dB HP")): k(1084+93*(i%2),480+50*(i//2),n,i==1,w=78)
D.leds(1250,480,["Single","Serial","Parallel","Dual"],0,33)
K(1456,428,"Frequency",.72,R=48,kind="blk"); K(1590,418,"Resonance",.12,"Filter Balance"); K(1700,418,"EG2 > Freq",.7,"LFO2 > Freq"); K(1810,418,"Keytrack",.5,"Velocity")
for i,(n,v,sb) in enumerate((("Attack",.0,None),("Decay",.45,None),("Sustain",.3,None),("Release",.4,None),("EG Slope",.5,None))): K(1370+110*i,594,n,v,sb)
D.al.ln([(1330,540),(1330,662)],T["fline"],1.4)
D.field(1025,692,850,213); D.title(1045,719,"EGs"); D.frame(1040,770,196,54); k(1084,797,"Amp",True,True,w=74); k(1192,797,"Aux",w=74)
for i,(n,v,sb) in enumerate((("Attack",.15,"Pan"),("Decay",.55,"LFO1 > Amp"),("Sustain",.9,"Level"),("Release",.45,"LFO2 > Pan"),("EG Slope",.5,"Velocity"))): K(1370+110*i,782,n,v,sb)
D.field(1887,345,213,560); D.title(1993,372,"MOD MATRIX","c")
src=["LFO 1","EG 3","Wheel","Off","Off","Off"]; dst=["Wave","Pitch","Cutoff","","",""]
def mm(L,x,y,w,h):
    for i in range(6):
        c=(.86,.95,1) if i<3 else tuple(q*.45 for q in ice); yy=y+22+i*32
        if i==0: L.rr(x+4,yy-14,w-8,28,3,ice,a=.26)
        L.text(x+12,yy,f"{i+1}",19,c,"mono","l"); L.text(x+32,yy,src[i],19,c,"mono","l"); L.text(x+w-8,yy,dst[i],19,c,"mono","r",maxw=78)
D.screen(1908,410,171,204,mm,9)
k(1945,664,"Select",w=70); D.leds(2006,664,["Slot 1"],0)
K(1945,734,"Source",.2,"Target"); K(2042,734,"Amount",.75); D.label(1993,850,"drag onto any knob",ice,20)
# bottom
D.field(100,920,600,350); D.title(120,947,"LFOs"); D.frame(114,990,306,56)
for i in range(3): D.led(165+i*102,974,i==0); k(165+i*102,1018,str(i+1),i==0,i==0,w=80,h=38)
D.leds(145,1098,["Mono","Poly","Random"],1,38); 
def lf(L,x,y,w,h): L.ln([(x+14,y+h/2+22),(x+14+(w-28)*.25,y+20),(x+14+(w-28)*.75,y+h-20),(x+w-14,y+h/2-22)],(.8,.93,1),2.4); L.text(x+12,y+h-14,"TRIANGLE",17,ice,"mono","l",a=.7)
D.screen(258,1090,178,104,lf,9)
K(510,1000,"Shape",.12); K(620,1000,"Rate",.55); K(510,1140,"Clock",.0); K(620,1140,"Delay",.0)
D.field(715,920,295,350); D.title(735,947,"AMP"); K(790,1000,"Level",.7); K(930,1000,"Velocity",.3); K(790,1140,"Pan",.5,"Auto Pan"); K(930,1140,"Tremolo",.0)
D.field(1025,920,1075,350); D.title(1045,947,"EFFECTS")
rows=[("EQ Low",1,"Low Freq","Low Gain","Mid Freq","Mid Q","Mid Gain"),("EQ High",0,"Mid 2 Freq","Mid 2 Q","Mid 2 Gain","High Freq","High Gain"),("Formant",0,"Gain","Tune","Mod","LFO","Env"),("Distortion",0,"Mix","Drive","Type","Tone","Level"),("Phaser",0,"Mix","Feedback","Speed","Depth","Frequency"),("Chorus",1,"Mix","Mode","Time","Feedback","Depth"),("Delay",1,"Mix","Time","Feedback","Ping Pong","Clock"),("Reverb",1,"Mix","Time","Predelay","Damping","Darkness")]
xs=[1422+i*146 for i in range(5)]
for i,v in enumerate((.35,.6,.2,.45,.3)): K(xs[i],985,rows[7][2+i],v,lab=False)
k(1084,1060,"up",sym="up",w=66,h=38); k(1084,1120,"down",sym="dn",w=66,h=38); D.label(1084,1160,"Select",size=20)
for i,r in enumerate(rows):
    y=1052+i*27; sel=i==7
    D.al.ln([(1150,y-13.5),(2085,y-13.5)],T["fline"],1.0,.9)
    if sel: D.al.rr(1150,y-12.5,935,26,2,T["tag"])
    D.label(1160,y,r[0],size=21,al="l",col=(1,1,1) if sel or r[1] else T["dim"]); D.led(1290,y,bool(r[1]))
    for j in range(5): D.label(xs[j],y,r[2+j],size=20,col=(1,1,1) if sel else T["dim"])
D.logo(2090,1284,30); D.label(110,1300,"128 WAVES   |   UP TO 32 VOICES   |   MPE",T["dim"],19,"l")
if __name__=="__main__":
    n=D.check()
    if len(sys.argv)>1: D.render(sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),eval(sys.argv[4]) if len(sys.argv)>4 else None)

"""A whole panel as one 3D scene. Print is drawn with cairo and lies on the metal as ink,
   every control is modelled, one softbox at the upper left lights it (Blender Cycles)."""
import math, os, random, sys
import cairocffi as cairo, numpy as np, cv2
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),"..",".."); F=R+"/fonts/"
from PIL import Image, ImageFont, ImageDraw
TS=2.0
FONTS={"c":F+"BarlowCondensed-SemiBold.ttf","mono":F+"ShareTechMono-Regular.ttf"}
_fc={}
def font(k,s):
    if (k,s) not in _fc: _fc[(k,s)]=ImageFont.truetype(FONTS[k],s)
    return _fc[(k,s)]
def hexc(h): return tuple(int(h[i:i+2],16)/255 for i in (1,3,5))
class Layer:
    """a cairo picture in panel units"""
    def __init__(s,W,H,bg=None):
        s.w,s.h=round(W*TS),round(H*TS); s.s=cairo.ImageSurface(cairo.FORMAT_ARGB32,s.w,s.h); s.c=cairo.Context(s.s); s.c.scale(TS,TS)
        if bg: s.c.set_source_rgb(*bg); s.c.paint()
        s.boxes=[]; s.lines=[]; s.fields=[]
    def rr(s,x,y,w,h,r,fill=None,line=None,lw=1.5,a=1):
        c=s.c; c.new_sub_path(); r=min(r,w/2,h/2)
        c.arc(x+w-r,y+r,r,-math.pi/2,0); c.arc(x+w-r,y+h-r,r,0,math.pi/2); c.arc(x+r,y+h-r,r,math.pi/2,math.pi); c.arc(x+r,y+r,r,math.pi,1.5*math.pi); c.close_path()
        if fill: c.set_source_rgba(*fill,a); (c.fill_preserve if line else c.fill)()
        if line: c.set_source_rgba(*line,a); c.set_line_width(lw); c.stroke()
        c.new_path()
    def ln(s,pts,col,lw=1.5,a=1):
        if len(pts)==2 and math.dist(*pts)>25: s.lines.append(pts)
        c=s.c; c.set_source_rgba(*col,a); c.set_line_width(lw); c.set_line_join(cairo.LINE_JOIN_ROUND); c.set_line_cap(cairo.LINE_CAP_ROUND); c.move_to(*pts[0]); [c.line_to(*p) for p in pts[1:]]; c.stroke()
    def disc(s,x,y,r,col,a=1): c=s.c; c.set_source_rgba(*col,a); c.arc(x,y,r,0,7); c.fill()
    def text(s,x,y,t,size,col,f="c",al="c",sp=0,a=1,maxw=None):
        if not t: return 0
        fo=font(f,round(size*TS*2)); adv=[fo.getlength(ch)/(TS*2)+sp for ch in t] if sp else None
        w=(sum(adv)-sp) if sp else fo.getlength(t)/(TS*2)
        k=min(1,maxw/w) if maxw else 1
        x0=x-(w*k/2 if al=="c" else w*k if al=="r" else 0); cap=fo.getbbox("H"); ch=(cap[3]-cap[1])/(TS*2)
        im=Image.new("L",(int(w*TS*2)+60,int(size*TS*4)),0); d=ImageDraw.Draw(im); oy=30-cap[1]
        if sp:
            px=20.0
            for c_,ad in zip(t,adv): d.text((px,oy),c_,255,font=fo); px+=ad*TS*2
        else: d.text((20,oy),t,255,font=fo)
        A=np.asarray(im); h,wd=A.shape; st=cairo.ImageSurface.format_stride_for_width(cairo.FORMAT_A8,wd); buf=np.zeros((h,st),np.uint8); buf[:,:wd]=A
        m=cairo.ImageSurface(cairo.FORMAT_A8,wd,h,data=bytearray(buf.tobytes()),stride=st)
        c=s.c; c.save(); c.translate(x0,y-ch/2); c.scale(k/(TS*2),1/(TS*2)); c.set_source_rgba(*col,a); c.mask_surface(m,-20,-30); c.restore()
        s.boxes.append((x0,y-ch/2-1,w*k,ch+ (size*.2 if any(q in t for q in "gjpqy,") else 2),t)); return w*k
    def arr(s): return np.ndarray((s.h,s.w,4),np.uint8,bytearray(s.s.get_data())).copy()[...,:3][...,::-1]
class Desk:
    def __init__(s,W,H,T,on=None):
        s.on=on; s.K=[]; s.B=[]; s.L=[]; s.S=[]
        s.W,s.H,s.T=W,H,T; s.al=Layer(W,H,T["case"]); s.em=Layer(W,H,(0,0,0)); s.ro=Layer(W,H,(T.get("rough",.45),)*3); s.o=[]; s.parts=[]; s.rnd=random.Random(7)
    def field(s,x,y,w,h,title=None,r=5,col=None,plate=False,ta="l",line=None,tx=None):
        T=s.T; col=col or T["field"]
        s.al.rr(x,y,w,h,r,col,line or T.get("fline"),1.6); s.al.fields.append((x,y,w,h))
        if plate: s.o.append(("plate",x,y,w,h,r))
        if title: s.title(x+(20 if ta=="l" else w/2),y+27,title,ta)
    def title(s,x,y,t,al="l"):
        T=s.T; w=s.al.text(x,y,t,T.get("tsize",27),T["title"],T.get("tfont","c"),al,sp=T.get("tsp",1.2))
        if T.get("under"): x0=x if al=="l" else x-w/2; s.al.ln([(x0,y+17),(x0+w,y+17)],T["title"],1.4)
    def label(s,x,y,t,col=None,size=None,al="c",f=None,maxw=None): s.al.text(x,y,t,size or s.T.get("lsize",22),col or s.T["ink"],f or s.T.get("lfont","c"),al,maxw=maxw)
    def knob(s,x,y,t,v,sub=None,R=30,kind="cap",bi=False,ring=None,mod=None,lab=True,subon=False,id=None):
        s.K.append((id or t,x,y,R,kind!="cap",t,sub)); subon=bool(s.on)
        T=s.T; q=R*1.17+12 if ring is not None else R*1.17+12 if s.T.get('ticks') else R; s.parts.append((x-q*.94,y-max(q,R*1.2),2*q*.94,max(q,R*1.2)+R,t)); s.o.append(("knob",x,y,R,kind,v,s.rnd.random()))
        a=lambda q:(-140+280*q)*math.pi/180
        if T.get("ticks"):
            for i in range(11):
                q=a(i/10); r0=R*1.17+5; L=8 if i in(0,5,10) else 5
                s.al.ln([(x+math.sin(q)*r0,y-math.cos(q)*r0),(x+math.sin(q)*(r0+L),y-math.cos(q)*(r0+L))],T["ink"],1.7,.75 if i in(0,5,10) else .45)
        if ring is not None:
            n=25
            for i in range(n):
                q=a(i/(n-1)); r0=R*1.17+9; px,py=x+math.sin(q)*r0,y-math.cos(q)*r0; u=i/(n-1)
                on=(min(.5,v)-.01<=u<=max(.5,v)+.01) if bi else u<=v+.01
                m=mod and min(v,v+mod)-.01<=u<=max(v,v+mod)+.01 and not on
                s.al.disc(px,py,2.6,(.02,.02,.02)); 
                if on: s.em.disc(px,py,2.2,ring)
                elif m: s.em.disc(px,py,2.2,T["mod"])
        if lab:
            d=R*1.17+T.get("lgap",19); s.label(x,y+d,t,T["dim"] if sub and subon else None)
            if sub: 
                if subon: 
                    w=font("c",40).getlength(sub)/40*21+12; s.al.rr(x-w/2,y+d+11.5,w,22,3,T["tag"]); s.label(x,y+d+22.5,sub,(1,1,1),21)
                else: s.label(x,y+d+22,sub,T["sub"],21)
    def key(s,x,y,t,on=False,held=False,w=62,h=34,sym=None,led=False,size=20,id=None):
        s.B.append((id or t,x,y,w,h)); on,held=(bool(s.on),False) if s.on is not None else (on,held)
        T=s.T; s.parts.append((x-w/2,y-h/2,w,h,t)); s.o.append(("key",x,y,w,h,held,on,s.rnd.random()))
        s.al.rr(x-w/2-4,y-h/2-4,w+8,h+8,5,T["key"]); s.ro.rr(x-w/2-4,y-h/2-4,w+8,h+8,5,(.42,)*3)
        L=s.em if on else s.al; col=T["lit"] if on else T["keyink"]
        if on:
            g=cairo.RadialGradient(x,y,2,x,y,w*.62); c=T["lit"]; k=T.get("keyglow",.35); g.add_color_stop_rgba(0,*c,k); g.add_color_stop_rgba(1,*c,k*.12)
            s.em.rr(x-w/2,y-h/2,w,h,4,(0,0,0)); s.em.c.save(); s.em.c.rectangle(x-w/2,y-h/2,w,h); s.em.c.set_source(g); s.em.c.fill(); s.em.c.restore(); col=tuple(min(1,q*.55+.5) for q in c)
        if sym: s.sym(L,x,y,sym,col)
        else: L.text(x,y,t,size,col,"c",maxw=w-10)
    def sym(s,L,x,y,k,col,q=1.0):
        P={"saw":[(-12,7),(6,-7),(6,7)],"sqr":[(-12,7),(-6,7),(-6,-7),(5,-7),(5,7),(12,7)],"pls":[(-12,7),(-3,7),(-3,-7),(3,-7),(3,7),(12,7)],"tri":[(-12,6),(0,-7),(12,6)],
           "l":[(11,0),(-11,0)],"r":[(-11,0),(11,0)],"up":[(0,9),(0,-9)],"dn":[(0,-9),(0,9)],"-":[(-7,0),(7,0)],"+":[(-7,0),(7,0)],"play":[(-6,-8),(8,0),(-6,8),(-6,-8)]}[k]
        L.ln([(x+a*q,y+b*q) for a,b in P],col,2.2)
        E={"l":[(-5,-6),(-11,0),(-5,6)],"r":[(5,-6),(11,0),(5,6)],"up":[(-6,-3),(0,-9),(6,-3)],"dn":[(-6,3),(0,9),(6,3)],"+":[(0,-7),(0,7)]}.get(k)
        if E: L.ln([(x+a*q,y+b*q) for a,b in E],col,2.2)
    def frame(s,x,y,w,h,col=None): s.al.rr(x,y,w,h,3,col or s.T["frame"])
    def led(s,x,y,on=False,col=None):
        if s.on is not None: on=False
        s.L.append((x,y)); s.parts.append((x-9,y-9,18,18,'led')); s.o.append(("led",x,y,on,col or s.T["lit"])); 
    def leds(s,x,y,names,sel,dy=27,al="l",size=21):
        for i,n in enumerate(names):
            s.led(x,y+i*dy,i==sel); s.label(x+17,y+i*dy,n,s.T["ink"] if i==sel else s.T.get("dim",s.T["ink"]),size,"l")
    def fader(s,x,y,h,v,t=None,cap="cap",w=38,col=None):
        s.parts.append((x-w/2,y-12,w,h+24,t)); s.al.rr(x-4.5,y-6,9,h+12,4.5,(.004,.004,.005)); s.ro.rr(x-4.5,y-6,9,h+12,4.5,(.9,)*3); s.al.rr(x-4.5,y-6,9,h+12,4.5,None,s.T.get("lip",(.32,.33,.34)),1.0,.55)
        for i in range(11):
            yy=y+h*i/10; L=9 if i%5==0 else 5; s.al.ln([(x-w/2-3-L,yy),(x-w/2-3,yy)],s.T["ink"],1.5,.6 if i%5==0 else .35)
        s.o.append(("fader",x,y+h*(1-v),w,cap,s.rnd.random(),col))
        if t: s.label(x,y+h+30,t)
    def screen(s,x,y,w,h,draw,bez=10,id=None):
        s.S.append((id,x,y,w,h)); draw=(lambda *a:None) if s.on is not None else draw
        s.parts.append((x-bez,y-bez,w+2*bez,h+2*bez,"screen")); s.o.append(("screen",x,y,w,h,bez)); s.al.rr(x-bez,y-bez,w+2*bez,h+2*bez,6,(.008,.008,.009)); s.em.c.save(); s.em.c.rectangle(x,y,w,h); s.em.c.clip(); draw(s.em,x,y,w,h); s.em.c.restore()
    def logo(s,x,y,h):
        im=Image.open(R+"/res/swtdr34mz-tag.png").convert("RGBA"); w=im.size[0]*h/im.size[1]; im=im.resize((round(w*TS),round(h*TS)),Image.LANCZOS); a=np.asarray(im).astype(np.float32); pm=a.copy(); pm[...,:3]*=a[...,3:]/255
        b=pm[...,[2,1,0,3]].astype(np.uint8); su=cairo.ImageSurface(cairo.FORMAT_ARGB32,im.size[0],im.size[1],data=bytearray(np.ascontiguousarray(b).tobytes()),stride=im.size[0]*4)
        c=s.al.c; c.save(); c.translate(x-w,y); c.scale(1/TS,1/TS); c.set_source_surface(su); c.paint(); c.restore()
    def wear(s):
        """dust and a few hair-thin scratches, on the metal only, never on a control"""
        r=random.Random(3); T=s.T; busy=lambda x,y,m=6:any(a-m<x<a+w+m and b-m<y<b+h+m for a,b,w,h,_ in s.parts)
        for _ in range(420):
            x,y=r.uniform(70,s.W-70),r.uniform(6,s.H-6)
            if not busy(x,y): s.al.disc(x,y,r.uniform(.35,.85),(.75,.75,.72),r.uniform(.12,.4))
        for _ in range(34):
            x,y=r.uniform(80,s.W-80),r.uniform(20,s.H-20); a=r.uniform(-.5,.5)+(0 if r.random()<.7 else 1.4); L=r.uniform(12,55); e=(x+math.cos(a)*L,y+math.sin(a)*L)
            if not busy(x,y,3) and not busy(*e,3): s.al.ln([(x,y),((x+e[0])/2+r.uniform(-1,1),(y+e[1])/2+r.uniform(-1,1)),e],(.7,.7,.7),.55,r.uniform(.10,.26))
    def check(s):
        """print on print, print under a control, controls into each other"""
        n=0; hit=lambda a,b,m=0:a[0]<b[0]+b[2]-m and b[0]<a[0]+a[2]-m and a[1]<b[1]+b[3]-m and b[1]<a[1]+a[3]-m
        B=s.al.boxes
        for i,a in enumerate(B):
            for b in B[i+1:]:
                if hit(a,b,1): print("TEXT x TEXT",a[4],"|",b[4],round(a[0]),round(a[1])); n+=1
            for p in s.parts:
                if hit(a,p,2) and not (p[4]==a[4] and p[3]<60 and a[0]>=p[0]-1 and a[1]>p[1] and a[1]+a[3]<p[1]+p[3]+2): print("TEXT x PART",a[4],"|",p[4],round(a[0]),round(a[1])); n+=1
        for i,a in enumerate(s.parts):
            for b in s.parts[i+1:]:
                if hit(a,b): print("PART x PART",a[4],"|",b[4],round(a[0]),round(a[1])); n+=1
        for a in B:
            for f in s.al.fields:
                if hit(a,f) and not (a[0]>f[0]+3 and a[1]>f[1]+3 and a[0]+a[2]<f[0]+f[2]-3 and a[1]+a[3]<f[1]+f[3]-3): print("TEXT x EDGE",a[4],round(a[0]),round(a[1])); n+=1
            for (x0,y0),(x1,y1) in s.al.lines:
                if hit(a,(min(x0,x1),min(y0,y1)-1,abs(x1-x0)+1,abs(y1-y0)+2)): print("TEXT x LINE",a[4],round(a[0]),round(a[1])); n+=1
        for a in s.parts:
            for f in s.al.fields:
                if hit(a,f) and not (a[0]>f[0]+2 and a[1]>f[1]+2 and a[0]+a[2]<f[0]+f[2]-2 and a[1]+a[3]<f[1]+f[3]-2): print("PART x EDGE",a[4],round(a[0]),round(a[1])); n+=1
            for (x0,y0),(x1,y1) in s.al.lines:
                if abs(x1-x0)+abs(y1-y0)>60 and hit(a,(min(x0,x1),min(y0,y1)-1,abs(x1-x0)+1,abs(y1-y0)+2)): print("PART x LINE",a[4],round(a[0]),round(a[1])); n+=1
        print("layout:",n,"clashes,",len(s.parts),"parts"); return n
    def render(s,out,px=2400,spp=96,crop=None):
        import bpy; from mathutils import Vector
        s.wear(); T=s.T; W,H=s.W,s.H; d="/tmp/rf_"+os.path.basename(out)[:-4]
        cv2.imwrite(d+"_a.png",s.al.arr()[...,::-1]); cv2.imwrite(d+"_e.png",s.em.arr()[...,::-1]); cv2.imwrite(d+"_r.png",s.ro.arr()[...,::-1])
        bpy.ops.wm.read_factory_settings(use_empty=True); S=bpy.context.scene; S.render.engine="CYCLES"; S.cycles.samples=spp; S.cycles.use_denoising=True; S.cycles.denoiser="OPENIMAGEDENOISE"; S.cycles.denoising_input_passes="RGB_ALBEDO_NORMAL"; S.cycles.max_bounces=5; S.cycles.use_adaptive_sampling=True; S.cycles.adaptive_threshold=.02; S.cycles.sample_clamp_indirect=4
        S.view_settings.view_transform="Standard"; S.render.image_settings.color_mode="RGB"
        w=bpy.data.worlds.new("w"); S.world=w; w.use_nodes=True; bg=w.node_tree.nodes["Background"]; bg.inputs[0].default_value=(.86,.93,1,1); bg.inputs[1].default_value=T.get("amb",.24)
        def P(x,y,z=0): return (x-W/2,H/2-y,z)
        def area(loc,size,e,col,to=(0,0,0),sy=None):
            l=bpy.data.lights.new("a","AREA"); l.energy=e; l.size=size; l.color=col
            if sy: l.shape="RECTANGLE"; l.size_y=sy
            o=bpy.data.objects.new("a",l); S.collection.objects.link(o); o.location=loc; o.rotation_euler=(Vector(to)-Vector(loc)).to_track_quat("-Z","Y").to_euler()
        k=T.get("lamp",1.0)
        area((-2300,2150,3900),1250,2.05e8*k,(1,.965,.91),(-100,60,0)); area((400,-2600,1300),2200,1.7e7*k,(.90,.95,1),(0,0,0),260)
        TI=math.radians(9.0); c=bpy.data.cameras.new("c"); c.type="ORTHO"; c.clip_end=9000; c.sensor_fit="HORIZONTAL"
        cx,cy,cw,ch=crop or (0,0,W,H); c.ortho_scale=cw; o=bpy.data.objects.new("c",c); S.collection.objects.link(o); S.camera=o; o.rotation_euler=(TI,0,0)
        m0=P(cx+cw/2,cy+ch/2); o.location=(m0[0],m0[1]-math.sin(TI)*4000,math.cos(TI)*4000); S.render.resolution_x=px; S.render.resolution_y=round(px*ch*math.cos(TI)/cw); S.render.resolution_percentage=100
        img={q:bpy.data.images.load(d+f"_{q}.png") for q in "aer"}; img["r"].colorspace_settings.name="Non-Color"
        def base(n,col=(.5,.5,.5),ro=.5,me=0,sp=.5):
            m=bpy.data.materials.new(n); m.use_nodes=True; p=m.node_tree.nodes["Principled BSDF"]; p.inputs["Base Color"].default_value=(*col,1); p.inputs["Roughness"].default_value=ro; p.inputs["Metallic"].default_value=me; p.inputs["Specular IOR Level"].default_value=sp; return m,m.node_tree,p
        def noise(nt,scale,det=4,vec=None,st=(1,1,1),coord="Object"):
            t=nt.nodes.new("ShaderNodeTexCoord"); mp=nt.nodes.new("ShaderNodeMapping"); mp.inputs["Scale"].default_value=st; nt.links.new(t.outputs[coord],mp.inputs[0]); n=nt.nodes.new("ShaderNodeTexNoise"); n.inputs["Scale"].default_value=scale; n.inputs["Detail"].default_value=det; nt.links.new(mp.outputs[0],n.inputs["Vector"]); return n
        def bump(nt,p,n,st,dist): b=nt.nodes.new("ShaderNodeBump"); b.inputs["Strength"].default_value=st; b.inputs["Distance"].default_value=dist; nt.links.new(n.outputs[0],b.inputs["Height"]); nt.links.new(b.outputs[0],p.inputs["Normal"])
        def rvar(nt,p,n,a,b_): r=nt.nodes.new("ShaderNodeMapRange"); r.inputs[1].default_value=.32; r.inputs[2].default_value=.68; r.inputs[3].default_value=a; r.inputs[4].default_value=b_; nt.links.new(n.outputs[0],r.inputs[0]); nt.links.new(r.outputs[0],p.inputs["Roughness"])
        def printed(n,grain,em,key=False):
            m,nt,p=base(n,sp=.26); g=nt.nodes.new("ShaderNodeNewGeometry"); mp=nt.nodes.new("ShaderNodeMapping"); mp.inputs["Scale"].default_value=(1/W,1/H,0); mp.inputs["Location"].default_value=(.5,.5,0); nt.links.new(g.outputs["Position"],mp.inputs[0])
            for q,s_ in (("a","Base Color"),("e","Emission Color"),("r",None)):
                t=nt.nodes.new("ShaderNodeTexImage"); t.image=img[q]; t.extension="EXTEND"; nt.links.new(mp.outputs[0],t.inputs[0])
                if s_: nt.links.new(t.outputs[0],p.inputs[s_])
                elif not key:
                    sm=noise(nt,.004,2); mm=nt.nodes.new("ShaderNodeMapRange"); mm.inputs[1].default_value=.35; mm.inputs[2].default_value=.65; mm.inputs[3].default_value=-.018; mm.inputs[4].default_value=.022; nt.links.new(sm.outputs[0],mm.inputs[0]); ad=nt.nodes.new("ShaderNodeMath"); ad.operation="ADD"; nt.links.new(t.outputs[0],ad.inputs[0]); nt.links.new(mm.outputs[0],ad.inputs[1]); nt.links.new(ad.outputs[0],p.inputs["Roughness"])
            p.inputs["Emission Strength"].default_value=em
            if key: p.inputs['Specular IOR Level'].default_value=.28; rvar(nt,p,noise(nt,.05,3),.36,.46)
            bump(nt,p,noise(nt,*((.9,2) if key else (T.get("grain",.42),3))),*grain); return m
        PAN=printed("panel",T.get("coat",(.30,.5)),T.get("emk",1.6)); KEY=printed("key",(.10,.25),T.get("keyem",1.6),True)
        def mesh(v,f,mats,mi=None,smooth=True,sharp=28):
            me=bpy.data.meshes.new("m"); me.from_pydata(v,[],f); [me.materials.append(q) for q in mats]
            for i,q in enumerate(me.polygons): q.use_smooth=smooth; q.material_index=mi[i] if mi else 0
            me.update()
            if smooth: me.set_sharp_from_angle(angle=math.radians(sharp))
            o=bpy.data.objects.new("m",me); S.collection.objects.link(o); return o
        def lathe(prof,mats,seg=128):
            v=[];f=[];mi=[]
            for r,z,_ in prof: v+=[(r*math.cos(2*math.pi*i/seg),r*math.sin(2*math.pi*i/seg),z) for i in range(seg)]
            for q in range(len(prof)-1):
                for i in range(seg): j=(i+1)%seg; f.append((q*seg+i,q*seg+j,(q+1)*seg+j,(q+1)*seg+i)); mi.append(prof[q][2])
            return mesh(v,f,mats,mi)
        def slab(x,y,w_,h_,r,z0,z1,bev,m,seg=8):
            """a rounded plate with a rounded upper edge"""
            r=max(.6,min(r,w_/2-.1,h_/2-.1)); v=[];f=[]; rows=[(0,z0),(0,z1-bev)]+[(bev*(1-math.cos(a*math.pi/8)),z1-bev+bev*math.sin(a*math.pi/8)) for a in (1,2,3,4)]
            for ins,z in rows:
                rr=max(.05,r-ins)
                for cxx,cyy,a0 in ((w_/2-r,h_/2-r,0),(-w_/2+r,h_/2-r,1),(-w_/2+r,-h_/2+r,2),(w_/2-r,-h_/2+r,3)):
                    for i in range(seg+1): a=(a0+i/seg)*math.pi/2; v.append((cxx+rr*math.cos(a),cyy+rr*math.sin(a),z))
            n=4*(seg+1)
            for q in range(len(rows)-1): f+=[(q*n+i,q*n+(i+1)%n,(q+1)*n+(i+1)%n,(q+1)*n+i) for i in range(n)]
            f.append(tuple(range((len(rows)-1)*n,len(rows)*n))); o=mesh(v,f,[m]); o.location=P(x,y); return o
        # the body
        slab(W/2,H/2,W-2*T.get("cheek",60)+4 if T.get("cheek",60) else W+40,H+40 if T.get("cheek",60) else H+40,4,-20,0,1.5,PAN)
        if T.get("cheek",60):
            m,nt,p=base("wood",ro=.42); n=noise(nt,.022,8,st=(4.2,.16,1),coord="Object"); n.inputs["Distortion"].default_value=.8; q=nt.nodes.new("ShaderNodeValToRGB"); wc=T.get("wood",((.030,.012,.006),(.115,.048,.022),(.20,.095,.045))); q.color_ramp.elements[0].position=.30; q.color_ramp.elements[0].color=(*wc[0],1); q.color_ramp.elements[1].position=.72; q.color_ramp.elements[1].color=(*wc[2],1); e=q.color_ramp.elements.new(.5); e.color=(*wc[1],1); nt.links.new(n.outputs[0],q.inputs[0])
            po=noise(nt,.5,3,st=(3,.05,1)); mx=nt.nodes.new("ShaderNodeMix"); mx.data_type="RGBA"; mx.blend_type="MULTIPLY"; mx.inputs[0].default_value=.55; nt.links.new(q.outputs[0],mx.inputs[6]); r2=nt.nodes.new("ShaderNodeValToRGB"); r2.color_ramp.elements[0].position=.36; r2.color_ramp.elements[0].color=(.25,.2,.18,1); r2.color_ramp.elements[1].position=.47; nt.links.new(po.outputs[0],r2.inputs[0]); nt.links.new(r2.outputs[0],mx.inputs[7]); nt.links.new(mx.outputs[2],p.inputs["Base Color"]); bump(nt,p,po,.25,.5)
            C=T.get("cheek",60)
            for x in (C/2-14,W-C/2+14): slab(x,H/2,C+26,H+60,9,-40,24,7,m)
        # the parts
        def capmat(tone,i):
            c=T["cap"]; f=.93+.14*tone; m,nt,p=base(f"cap{i}",tuple(min(1,q*f*(1+(.02*(tone-.5) if j==2 else 0))) for j,q in enumerate(c)),.42,T.get("capmetal",.8)); n=noise(nt,.035,2); rvar(nt,p,n,.38,.46); bump(nt,p,noise(nt,1.9,2),.13,.22); return m
        caps=[capmat(i/5,i) for i in range(6)]; sides=[]
        for i in range(6):
            c=tuple(q*(.80+.05*(i%3)) for q in T["cap"]); m,nt,p=base(f"side{i}",c,.38,T.get("capmetal",.8)+.1); bump(nt,p,noise(nt,.9,3,st=(1,1,.05)),.06,.2); sides.append(m)
        blk,nt,p=base("blk",(.010,.010,.011),.45,0,.30); rvar(nt,p,noise(nt,.03,2),.40,.48); bump(nt,p,noise(nt,1.5,3),.16,.25)
        blks,_,_=base("blks",(.009,.009,.010),.33); ptr,_,_=base("ptr",(.012,.012,.013),.6); ptw,_,pp=base("ptw",T.get("bptr",(.85,.86,.86)),.5)
        foot,_,_=base("foot",(.004,.004,.004),.7); col,_,_=base("collar",T.get("collar",(.6,.6,.6)),.28,1.0)
        glass,nt,p=base("glass",(.004,.004,.005),.10); bez,_,_=base("bez",(.012,.012,.013),.38); hole,_,_=base("hole",(.003,.003,.003),.6)
        for it in s.o:
            k=it[0]
            if k=="plate": _,x,y,w_,h_,r=it; slab(x+w_/2,y+h_/2,w_,h_,r,-2,2.4,.9,PAN)
            elif k=="knob":
                _,x,y,R,kind,v,rn=it; z=2.0; H_=R*(1.22 if kind=="cap" else .95); i=int(rn*6)%6; b=kind!="cap"; mats=[blk if b else caps[i],blks if b else sides[(i*5+2)%6],foot,col]
                lo=1.05; e=R*.045+.5; pr=[(R*lo+1.2,0,2),(R*lo+1.2,z,2),(R*lo,z,1)]
                if kind=="collar": pr=[(R*1.17,0,3),(R*1.17,3.6,3),(R*1.14,4.6,3),(R*lo+1.2,4.6,2),(R*lo,4.7,1)]
                pr+=[(R*1.0,H_-e,1),(R-e*.12,H_-e*.62,0),(R-e*.38,H_-e*.26,0),(R-e,H_,0),(R*.6,H_-.25,0),(.001,H_-.35,0)]
                o=lathe(pr,mats); o.location=P(x,y); o.rotation_euler[2]=rn*6
                a=-math.radians(-140+280*v)+math.pi/2; w2=max(1.5,R*.052); r0,r1=R*(.44 if not b else .52),R*1.0
                zt=H_+.12; pts=[(r0,zt),(r1-e*.9,zt),(r1+.12,H_-e*.95),(R*1.018+.15,H_*.66)]; vv=[];ff=[]
                for rr,zz in pts: vv+=[(rr,-w2,zz),(rr,w2,zz)]
                for q in range(3): ff.append((2*q,2*q+2,2*q+3,2*q+1))
                o=mesh(vv,ff,[ptw if b else ptr],smooth=False); o.rotation_euler[2]=a; o.location=P(x,y)
            elif k=="key":
                _,x,y,w_,h_,held,on,rn=it; slab(x,y,w_+5,h_+5,4.5,-1,2.7,.4,hole); o=slab(x,y,w_,h_,3.2,0,4.4 if held else 8.6,1.5,KEY); o.rotation_euler=(math.radians((rn-.5)*1.2),math.radians((rn*7%1-.5)*1.0),math.radians((rn*3%1-.5)*.7))
            elif k=="led":
                _,x,y,on,cl=it; o=lathe([(6.6,0,0),(6.6,2.9,0),(5.2,3.3,0),(4.7,2.9,0)],[hole],40); o.location=P(x,y)
                m,nt,p=base("led",tuple(q*.10+.05 for q in cl) if not on else cl,.14)
                if on: p.inputs["Emission Color"].default_value=(*[q**1.6 for q in cl],1); p.inputs["Emission Strength"].default_value=T.get("ledem",2.2)
                o=lathe([(4.6*math.cos(a*math.pi/16),2.7+3.0*math.sin(a*math.pi/16),0) for a in range(8)]+[(.001,5.7,0)],[m],40); o.location=P(x,y)
                if on: s.em.disc(x,y,4.4,cl)
            elif k=="fader":
                _,x,y,w_,kind,rn,cl=it; h2=13; prf=[(-h2,3),(-h2+1.2,15.4),(-h2+3.2,17),(-5.2,17.2),(-3.4,13.6),(3.4,13.6),(5.2,17.2),(h2-3.2,17),(h2-1.2,15.4),(h2,3)]; n=len(prf); vv=[]
                for sx,ins in ((-w_/2,0),(-w_/2+.9,-.8),(w_/2-.9,-.8),(w_/2,0)): vv+=[(sx,-py*(1-.03*(ins==0)),pz-(1.1 if ins==0 else 0)) for py,pz in prf]
                ff=[(q*n+i,q*n+i+1,(q+1)*n+i+1,(q+1)*n+i) for q in range(3) for i in range(n-1)]+[tuple(range(n))[::-1],tuple(range(3*n,4*n))]
                fm=blk if kind=="blk" else caps[int(rn*6)%6]; o=mesh(vv,ff,[fm],sharp=24); o.location=P(x,y); o.rotation_euler[2]=math.radians((rn-.5)*1.4)
                lm,_,lp=base("fl",cl or ((.9,.9,.88) if kind=="blk" else (.02,.02,.02)),.5)
                if cl: lp.inputs["Emission Color"].default_value=(*cl,1); lp.inputs["Emission Strength"].default_value=1.6
                o=mesh([(-w_/2+1.2,-1.3,13.8),(w_/2-1.2,-1.3,13.8),(w_/2-1.2,1.3,13.8),(-w_/2+1.2,1.3,13.8)],[(0,1,2,3)],[lm],smooth=False); o.location=P(x,y)
            elif k=="screen":
                _,x,y,w_,h_,b_=it
                for (a,b,c_,d_) in ((x-b_,y-b_,w_+2*b_,b_),(x-b_,y+h_,w_+2*b_,b_),(x-b_,y-1,b_,h_+2),(x+w_,y-1,b_,h_+2)): slab(a+c_/2,b+d_/2,c_,d_,1.6,0,5.2,1.0,bez)
                g,gn,gp=base("scr",(.004,.005,.006),.16,0,.22); ge=gn.nodes.new("ShaderNodeNewGeometry"); mp=gn.nodes.new("ShaderNodeMapping"); mp.inputs["Scale"].default_value=(1/W,1/H,0); mp.inputs["Location"].default_value=(.5,.5,0); gn.links.new(ge.outputs["Position"],mp.inputs[0]); t=gn.nodes.new("ShaderNodeTexImage"); t.image=img["e"]; gn.links.new(mp.outputs[0],t.inputs[0]); gn.links.new(t.outputs[0],gp.inputs["Emission Color"]); gp.inputs["Emission Strength"].default_value=T.get("scrk",1.15)
                q0,q1=P(x,y+h_,2.8),P(x+w_,y,2.8); mesh([q0,(q1[0],q0[1],2.8),q1,(q0[0],q1[1],2.8)],[(0,1,2,3)],[g],smooth=False)
        if s.on is not None:      # (the pointers turn in the plugin: not in the picture)
            for o in [o for o in bpy.data.objects if o.type=="MESH" and o.data.materials and o.data.materials[0] in (ptr,ptw)]: bpy.data.objects.remove(o)
        S.render.filepath=d+"_o.png"; bpy.ops.render.render(write_still=True)
        im=cv2.imread(d+"_o.png"); im=cv2.resize(im,(px,round(px*ch/cw)),interpolation=cv2.INTER_CUBIC).astype(np.float32)/255
        e=s.em.arr()[...,::-1][int(cy*TS):int((cy+ch)*TS),int(cx*TS):int((cx+cw)*TS)]; e=cv2.resize(e,(im.shape[1],im.shape[0]),interpolation=cv2.INTER_AREA).astype(np.float32)/255; u=px/cw; gl=sum(k_*cv2.GaussianBlur(e,(0,0),r_*u) for r_,k_ in (((3,.30),(9,.26),(26,.20)) if s.on is None else ((3,.30),(9,.20))))*T.get("bloom",1)
        im=1-(1-im)*(1-np.clip(gl,0,.9)); im=np.clip(im+np.random.default_rng(1).normal(0,.004,im.shape[:2])[...,None].astype(np.float32),0,1)
        cv2.imwrite(out,(im*255+.5).astype(np.uint8),[cv2.IMWRITE_JPEG_QUALITY,91,cv2.IMWRITE_JPEG_SAMPLING_FACTOR,0x111111] if out.endswith("jpg") else []); print("wrote",out)

from kit import *
import numpy as np
FONT=None
def wave(n,seed=5):
    r=np.random.default_rng(seed); x=np.linspace(0,1,n,endpoint=False); e=np.zeros(n)
    for k in range(8):
        for off,a,d in ((0,1,9),(.5,.62,14),(.75,.4,20)): t=(x*8-k-off)%8; e+=a*(.6+.4*((k*7+3)%5)/4)*np.exp(-t*d/6)
    return np.clip(e*(.55+.45*r.random(n)),.05,1.15)/1.15
def polar(f,n=720): return [(f(2*pi*i/n)*math.cos(2*pi*i/n),f(2*pi*i/n)*math.sin(2*pi*i/n)) for i in range(n)]
def hole(r,x=0,y=0,n=48): return [(x+r*math.cos(-2*pi*i/n),y+r*math.sin(-2*pi*i/n)) for i in range(n)]
def ease(x): x=max(0,min(1,x)); return x*x*(3-2*x)
def notch(R,d,n,w,soft=.012,ph=0):
    """a round edge with n notches of depth d and angular width w"""
    def f(a):
        t=((a+ph)*n/(2*pi))%1; q=abs(t-.5)*2*pi/n; return R-d*ease((w/2+soft-q)/(2*soft))
    return f
class Build:
    """all parts of the machine, each on its own empty so that it can sit anywhere on the axis (z)"""
    def __init__(s,m): s.m=m; s.p={}
    def group(s,name,objs):
        e=bpy.data.objects.new('P_'+name,None); bpy.context.collection.objects.link(e)
        for o in objs: o.parent=e
        s.p[name]=e; return e
    def text(s,t,size,h,mat,at,rot):
        global FONT
        if FONT is None: FONT=bpy.data.fonts.load(D+'../Source/assets/Barlow-600.ttf')
        c=bpy.data.curves.new('tx','FONT'); c.body=t; c.font=FONT; c.size=size; c.extrude=h; c.align_x='CENTER'; c.align_y='CENTER'; c.bevel_depth=.002; o=bpy.data.objects.new('tx',c); bpy.context.collection.objects.link(o); c.materials.append(mat); o.location=at; o.rotation_euler=rot; return o
    def bolts(s,r,n,z,rad,ph=0):
        o=[]
        for i in range(n):
            a=ph+2*pi*i/n; x,y=r*math.cos(a),r*math.sin(a); l=lathe('b',[(1e-4,-.08),(rad*.5,-.08),(rad*.5,0),(rad,0),(rad,.03),(rad*.85,.042),(rad*.6,.042),(rad*.52,.018),(1e-4,.018)],s.m['steel'],n=32,closed=False); l.location=(x,y,z); o.append(l)
        return o
    def cap(s):      # the clear front
        return s.group('cap',[lathe('cap',[(1e-4,-.02),(.99,-.02),(1.03,.0),(1.03,.03),(1.0,.055),(.96,.06),(.9,.045),(1e-4,.045)],s.m['gloss'],closed=False),circle(1.045,.012,.007,s.m['steel'])])
    def drum(s):     # the loop, wound round a drum: every fin is one moment of it
        n=300; w=wave(n); v=[];f=[]; r0=.80; H=.62
        for i in range(n):
            a=2*pi*i/n; d=.0062; h=.05+.52*w[i]; r1=r0+.035+.16*w[i]
            for r,z in ((r0-.02,-h/2),(r1-.02,-h/2),(r1,-h/2+.02),(r1,h/2-.02),(r1-.02,h/2),(r0-.02,h/2)):
                for sg in (-1,1): ang=a+sg*d*.8/r*1.0; v.append((r*math.cos(ang),r*math.sin(ang),z))
            b=i*12
            for j in range(6): k=(j+1)%6; f.append((b+2*j,b+2*j+1,b+2*k+1,b+2*k))
            f.append(tuple(b+2*j for j in range(6))[::-1]); f.append(tuple(b+2*j+1 for j in range(6)))
        o=[mesh('fins',v,f,s.m['alu'],smooth=False),lathe('core',[(.60,-H/2),(.78,-H/2),(.80,-H/2+.02),(.80,H/2-.02),(.78,H/2),(.60,H/2),(.585,H/2-.02),(.585,-H/2+.02)],s.m['black'])]
        for z in (-H/2-.03,H/2+.03): o.append(lathe('rim',[(.58,z-.025),(.985,z-.025),(1.0,z-.012),(1.0,z+.012),(.985,z+.025),(.58,z+.025)],s.m['black'])); o.append(circle(.90,z+(.027 if z>0 else -.027),.006,s.m['copper']))
        o+=s.bolts(.69,8,H/2+.055,.032); o.append(lathe('hub',[(1e-4,.18),(.55,.18),(.565,.195),(.565,.27),(.555,.28),(.53,.28),(.525,.262),(1e-4,.262)],s.m['black'],closed=False))
        import json; L=json.load(open(D+'logo.json'))['parts']; g=.62
        for i,q in enumerate(L): o.append(slab([((x-.33)*g,(y-.5)*g) for x,y in q],.03,s.m['copper' if i==len(L)-1 else 'white'],(0,0,.275),bev=.004))
        return s.group('drum',o)
    def cutter(s):   # grain size: the notched ring that cuts
        k=slab(polar(notch(1.0,.10,8,.24,.02)),.10,s.m['black'],bev=.012,holes=[hole(.70,n=160)]); j=slab(polar(notch(.80,.035,48,.045,.012)),.05,s.m['alu'],(0,0,.075),bev=.006,holes=[hole(.68,n=160)]); return s.group('cutter',[k,j,lathe('lip',[(.665,-.06),(.70,-.06),(.70,.115),(.68,.125),(.665,.115)],s.m['steel'])]+s.bolts(.885,8,.062,.034,pi/8))
    def iris(s):     # density: how far the blades let the grains through
        o=[]; n=9
        for i in range(n):
            a=2*pi*i/n; P=[]
            for t in np.linspace(0,1,24): ang=a+t*1.25; r=.86-.56*t**1.15; P.append((r*math.cos(ang),r*math.sin(ang)))
            for t in np.linspace(1,0,24): ang=a+.62*(1-t*.1)+t*1.02; r=.86-.44*t**1.5; P.append((r*math.cos(ang),r*math.sin(ang)))
            b=slab(P[::-1],.008,s.m['satin'],(0,0,.012*(i%3)-.012),bev=.004); b.rotation_euler=(.045*math.cos(a+.9),.045*math.sin(a+.9),0); o.append(b); o.append(lathe('pv',[(1e-4,-.05),(.035,-.05),(.035,.05),(.025,.06),(1e-4,.06)],s.m['copper'],n=24,closed=False)); o[-1].location=(.80*math.cos(a+.18),.80*math.sin(a+.18),0)
        o.append(slab(polar(notch(.98,.03,36,.05,.01)),.07,s.m['black'],(0,0,-.05),bev=.01,holes=[hole(.84,n=160)])); return s.group('iris',o)
    def spring(s,r=.42,turns=5.5,h=.95,w=.026):    # spray
        n=int(turns*72); pts=[]
        for i in range(n+1):
            t=i/n; z=ease(min(t/.1,1)*.5)*2*.0; q=t if .08<t<.92 else (.08*(t/.08)**2 if t<=.08 else 1-.08*((1-t)/.08)**2); pts.append((r*math.cos(2*pi*turns*t),r*math.sin(2*pi*turns*t),(q-.5)*h))
        return s.group('spring',[tube(pts,w,s.m['gloss'],res=8)])
    def scale(s):    # pitch: a ring with the semitones
        o=[lathe('sc',[(.70,-.07),(.99,-.07),(1.03,-.04),(1.03,.01),(.80,.11),(.72,.11),(.70,.09)],s.m['black'])]; sl=math.atan2(.10,.23)
        for i in range(24):
            a=-2*pi*i/24+pi/2; big=i%2==0; r=.985; o.append(slab([(-.028 if big else -.016,-.0042),(.028 if big else .016,-.0042),(.028 if big else .016,.0042),(-.028 if big else -.016,.0042)],.006,s.m['white'],bev=0)); q=o[-1]; q.location=(r*math.cos(a),r*math.sin(a),.032); q.rotation_euler=(Matrix.Rotation(a,3,'Z')@Matrix.Rotation(sl,3,'Y')).to_euler()
            if big: v=i if i<=12 else i-24; t='0' if i==0 else ('+12' if i==12 else f'{v:+d}'); r=.885; o.append(s.text(t,.115,.006,s.m['copperlit' if i==14 else 'white'],(r*math.cos(a),r*math.sin(a),.079),(Matrix.Rotation(a-pi/2,3,'Z')@Matrix.Rotation(-sl,3,'X')).to_euler()))
        o.append(slab(polar(notch(1.075,.03,60,.05,.01)),.05,s.m['steel'],(0,0,-.05),bev=.006,holes=[hole(1.0,n=200)])); return s.group('scale',o)
    def turbine(s):  # flaw: the one warm part
        o=[lathe('tb',[(.90,-.26),(1.05,-.26),(1.08,-.23),(1.08,.23),(1.05,.26),(.90,.26),(.885,.24),(.885,-.24)],s.m['brown']),lathe('ti',[(.86,-.25),(.888,-.25),(.888,.25),(.86,.25)],s.m['copper']),lathe('tw',[(.87,.255),(1.06,.255),(1.055,.272),(.875,.272)],s.m['white'])]
        for i in range(20):
            a=2*pi*i/20; v=[];f=[]
            for z,tw in ((-.23,-.16),(.20,.16)):
                for r,dd in ((.87,-.03),(.60+.05*(i%3),-.012),(.60+.05*(i%3),.006),(.87,.05)): v.append((r*math.cos(a+tw+dd),r*math.sin(a+tw+dd),z))
            f=[(3,2,1,0),(4,5,6,7)]+[(j,(j+1)%4,4+(j+1)%4,4+j) for j in range(4)]; q=mesh('fin',v,f,s.m['copper'],smooth=False); b=q.modifiers.new('b','BEVEL'); b.width=.006; b.segments=2; o.append(q)
        for a in (0.3,.3+pi): t=slab(pill(0,0,.34,.2,0)[::-1],.03,s.m['black'],bev=.012); t.location=(1.09*math.cos(a),1.09*math.sin(a),0); t.rotation_euler=(pi/2,0,a+pi/2); o.append(t)
        return s.group('turbine',o)
    def lens(s):     # shape: the window every grain is seen through
        P=[(1e-4,-.16)]+[(.72*math.sin(t),-.16+.72*(1-math.cos(t))*.42) for t in np.linspace(.05,1.3,24)]; q=[(.70*math.sin(t),.24-.66*(1-math.cos(t))*.42) for t in np.linspace(1.3,.05,24)]+[(1e-4,.24)]
        return s.group('lens',[lathe('ln',P+q,s.m['glass'],n=200,closed=False),lathe('lr',[(.69,-.06),(.90,-.06),(.92,-.04),(.92,.11),(.90,.13),(.80,.13),(.74,.07),(.69,.07)],s.m['black']),circle(.86,.132,.006,s.m['steel'])])
    def bowl(s):     # space: what the sound rings in
        P=[(1.02,.32),(1.10,.32),(1.12,.29),(1.12,.12),(1.04,.02),(.92,-.30),(.60,-.52),(.36,-.56),(.34,-.80),(.30,-.83),(.12,-.83),(.12,-.50),(.55,-.46),(.86,-.24),(1.0,.06)]; o=[lathe('bw',P,s.m['gloss'])]+s.bolts(1.06,12,.322,.026)
        for i in range(6):
            a=2*pi*i/6+.26; e=lathe('lg',[(1e-4,0),(.075,0),(.085,.01),(.085,.12),(.06,.13),(.06,.20),(.10,.21),(.115,.22),(.115,.32),(.10,.34),(.05,.35),(1e-4,.35)],s.m['satin'],n=48,closed=False); e.location=(1.08*math.cos(a),1.08*math.sin(a),.2); e.rotation_euler=(0,pi/2,a); o.append(e)
        return s.group('bowl',o)
    def washer(s,name='washer',r=.62): return s.group(name,[slab(polar(notch(r+.2,.03,6,.2,.02)),.03,s.m['alu'],bev=.006,holes=[hole(r,n=120)]+[hole(.022,(r+.1)*math.cos(2*pi*i/12),(r+.1)*math.sin(2*pi*i/12),16) for i in range(12)])])
    def oring(s,name,r,w=.03,mat='black'): return s.group(name,[circle(r,0,w,s.m[mat],n=200)])
    def shaft(s,l=1.2,name='shaft'): return s.group(name,[lathe('sh',[(1e-4,-l/2),(.07,-l/2),(.085,-l/2+.02),(.085,-l*.2),(.13,-l*.2),(.13,-l*.05),(.06,-l*.05),(.06,l*.25),(.10,l*.25),(.10,l/2-.03),(.08,l/2),(1e-4,l/2)],s.m['steel'],n=64,closed=False)])
def studio():
    m=dict(black=plain('#17181a',.38,.25),gloss=plain('#08090a',.16,1),satin=plain('#4a4d50',.32,.3),alu=metal('#c3c6c8',.28),steel=metal('#e2e4e6',.12),copper=metal('#c4561c',.26),brown=metal('#4a3227',.24),white=plain('#e8e6e2',.35,.3),glass=glass('#f2f5f6',.0))
    q=M('cl'); e=q.n('Emission',i_Strength=1.5); q.put(e,'Color',rgb('#ff6a1f')); m['copperlit']=q.end(e.outputs[0]); m['glass'].name='glass'; return m
def axis(e,z,A,c,spin=0):      # puts a part on the axis with direction A through c
    z_=Vector(A).normalized(); u=Vector((0,0,1)) if abs(z_.z)<.95 else Vector((0,1,0)); x_=u.cross(z_).normalized(); y_=z_.cross(x_); q=Matrix((x_,y_,z_)).transposed().to_4x4(); e.matrix_world=Matrix.Translation(Vector(c)+Vector(A).normalized()*z)@q@Matrix.Rotation(spin,4,'Z')
def marks(names,B,path,extra={}):
    from bpy_extras.object_utils import world_to_camera_view as wv; import json; bpy.context.view_layer.update(); s=bpy.context.scene; o={}
    for k in names:
        w=B.p[k].matrix_world; c=wv(s,s.camera,w.translation); P=[wv(s,s.camera,w@Vector((1.05*math.cos(t),1.05*math.sin(t),0))) for t in np.linspace(0,2*pi,24)]
        o[k]=[round(c.x*1440),round(900-c.y*900),round(min(p.x for p in P)*1440),round(900-max(p.y for p in P)*900),round(max(p.x for p in P)*1440),round(900-min(p.y for p in P)*900)]
    json.dump(o,open(path,'w')); print(o)

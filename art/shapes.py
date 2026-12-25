from parts import *
from shapely.geometry import Polygon,Point,LineString,box
from shapely import affinity
from shapely.ops import unary_union as U
cp=lambda x,y,r:Point(x,y).buffer(r,quad_segs=48)
def ring(n,r,q,a0=0): return U([cp(r*math.cos(a0+2*pi*i/n),r*math.sin(a0+2*pi*i/n),q) for i in range(n)])
def sector(r0,r1,a,b): return Polygon([(r1*math.cos(t),r1*math.sin(t)) for t in np.linspace(a,b,60)]+[(r0*math.cos(t),r0*math.sin(t)) for t in np.linspace(b,a,60)])
def soft(p,r=.035): return p.buffer(r).buffer(-2*r).buffer(r)
def arm(a,l,w0,w1): return Polygon([(0,-w0),(l,-w1),(l,w1),(0,w0)]).union(cp(l,0,w1)) if a==0 else affinity.rotate(arm(0,l,w0,w1),math.degrees(a),origin=(0,0))
def S(k):
    if k==0: return soft(U([sector(.62,.92,-2.6,-.35),cp(0,.1,.36),Polygon([(-.3,.2),(-.79,-.48),(-.55,-.50),(-.05,-.15)]),Polygon([(.3,.2),(.86,-.32),(.6,-.42),(.05,-.15)]),Polygon([(-.05,0),(.05,0),(.09,-.7),(-.09,-.7)])])).difference(ring(6,.25,.035).buffer(0)).difference(cp(0,.1,.12)).difference(affinity.translate(ring(6,.25,.03),0,.1))
    if k==1: return soft(U([cp(0,0,.42)]+[arm(a,.80,.11,.10) for a in (1.85,-.12,3.95)])).difference(U([cp(0,0,.10),ring(6,.24,.042)]+[affinity.rotate(LineString([(.50,0),(.68,0)]).buffer(.045),math.degrees(a),origin=(0,0)) for a in (1.85,-.12,3.95)]+[cp(.80*math.cos(a),.80*math.sin(a),.055) for a in (1.85,-.12,3.95)]))
    if k==2: return Polygon(polar(notch(.72,.10,22,.10,.05))).difference(U([cp(0,0,.2)]+[sector(.30,.52,a+.18,a+2*pi/5-.18).buffer(-.03).buffer(.03) for a in np.arange(5)*2*pi/5]))
    if k==3: return soft(cp(0,0,.62).difference(cp(.42,.30,.50)).union(cp(-.25,-.2,.3))).difference(U([cp(-.25,-.22,.09),cp(.05,-.42,.05),cp(-.46,.12,.05)]))
    if k==4: return soft(LineString([(-.55,-.5),(.5,.55)]).buffer(.17).union(cp(-.55,-.5,.27)).union(cp(.5,.55,.24))).difference(U([cp(-.55,-.5,.12),cp(.5,.55,.09),LineString([(-.28,-.23),(.25,.30)]).buffer(.055)]))
    if k==5: return cp(0,0,.42).difference(U([cp(0,0,.20),ring(12,.31,.028)]))
    if k==6: return soft(U([cp(0,0,.5),Polygon([(-.5,0),(-.62,.72),(-.36,.80),(-.1,.45)]),Polygon([(.4,.25),(.86,.36),(.90,.10),(.5,-.1)]),Polygon([(-.2,-.4),(.0,-.92),(.26,-.86),(.35,-.3)])]),.05).difference(U([cp(0,0,.15),sector(.27,.38,.6,2.2),cp(-.42,.62,.05),cp(.74,.22,.05),cp(.10,-.72,.055)]))
    if k==7: return soft(sector(.40,.80,.2,4.9)).difference(ring(16,.62,.03))
    if k==8: return Polygon(polar(notch(.80,.05,60,.05,.012))).difference(U([cp(0,0,.52)])).union(U([box(-.6,-.05,.6,.05),cp(0,0,.18)])).difference(cp(0,0,.07))
    if k==9: return soft(U([box(-.72,-.22,.72,.22),cp(-.35,.22,.26),cp(.42,-.2,.30)]),.05).difference(U([cp(-.35,.2,.11),cp(.42,-.2,.14),LineString([(-.55,-.08),(.05,-.08)]).buffer(.05),cp(.58,.10,.04)]))
    if k==10: return soft(sector(.12,.84,.5,2.65).union(cp(0,0,.24)),.04).difference(U([sector(.36,.70,.75,1.45).buffer(-.02),sector(.36,.70,1.62,2.4).buffer(-.02),cp(0,0,.09)]))
    if k==11: return U([cp(0,0,.24)]+[affinity.rotate(Polygon([(.1,-.08),(.45,-.16),(.78,.06),(.72,.16),(.4,.10),(.1,.12)]),a*51.43,origin=(0,0)) for a in range(7)]).buffer(.03).buffer(-.03).difference(cp(0,0,.1))
    if k==12: return soft(Polygon([(-.5,.1),(.1,.42),(.36,.38),(.45,-.36),(.1,-.38)]).buffer(.05),.05).difference(U([soft(Polygon([(-.34,.10),(.06,.30),(.2,-.24),(.05,-.26)]),.04),cp(.30,.24,.07)]))
    if k==13: return Polygon(polar(lambda a:.66-.18*((a*9/(2*pi))%1))).buffer(.01).difference(U([cp(0,0,.14),ring(9,.34,.05,.2)]))
    if k==14: return soft(LineString([(-.62,.42),(0,-.35),(.62,.42)]).buffer(.13).union(cp(0,-.35,.26)),.04).difference(U([cp(0,-.35,.12),cp(-.62,.42,.055),cp(.62,.42,.055)]))
    if k==15: return cp(0,0,.24).difference(box(-.3,-.035,.3,.035))

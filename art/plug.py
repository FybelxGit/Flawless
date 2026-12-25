# Pictures for the real plug-in: the empty stage, and every part in every position it can take, lit by the same hall.
#   plug.py VIEW(w|c) QUALITY(t|f) plate|parts|slices|dry
from see import *
import see
from shapes import *
VW,Q,WHAT=sys.argv[1:4]; ONLY=sys.argv[4].split(',') if len(sys.argv)>4 else None; pct=33 if Q=='t' else 100; smp=16 if Q=='t' else int(os.environ.get('SMP','40'))
s=start(2880,1800,smp,(.0015,.0017,.0025),pct,bounces=7); s.render.use_persistent_data=True; R=mats('real'); r=random.Random(8)
wall=plain('#3a3d44',.55); dark=plain('#0c0d10',.45); xs=[-6.72+i*.896 for i in range(16)]
bx(-30,-20,-.2,30,8,0,floormat()); bx(-30,4.2,0,30,4.4,9,dark)
for i in range(74): x=-7.4+i*.2; bx(x,4.0,.5,x+.13,4.2,5.0,wall)
bx(-8.6,1.0,5.05,8.6,4.2,7,dark); bx(-7.5,.6,.0,-7.38,4.2,5.05,dark); bx(7.38,.6,.0,7.5,4.2,5.05,dark)
for i in range(9): x=-5.4+i*1.35; bx(x-.60,1.5,4.98,x+.60,3.4,5.06,em('#e6ecff',5.2))
bx(-7.6,.9,.0,7.6,4.2,.34,dark); bx(-7.6,.885,.30,7.6,.9,.345,em('#dfe6ff',2.2))
bx(-7.6,-.42,.62,7.6,.42,.70,R['satin'])
for x in np.arange(-7.4,7.5,.30): o=lathe('ro',[(1e-4,-.44),(.075,-.44),(.075,.44),(1e-4,.44)],R['steel'],n=24,closed=False); o.location=(x,0,.60); o.rotation_euler=(pi/2,0,0)
if VW=='c':
    for x in np.arange(-3,3.01,.115): o=lathe('ro',[(1e-4,-.40),(.034,-.40),(.034,.40),(1e-4,.40)],R['steel'],n=32,closed=False); o.location=(x,0,.70); o.rotation_euler=(pi/2,0,0)
bx(-7.6,-.50,.50,7.6,-.44,.74,dark); bx(-7.6,-.512,.735,7.6,-.44,.75,em('#ff5a18',1.2 if VW=='w' else 2.6))
for x in (-6.4,-3.2,0,3.2,6.4): bx(x-.10,-.36,0,x+.10,.36,.55,dark)
if VW=='w':
    for x in xs: bx(x-.16,-.06,.70,x+.16,.06,.735,R['black'])
robot(R,(-4.6,2.3),[(-5.35,2.3,2.7),(-4.2,2.25,4.05),(-3.35,2.2,3.95)],(-2.9,1.35,3.45) if VW=='c' else (-2.72,1.75,3.6)); robot(R,(5.0,2.3),[(5.7,2.3,2.7),(4.7,2.1,4.15),(3.9,1.6,4.15)],(3.35,1.3,3.5) if VW=='c' else (3.0,1.35,3.5))
area((0,2.4,4.9),(0,2.2,0),11,1.8,520,(.88,.92,1)); area((-5,-5,5),(0,1.5,2.2),2.5,2.5,150,(.75,.82,1)); area((6,-3,3.5),(0,1.5,2.4),.6,3,70,(.9,.92,1)); area((0,-4,2.2),(0,0,.9),9,.4,40,(.8,.86,1))
if VW=='w': X=Vector((-1,-.62,.10)); c=Vector((.10,1.7,2.72)); k=.97; zz=.88
else: X=Vector((-1,-.52,.0)); c=Vector((0,-.02,1.47)); k=.140; zz=1.0
X.normalize()
if VW=='c':
    c3=c; robot(R,(-.66,.26),[(-.83,.26,1.42),(-.72,.22,1.83),(-.64,.12,1.80)],c3+X*4.55*k+Vector((-.01,.06,.135)),.27,.70); robot(R,(.66,.30),[(.84,.30,1.42),(.74,.26,1.83),(.65,.18,1.80)],c3-X*4.25*k+Vector((.01,.06,.14)),.27,.70)
    area((-.5,-1.3,2.5),c3,.7,.14,5.0,(.9,.94,1)); area((1.1,-.9,1.7),c3,.07,.7,2.4,(.9,.94,1)); area((-1.1,-.5,1.6),c3,.07,.7,1.6,(1,.62,.36)); area((0,-1.0,.86),c3,1.4,.05,.9,(1,.45,.18))
    cam((0,-3.45,1.60),(0,0,1.235),lens=66,fstop=1.5,focus=(0,-.06,1.47))
else: cam((0,-15.5,2.55),(0,0,1.62),lens=38,shift=(0,-.012))
hall=[o for o in bpy.data.objects if o.type in('MESH','CURVE','FONT')]
# ---- the machine, taken apart into things that move on their own
B=Build(R); P={}
def place(n,q,sp=0): axis(B.p[n],q*k*zz,X,c,sp); B.p[n].scale=(k,)*3
def base(n): return [o for o in B.p[n].children]
def frame_rot(n,q,a): place(n,q,a)
B.drum(); B.oring('o1',.82,.034); B.cutter(); B.washer(); B.iris(); B.turbine(); B.scale(); B.lens(); B.bowl(); B.shaft(1.3)
pos=dict(ORDER_:=[(n,q) for n,q,_ in ORDER])
for n in ('drum','o1','cutter','washer','iris','turbine','scale','lens','bowl','shaft'): place(n,pos[n],.2 if n=='cutter' else .55 if n=='turbine' else .1 if n=='bowl' else 0)
for o in base('scale'):      # no orange number: any of them can be the one
    if o.type=='FONT': o.data.materials[0]=R['white']
SP=[]
for i in range(14): h=.52+.88*i/13; e=B.spring(h=h); B.p['spring%d'%i]=e; place('spring%d'%i,pos['spring']); SP.append(e)
blades=[(o,o.rotation_euler.copy()) for o in base('iris') if o.name.startswith('s') and o!=base('iris')[-1]]
piv=[]
for i,(o,e) in enumerate(blades): a=2*pi*i/9; piv.append(Vector((.80*math.cos(a+.18),.80*math.sin(a+.18),0)))
fins=bpy.data.objects.new('P_fins',None); bpy.context.collection.objects.link(fins); fins.parent=B.p['turbine']
for o in base('turbine'):
    if o.name.startswith('fin') or o.name.startswith('ti'): o.parent=fins
glass_=[o for o in base('lens') if o.name.startswith('ln')][0]
# a bowl that is lit from within
gl=M('glow'); e=gl.n('Emission',i_Strength=1.0); gl.put(e,'Color',rgb('#ff5a18')); glm=gl.end(e.outputs[0]); ring1=circle(.80,-.12,.022,glm,n=160); ring2=circle(.50,-.40,.018,glm,n=120)
for o in (ring1,ring2): o.parent=B.p['bowl']; o.hide_render=True
def iris(t):      # t 0 closed .. 1 open
    a=-.62*t+.10
    for (o,e),p in zip(blades,piv): M_=Matrix.Translation(p)@Matrix.Rotation(a,4,'Z')@Matrix.Translation(-p); o.matrix_basis=M_@Matrix.LocRotScale(Vector(o['l0']),e,None)
for o,e in blades: o['l0']=tuple(o.location)
def spring(i):
    for j,e in enumerate(SP):
        for o in e.children: o.hide_render=j!=i
def bowl(i):
    for o in (ring1,ring2): o.hide_render=i==0
FR=dict(drum=(36 if VW=='c' else 18,lambda i:place('drum',pos['drum'],-2*pi*i/(36 if VW=='c' else 18))),o1=(1,lambda i:None),cutter=(10,lambda i:place('cutter',pos['cutter'],.2+pi/4*i/10)),washer=(1,lambda i:None),iris=(12,lambda i:iris(i/11)),spring=(14,spring),turbine=(6,lambda i:setattr(fins,'rotation_euler',(0,0,pi/10*i/6))),scale=(24,lambda i:place('scale',pos['scale'],2*pi*(i-12)/24)),lens=(6,lambda i:setattr(glass_,'scale',(1,1,.3+1.15*i/5))),bowl=(2,bowl))
iris(.55); spring(7); bowl(0)
def grp(n):
    o=[]
    def rec(e):
        for q in e.children: o.append(q); rec(q)
    if n=='spring':
        for e in SP: rec(e)
        rec(B.p['shaft'])
    elif n in B.p: rec(B.p[n])
    return [q for q in o if q.type in('MESH','CURVE','FONT')]
parts={n:grp(n) for n in FR}
# ---- the slices on the belt
order=[0,5,1,12,2,15,9,3,6,10,14,8,4,13,7,11]; SL=[]
if VW=='w':
    for i,x in enumerate(xs):
        p=affinity.scale(affinity.rotate(S(order[i]),r.uniform(-10,10),origin=(0,0)),.40,.40,origin=(0,0)); p=affinity.translate(p,0,-(p.bounds[1]+p.bounds[3])/2); e=bpy.data.objects.new('P_slice',None); bpy.context.collection.objects.link(e); L=[]
        for y,sc,hh in ((-.045,1,.05),(.06,.84,.04)):
            q=affinity.scale(p,sc,sc,origin=(0,0))
            for g in (q.geoms if hasattr(q,'geoms') else [q]): o=slab(list(g.exterior.simplify(.0006).coords)[:-1],hh,R[('alu','white','steel','alu')[(i*3+i//4)%4]],(0,0,-y),bev=.009,holes=[list(t.simplify(.0006).coords)[:-1] for t in g.interiors]); o.parent=e; L.append(o)
        e.location=(x,0,1.09); e.rotation_euler=(pi/2,0,r.uniform(-.22,.22)); SL.append((e,L))
def vis(objs,on):
    for o in objs: o.visible_camera=on
allp=[o for n in parts for o in parts[n]]; alls=[o for _,L in SL for o in L]
info=dict(view=VW); bpy.context.view_layer.update()
def bounds(objs,pad):
    p=[]
    for o in objs:
        for cc in o.bound_box: q=wv(s,s.camera,o.matrix_world@Vector(cc)); p.append((q.x,1-q.y))
    x=[a for a,_ in p]; y=[b for _,b in p]; f=lambda v,n:max(0,min(n,v)); return [f(math.floor(min(x)*2880)-pad,2880),f(math.floor(min(y)*1800)-pad,1800),f(math.ceil(max(x)*2880)+pad,2880),f(math.ceil(max(y)*1800)+pad,1800)]
def crop(b): s.render.use_border=True; s.render.use_crop_to_border=True; s.render.border_min_x=b[0]/2880; s.render.border_max_x=b[2]/2880; s.render.border_min_y=1-b[3]/1800; s.render.border_max_y=1-b[1]/1800
def shot(path): s.render.filepath=path; bpy.ops.render.render(write_still=True)
O=D+'plug/'
if WHAT in('plate','full'):
    if WHAT=='plate': vis(allp+alls,False)
    shot(f'{O}{VW}_{WHAT}{Q}.exr')
if WHAT=='patch':      # the bowl hangs close to the wall: its place once more without it
    vis(allp+alls,False)
    for o in parts['bowl']: o.hide_render=True
    crop([1660,440,2180,980]); shot(f'{O}w_patch{Q}.exr'); sys.exit()
s.render.film_transparent=True; s.render.image_settings.color_mode='RGBA'
if WHAT in('parts','dry'):
    vis(hall+allp+alls,False)
    for n,(cnt,fn) in FR.items():
        if ONLY and n not in ONLY: continue
        bb=None
        for i in range(cnt): fn(i); bpy.context.view_layer.update(); b=bounds([o for o in parts[n] if not o.hide_render],10 if VW=='w' else 16); bb=b if bb is None else [min(bb[0],b[0]),min(bb[1],b[1]),max(bb[2],b[2]),max(bb[3],b[3])]
        q=wv(s,s.camera,(B.p[n] if n in B.p else B.p['shaft']).matrix_world.translation); info[n]=dict(box=bb,n=cnt,at=[q.x*1440,900-q.y*900])
        if WHAT=='dry': continue
        json.dump(info[n],open(f'{O}{VW}_{n}.json','w')); vis(parts[n],True); crop(bb)
        for i in range(cnt):
            if Q=='t' and i not in(0,cnt//2,cnt-1): continue
            f=f'{O}{VW}_{n}_{i:02d}{Q}.exr'
            if not (Q=='f' and os.path.exists(f)): fn(i); shot(f)
        vis(parts[n],False)
if WHAT=='slices':
    vis(hall+allp+alls,False); hot=metal('#d8581c',.24); hm=M('hotm'); p=hm.n('BsdfPrincipled',i_Metallic=1.0,i_Roughness=.24); hm.put(p,'Base Color',rgb('#e0601f')); hm.put(p,'Emission Color',rgb('#ff4a10')); hm.put(p,'Emission Strength',.55); hot=hm.end(p.outputs[0])
    for i,(e,L) in enumerate(SL):
        b=bounds(L,10); json.dump(dict(box=b,at=[px(e.location)[0],px(e.location)[1]]),open(f'{O}s{i:02d}.json','w')); vis(L,True); crop(b); own=[o.data.materials[0] for o in L]
        for h in (0,1):
            if Q=='t' and i not in(0,8): continue
            for o,m0 in zip(L,own): o.data.materials[0]=hot if h else m0
            shot(f'{O}s{i:02d}_{h}{Q}.exr')
        for o,m0 in zip(L,own): o.data.materials[0]=m0
        vis(L,False)
if WHAT=='dry': print(json.dumps(info))

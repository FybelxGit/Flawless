# see-through machines in a real hall: shells you look through, a skin of measured points, real metal where it counts
from parts import *
import json
from bpy_extras.object_utils import world_to_camera_view as wv
SPEC=dict(black=('#17181a',.34,0),gloss=('#08090a',.14,0),satin=('#4a4d50',.30,0),alu=('#c3c6c8',.26,1),steel=('#e2e4e6',.12,1),copper=('#c4561c',.24,1),brown=('#4a3227',.24,1),white=('#e8e6e2',.35,0),glass=('#dfe6ec',.05,0),copperlit=('#ff6a1f',.3,0))
def mat(name,mode,x0=0,edge=1.0,body=.10):
    """mode: 'real', 'ghost' (looked through), 'split' (real left of the plane x0, looked through right of it)"""
    c,r,me=SPEC[name]; m=M(name+mode); p=m.n('BsdfPrincipled',i_Roughness=r,i_Metallic=float(me)); m.put(p,'Base Color',rgb(c)); m.put(p,'Coat Weight',.3 if not me else 0)
    if mode=='real' and name!='glass': return m.end(p.outputs[0])
    hot=name in('copper','brown','copperlit'); f=m.math('POWER',m.n('LayerWeight',i_Blend=.5).outputs[1],2.4); g=m.n('BsdfGlossy',i_Roughness=.10); m.put(g,'Color',(1,.62,.40,1) if hot else (.86,.92,1,1)); t=m.n('BsdfTransparent'); m.put(t,'Color',(.98,.80,.68,1) if hot else (.90,.93,.96,1)); a=m.shade(m.math('ADD',body*(1.5 if hot else 1),m.math('MULTIPLY',f,.34)),t.outputs[0],g.outputs[0])
    e=m.n('Emission'); m.put(e,'Color',(1,.24,.05,1) if hot else (.70,.82,1,1)); m.put(e,'Strength',m.math('ADD',.012*edge if not hot else .10*edge,m.math('MULTIPLY',f,(.36 if hot else .16)*edge))); s=m.n('AddShader'); m.t.links.new(a,s.inputs[0]); m.t.links.new(e.outputs[0],s.inputs[1])
    if mode!='split': return m.end(s.outputs[0])
    q=m.n('SeparateXYZ'); m.t.links.new(m.n('NewGeometry').outputs['Position'],q.inputs[0]); return m.end(m.shade(m.math('GREATER_THAN',q.outputs[0],x0),p.outputs[0],s.outputs[0]))
def mats(mode,x0=0,real=('steel',),**k): return {n:mat(n,'real' if n in real and mode=='ghost' else mode,x0,**k) for n in SPEC}
_m=mats
def mats(mode,x0=0,**k):
    d=_m(mode,x0,**k)
    if mode!='real':
        m=M('fins'); t=m.n('BsdfTransparent'); m.put(t,'Color',(.992,.994,.997,1)); e=m.n('Emission',i_Strength=.0016); a=m.n('AddShader'); m.t.links.new(t.outputs[0],a.inputs[0]); m.t.links.new(e.outputs[0],a.inputs[1])
        if mode=='split': p=m.n('BsdfPrincipled',i_Roughness=.26,i_Metallic=1.0); q=m.n('SeparateXYZ'); m.t.links.new(m.n('NewGeometry').outputs['Position'],q.inputs[0]); d['fins']=m.end(m.shade(m.math('GREATER_THAN',q.outputs[0],x0),p.outputs[0],a.outputs[0]))
        else: d['fins']=m.end(a.outputs[0])
    return d
def bx(x0,y0,z0,x1,y1,z1,mt): v=[(x,y,z) for x in(x0,x1) for y in(y0,y1) for z in(z0,z1)]; return mesh('bx',v,[(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)],mt,smooth=False)
def em(c,k): q=M('em'); e=q.n('Emission',i_Strength=k); q.put(e,'Color',rgb(c)); return q.end(e.outputs[0])
def floormat(lo=.07,va=.14): fl=M('floor'); p=fl.n('BsdfPrincipled'); fl.put(p,'Base Color',rgb('#0a0b0f')); nz=fl.n('TexNoise',i_Scale=1.6); fl.put(p,'Roughness',fl.math('ADD',lo,fl.math('MULTIPLY',nz.outputs[0],va))); return fl.end(p.outputs[0])
ORDER=(('drum',4.55,0),('o1',3.72,0),('cutter',3.05,.2),('washer',2.50,.5),('iris',1.85,0),('spring',.75,0),('shaft',.75,0),('turbine',-.40,.55),('scale',-1.65,1.0),('lens',-2.70,0),('bowl',-4.25,.1))
def machine(mt,X,c,k,z=1.0,only=None,order=ORDER):
    B=Build(mt); f=dict(o1=lambda:B.oring('o1',.82,.034),shaft=lambda:B.shaft(1.3))
    for n,q,sp in order:
        if only and n not in only: continue
        f.get(n,getattr(B,n,None))()
        if n=='drum' and 'fins' in mt:
            for o in B.p[n].children:
                if o.name.startswith('fins'): o.data.materials[0]=mt['fins']
        axis(B.p[n],q*k*z,X,c,sp); B.p[n].scale=(k,)*3
    return B
PALE2=[None]; WHITE={}
def dup(B,X,c,k,zs):      # the same parts again, without new meshes
    o=[]
    for n,q,sp in zs:
        src=B.p[n]; e=bpy.data.objects.new('P_'+n,None); bpy.context.collection.objects.link(e); axis(e,q*k,X,c,sp); e.scale=(k,)*3; o.append(e)
        if n=='turbine': e.name='P_t2'
        for ch in src.children:
            d=ch.copy()
            if n=='turbine':
                if ch.data.name not in WHITE: w=ch.data.copy(); w.materials.clear(); w.materials.append(PALE2[0]); WHITE[ch.data.name]=w
                d.data=WHITE[ch.data.name]
            d.parent=e; bpy.context.collection.objects.link(d)
    return o
def robot(m,base,J,grip,s=1.0,z0=.34):
    x,y=base; V=lambda p:Vector((x,y,z0))+(Vector(p)-Vector((x,y,z0)))*1.0; o=lathe('rb',[(1e-4,0),(.52,0),(.55,.04),(.55,.16),(.44,.22),(.40,.46),(.34,.54),(1e-4,.54)],m['black'],n=96,closed=False); o.location=(x,y,z0); o.scale=(s,)*3; P=[Vector((x,y,z0+.68*s))]+[Vector(j) for j in J]
    for i,(a,b) in enumerate(zip(P,P[1:])):
        L=(b-a).length/s; d=(b-a).normalized(); w=.34-.055*i; f=Vector((0,-1,0)); u=(f-d*f.dot(d)).normalized(); R=Matrix((d,u.cross(d),u)).transposed().to_4x4()@Matrix.Scale(s,4); hs=[pill(L*.5,0,L*.42,w*.32,0)] if L>1 else []
        for off in (-.17+.02*i,.17-.02*i): o=slab(pill(L/2,0,L+w,w,0)[::-1],.05,m['white' if i<2 else 'satin'],bev=.014,holes=hs); o.matrix_world=Matrix.Translation(a+u*off*s)@R
        o=slab(pill(L/2,0,L*.72,w*.5,0)[::-1],.22,m['black'],bev=.02); o.matrix_world=Matrix.Translation(a)@R
        for q in (a,b): o=lathe('jt',[(1e-4,-.25),(w*.40,-.25),(w*.44,-.23),(w*.44,.23),(w*.40,.25),(w*.2,.25),(w*.18,.235),(1e-4,.235)],m['black'],n=64,closed=False); o.matrix_world=Matrix.Translation(q)@R; o2=circle(w*.30,.252,.008,m['copper']); o2.matrix_world=Matrix.Translation(q)@R
        tube([tuple(a+d*(L*s*t)+u*.10*s+Vector((0,0,(.24+.10*math.sin(pi*t))*s))) for t in np.linspace(0,1,24)],.022*s,m['gloss'])
    w=P[-1]; g=(Vector(grip)-w); d=g.normalized(); n=d.cross(Vector((0,1,0))).normalized(); h=w+d*(g.length-.30*s); tube([tuple(w),tuple(h)],.075*s,m['steel']); tube([tuple(h-n*.22*s),tuple(h+n*.22*s)],.06*s,m['black'])
    for q in (-1,1): tube([tuple(h+n*q*.20*s),tuple(h+n*q*.22*s+d*.16*s),tuple(h+n*q*.10*s+d*.34*s)],.032*s,m['steel'])
def at(e,a,rr=1.06): bpy.context.view_layer.update(); return e.matrix_world@Vector((rr*math.cos(a),rr*math.sin(a),0))
SOLID=('steel',)
def points(emps,path,dens=9e4,edge=2600,x0=None,pct=100,scale=1.0,cap=500000):
    """measures the parts with a laser: random points on the faces, more on the edges, seen through the same camera and the same lens"""
    import bmesh; s=bpy.context.scene; W,H=s.render.resolution_x*pct//100,s.render.resolution_y*pct//100; bpy.context.view_layer.update(); dg=bpy.context.evaluated_depsgraph_get(); C=s.camera; P=np.array(C.calc_matrix_camera(dg,x=W,y=H)); V=np.array(C.matrix_world.inverted()); rng=np.random.default_rng(2); I=np.zeros((2,H*W)); f=C.data; ap=(f.lens/1000/f.dof.aperture_fstop) if f.dof.use_dof else 0; fd=f.dof.focus_distance; q=(pct/100)
    def splat(p,w,ch):
        if x0 is not None: p=p[p[:,0]>x0]
        v=p@V[:3,:3].T+V[:3,3]; c=np.c_[v,np.ones(len(v))]@P.T; x=(c[:,0]/c[:,3]*.5+.5)*W; y=(.5-c[:,1]/c[:,3]*.5)*H; d=-v[:,2]; b=np.abs(d-fd)/fd*ap*(f.lens/36*W)/np.maximum(d,.01)*.5 if ap else np.zeros(len(d)); r=b*np.sqrt(rng.random(len(b))); a=rng.random(len(b))*2*np.pi; x=x+r*np.cos(a)+rng.normal(0,.3,len(x)); y=y+r*np.sin(a)+rng.normal(0,.3,len(x)); i=np.floor(x).astype(np.int64); j=np.floor(y).astype(np.int64); m=(i>=0)&(i<W)&(j>=0)&(j<H)&(d>0); I[ch]+=np.bincount(j[m]*W+i[m],weights=np.full(m.sum(),w),minlength=H*W)
    cache={}
    for e in emps:
        ch=1 if e.name.startswith('P_turbine') or e.get('hot') else 0
        for o in e.children:
            if o.type not in('MESH','CURVE','FONT') or o.hide_render: continue
            k=o.data.name
            if k not in cache:
                me=o.evaluated_get(dg).to_mesh(); n=len(me.vertices)
                if not n: cache[k]=None; continue
                v=np.empty(n*3,np.float32); me.vertices.foreach_get('co',v); v=v.reshape(-1,3); me.calc_loop_triangles(); t=np.empty(len(me.loop_triangles)*3,np.int32); me.loop_triangles.foreach_get('vertices',t); bm=bmesh.new(); bm.from_mesh(me); E=[(a.verts[0].index,a.verts[1].index) for a in bm.edges if len(a.link_faces)==2 and a.calc_face_angle(0)>.45]; bm.free(); cache[k]=(v,t.reshape(-1,3),np.array(E,np.int64).reshape(-1,2))
            if cache[k] is None: continue
            v,t,E=cache[k]; mw=np.array(o.matrix_world); v=v@mw[:3,:3].T+mw[:3,3]; sc=e.scale[0]; a,b,c=v[t[:,0]],v[t[:,1]],v[t[:,2]]; ar=np.linalg.norm(np.cross(b-a,c-a),axis=1)/2; S=ar.sum()/sc**2; fin=o.name.startswith('fins'); N=int(min(cap,S*dens*q*q*scale)*(.22 if fin else 1))
            if N>20 and ar.sum()>0: i=rng.choice(len(t),N,p=ar/ar.sum()); r1=np.sqrt(rng.random(N)); r2=rng.random(N); splat(a[i]*(1-r1)[:,None]+b[i]*(r1*(1-r2))[:,None]+c[i]*(r1*r2)[:,None],.034,ch)
            if len(E): l=np.linalg.norm(v[E[:,0]]-v[E[:,1]],axis=1); N=int(min(cap,l.sum()/sc*edge*q*scale)*(.30 if fin else 1)); i=rng.choice(len(E),max(1,N),p=l/l.sum()); u=rng.random(max(1,N))[:,None]; splat(v[E[i,0]]*(1-u)+v[E[i,1]]*u,.085,ch)
    np.savez_compressed(path,I=I.reshape(2,H,W).astype(np.float32))
def px(p): bpy.context.view_layer.update(); q=wv(bpy.context.scene,bpy.context.scene.camera,Vector(p)); return round(q.x*1440),round(900-q.y*900)
def go(name,Q,emps,**k):
    s=bpy.context.scene; pct=s.render.resolution_percentage; points(emps,f'{D}{name}{Q}.npz',pct=100 if Q=='f' else pct,**k)
    if os.environ.get('DRY'): return
    s.render.filepath=f'{D}{name}{Q}.exr'; bpy.ops.render.render(write_still=True)

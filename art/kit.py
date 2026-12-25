import bpy, math, sys, os, random
from mathutils import Vector, Euler, Matrix
D=os.path.dirname(os.path.abspath(__file__))+'/'; pi=math.pi
def start(w,h,samples,world=(0,0,0),pct=100,bounces=8):
    bpy.ops.wm.read_factory_settings(use_empty=True); s=bpy.context.scene; s.render.engine='CYCLES'; c=s.cycles; c.device='CPU'; c.samples=samples; c.use_adaptive_sampling=True; c.adaptive_threshold=.03; c.use_denoising=True; c.denoiser='OPENIMAGEDENOISE'; c.max_bounces=bounces; c.transparent_max_bounces=24; c.caustics_reflective=False; c.caustics_refractive=False; c.sample_clamp_indirect=4
    s.render.resolution_x=w; s.render.resolution_y=h; s.render.resolution_percentage=pct; s.render.image_settings.file_format='OPEN_EXR'; s.render.image_settings.color_depth='16'; s.render.film_transparent=False; s.view_settings.view_transform='Raw'
    W=bpy.data.worlds.new('w'); s.world=W; W.use_nodes=True; W.node_tree.nodes['Background'].inputs[0].default_value=(*world,1); return s
def cam(loc,at,lens=50,ortho=None,fstop=None,focus=None,roll=0,shift=(0,0)):
    c=bpy.data.cameras.new('c'); o=bpy.data.objects.new('c',c); bpy.context.collection.objects.link(o); o.location=loc; q=(Vector(at)-Vector(loc)).to_track_quat('-Z','Y'); o.rotation_euler=(q.to_matrix()@Matrix.Rotation(roll,3,'Z')).to_euler(); c.lens=lens; c.shift_x,c.shift_y=shift; c.clip_end=200
    if ortho: c.type='ORTHO'; c.ortho_scale=ortho
    if fstop: c.dof.use_dof=True; c.dof.aperture_fstop=fstop; c.dof.focus_distance=(Vector(focus)-Vector(loc)).length
    bpy.context.scene.camera=o; return o
def area(loc,at,sx,sy,power,col=(1,1,1)):
    l=bpy.data.lights.new('a','AREA'); l.shape='RECTANGLE'; l.size=sx; l.size_y=sy; l.energy=power; l.color=col; o=bpy.data.objects.new('a',l); bpy.context.collection.objects.link(o); o.location=loc; o.rotation_euler=(Vector(at)-Vector(loc)).to_track_quat('-Z','Y').to_euler(); return o
class M:
    """a small helper to wire shader nodes"""
    def __init__(s,name): s.m=bpy.data.materials.new(name); s.m.use_nodes=True; s.t=s.m.node_tree; s.t.nodes.clear(); s.out=s.t.nodes.new('ShaderNodeOutputMaterial')
    def n(s,k,**kw):
        o=s.t.nodes.new('ShaderNode'+k)
        for a,v in kw.items():
            if a.startswith('i_'): s.put(o,a[2:].replace('_',' '),v)
            else: setattr(o,a,v)
        return o
    def put(s,node,i,v):
        k=node.inputs[int(i)] if i.isdigit() else node.inputs[i]
        if hasattr(v,'is_output'): s.t.links.new(v,k)
        else: k.default_value=v
    def math(s,op,a,b=0,clamp=False):
        o=s.n('Math',operation=op,use_clamp=clamp); s.put(o,'0',a); s.put(o,'1',b); return o.outputs[0]
    def mixc(s,f,a,b): o=s.n('Mix',data_type='RGBA'); s.put(o,'0',f); s.put(o,'6',a); s.put(o,'7',b); return o.outputs[2]
    def shade(s,f,a,b): o=s.n('MixShader'); s.put(o,'0',f); s.t.links.new(a,o.inputs[1]); s.t.links.new(b,o.inputs[2]); return o.outputs[0]
    def end(s,sh): s.t.links.new(sh,s.out.inputs[0]); return s.m
    def img(s,file,cs='Non-Color',vec=None):
        o=s.n('TexImage'); o.image=bpy.data.images.load(D+file,check_existing=True); o.image.colorspace_settings.name=cs; o.interpolation='Cubic'; o.extension='EXTEND'
        if vec: s.t.links.new(vec,o.inputs[0])
        return o.outputs[0]
def rgb(h,k=1):
    v=[int(h[i:i+2],16)/255 for i in (1,3,5)]; return tuple((c/12.92 if c<.04 else ((c+.055)/1.055)**2.4)*k for c in v)+(1,)
DARK=rgb('#050a0a'); PALE=rgb('#c9d6d2')
def vinyl(i,clear=0,rough=.22,dark=DARK,pale=PALE,cleardark=None,groove=1):
    m=M(f'vinyl{i}'); uv=m.n('TexCoord').outputs['UV']; t=m.img(f'v{i}.png',vec=uv); g=m.img('groove.png',vec=uv)
    tan=m.n('Tangent',direction_type='RADIAL',axis='Z').outputs[0]; bmp=m.n('Bump',i_Strength=.10*groove,i_Distance=.004); m.put(bmp,'Height',g)
    r=m.math('ADD',rough,m.math('MULTIPLY',g,.10)); p=m.n('BsdfPrincipled'); m.put(p,'Base Color',m.mixc(t,dark,pale)); m.put(p,'Roughness',r); m.put(p,'Anisotropic',.82); m.put(p,'Tangent',tan); m.put(p,'Normal',bmp.outputs[0]); m.put(p,'IOR',1.55); m.put(p,'Coat Weight',.6); m.put(p,'Coat Roughness',.05)
    if clear<=0 and not cleardark: return m.end(p.outputs[0])
    tr=m.n('BsdfTransparent'); m.put(tr,'Color',m.mixc(t,rgb('#a9c4bf'),rgb('#dfeae7'))); f=m.math('ADD',m.math('MULTIPLY',t,(clear)-(cleardark if cleardark is not None else clear)),cleardark if cleardark is not None else clear); return m.end(m.shade(f,p.outputs[0],tr.outputs[0]))
def metal(col='#aebab7',rough=.18,aniso=0):
    m=M('metal'); p=m.n('BsdfPrincipled',i_Metallic=1.0,i_Roughness=rough); m.put(p,'Base Color',rgb(col)); 
    if aniso: m.put(p,'Anisotropic',aniso); m.put(p,'Tangent',m.n('Tangent',direction_type='RADIAL',axis='Z').outputs[0])
    return m.end(p.outputs[0])
def plain(col,rough=.4,coat=0): m=M('plain'); p=m.n('BsdfPrincipled',i_Roughness=rough); m.put(p,'Base Color',rgb(col)); m.put(p,'Coat Weight',coat); return m.end(p.outputs[0])
def glass(col='#dcebe7',rough=.02,ior=1.45): m=M('glass'); p=m.n('BsdfGlass',i_Roughness=rough,i_IOR=ior); m.put(p,'Color',rgb(col)); return m.end(p.outputs[0])
def thin(col='#c4d6d2',f=.12,rough=.08):   # clear plastic, no refraction: the case of the fourth picture
    m=M('thin'); g=m.n('BsdfGlossy',i_Roughness=rough); m.put(g,'Color',rgb(col)); d=m.n('BsdfDiffuse'); m.put(d,'Color',rgb(col,.8)); t=m.n('BsdfTransparent'); m.put(t,'Color',rgb('#e4efec')); fr=m.n('LayerWeight',i_Blend=.35).outputs[1]; a=m.shade(.45,g.outputs[0],d.outputs[0]); return m.end(m.shade(m.math('ADD',m.math('MULTIPLY',fr,.55),f,True),t.outputs[0],a))
def depth(near,far,cols,tone=None,relief=.0,clear=0,rim=0,inv=False,gamma=1.0):
    """the depth filter as a material: colour is nothing but the distance to the camera"""
    m=M('depth'); z=m.n('CameraData').outputs['View Z Depth']; v=m.math('DIVIDE',m.math('SUBTRACT',z,near),far-near)
    if tone is not None: t=m.img(f'v{tone}.png',vec=m.n('TexCoord').outputs['UV']); v=m.math('ADD',v,m.math('MULTIPLY',m.math('SUBTRACT',t,.5),relief))
    if rim: v=m.math('ADD',v,m.math('MULTIPLY',m.math('POWER',m.n('LayerWeight',i_Blend=.5).outputs[1],2.2),rim))
    v=m.math('POWER',m.math('MAXIMUM',v,0.0),gamma); c=m.n('ValToRGB'); e=c.color_ramp.elements
    for k,(pos,h) in enumerate(cols):
        q=e[k] if k<2 else e.new(pos); q.position=pos; q.color=rgb(h)
    m.put(c,'0',v); em=m.n('Emission'); m.put(em,'Color',c.outputs[0]); 
    if not clear: return m.end(em.outputs[0])
    return m.end(m.shade(clear,em.outputs[0],m.n('BsdfTransparent').outputs[0]))
def mesh(name,v,f,mat,uv=None,smooth=True,parent=None):
    me=bpy.data.meshes.new(name); me.from_pydata(v,[],f); me.update(); o=bpy.data.objects.new(name,me); bpy.context.collection.objects.link(o)
    if uv:
        l=me.uv_layers.new(); 
        for p in me.polygons:
            for li,vi in zip(p.loop_indices,p.vertices): l.data[li].uv=uv(v[vi])
    if smooth: me.polygons.foreach_set('use_smooth',[True]*len(me.polygons)); me.set_sharp_from_angle(angle=math.radians(38))
    if mat: me.materials.append(mat)
    if parent: o.parent=parent
    return o
def lathe(name,prof,mat,n=256,uvR=1,parent=None,closed=True):
    v=[(r*math.cos(2*pi*i/n),r*math.sin(2*pi*i/n),z) for i in range(n) for r,z in prof]; k=len(prof); f=[]; e=k if closed else k-1
    for i in range(n):
        for j in range(e): a=i*k+j; b=i*k+(j+1)%k; c=((i+1)%n)*k+(j+1)%k; d=((i+1)%n)*k+j; f.append((a,d,c,b))
    return mesh(name,v,f,mat,uv=lambda p:(p[0]/uvR/1.02/2+.5,p[1]/uvR/1.02/2+.5),parent=parent)
def disc(r0,r1,mat,h=.022,uvR=None,loc=(0,0,0),rot=(0,0,0),lip=True,n=320):
    b=h*.45; q=[(b*math.cos(a),b*math.sin(a)) for a in [pi/2*k/4 for k in range(5)]]; t=h/2; top=[(r1-b+x,t-b+y) for x,y in q]; 
    prof=[(r0,-t),(r1-b,-t)]+[(r1-b+x,-(t-b)-y) for x,y in reversed(q)]+top+([(r1-.05,t),(r1-.06,t-.004)] if lip else [])+[(r0+.004,t-(.004 if lip else 0)),(r0,t-.008)]
    # denser rings so that the texture and the shading stay round
    o=lathe('disc',prof,mat,n=n,uvR=uvR or r1); o.location=loc; o.rotation_euler=rot; return o
def ball(loc,r,mat,rot=(0,0,0)):
    n,k=96,48; prof=[(max(1e-5,r*math.sin(pi*j/k)),-r*math.cos(pi*j/k)) for j in range(k+1)]; o=lathe('ball',prof,mat,n=n,uvR=r,closed=False); o.location=loc; o.rotation_euler=rot; return o
def tube(pts,r,mat,res=10,cyc=False):
    c=bpy.data.curves.new('t','CURVE'); c.dimensions='3D'; c.bevel_depth=r; c.bevel_resolution=res; c.use_fill_caps=True; s=c.splines.new('POLY'); s.points.add(len(pts)-1); s.use_cyclic_u=cyc; s.use_smooth=True
    for p,q in zip(s.points,pts): p.co=(*q,1)
    o=bpy.data.objects.new('t',c); bpy.context.collection.objects.link(o); c.materials.append(mat); return o
def circle(r,z,rad,mat,n=360,a0=0,a1=2*pi):
    full=abs(a1-a0-2*pi)<1e-6; return tube([(r*math.cos(a0+(a1-a0)*i/n),r*math.sin(a0+(a1-a0)*i/n),z) for i in range(n if full else n+1)],rad,mat,cyc=full,res=5)
def slab(outline,h,mat,loc=(0,0,0),bev=.02,holes=(),rot=0):
    c=bpy.data.curves.new('s','CURVE'); c.dimensions='2D'; c.fill_mode='BOTH'; c.extrude=h/2; c.bevel_depth=bev; c.bevel_resolution=3
    for o in [outline,*holes]:
        s=c.splines.new('POLY'); s.points.add(len(o)-1); s.use_cyclic_u=True
        for p,q in zip(s.points,o): p.co=(q[0],q[1],0,1)
    o=bpy.data.objects.new('s',c); bpy.context.collection.objects.link(o); o.location=loc; o.rotation_euler=(0,0,rot); c.materials.append(mat); return o
def rrect(x0,y0,x1,y1,r,n=8):
    p=[]
    for cx,cy,a in ((x1-r,y1-r,0),(x0+r,y1-r,pi/2),(x0+r,y0+r,pi),(x1-r,y0+r,1.5*pi)): p+=[(cx+r*math.cos(a+pi/2*i/n),cy+r*math.sin(a+pi/2*i/n)) for i in range(n+1)]
    return p
def pill(cx,cy,l,w,a,n=8):
    p=rrect(-l/2,-w/2,l/2,w/2,w/2*.999,n); return [(cx+x*math.cos(a)-y*math.sin(a),cy+x*math.sin(a)+y*math.cos(a)) for x,y in p][::-1]
def rounded(poly,r,n=7):
    o=[]
    for i,p in enumerate(poly):
        a=Vector(poly[i-1]); b=Vector(p); c=Vector(poly[(i+1)%len(poly)]); u=(a-b).normalized(); v=(c-b).normalized(); s=b+u*r; e=b+v*r
        for k in range(n+1): t=k/n; q=s*(1-t)**2+b*2*t*(1-t)+e*t*t; o.append((q.x,q.y))
    return o
def screw(x,y,z,r,mat,dark):
    lathe('scr',[(1e-4,0),(r,0),(r,.03),(r*.86,.045),(r*.62,.045),(r*.55,.02),(1e-4,.02)],mat,n=48,closed=False).location=(x,y,z); slab([(r*.42*math.cos(k*pi/3),r*.42*math.sin(k*pi/3)) for k in range(6)],.01,dark,(x,y,z+.022),bev=0)
def render(path):
    from bpy_extras.object_utils import world_to_camera_view as wv; import json; bpy.context.view_layer.update(); sc=bpy.context.scene; o=[]
    for b in bpy.data.objects:
        if b.name.split('.')[0] in('ball','lab','disc'):
            p=wv(sc,sc.camera,b.matrix_world.translation); q=max((wv(sc,sc.camera,b.matrix_world@Vector(c)) for c in b.bound_box),key=lambda c:c.x); o.append((b.name,round(p.x*1440),round(900-p.y*900),round((q.x-p.x)*1440)))
    json.dump(o,open(path[:-5].rstrip('t')+'.json','w'))
    if os.environ.get('DRY'): return
    bpy.context.scene.render.filepath=path; bpy.ops.render.render(write_still=True)
def xray(col='#8fa8a3',base=.05,edge=.6,p=2.2,keep=.94,tone=None,tk=.5,shade=0):
    """adds up like a radiograph: thin where it is seen from the front, bright along its edges"""
    m=M('xray'); f=m.math('POWER',m.n('LayerWeight',i_Blend=.5).outputs[1],p); v=m.math('ADD',base,m.math('MULTIPLY',f,edge))
    if tone is not None: v=m.math('ADD',v,m.math('MULTIPLY',m.img(f'v{tone}.png',vec=m.n('TexCoord').outputs['UV']),tk))
    e=m.n('Emission'); m.put(e,'Color',rgb(col)); m.put(e,'Strength',v); t=m.n('BsdfTransparent'); m.put(t,'Color',(keep,keep,keep,1)); a=m.n('AddShader'); m.t.links.new(e.outputs[0],a.inputs[0]); m.t.links.new(t.outputs[0],a.inputs[1]); return m.end(a.outputs[0])

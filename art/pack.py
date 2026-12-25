# Puts the rendered pictures (OpenEXR, see art/) into the one file the plug-in reads: art/hall.pack DIR_WITH_EXR OUT [t]
import sys,json,glob,os,re
from cg import *
import cv2
D,OUT=sys.argv[1:3]; Q=sys.argv[3] if len(sys.argv)>3 else 'f'; frames={}; places={}; blob=bytearray()
def jpg(a,q,grey=False):
    b=np.clip(a*255+.5,0,255).astype('uint8'); b=b if grey else b[...,::-1]; return cv2.imencode('.jpg',b,[cv2.IMWRITE_JPEG_QUALITY,q,cv2.IMWRITE_JPEG_OPTIMIZE,1])[1].tobytes()
def add(k,x,y,c,a=None,q=90):
    h,w=c.shape[:2]; o=len(blob); j=jpg(c,q); blob.extend(j); e=[x,y,w,h,o,len(j),0,0]
    if a is not None: o=len(blob); j=jpg(a,90,True); blob.extend(j); e[6:]=[o,len(j)]
    frames[k]=e
def one(k,f,box):
    c,a=sprite(f); a=np.where(a<.012,0,a); ys,xs=np.where(a>0)
    if Q=='t': c=cv2.resize(c,(box[2]-box[0],box[3]-box[1])); a=cv2.resize(a,(box[2]-box[0],box[3]-box[1])); ys,xs=np.where(a>0)
    x0,x1,y0,y1=max(0,xs.min()-2),xs.max()+3,max(0,ys.min()-2),ys.max()+3; c=c[y0:y1,x0:x1].astype('float32'); a=a[y0:y1,x0:x1].astype('float32')
    m=(a>.35).astype('float32'); n=cv2.GaussianBlur(m,(0,0),4); fill=cv2.GaussianBlur(c*m[...,None],(0,0),4)/np.maximum(n,1e-3)[...,None]; w=np.clip(a/.35,0,1)[...,None]; w=w if True else 1; c=np.where(n[...,None]>.02,c*w+fill*(1-w),c)      # colour runs on past the edge, so that nothing fringes
    add(k,box[0]+int(x0),box[1]+int(y0),c,a,88)
for v in 'wc':
    p=f'{D}/{v}_plate{Q}.exr'; low=not os.path.exists(p)
    if low: p=f'{D}/{v}_platet.exr'
    if os.path.exists(p):
        i=load(p)[...,:3].copy()
        if v=='w' and not low and os.path.exists(f'{D}/w_patch{Q}.exr'): q=load(f'{D}/w_patch{Q}.exr')[...,:3]; h,w=q.shape[:2]; m=np.zeros((h,w),'float32'); m[50:-50,50:-50]=1; m=cv2.GaussianBlur(m,(0,0),16)[...,None]; i[440:440+h,1660:1660+w]=i[440:440+h,1660:1660+w]*(1-m)+q*m
        i=film(bloom(i,.35,.7),1.25).astype('float32')
        if Q=='t' or low: i=cv2.resize(i,(2880,1800))
        add('plate_'+v,0,0,i,None,90)
    for n in ('drum','o1','cutter','washer','iris','spring','turbine','scale','lens','bowl'):
        if not os.path.exists(f'{D}/{v}_{n}.json'): continue
        d=json.load(open(f'{D}/{v}_{n}.json')); fs=sorted(glob.glob(f'{D}/{v}_{n}_*{Q}.exr'))
        if not fs: continue
        places[f'{v}_{n}']=[*d['at'],len(fs)]
        for i,f in enumerate(fs): one(f'{v}_{n}_{i}',f,d['box'])
for i in range(16):
    d=json.load(open(f'{D}/s{i:02d}.json'))
    for h in (0,1):
        f=f'{D}/s{i:02d}_{h}{Q}.exr'
        if os.path.exists(f): one(f's{i}_{h}',f,d['box'])
t=json.dumps(dict(frames=frames,places=places),separators=(',',':')).encode(); open(OUT,'wb').write(b'%08d'%len(t)+t+blob); print(len(frames),'pictures',round((len(blob)+len(t))/1e6,2),'MB')

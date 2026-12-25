import os; os.environ['OPENCV_IO_ENABLE_OPENEXR']='1'
import cv2,numpy as np,sys,OpenEXR
def load(p):
    c=OpenEXR.File(p).channels(); k='RGBA' if 'RGBA' in c else 'RGB' if 'RGB' in c else None
    return np.maximum((c[k].pixels if k else np.stack([c[x].pixels for x in ('RGBA' if 'A' in c else 'RGB')],-1)).astype(np.float32),0)
def film(i,exp=1): return np.clip(1-np.exp(-i*exp*1.5),0,1)**(1/2.2)
def bloom(i,k,t=.8):
    h,w=i.shape[:2]; q=cv2.resize(np.clip(i-t,0,4),(w//4,h//4),interpolation=cv2.INTER_AREA); return i+k*cv2.resize(cv2.GaussianBlur(q,(0,0),w/500)+.5*cv2.GaussianBlur(q,(0,0),w/90),(w,h))
def save(o,p,grain=.012,q=93):
    g=np.random.default_rng(1).standard_normal(o.shape[:2]).astype(np.float32); o=o+(grain*cv2.GaussianBlur(g,(0,0),.6)*1.6)[...,None]; cv2.imwrite(p,(np.clip(o,0,1)*255+.5).astype(np.uint8)[...,::-1],[cv2.IMWRITE_JPEG_QUALITY,q])
def hexc(h): return np.array([int(h[k:k+2],16) for k in (1,3,5)],np.float32)/255

from comp import *
import glob

def sprite(p,ex=1.25):
    i=load(p); al=np.clip(i[...,3],0,1); c=i[...,:3]/np.maximum(al,.02)[...,None]; return film(c,ex),al
if __name__=='__main__':
    i=load(sys.argv[1])[...,:3]; save(film(bloom(i,.35,.7),1.25),sys.argv[2],.010,94)

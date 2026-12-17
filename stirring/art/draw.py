import os,sys
from pathlib import Path
from functools import lru_cache
import ctypes as ct
import numpy as np
from scipy.ndimage import gaussian_filter, maximum_filter1d, minimum_filter1d
from PIL import Image
sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from check import load,wall
lib=ct.CDLL(str(Path(__file__).with_name('mug.so').resolve()))
I,F,P=ct.c_int,ct.c_float,ct.c_void_p
lib.ceramic.argtypes=[P,P,I,I,F]
lib.coffee.argtypes=[P,P,I,I,F,P,I,I,I,F,F,P]
lib.steel.argtypes=[P,P,I,I,F,F,F]
lib.ceramic.restype=lib.coffee.restype=lib.steel.restype=None
root=Path(os.environ.get('CASES','main'))
@lru_cache(None)
def case(code):
 p=root/code
 d,a,m=load(p)
 nx,ny,nz=map(int,[d['nx'],d['ny'],d['nz']])
 dx=d['dx']*1000
 z=(np.arange(nz)+.5-d['floorz'])*dx
 r=np.hypot(np.arange(nx)+.5-nx/2,(np.arange(ny)+.5-ny/2)[:,None])*dx
 shell=(r<40)&(z[:,None,None]<84)&((r>=36)|(z[:,None,None]<0))
 # Extend the liquid fraction only into ceramic for visualization, using a
 # masked convolution so the inferred surface does not pull away from the wall.
 norm=gaussian_filter((~shell).astype(np.float32),.61,truncate=3)
 factor=(1./(255.*np.maximum(norm,.20))).astype('f')
 vel=np.load(p/'section.npz')['velocity'] if (p/'section.npz').is_file() else np.memmap(p/'section.f32',dtype='f',mode='r',shape=(len(a),2,nz,nx))
 return d,a,m,factor,vel
@lru_cache(8)
def field(code,k):
 d,a,m,factor,vel=case(code)
 f=gaussian_filter(a[k].astype('f'),.61,truncate=3)*factor
 return f
@lru_cache(8)
def pottery(s,cut,ang):
 a=np.zeros((s,s,4),np.uint8);z=np.empty((s,s),np.float32)
 lib.ceramic(a.ctypes.data,z.ctypes.data,s,cut,np.deg2rad(ang))
 return a,z
def mug(code,index,s,cut=1,ang=12):
 d,a,m,factor,vel=case(code)
 k=int(index)
 f=field(code,k)
 frac=index-k
 if frac>1.e-6:f=f*(1-frac)+field(code,k+1)*frac
 img,z=pottery(s,cut,ang);img=img.copy();z=z.copy()
 nz,ny,nx=f.shape
 dx=d['dx']*1000
 # Tighter conservative ray bounds per column.
 mask=f>.38
 zmask=mask.any(axis=1);ymask=mask.any(axis=0)
 top=(nz-np.argmax(zmask[::-1],axis=0)-d['floorz']+1)*dx
 bottom=(np.argmax(zmask,axis=0)-d['floorz']-1)*dx
 right=(ny/2-np.argmax(ymask[::-1],axis=0)+1)*dx
 left=(np.argmax(ymask,axis=0)-ny/2-1)*dx
 empty=~zmask.any(axis=0);top[empty]=-90;bottom[empty]=150;right[empty]=-90;left[empty]=90
 bounds=np.stack((maximum_filter1d(top,3),minimum_filter1d(bottom,3),minimum_filter1d(left,3),maximum_filter1d(right,3)),1).astype('f')
 lib.coffee(img.ctypes.data,z.ctypes.data,s,cut,np.deg2rad(ang),f.ctypes.data,nx,ny,nz,dx,d['floorz'],bounds.ctypes.data)
 if d.get('stir',0) and d.get('remove',-1)<0 and not cut:
  sec=index*.01+d.get('pre',0)
  ramp=.12
  theta=d['phase']+2*np.pi*d['stir']*(sec**2/(2*ramp) if sec<ramp else sec-ramp/2)
  pad=int(round(.375*s)); img=np.pad(img,((pad,0),(0,0),(0,0)))
  lib.steel(img.ctypes.data,z.ctypes.data,s,pad,np.deg2rad(ang),d['track_mm']*np.cos(theta),d['track_mm']*np.sin(theta))
 else:
  img=np.pad(img,((int(round(.375*s)),0),(0,0),(0,0)))
 return Image.fromarray(img)
def interp(arr,u):
 k=int(u)
 return arr[k] if (u-k)<1e-6 else (k+1-u)*arr[k]+(u-k)*arr[k+1]

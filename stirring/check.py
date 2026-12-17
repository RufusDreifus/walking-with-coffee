import numpy as np,sys,os
from pathlib import Path
def load(dir):
 p=Path(dir)
 d={k:float(s) for k,s in (x.split() for x in (p/'case.txt').read_text().splitlines())}
 nx,ny,nz=map(int,[d['nx'],d['ny'],d['nz']])
 m=np.loadtxt(p/'measurements.csv',delimiter=',',skiprows=1,ndmin=2)
 if (p/'phi.npz').is_file():a=np.load(p/'phi.npz')['phi']
 else:
  n=os.path.getsize(p/'phi.u8')//(nx*ny*nz)
  a=np.memmap(p/'phi.u8',mode='r',dtype=np.uint8,shape=(n,nz,ny,nx))
 return d,a,m
def wall(d,a):
 n,nz,ny,nx=a.shape
 dx=d['dx']*1000
 # Near-wall surface signal. Vertical sum on an inside strip through the centre.
 x=(np.arange(nx)+.5-nx/2)*dx
 y=(np.arange(ny)+.5-ny/2)*dx
 i=np.flatnonzero((x<36)&(x>36-2*dx))
 j=np.flatnonzero(abs(y)<4)
 return np.array([a[:,:,j[0]:j[-1]+1,k[0]:k[-1]+1].sum(axis=1).mean(axis=(1,2))*dx/255-d['fluid_height']*1000 for k in (nx-1-i[::-1],i)])

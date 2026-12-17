"""Recompute spill times and volume from raw or compressed liquid fractions.
Usage: python3 study.py [case_directory]. Paths are relative to the package.
"""
import numpy as np
from pathlib import Path
import sys, csv
from check import load,wall

NAMES=('control','stirred','headstart','removed','rested','first90','early90','plain_coarse','probe','quarter','opposite','threequarter','pre','prequarter','prehalf','prethreequarter','spinonly')
def inventory(d,a):
    dx=d['dx']*1000
    nt,nz,ny,nx=a.shape
    x=(np.arange(nx)+.5-nx/2)*dx
    y=(np.arange(ny)+.5-ny/2)*dx
    z=(np.arange(nz)+.5-d['floorz'])*dx
    radius=np.hypot(x,y[:,None])
    region=(radius>=40.-1.e-8)&(z[:,None,None]<=80.+1.e-8)
    vol=np.array([q[region].sum()*dx**3/(255*1000) for q in a])
    return vol
def analyze(p,save=True):
    d,a,m=load(p)
    assert a.shape[1:]==tuple(int(d[t]) for t in ("nz","ny","nx"))
    assert len(m)==len(a)==1+int(d['last']) and np.isfinite(m).all(),p
    assert np.max(abs(m[:,1]-.01*np.arange(len(m))))<1.e-6
    v=inventory(d,a)
    h=wall(d,a)
    if m.shape[1]>14:
        assert np.max(np.abs(v-m[:,14]))<.003
    if d.get('pre',0)>0:
        spinup=np.loadtxt(p/'pre.csv',skiprows=1,delimiter=',',ndmin=2)
        assert abs(spinup[:,1]).max()<.001
    def first(th):
        reached=np.where(v>=th)[0]
        return '' if not len(reached) else round(m[reached[0],1],3)
    startspin=m[0,13] if m.shape[1]>13 else 0
    spin=m[75,13] if m.shape[1]>13 else 0
    if save:
        np.savetxt(p/'comparison.csv',np.column_stack((m[:,1],h.T,v)),
                   delimiter=',',header='time_s,left_mm,right_mm,exterior_4mm_below_lip_ml',
                   comments='',fmt=['%.2f','%.5f','%.5f','%.7f'])
    return [p.name,round(d['dx']*1000,2),d.get('stir',0),d.get('phase',0),d.get('pre',0),d.get('remove',-1),*map(first,[.02,.1,.25,.5]),
        *[round(v[k],5) for k in (80,90,100)],round(v[:101].max(),5),round(h[1,:81].max(),3),
        round(startspin,4),round(spin,4),round(100*abs(m[:101,6]/m[0,6]-1).max(),4),
        round(m[:81,9].max(),5),round(m[:101,9].max(),5),round(m[:101,10].min(),4),round(m[:101,11].max(),4)]
if __name__=='__main__':
    root=Path(sys.argv[1] if len(sys.argv)>1 else 'main')
    cases=NAMES[:4] if '--film' in sys.argv else NAMES
    rows=[analyze(root/id) for id in cases]
    for a in cases[1:]:
        b='control'
        a1=load(root/a)[2][:101,1:6]
        b1=load(root/b)[2][:101,1:6]
        assert np.allclose(a1,b1,atol=1.e-6)
    with (root/('film.csv' if '--film' in sys.argv else 'summary.csv')).open('w',newline='') as f:
        w=csv.writer(f)
        w.writerow('case,dx_mm,stir_rev_s,initial_phase_rad,spinup_s,removal_elapsed_s,first_0p02_s,first_0p10_s,first_0p25_s,first_0p50_s,outside_080_ml,outside_090_ml,outside_100_ml,peak_outside_first_s_ml,right_rise_thru_080_mm,rotation_proxy_start_rev_s,rotation_proxy_075_rev_s,fill_drift_pct,umax_lu_thru080,umax_lu_thru100,rho_min_thru100,rho_max_thru100'.split(','))
        for row in rows:
            w.writerow(row)
            onset=f"{row[7]:.2f} s" if row[7]!="" else "not detected"
            print(f"{row[0]:16s} 0.10 mL crossing {onset}    outside at 0.80 s {row[10]:.3f} mL    outside at 1.00 s {row[12]:.3f} mL")

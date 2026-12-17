"""Encode four shots directly from the archived solver output. Run from project root."""
import os,sys,subprocess
from pathlib import Path
import concurrent.futures as futures
from time import monotonic
os.environ["OMP_NUM_THREADS"]="1"
os.environ["OPENBLAS_NUM_THREADS"]="1"
from film import opening,pair,ending
root=Path(os.getenv('OUT','movie'))
root.mkdir(exist_ok=True,parents=True)
def encoder(path):
 return subprocess.Popen(['ffmpeg','-loglevel','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s','1080x1350','-r','30','-i','-','-an','-vf','scale=in_range=full:out_range=tv:out_color_matrix=bt709,format=yuv420p','-c:v','libx264','-color_primaries','bt709','-colorspace','bt709','-color_trc','bt709','-profile:v','high','-level:v','4.1','-threads','2','-crf','15','-preset','veryfast','-movflags','+faststart',str(path)],stdin=subprocess.PIPE)
def frame(i):
 if i<99:
  im=opening(1.+52.*i/98.)
 elif i<324:
  j=i-99
  u=(63.*j/141. if j<=141 else 63.+17.*(j-141)/83.)
  im=pair(u)
 elif i<480:
  im=pair(60.+20.*(i-324)/155.,True)
 else:
  im=ending((i-480)/30.)
 return im.tobytes()
def render():
 workers=int(os.getenv("JOBS",4))
 frames=663
 output=root/'Coffee_Stirring.mp4'
 start=monotonic()
 with futures.ProcessPoolExecutor(workers) as pool:
  waiting={i:pool.submit(frame,i) for i in range(workers+4)}
  pipe=encoder(output)
  try:
   for i in range(frames):
    image=waiting.pop(i).result()
    j=i+workers+4
    if j<frames:waiting[j]=pool.submit(frame,j)
    pipe.stdin.write(image)
    if i%30==0:print(i,round(monotonic()-start,2),flush=True)
  finally:
   pipe.stdin.close()
   if pipe.wait()!=0:raise RuntimeError('Video encoding error')
 print(output,frames,'frames',round(monotonic()-start,2),'seconds')
if __name__=='__main__':render()

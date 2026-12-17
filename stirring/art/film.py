"""Typeset the coffee experiment in a 4:5 frame from the saved solver arrays."""
from draw import *
from PIL import ImageDraw,ImageFont,ImageFilter
from math import sin,cos,pi
from time import monotonic
R=Path(__file__).resolve().parent
W,H=1080,1350
ink='#202e2e'
light='#68695f'
blue='#156664'
red='#a54121'
rule='#bcb8a8'
fdir=R/'fonts'
fonts={'title':'fraunces/Fraunces_700Bold.ttf','italic':'fraunces/Fraunces_700Bold_Italic.ttf','serif':'fraunces/Fraunces_400Regular.ttf','it':'fraunces/Fraunces_400Regular_Italic.ttf','text':'ibm-plex-sans/IBMPlexSans_400Regular.ttf','bold':'ibm-plex-sans/IBMPlexSans_700Bold.ttf','num':'dm-mono/DMMono_400Regular.ttf'}
@lru_cache(100)
def f(name,size):
 return ImageFont.truetype(str(fdir/fonts[name]),size)
def txt(g,x,y,t,face='text',size=32,color=ink,anchor='ls',limit=None):
 font=f(face,size)
 if limit and font.getlength(t)>limit:font=f(face,int(size*limit/font.getlength(t)))
 g.text((x,y),t,font=font,fill=color,anchor=anchor)
 return x+font.getlength(t)
@lru_cache(None)
def paper():
 rng=np.random.default_rng(1204)
 xx=np.linspace(-1,1,W,dtype=np.float32)[None,:];yy=np.linspace(-1,1,H,dtype=np.float32)[:,None]
 out=np.empty((H,W,3),np.uint8)
 grit=rng.normal(0,2.25,(H,W)).astype('f')
 for size,amount in [(80,1.0),(400,.72)]:
  small=Image.fromarray(rng.normal(0,amount,(size,size)).astype('f'))
  grit+=np.asarray(small.resize((W,H),Image.Resampling.BICUBIC))
 for j,v in enumerate([248,245,235]):
  out[:,:,j]=np.clip(v+grit-(3+j)*(xx*xx+yy*yy)*.82-1.4*yy,0,255)
 return Image.fromarray(out)
import os
import sys
from study import inventory
dark='#835532'
def center(g,y,t,face='text',size=36,color=ink,lim=972):
 txt(g,540,y,t,face,size,color,'ms',lim)
def headline(g,y,s1,s2,size=72):
 while f('title',size).getlength(s1)+f('italic',size).getlength(s2)>969:size-=1
 left=(1080-f('title',size).getlength(s1)-f('italic',size).getlength(s2))/2
 x=txt(g,round(left),y,s1,'title',size,ink)
 txt(g,x,y,s2,'italic',size,red)
def ease(t):
 t=min(1,max(0,t));return t*t*(3-2*t)
@lru_cache(None)
def stationery(tag):
 im=paper().copy();g=ImageDraw.Draw(im)
 for i in range(3):
  g.line([(58+j,round(40+i*9+3*sin(2*pi*j/31.5))) for j in range(50)],fill=blue,width=3)
 txt(g,124,58,'EVERYDAY FLOW','bold',28,blue)
 txt(g,355,58,'/ COFFEE 02','num',26,light)
 txt(g,1018,58,tag,'num',25,light,'rs',430)
 g.line((58,88,1022,88),fill=rule,width=2)
 return im
@lru_cache(None)
def traces(c):
 d,a,m,_,_=case(c)
 return wall(d,a)[1],inventory(d,a)
RHS=os.getenv('EARLY_CASE','headstart')
CTRL=os.getenv('PLAIN_CASE','control')
def place(im,c,u,mid,base,ppm,view=25,follow=.72,quality=704):
 d,a,m,_,_=case(c)
 s=int(round(ppm*128));px=s/128.
 x,z=(interp(m,u)[2:4])
 layer=mug(c,u,quality,0,view)
 layer=layer.resize((s,round(s*1.375)),Image.Resampling.LANCZOS)
 x0=round(mid+(x*follow-72)*px);y0=round(base-(146+follow*z*cos(view*pi/180))*px)
 im.paste(layer,(x0,y0),layer)
def opening(u):
 im=stationery('FluidX3D   /   SLOW MOTION').copy();g=ImageDraw.Draw(im)
 center(g,180,'Can stirring save','title',85)
 center(g,266,'your coffee?','italic',91,red)
 place(im,'stirred',u,599,996,5.45,32,.32,1056)
 g.line((58,1151,1022,1151),fill=rule,width=2)
 center(g,1218,'“I just stir it all the time while walking.”','it',47)
 center(g,1280,'A comment on Part 1','bold',34,blue)
 return im
def muglabel(g,x,y,letter,title,col,sz=36):
 w=f('bold',sz).getlength(title)
 l=round(x-(w+63)/2)
 g.ellipse((l,y-35,l+46,y+11),fill=col)
 txt(g,l+23,y-2,letter,'bold',29,'#fff8e9','ms')
 txt(g,l+62,y,title,'bold',sz,col)
def axes(im,u,cases,amount):
 g=ImageDraw.Draw(im)
 x0,x1=145,999
 left,right=(60,80) if amount else (0,80)
 px=lambda v:x0+(x1-x0)*(v-left)/(right-left)
 if amount:
  ticks=[60,65,70,75,80];yy=[0,1,2]
  py=lambda h:1147-h*79
  label='Liquid outside the mug (mL)'
 else:
  ticks=[0,20,40,60,80];yy=[-10,0,11,20]
  py=lambda h:1090-h*5.15
  label='Rise at the right wall (mm)'
 g.line((60,894,1020,894),fill=rule,width=2)
 txt(g,60,950,label,'bold',35)
 txt(g,1019,948,'t = %.2f s'%(u/100),'num',32,ink,'rs')
 for h in yy:
  y=round(py(h))
  if h==11:
   for v in range(x0,x1,18):g.line((v,y,min(x1,v+10),y),fill='#85664e',width=2)
   txt(g,x0-17,y+9,'Rim','bold',27,'#735943','rs')
  else:
   g.line((x0,y,x1,y),fill='#9b988c' if not h else '#c1bfb6',width=2 if not h else 1)
   txt(g,x0-17,y+8,str(h),'num',26,light,'rs')
 for t in ticks:
  x=round(px(t));g.line((x,1159,x,1171),fill=light,width=2)
  txt(g,x,1205,('%.2f'%(t/100) if t else '0')+(' s' if t==80 else ''),'num',26,light,'ms')
 S=3
 layer=Image.new('RGBA',(902*S,220*S));c=ImageDraw.Draw(layer)
 def pos(i,v):return round(S*(px(i)-120)),round(S*(py(v)-965))
 for name,col in cases:
  data=traces(name)[int(amount)]
  pts=[pos(i,data[i]) for i in range(left,int(u)+1)]
  pts.append(pos(u,interp(data,u)))
  c.line(pts,fill=col,width=5*S,joint='curve')
  x,y=pts[-1];r=10*S
  c.ellipse((x-r,y-r,x+r,y+r),fill=col,outline='#fff9ea',width=2*S)
 layer=layer.resize((902,220),Image.Resampling.LANCZOS);im.paste(layer,(120,965),layer)
 g.line((60,1230,1020,1230),fill=rule,width=2)
def pair(u,early=False):
 im=stationery('108 STEPS PER MINUTE').copy();g=ImageDraw.Draw(im)
 if not early:
  headline(g,172,'Same mug. ','Same walk.')
  center(g,231,'11 mm to the rim. The spoon turns twice a second.','text',37)
  muglabel(g,274,304,'A','No stirring',blue)
  muglabel(g,790,304,'B','Stir from step one',red)
  codes=((CTRL,blue),('stirred',red))
  note='Both mugs get the same 3.6 Hz wobble.' if u<43 else ('Watch the right rim on both mugs.' if u<72 else 'Both spill at about 0.75 seconds.')
 else:
  headline(g,172,'Start stirring ','earlier.')
  center(g,231,'C gets a one-second head start. Both keep stirring.','text',38)
  muglabel(g,271,304,'B','Stir from step one',red)
  muglabel(g,794,304,'C','Stir 1 s earlier',blue)
  codes=(('stirred',red),(RHS,blue))
  note='Same spoon speed. Same walking motion.' if u<73.9 else 'Watch how much coffee gets outside.'
 for (code,col),x in zip(codes,(315,822)):place(im,code,u,x,800,3.56,27,.69,704)
 axes(im,u,codes,early)
 center(g,1297,note,'serif',39)
 return im

def ending(t):
 """t is the time in the final shot, in playback seconds."""
 im=stationery('3D FREE SURFACE   /   1.5 mm').copy();g=ImageDraw.Draw(im)
 headline(g,190,'All four ','spilled.',84)
 center(g,264,'Coffee outside the mug at 0.80 seconds','text',43)
 vals=[('A','No stirring',CTRL,blue),('B','Start stirring with the first step','stirred',red),
       ('C','Start 1 s early and keep stirring',RHS,blue),
       ('D','Start 1 s early and stop at step one','removed','#516780')]
 for i,(letter,label,code,col) in enumerate(vals):
  y=373+164*i
  g.ellipse((67,y-39,121,y+15),fill=col)
  txt(g,94,y,letter,'bold',34,'#fff8e9','ms')
  txt(g,149,y,label,'bold',38,ink,limit=858)
  v=float(traces(code)[1][80])
  delay=(.0,.23,.55,1.5)[i]
  prop=ease((t-delay)/.75)
  g.rectangle((149,y+35,771,y+76),fill='#e4dfcf')
  if prop>0:g.rectangle((149,y+35,149+round(622*prop*v/2.),y+76),fill=col)
  if t>delay+.50:txt(g,1010,y+72,'%.2f mL'%v,'num',43,col,'rs')
 g.line((60,1025,1020,1025),fill=rule,width=2)
 if t<2.95:
  center(g,1120,'The one-second head start helped.','serif',49)
  center(g,1190,'What if you stop at the first step?','it',48,red)
 else:
  center(g,1120,'The head start helped here,','serif',51)
  center(g,1190,'even when stirring stopped.','italic',52,red)
 g.line((60,1235,1020,1235),fill=rule,width=2)
 center(g,1295,'FluidX3D by Dr. Moritz Lehmann   /   Simplified stirrer','text',32,light)
 return im

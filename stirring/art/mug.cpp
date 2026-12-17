// Coffee on foot | orthographic renderer. One unit is 1 mm.
// The pottery is a static section through a rounded annular shell. The handle
// and finish are illustration only. All moving liquid comes from the CFD grid.
#include <cmath>
#include <cstdint>
#include <algorithm>
using std::min;
using std::max;
struct V{
 float x,y,z;
 V operator+(V a)const{return{x+a.x,y+a.y,z+a.z};}
 V operator-(V a)const{return{x-a.x,y-a.y,z-a.z};}
 V operator*(float s)const{return{x*s,y*s,z*s};}
 float dot(V a)const{return x*a.x+y*a.y+z*a.z;}
 V unit()const{return *this*(1.f/sqrtf(dot(*this)+1e-12f));}
};
inline float sq(float v){return v*v;}
inline float len(float a,float b){return sqrtf(a*a+b*b);}
inline float sat(float v){return min(1.f,max(v,0.f));}
inline float smooth(float a,float b,float q){q=sat((q-a)/(b-a));return q*q*(3-2*q);}
inline float gaussian(float x){return expf(-x*x);}
inline float mix(float a,float b,float s){return a+(b-a)*s;}
inline V blend(V a,V b,float x){return a+(b-a)*sat(x);}
inline uint32_t hash32(uint32_t x){
 x^=x>>16;x*=0x7feb352d;x^=x>>15;x*=0x846ca68b;x^=x>>16;return x;
}
inline float rnd(int x,int y){return (hash32(uint32_t(x)*3889u+uint32_t(y)*54629u)&65535u)/65535.f;}
inline float grain(float x,float y){
 int i=floorf(x),j=floorf(y);float a=smooth(0,1,x-i),b=smooth(0,1,y-j);
 return mix(mix(rnd(i,j),rnd(i+1,j),a),mix(rnd(i,j+1),rnd(i+1,j+1),a),b);
}
inline float smin(float a,float b,float k){return min(a,b)-.25f*k*sq(sat(1.f-fabsf(a-b)/k));}
inline float rect(float u,float v,float r){
 u+=r;v+=r;return min(max(u,v),0.f)+len(max(u,0.f),max(v,0.f))-r;
}
inline float ring(V p){float r=len(p.x,p.y);
 float shell=rect(fabsf(r-38)-2,fabsf(p.z-39.3f)-44.7f,1.02f);
 float base=rect(r-39.85f,fabsf(p.z+2.9f)-2.9f,2.f);
 return smin(shell,base,1.8f);
}
// Half-ellipse with an asymmetrical, gently tapered grip.
inline float handle(V p){
 float z=(p.z-43.f)/26.3f;
 float u=-p.x-38.9f-(p.z-43.f)*.095f;
 if(u< -3.f)return 25.f;
 float d=(len(max(u,0.f)/21.4f,z)-1.f)*22.55f;
 float tube=4.65f+.42f*z+.68f*gaussian(u/5.f);
 return len(d,p.y*.855f)-tube;
}
inline float pot(V p,int cut){
 float a=ring(p);
 if(cut)a=max(a,-p.y);
 if(p.x> -36.05f)return a;
 float b=handle(p);
 if(cut && p.x>-40.f)b=max(b,p.x+39.85f);
 return smin(a,b,cut?.32f:1.8f);
}
V pottery(V p,int cut,V view){
 const V dx={.025f,0,0},dy={0,.025f,0},dz={0,0,.025f};
 V n=V{pot(p+dx,cut)-pot(p-dx,cut),pot(p+dy,cut)-pot(p-dy,cut),pot(p+dz,cut)-pot(p-dz,cut)}.unit();
 float r=len(p.x,p.y),u=39.f*atan2f(p.x,p.y<0?-p.y:p.y),t=p.z+.03f*p.y;
 if(p.x < -40.f){u=p.x+1.05f*p.y;t=p.z+.47f*p.y;}
 float t1=grain(u*6.f,t*6.f)-.5f,t2=grain(u*1.64f,t*1.65f)-.5f,t3=grain(u*.14f,t*.16f)-.5f;
 float jitter=6*t1+3.6f*t2+7*t3;
 float freckle=grain(u*2.65f+182.f,t*2.65f);
 bool section=cut&&fabsf(p.y)<.05f&&n.y<-.8f&&p.x>=-40.02f;
 if(section){
  float stripe=std::remainderf(p.z-p.x,1.48f);
  V body=V{218,174,124}+V{1,1,1}*jitter;
  body=blend(body,{113,68,45},.62f*gaussian(stripe/.157f));
  float outline=p.z<0.f?min(min(-p.z+max(0.f,fabsf(p.x)-36),p.z+5.6f),40-fabsf(p.x)):min(min(84-p.z,fabsf(p.x)-36),40.f-fabsf(p.x));
  return blend(body,{58,46,35},.94f*smooth(.31,.06,outline));
 }
 bool grip=p.x< -39.96f&&p.z>8&&p.z<78;
 bool inside=(p.x*n.x+p.y*n.y< -9.f&&!grip);
 float z=p.z+.12f*sinf(.075f*u)+.11f*t2+.31f*t3;
 V base=V{36,80,84}+V{.8,1,1}*(2.8f*sinf(1.42f*z+.036f*u)+1.7f*cosf(3.8f*z)+2.2f*sinf(5.75f*z)+jitter*1.45f);
 V cream=V{233,222,197}+V{1.f,.88f,.74f}*jitter;
 if(!grip){
  if(inside || z>81.45f)base=cream;
  float lines=max(smooth(1.15f,.88f,fabsf(z-76.f)),smooth(.42f,.23f,fabsf(z-73.1f)));
  if(!inside)base=blend(base,cream,lines*.90f);
  if(z<-.3f)base=V{173,117,72}+V{1,1,1}*(jitter*2.f+8*t1);
  if(z>83.3f&&r>38.8f)base=blend(base,{107,70,34},.33f+.45f*t2);
 }
 base=blend(base,{41,30,23},.53f*smooth(.81f,.98f,freckle));
 base=blend(base,cream,.5f*smooth(.88f,.98f,grain(u*1.74f,t*1.74f)));
 V key=V{-.61f,-.59f,.765f}.unit();
 float occ=1;
 if(inside)occ=.58f+.42f*sat((p.z-53)/30.f);
 if(grip)occ*=.63f+.37f*sat((r-40.f)/8.f);
 if(!grip&&p.x< -25.f&&p.z>8&&p.z<77)occ*=1.f-.36f*gaussian(max(0.f,handle(p))/4.f);
 float diffuse=.60f+.54f*max(0.f,n.dot(key))+.055f*n.z+.1f*sat(n.x*.9f);
 V halfv=(key+view).unit();
 float edge=powf(sat(1.f-n.dot(view)),4.f);
 float shine=.18f*powf(sat(halfv.dot(n)),14.f)+.23f*powf(sat(halfv.dot(n)),78.f)+.14f*edge;
 if(!grip&&!inside&&p.z>0){
  float s=atan2f(n.x,-n.y)+.0009f*jitter;
  shine+=.095f*smooth(.25,.08,fabsf(s+.59f))+.08f*gaussian((s+.73f)/.024f)+.055f*gaussian((s-1.23f)/.114f);
 }
 if(p.z<0.f)shine*=.14f;
 return (base*diffuse+V{244,242,228}*shine)*occ;
}
inline void put(uint8_t* rgba,V c){
 rgba[0]=uint8_t(min(255.f,max(0.f,c.x+.5f)));rgba[1]=uint8_t(min(255.f,max(0.f,c.y+.5f)));
 rgba[2]=uint8_t(min(255.f,max(0.f,c.z+.5f)));rgba[3]=255;
}
extern "C" void ceramic(uint8_t *out,float *zbuf,int s,int cut,float ang){
 float co=cosf(ang),si=sinf(ang),step=128.f/s;
 V view={0,-co,si};
 #pragma omp parallel for schedule(dynamic,8)
 for(int j=0;j<s;j++)for(int i=0;i<s;i++){
  int q=j*s+i;
  zbuf[q]=60.f;
  float x=(i+.5f)*step-72.f,h=98.f-(j+.5f)*step;
  if(x>40.3f||x< -67.6f||h< -29.f||h>102)continue;
  float y=(cut? (x< -36.f?-8.f:0.f) : -42.f);
  for(int k=0;k<130&&y<=41.5f;k++){
   V p={x,y,(h-y*si)/co};
   float r=pot(p,cut);
   if(r<.007f){zbuf[q]=y;put(out+4*q,pottery(p,cut,view));break;}
   y+=max(.005f,.80f*r*co);
  }
 }
}
struct Grid{
 const float *a;
 int nx,ny,nz;
 float unit,bottom;
 inline float operator()(V p)const{
  p.x=p.x*unit+.5f*(nx-1);p.y=p.y*unit+.5f*(ny-1);p.z=p.z*unit+bottom-.5f;
  if(p.x<0||p.x>=nx-1||p.y<0||p.y>=ny-1||p.z<0||p.z>=nz-1)return 0;
  int i=p.x,j=p.y,k=p.z,b=nx*ny;
  float x=p.x-i,y=p.y-j,z=p.z-k;
  const float* f=a+i+nx*j+b*k;
  return mix(mix(mix(f[0],f[1],x),mix(f[nx],f[nx+1],x),y),mix(mix(f[b],f[b+1],x),mix(f[b+nx],f[b+nx+1],x),y),z);
 }
 inline V normal(V p)const{
  V x={.76,0,0},y={0,.76,0},z={0,0,.76};
  return V{(*this)(p-x)-(*this)(p+x),(*this)(p-y)-(*this)(p+y),(*this)(p-z)-(*this)(p+z)}.unit();
 }
};
V espresso(V p,V n,V view){
 float ndv=sat(view.dot(n));
 V refl=n*(2.f*ndv)-view;
 float r=len(p.x,p.y);
 // Soft overcast studio and two window panes reflected in the wave.
 float b=refl.z-.048f*refl.y+.0046f*(p.z-75);
 float u=refl.x+.002f*p.x;
 float f=.021f+.92f*powf(1-ndv,5.f);
 float tile=smooth(-.97f,-.78f,u)*smooth(-.02f,-.18f,u)*smooth(-.15f,.31f,b)*smooth(.975f,.86f,b);
 float stripe=1-.88f*gaussian((u+.42f)/.045f);
 float glint=smooth(.96f,.73f,fabsf(u-.30f))*smooth(.92f,.60f,fabsf(b-.04f));
 float rim=gaussian((b-.17f)/.075f)*smooth(.13f,.47f,u)*smooth(.93f,.76f,u);
 float eaves=smooth(-.3f,.38f,b);
 float spec=smooth(.07f,.02f,fabsf(b-.48f-.14f*u))*smooth(.98f,.69f,fabsf(u-.1f));
 float pane=smooth(.23f,.18f,fabsf(u+.58f))*smooth(.7f,.54f,fabsf(b-.22f))*smooth(.54f,.62f,b);
 float light=smooth(.004f,.04f,b)*smooth(.31f,.21f,b)*smooth(.4f,.17f,fabsf(u-.26f));
 V reflected=V{56,44,40}+V{37,56,69}*eaves+V{360,366,369}*(pane*stripe)+V{134,124,108}*rim+V{175,166,137}*(spec+.9f*light);
 float mod=.78f+.18f*n.z+.10f*glint+.05f*sinf(p.x*.1f);
 V core=blend({29,11,5},{147,59,9},.07f+.58f*gaussian((r-36.f)/2.0f)+.45f*smooth(37,41,r))*mod;
 float wall=smooth(34.f,36.f,r)*smooth(85,80,p.z);
 V c=blend(core,reflected,f)+V{1.f,1.f,.96f}*(7.f*glint+12.f*tile+24.f*rim+42.f*spec+64.f*pane+29.f*light);
 float edge_catch=gaussian((35.55f-r)/.38f)*smooth(86,82,p.z);
 return c*(1-.31f*wall)+V{208,138,81}*(.6f*edge_catch)+V{253,232,202}*(1.03f*powf(sat(n.dot(V{-.38f,-.58f,.76f}.unit())),130.f));
}
V cross_section(V p,float val){
 float depth=.86f+.14f*sat((p.z+5)/80);
 float a=sat(.19f+.37f*gaussian((p.x+12)/28.f)+.25f*sat(p.z/80));
 float b=(.55f*gaussian((fabsf(p.x)-36)/2.2f)+.22f*gaussian(p.z/2.85f))*smooth(88,80,p.z);
 float noise=.35f*grain(p.x*.28f,p.z*.28f)+.55f*grain(p.x*4.8f,p.z*4.8f);
 V c=blend({38,19,16},{107,52,25},a)*depth+V{1,.8,.6}*(10.f*noise-5);
 return blend(c,{177,89,37},b+.76f*smooth(.96,.53,val));
}
// Pixels enter at the section plane for the cut view. March the reconstructed
// volume to the first 0.5 crossing or the opaque ceramic, whichever is nearer.
extern "C" void coffee(uint8_t* img,float* zbuf,int s,int cut,float ang,const float* a,int nx,int ny,int nz,float dx,float floorz,const float *limits){
 Grid phi={a,nx,ny,nz,1/dx,floorz};
 float co=cosf(ang),si=sinf(ang),step=128.f/s;
 V view={0,-co,si};
 #pragma omp parallel for schedule(dynamic,8)
 for(int j=0;j<s;j++)for(int i=0;i<s;i++){
  int q=j*s+i;
  float x=(i+.5f)*step-72.f,h=98.f-(j+.5f)*step;
  if(fabsf(x)>62.f||h< -29.5f||h>113.f)continue;
  int ix=int(x/dx+nx/2);
  float top=limits[ix*4],bottom=limits[ix*4+1];
  float ylo=max(cut?0.f:limits[ix*4+2],(h-top*co)/si-.01f);
  float yhi=min(zbuf[q],min(limits[ix*4+3],(h-bottom*co)/si));
  if(ylo>yhi)continue;
  V p={x,ylo,(h-ylo*si)/co};
  float val=phi(p);
  if(cut&&ylo<=.005f&&fabsf(x)>36.f&&fabsf(x)<40.f&&p.z<83.83f)continue;
  if(cut&&ylo<=.005f&&val>=.5f){
   zbuf[q]=0.f;put(img+4*q,cross_section(p,val));continue;
  }
  float dy=.65f;
  float y=ylo;
  while(val<.5f&&y<yhi){
    float ya=y;
    y=min(y+dy,yhi);
    p={x,y,(h-y*si)/co};
    val=phi(p);
    if(val>=.5f){
      for(int r=0;r<5;r++){
       float ym=.5f*(ya+y);
       V test={x,ym,(h-ym*si)/co};
       if(phi(test)<.5f)ya=ym;else y=ym;
      }
      p={x,y,(h-y*si)/co};
      break;
    }
  }
  if(val>=.5f){
   float r=len(p.x,p.y);
   if(r>36.12f&&r<39.92f&&p.z<83.75f)continue;
   if(p.z<-.2f&&r<40.f)continue;
   V n=phi.normal(p);
   V shade=espresso(p,n,view);
   if(r>=38){
    float through=1.f-smooth(.37f,.68f,phi(p-view*2.4f));
    shade=shade+V{79,33,4}*(through*sat(n.dot(view)*1.9f));
   }
   zbuf[q]=y;put(img+4*q,shade);
  }
 }
}

// Analytic steel handle with a rounded end. It follows the CFD forcing path.
// The submerged bowl is hidden below the reconstructed liquid surface.
extern "C" void steel(uint8_t* rgba,const float* depth,int s,int pad,float elev,float ax,float ay){
 const float co=cosf(elev),si=sinf(elev),px=128.f/s;
 const int ilo=max(0,int((72+ax-5)/px)),ihi=min(s,int((72+ax+5)/px)+1);
 for(int j=0;j<s+pad;j++)for(int i=ilo;i<ihi;i++){
  float h=98-(j-pad+.5f)*px;
  float x=(i+.5f)*px-72-ax;
  float z=(h-si*ay)/co;
  if(z<40||z>153)continue;
  float y=0,rad=2.5f;
  for(int kk=0;kk<4;kk++){
   rad=2.5f+1.75f*smooth(90,129,z)+.56f*gaussian((z-135)/6);
   float d=max(0.f,z-135);
   y=ay-sqrtf(max(0.f,sq(rad)-sq(x)-sq(d)));
   z=(h-si*y)/co;
  }
  float cap=max(0.f,z-135);
  if(z<39||sq(x)+sq(cap)>=sq(rad))continue;
  if(j>=pad && y>=depth[(j-pad)*s+i])continue;
  V n=V{x,y-ay,cap}.unit();
  const float a=n.x+.015f*sinf(h*1.03f)+.10f*n.z;
  float stripe=.48f+.46f*gaussian((a+.52f)/.22f)-.32f*gaussian((a-.29f)/.25f)+.54f*gaussian((a-.78f)/.095f);
  stripe+=.12f*gaussian((a+.38f)/.03f)+.18f*n.z;
  stripe-=.21f*smooth(.78f,1.f,fabsf(n.x));
  stripe+=.043f*(rnd(i,j)-.5f)+.02f*grain(x*10,z*.42f);
  stripe-=.20f*gaussian((z-129)/.55f)+.12f*gaussian((z-131)/.35f);
  V c=blend({34,35,36},{255,255,252},stripe);
  c=blend(c,{159,84,42},.49f*smooth(94,64,z));
  put(rgba+4*(j*s+i),c);
 }
}

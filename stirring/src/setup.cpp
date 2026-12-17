// Altered FluidX3D case for an educational study of sloshing in a carried cup.
// All standard examples in setup.cpp replaced. Upstream by Dr. Moritz Lehmann.
// Part 2. Added stirring inputs, a spin-up option, and an angular momentum diagnostic.
// D3Q19, SRT, FP32, VOLUME_FORCE, SURFACE, SUBGRID. See LICENSE.md.
#include "setup.hpp"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <vector>
static double param(const char* key,double fallback) {
    const char* s=std::getenv(key); return s ? std::stod(s) : fallback;
}
void main_setup(){
    const int D=int(param("BORE",48)); // number of cells across nominal 72 mm diameter
    const double dx=.072/D, invdt=param("RATE",8000.), dt=1./invdt;
    const uint stride=uint(std::llround(.01*invdt)); // 100 samples per simulated second
    const uint last=uint(param("LAST",300));
    const ulong nt=stride*last;
    const auto even=[](double a){return uint(2*std::ceil(a/2.));};
    const uint nx=even(.128/dx),ny=even(.096/dx),nz=uint(8*std::ceil(.128/dx/8));
    const int floorz=int(std::lround(.010/dx)), height=int(std::lround(.084/dx)), rim=floorz+height-1;
    const double radius=.036, outer=.040, liquid=param("LEVEL",73.)*.001;
    const double rhoSI=1000., sigmaSI=.060, nuSI=param("NU",1.e-6),grav=9.81;
    const float nu=float(nuSI*dt/(dx*dx)),sig=float(sigmaSI*dt*dt/(rhoSI*dx*dx*dx));
    const double w=2.*3.14159265358979323846*param("PACE",1.8);
    const double A=param("HORIZ",6.)*.001, B=param("EXTRA",2.)*.001, V=param("VERT",9.)*.001;
    const double ratio=param("RATIO",2.);
    // In a frame translating with the level mug, the acceleration acting on the
    // liquid is gravity minus the acceleration of the prescribed mug centre.
    auto ax=[&](double t){return -w*w*(A*std::sin(w*t)+B*ratio*ratio*std::sin(ratio*w*t));};
    auto az=[&](double t){return V*w*w*std::cos(w*t);};
    auto xf=[&](double t){return A*std::sin(w*t)+B*std::sin(ratio*w*t);};
    auto zf=[&](double t){return -V*std::cos(w*t);};
    const double pre=param("PRE",0.);
    const double af=dt*dt/dx;
    LBM lbm(nx,ny,nz,nu,0.f,0.f,float(-(grav+(pre>0.?0.:az(0.)))*af),sig);
    std::vector<unsigned char> zone(lbm.get_N(),0u);
    for(ulong n=0;n<lbm.get_N();n++){
        uint x,y,z;lbm.coordinates(n,x,y,z);
        const double X=(x+.5-.5*nx)*dx,Y=(y+.5-.5*ny)*dx;
        const double r=std::sqrt(X*X+Y*Y);
        const int k=int(z)-floorz;
        const bool shell=(r<outer&&int(z)<=rim&&(r>=radius||k<0));
        if(x==0||x+1==nx||y==0||y+1==ny||z==0||z+1==nz||shell) {lbm.flags[n]=TYPE_S;continue;}
        if(r<radius&&k>=0){
            double F=liquid/dx-k;
            if(F>1e-8){
                if(F>=1.-1e-8) lbm.flags[n]=TYPE_F;
                else {lbm.flags[n]=TYPE_I;lbm.phi[n]=float(F);}
                lbm.rho[n]=float(1.+3.*(grav+(pre>0.?0.:az(0.)))*af*std::max(F-.5,0.));
            }
        }
        if(r>=outer&&int(z)<=rim)zone[n]=1;
        if(r>=outer&&int(z)<=rim-2)zone[n]=2;
    }
    const std::string name=std::getenv("RESULT")?std::getenv("RESULT"):"out";
    std::filesystem::create_directories(name);
    std::ofstream raw(name+"/phi.u8",std::ios::binary),mon(name+"/measurements.csv"),config(name+"/case.txt");
    config<<std::setprecision(14)<<"nx "<<nx<<"\nny "<<ny<<"\nnz "<<nz<<"\ndx "<<dx<<"\ndt "<<dt<<"\nstride "<<stride<<"\nlast "<<last<<"\nfloorz "<<floorz<<"\nrim "<<rim<<"\nfluid_height "<<liquid<<"\nviscosity "<<nuSI<<"\nsigma "<<sigmaSI<<"\nA "<<A<<"\nB "<<B<<"\nV "<<V<<"\nratio "<<ratio<<"\nomega "<<w<<"\nstir "<<param("STIR",2.)<<"\nphase "<<param("PHASE",0.)<<"\ntrack_mm "<<param("TRACK",21.)<<"\ntau "<<param("TAU",.0004)<<"\npre "<<pre<<"\nremove "<<param("REMOVE",-1.)<<"\n";config.close();
    mon<<"index,t_s,cup_x_mm,cup_z_mm,cup_ax_m_s2,cup_az_m_s2,volume_ml,exterior_ml,below_lip_ml,umax_lu,rho_min_lu,rho_max_lu,Lz_in_cup_kg_m2_s,bulk_rev_s,outer4_ml\n"<<std::setprecision(9);
    std::vector<unsigned char> bits(lbm.get_N());
    // Export actual velocity in the moving frame, on the vertical centre plane.
    std::ofstream vec(name+"/section.f32",std::ios::binary);
    std::vector<float> section(2u*nx*nz);
    lbm.run(0u,nt);
    std::ofstream pretrace(name+"/pre.csv");
    pretrace<<"t_s,liquid_below_lip_outside_ml\n";
    for(int h=0;h<int(std::lround(pre*100));h++){
        lbm.run(stride,nt+ulong(std::llround(pre*invdt)));
        lbm.phi.read_from_device();lbm.flags.read_from_device();
        double loss=0.;
        for(ulong n=0;n<lbm.get_N();n++) if(zone[n]){
            const unsigned char f=lbm.flags[n];
            loss+=(f&(TYPE_S|TYPE_G))?0.:(f&TYPE_F?1.:lbm.phi[n]);
        }
        pretrace<<.01*(h+1)-pre<<","<<loss*1.e6*dx*dx*dx<<std::endl;
    }
    for(uint i=0;i<=last;i++){
        if(i) for(uint j=0;j<stride;){
            const uint m=std::min(5u,stride-j);
            const double t=(double(lbm.get_t())+.5*m)*dt-pre;
            lbm.set_f(float(-ax(t)*af),0.f,float(-(grav+az(t))*af));
            lbm.run(m,nt);
            j+=m;
        }
        const double now=double(lbm.get_t())*dt-pre;
        lbm.phi.read_from_device();lbm.u.read_from_device();lbm.rho.read_from_device();lbm.flags.read_from_device();
        float vmax=0.,lo=999.,hi=0.;
        double all=0,ext=0,down=0,outer4=0,lz=0,iz=0;
        for(ulong n=0;n<lbm.get_N();n++){
            unsigned char f=lbm.flags[n];
            const float ph=(f&(TYPE_S|TYPE_G))?0.f:(f&TYPE_F?1.f:lbm.phi[n]);
            if(!std::isfinite(ph))throw std::runtime_error("nonfinite fill");
            bits[n]=static_cast<unsigned char>(std::clamp(ph,0.f,1.f)*255.f+.5f);
            all+=ph;
            if(ph>0.){
                uint ii,jj,kk;lbm.coordinates(n,ii,jj,kk);
                const double X=(ii+.5-.5*nx)*dx,Y=(jj+.5-.5*ny)*dx,z=(double(kk)+.5-floorz)*dx;
                if(zone[n]&&z<=.080+1.e-10)outer4+=ph;
                if(X*X+Y*Y<radius*radius&&z>=0.&&z<.084){
                    lz+=ph*(X*lbm.u.y[n]-Y*lbm.u.x[n])*(dx/dt);
                    iz+=ph*(X*X+Y*Y);
                }
            }
            if(zone[n])ext+=ph;
            if(zone[n]==2)down+=ph;
            if(ph>.5f){
                const float x=lbm.u.x[n],y=lbm.u.y[n],z=lbm.u.z[n],rr=lbm.rho[n];
                const float v=std::sqrt(x*x+y*y+z*z);
                if(!std::isfinite(v)||!std::isfinite(rr))throw std::runtime_error("nonfinite flow");
                vmax=std::max(vmax,v);lo=std::min(lo,rr);hi=std::max(hi,rr);
            }
        }
        const double vol=1.e6*dx*dx*dx;
        for(uint z=0;z<nz;z++)for(uint x=0;x<nx;x++){
            const ulong m=lbm.index(x,ny/2-1,z),n=m+nx;
            const float conv=float(dx/dt);
            const uint k=z*nx+x;
            const float u=(lbm.u.x[n]+lbm.u.x[m])*.5f, v=(lbm.u.z[n]+lbm.u.z[m])*.5f;
            const bool liquid_here=(uint(bits[n])+uint(bits[m]))>=254;
            section[k]=liquid_here ? conv*u : 0.f;
            section[k+nx*nz]=liquid_here ? conv*v : 0.f;
        }
        vec.write((const char*)section.data(),section.size()*sizeof(float));
        raw.write((const char*)bits.data(),bits.size());
        mon<<i<<','<<now<<','<<xf(now)*1.e3<<','<<zf(now)*1.e3<<','<<ax(now)<<','<<az(now)<<','<<all*vol<<','<<ext*vol<<','<<down*vol<<','<<vmax<<','<<lo<<','<<hi<<','<<lz*rhoSI*dx*dx*dx<<','<<lz/iz/(2.*3.141592653589793)<<','<<outer4*vol<<std::endl;
        if(!mon||!raw||!vec||vmax>.5f||lo<.4f||hi>1.8f)throw std::runtime_error("check solution and storage");
    }
}

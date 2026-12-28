// The building as bare grey clay, cut open two metres above the floor and seen from the south, straight from the collision the game walks on.
//   g++ -std=c++20 -O2 -march=native -o Saved/Flow/clay Bench/flow/clay.cpp && Saved/Flow/clay SOUP OUT LOW CUT X0 Y0 X1 Y1 PIXELS_PER_METRE TILT
// Writes OUT.ppm. Whatever lies below LOW or above CUT (centimetres) is left out. Bench/flow/flow.py draws people on top of it.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
struct V{double x,y,z;};
static V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static double dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
struct Shape{std::string name;std::vector<float> t;};
int main(int n,char** a){
    if(n<11){std::fprintf(stderr,"SOUP OUT LOW CUT X0 Y0 X1 Y1 PIXELS_PER_METRE TILT\n");return 1;}
    const double Low=atof(a[3]),Cut=atof(a[4]),X0=atof(a[5]),Y0=atof(a[6]),X1=atof(a[7]),Y1=atof(a[8]),Px=atof(a[9])/100,Tilt=atof(a[10])*M_PI/180;
    FILE* f=std::fopen(a[1],"rb");if(!f)return 2;int32_t h[4];if(std::fread(h,4,4,f)!=4||h[0]!=0x50554F53)return 3;
    std::vector<Shape> S(static_cast<size_t>(h[1]));
    for(auto& s:S){int32_t l,t;if(std::fread(&l,4,1,f)!=1||l<0||l>4096)return 4;s.name.resize(size_t(l));if(l&&std::fread(s.name.data(),1,size_t(l),f)!=size_t(l))return 4;if(std::fread(&t,4,1,f)!=1||t<0)return 4;s.t.resize(size_t(t)*9);if(t&&std::fread(s.t.data(),4,s.t.size(),f)!=s.t.size())return 4;}
    constexpr int A=3;const double sy=std::sin(Tilt),cz=std::cos(Tilt);const int W=int((X1-X0)*Px),H=int((Y1-Y0)*Px*sy+(Cut-Low)*Px*cz),w=W*A,hh=H*A;const double k=Px*A,top=(Cut-Low)*k*cz;
    std::vector<float> Z(size_t(w)*size_t(hh),1e18f);std::vector<uint8_t> C(Z.size(),0);std::vector<float> L(Z.size(),0),Up(Z.size(),0);
    for(int i=0;i<h[2];i++){
        int32_t m[2];double p[7];if(std::fread(m,4,2,f)!=2||std::fread(p,8,7,f)!=7)return 5;const Shape& s=S[size_t(m[0])];
        const V q{p[3],p[4],p[5]};const double qw=p[6];const bool Room=std::isupper(static_cast<unsigned char>(s.name.size()>3?s.name[3]:'a'));
        auto place=[&](const float* v){const V u{v[0],v[1],v[2]};const V t1=cross(q,u);const V t{2*t1.x,2*t1.y,2*t1.z};const V c=cross(q,t);return V{u.x+qw*t.x+c.x+p[0],u.y+qw*t.y+c.y+p[1],u.z+qw*t.z+c.z+p[2]};};
        for(size_t t=0;t+8<s.t.size();t+=9){
            const V P[3]={place(&s.t[t]),place(&s.t[t+3]),place(&s.t[t+6])};
            if(std::min({P[0].z,P[1].z,P[2].z})>Cut||std::max({P[0].z,P[1].z,P[2].z})<Low)continue;
            V N=cross(P[2]-P[0],P[1]-P[0]);const double l=std::sqrt(dot(N,N));if(l<1e-9)continue;N={N.x/l,N.y/l,N.z/l};
            const double Faces=N.y*cz+N.z*sy;
            double x[3],y[3],d[3];for(int j=0;j<3;j++){x[j]=(P[j].x-X0)*k;y[j]=(P[j].y-Y0)*k*sy-(P[j].z-Low)*k*cz+top;d[j]=-P[j].y*cz-P[j].z*sy;}
            const double Area=(x[1]-x[0])*(y[2]-y[0])-(x[2]-x[0])*(y[1]-y[0]);if(std::fabs(Area)<1e-9)continue;
            const int u0=std::max(0,int(std::min({x[0],x[1],x[2]}))),u1=std::min(w-1,int(std::max({x[0],x[1],x[2]}))+1),v0=std::max(0,int(std::min({y[0],y[1],y[2]}))),v1=std::min(hh-1,int(std::max({y[0],y[1],y[2]}))+1);
            const double Sun=std::max(0.,N.x*-.42+N.y*.48+N.z*.77);
            for(int v=v0;v<=v1;v++)for(int u=u0;u<=u1;u++){
                const double cx=u+.5,cy=v+.5,b1=((cx-x[0])*(y[2]-y[0])-(x[2]-x[0])*(cy-y[0]))/Area,b2=((x[1]-x[0])*(cy-y[0])-(cx-x[0])*(y[1]-y[0]))/Area,b0=1-b1-b2;if(b0<0||b1<0||b2<0)continue;
                const double z=b0*P[0].z+b1*P[1].z+b2*P[2].z;if(z>Cut||z<Low)continue;
                const float e=float(b0*d[0]+b1*d[1]+b2*d[2]);const size_t o=size_t(v)*size_t(w)+size_t(u);if(e>=Z[o])continue;
                Z[o]=e;C[o]=Faces>0?(Room?1:2):3;L[o]=float(.34+.66*Sun);Up[o]=float(z);}
        }
    }
    std::fclose(f);
    // Open ground outside is paper; what is dark but enclosed is a cut wall.
    std::vector<uint8_t> Out(Z.size(),0);std::vector<size_t> Q;auto Push=[&](int u,int v){const size_t o=size_t(v)*size_t(w)+size_t(u);if(!Out[o]&&C[o]==0){Out[o]=1;Q.push_back(o);}};
    for(int u=0;u<w;u++){Push(u,0);Push(u,hh-1);}for(int v=0;v<hh;v++){Push(0,v);Push(w-1,v);}
    while(!Q.empty()){const size_t o=Q.back();Q.pop_back();const int u=int(o%size_t(w)),v=int(o/size_t(w));if(u)Push(u-1,v);if(u<w-1)Push(u+1,v);if(v)Push(u,v-1);if(v<hh-1)Push(u,v+1);}
    // Soft darkness where something higher stands beside the point: a cheap, honest shadow of the shape.
    std::vector<float> Dark(Z.size(),0);constexpr int Rays=12;const double Reach=130*k;
    #pragma omp parallel for schedule(dynamic,16)
    for(int v=0;v<hh;v++)for(int u=0;u<w;u++){const size_t o=size_t(v)*size_t(w)+size_t(u);if(C[o]!=1&&C[o]!=2)continue;double Sum=0;for(int r=0;r<Rays;r++){const double An=(r+.37*((u*7+v*13)%5)/5)*2*M_PI/Rays;double Worst=0;for(double s=2;s<Reach;s*=1.7){const int uu=int(u+std::cos(An)*s),vv=int(v+std::sin(An)*s);if(uu<0||vv<0||uu>=w||vv>=hh)break;const size_t q=size_t(vv)*size_t(w)+size_t(uu);const double Rise=(C[q]==3||(C[q]==0&&!Out[q])?Cut:C[q]==0?Low:Up[q])-Up[o];if(Rise>4)Worst=std::max(Worst,std::min(1.,Rise/(s/k)*.8)*(1-s/Reach));}Sum+=Worst;}Dark[o]=float(Sum/Rays);}
    FILE* g=std::fopen((std::string(a[2])+".ppm").c_str(),"wb");std::fprintf(g,"P6\n%d %d\n255\n",W,H);std::vector<uint8_t> Row(size_t(W)*3);
    for(int v=0;v<H;v++){for(int u=0;u<W;u++){double r=0,gr=0,b=0;for(int j=0;j<A;j++)for(int i=0;i<A;i++){const size_t o=size_t(v*A+j)*size_t(w)+size_t(u*A+i);double R,G,B;
        if(C[o]==1||C[o]==2){const double T=L[o]*(1-.72*Dark[o]),K=C[o]==1?1:.93;R=.80*T*K;G=.80*T*K;B=.775*T*K;}else if(Out[o]){R=.105;G=.112;B=.115;}else{R=.045;G=.048;B=.05;}r+=R;gr+=G;b+=B;}
        auto To=[&](double x){return uint8_t(255*std::pow(std::clamp(x/(A*A),0.,1.),1/1.9)+.5);};Row[size_t(u)*3]=To(r);Row[size_t(u)*3+1]=To(gr);Row[size_t(u)*3+2]=To(b);}std::fwrite(Row.data(),1,Row.size(),g);}
    std::fclose(g);std::printf("%d x %d\n",W,H);return 0;
}

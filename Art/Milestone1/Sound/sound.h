// The bench: chance, filters, transforms, ringing bodies, dynamics, files. Everything runs at 96 kHz; takes leave at 48.
#pragma once
#define NOMINMAX
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <immintrin.h>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

constexpr double SR=96000,PI=3.14159265358979323846,TAU=2*PI,AIR=343;
using Buf=std::vector<float>;
using Shape=std::function<double(double)>;
inline int N(double Seconds){return std::max(0,int(Seconds*SR+.5));}
inline double dB(double X){return std::pow(10.,X/20);}
inline double toDb(double X){return 20*std::log10(std::max(X,1e-9));}
inline double mix(double A,double B,double T){return A+(B-A)*T;}
inline double clamp(double X,double A,double B){return X<A?A:X>B?B:X;}
inline double ease(double X){X=clamp(X,0,1);return X*X*(3-2*X);}
inline double ease(double X,double A,double B){return ease((X-A)/(B-A));}
inline double glide(double A,double B,double T){return A*std::pow(B/A,clamp(T,0,1));}
inline double fall(double T,double Tau){return T<0?0:std::exp(-T/Tau);}
inline double curve(double X,double Bias=0){return (std::tanh(X+Bias)-std::tanh(Bias))/(1-Bias*Bias*.5);} // soft saturation
inline double hump(double T,double Rise,double Tau){return T<0?0:(1-std::exp(-T/Rise))*std::exp(-T/Tau);}

// ---- chance: every take has its own seed, so the bank is the same on every run
struct Rng{
    uint64_t A,B;double Spare=0;bool Has=false;
    explicit Rng(uint64_t S=1){auto Mix=[&]{S+=0x9E3779B97F4A7C15ull;uint64_t Z=S;Z=(Z^(Z>>30))*0xBF58476D1CE4E5B9ull;Z=(Z^(Z>>27))*0x94D049BB133111EBull;return Z^(Z>>31);};A=Mix();B=Mix();}
    uint64_t next(){uint64_t X=A,Y=B,R=X+Y;Y^=X;A=((X<<24)|(X>>40))^Y^(Y<<16);B=(Y<<37)|(Y>>27);return R;}
    double u(){return double(next()>>11)/9007199254740992.;}
    double u(double Lo,double Hi){return Lo+(Hi-Lo)*u();}
    int pick(int Count){return int(next()%uint64_t(Count));}
    double sign(){return next()>>63?1.:-1.;}
    float w(){uint64_t R=next();return float(int(R&0xFFFF)+int(R>>16&0xFFFF)+int(R>>32&0xFFFF)+int(R>>48)-131070)*(1/37837.f);} // sample noise, unit power
    double g(){if(Has){Has=false;return Spare;}double X,Y,S;do{X=u(-1,1);Y=u(-1,1);S=X*X+Y*Y;}while(S>=1||S==0);S=std::sqrt(-2*std::log(S)/S);Spare=Y*S;Has=true;return X*S;}
    double about(double X,double Share){return X*std::exp(Share*clamp(g(),-2.2,2.2));} // X give or take a share
    double power(double Lo,double Hi,double A){double K=1-A;return std::pow(std::pow(Lo,K)+u()*(std::pow(Hi,K)-std::pow(Lo,K)),1/K);} // p(x) ~ x^-A
};
inline uint64_t tag(const std::string& S){uint64_t H=1469598103934665603ull;for(char C:S){H^=uint8_t(C);H*=1099511628211ull;}return H;}

// ---- filters
struct Bq{
    double b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
    double operator()(double X){double Y=b0*X+z1;z1=b1*X-a1*Y+z2;z2=b2*X-a2*Y;return Y;}
    static Bq make(double B0,double B1,double B2,double A0,double A1,double A2){Bq F;F.b0=B0/A0;F.b1=B1/A0;F.b2=B2/A0;F.a1=A1/A0;F.a2=A2/A0;return F;}
    struct K{double c,a;K(double F,double Q,double R=SR){double W=TAU*clamp(F,1,R*.49)/R;c=std::cos(W);a=std::sin(W)/(2*Q);}};
    static Bq lp(double F,double Q=.7071,double R=SR){K k(F,Q,R);return make((1-k.c)/2,1-k.c,(1-k.c)/2,1+k.a,-2*k.c,1-k.a);}
    static Bq hp(double F,double Q=.7071,double R=SR){K k(F,Q,R);return make((1+k.c)/2,-1-k.c,(1+k.c)/2,1+k.a,-2*k.c,1-k.a);}
    static Bq bp(double F,double Q,double R=SR){K k(F,Q,R);return make(k.a,0,-k.a,1+k.a,-2*k.c,1-k.a);}
    static Bq bell(double F,double Q,double Db,double R=SR){K k(F,Q,R);double A=std::pow(10,Db/40);return make(1+k.a*A,-2*k.c,1-k.a*A,1+k.a/A,-2*k.c,1-k.a/A);}
    static Bq low(double F,double Db,double R=SR){K k(F,.7071,R);double A=std::pow(10,Db/40),S=2*std::sqrt(A)*k.a;return make(A*((A+1)-(A-1)*k.c+S),2*A*((A-1)-(A+1)*k.c),A*((A+1)-(A-1)*k.c-S),(A+1)+(A-1)*k.c+S,-2*((A-1)+(A+1)*k.c),(A+1)+(A-1)*k.c-S);}
    static Bq high(double F,double Db,double R=SR){K k(F,.7071,R);double A=std::pow(10,Db/40),S=2*std::sqrt(A)*k.a;return make(A*((A+1)+(A-1)*k.c+S),-2*A*((A-1)+(A+1)*k.c),A*((A+1)+(A-1)*k.c-S),(A+1)-(A-1)*k.c+S,2*((A-1)-(A+1)*k.c),(A+1)-(A-1)*k.c-S);}
};
struct Svf{ // may be retuned while it runs
    double g=0,k=1,a=1,s1=0,s2=0,Low=0,Band=0,High=0;
    void set(double F,double Q){g=std::tan(PI*clamp(F,5,SR*.47)/SR);k=1/Q;a=1/(1+g*(g+k));}
    void step(double X){double V=(X-(g+k)*s1-s2)*a;High=V;Band=g*V+s1;s1=g*V+Band;Low=g*Band+s2;s2=g*Band+Low;}
};
struct Pole{double c=1,z=0;Pole(double F=20000,double R=SR){c=1-std::exp(-TAU*F/R);}double operator()(double X){return z+=c*(X-z);}};
inline void run(Buf& X,Bq F){for(float& S:X)S=float(F(S));}
inline Buf through(Buf X,std::initializer_list<Bq> Chain){for(const Bq& F:Chain)run(X,F);return X;}

// ---- one or two channels
struct Ste{
    Buf L,R;
    explicit Ste(int Count=0):L(Count),R(Count){}
    explicit Ste(double Seconds):Ste(N(Seconds)){}
    Ste(Buf A,Buf B):L(std::move(A)),R(std::move(B)){}
    int n()const{return int(L.size());}
    void size(int Count){L.resize(Count);R.resize(Count);}
    Ste& add(const Buf& X,double At=0,double Gain=1,double Pan=0){ // constant power, the centre stays solid
        double A=(clamp(Pan,-1,1)+1)*PI/4;float GL=float(Gain*std::cos(A)*1.41421),GR=float(Gain*std::sin(A)*1.41421);int O=N(At),E=std::min(int(X.size()),n()-O);
        for(int i=0;i<E;i++){L[O+i]+=X[i]*GL;R[O+i]+=X[i]*GR;}return *this;}
    Ste& add(const Ste& X,double At=0,double Gain=1,double Pan=0){double A=(clamp(Pan,-1,1)+1)*PI/4;float GL=float(Gain*std::cos(A)*1.41421),GR=float(Gain*std::sin(A)*1.41421);int O=N(At),E=std::min(X.n(),n()-O);for(int i=0;i<E;i++){L[O+i]+=X.L[i]*GL;R[O+i]+=X.R[i]*GR;}return *this;}
    Ste& gain(double G){for(auto* C:{&L,&R})for(float& S:*C)S*=float(G);return *this;}
    Ste& eq(std::initializer_list<Bq> Chain){for(const Bq& F:Chain){run(L,F);run(R,F);}return *this;}
    template<class F> Ste& draw(F Level){int C=n();for(int i=0;i<C;i++){float G=float(Level(i/SR));L[i]*=G;R[i]*=G;}return *this;}
    double peak()const{double P=0;for(int i=0;i<n();i++)P=std::max(P,double(std::max(std::fabs(L[i]),std::fabs(R[i]))));return P;}
};
inline double peak(const Buf& X){double P=0;for(float S:X)P=std::max(P,double(std::fabs(S)));return P;}
inline double rms(const Buf& X,int A=0,int B=-1){if(B<0)B=int(X.size());double S=0;for(int i=A;i<B;i++)S+=double(X[i])*X[i];return std::sqrt(S/std::max(1,B-A));}
inline Buf& scale(Buf& X,double G){for(float& S:X)S*=float(G);return X;}
inline Buf level(Buf X,double Peak){double P=peak(X);return P>0?scale(X,Peak/P):X;}
inline Ste level(Ste X,double Peak){double P=X.peak();return P>0?X.gain(Peak/P):X;}
inline void sum(Buf& D,const Buf& X,double At=0,double G=1){int O=N(At),E=std::min(int(X.size()),int(D.size())-O);for(int i=0;i<E;i++)D[O+i]+=float(X[i]*G);}
template<class F> Buf draw(double Seconds,F Wave){Buf X(N(Seconds));for(int i=0;i<int(X.size());i++)X[i]=float(Wave(i/SR));return X;}
template<class F> Buf& shape(Buf& X,F Level){for(int i=0;i<int(X.size());i++)X[i]*=float(Level(i/SR));return X;}
inline Buf hiss(Rng& C,double Seconds){Buf X(N(Seconds));for(float& S:X)S=C.w();return X;}
inline Buf pick(const Buf& X,double At,double Gain,double Pitch,double Seconds){ // the same stretch at another speed
    Buf Y(N(Seconds));double P=At*SR;for(float& S:Y){int I=int(P);if(I+1>=int(X.size()))break;S=float((X[I]+(X[I+1]-X[I])*(P-I))*Gain);P+=Pitch;}return Y;}

// ---- transform and convolution
struct Fft{
    int Size,Log=0;std::vector<int> Rev;Buf Wr,Wi;
    explicit Fft(int S):Size(S),Rev(S),Wr(S),Wi(S){while(1<<Log<S)Log++;for(int i=0;i<S;i++){int R=0;for(int b=0;b<Log;b++)if(i>>b&1)R|=1<<(Log-1-b);Rev[i]=R;}
        for(int H=1;H<S;H*=2)for(int k=0;k<H;k++){Wr[H+k]=float(std::cos(PI*k/H));Wi[H+k]=float(-std::sin(PI*k/H));}}
    void run(float* __restrict Re,float* __restrict Im,bool Back=false)const{
        if(Back)std::swap(Re,Im);
        for(int i=0;i<Size;i++){int j=Rev[i];if(j>i){std::swap(Re[i],Re[j]);std::swap(Im[i],Im[j]);}}
        for(int H=1;H<Size;H*=2){const float* C=&Wr[H];const float* S=&Wi[H];
            for(int O=0;O<Size;O+=2*H){float *Ar=Re+O,*Ai=Im+O,*Br=Ar+H,*Bi=Ai+H;int k=0;
                for(;k+8<=H;k+=8){__m256 cr=_mm256_loadu_ps(C+k),ci=_mm256_loadu_ps(S+k),br=_mm256_loadu_ps(Br+k),bi=_mm256_loadu_ps(Bi+k),ar=_mm256_loadu_ps(Ar+k),ai=_mm256_loadu_ps(Ai+k);
                    __m256 tr=_mm256_fmsub_ps(br,cr,_mm256_mul_ps(bi,ci)),ti=_mm256_fmadd_ps(br,ci,_mm256_mul_ps(bi,cr));
                    _mm256_storeu_ps(Br+k,_mm256_sub_ps(ar,tr));_mm256_storeu_ps(Bi+k,_mm256_sub_ps(ai,ti));_mm256_storeu_ps(Ar+k,_mm256_add_ps(ar,tr));_mm256_storeu_ps(Ai+k,_mm256_add_ps(ai,ti));}
                for(;k<H;k++){float Tr=Br[k]*C[k]-Bi[k]*S[k],Ti=Br[k]*S[k]+Bi[k]*C[k];Br[k]=Ar[k]-Tr;Bi[k]=Ai[k]-Ti;Ar[k]+=Tr;Ai[k]+=Ti;}}}
        if(Back){float G=1.f/Size;for(int i=0;i<Size;i++){Re[i]*=G;Im[i]*=G;}}
    }
    static const Fft& of(int Size){static std::map<int,std::unique_ptr<Fft>> Made;static std::mutex Door;std::lock_guard<std::mutex> Hold(Door);auto& P=Made[Size];if(!P)P.reset(new Fft(Size));return *P;}
    static int fit(int Count){int S=1;while(S<Count)S*=2;return S;}
};
inline Ste through(const Buf& X,const Ste& Room,int Keep=0){ // one source into a stereo answer
    int Nx=int(X.size()),Nr=Room.n();if(Keep){Nx=std::min(Nx,Keep);Nr=std::min(Nr,Keep);}int Len=Nx+Nr,S=Fft::fit(Len);const Fft& F=Fft::of(S);Buf A(S),B(S),C(S),D(S);
    std::copy(X.begin(),X.begin()+Nx,A.begin());std::copy(Room.L.begin(),Room.L.begin()+Nr,C.begin());std::copy(Room.R.begin(),Room.R.begin()+Nr,D.begin());
    F.run(A.data(),B.data());F.run(C.data(),D.data());
    for(int i=0;i<S;i++){float Re=A[i]*C[i]-B[i]*D[i],Im=A[i]*D[i]+B[i]*C[i];A[i]=Re;B[i]=Im;}
    F.run(A.data(),B.data(),true);int E=Keep?std::min(Keep,S):Len;A.resize(E);B.resize(E);return Ste(std::move(A),std::move(B));}
inline Buf through(const Buf& X,const Buf& Answer,int Keep=0){return through(X,Ste(Answer,Buf(Answer.size())),Keep).L;}
inline Buf tint(const Buf& X,Shape Gain){ // draw a spectrum over a steady noise; the block wraps round, so loops stay loops
    int S=int(X.size()),P=Fft::fit(S);if(P!=S){Buf Y(X);Y.resize(P);for(int i=S;i<P;i++)Y[i]=X[i-S];Y=tint(Y,Gain);Y.resize(S);return Y;}
    const Fft& F=Fft::of(S);Buf A(X),B(S);F.run(A.data(),B.data());
    for(int i=0;i<=S/2;i++){float G=float(Gain(i*SR/S));A[i]*=G;B[i]*=G;if(i&&i<S/2){A[S-i]*=G;B[S-i]*=G;}}
    F.run(A.data(),B.data(),true);return A;}

// ---- ringing bodies: banks of damped partials driven by a force
struct Mode{double F,T60,L,R,Turn;};
struct Body{
    std::vector<Mode> M;
    Body& add(double F,double T60,double Gain,double Pan=0,double Turn=0){if(F>25&&F<42000){double A=(clamp(Pan,-1,1)+1)*PI/4;M.push_back({F,T60,Gain*std::cos(A)*1.41421,Gain*std::sin(A)*1.41421,Turn});}return *this;}
    Body& add(const Body& B,double Gain=1){for(Mode X:B.M){X.L*=Gain;X.R*=Gain;M.push_back(X);}return *this;}
    Ste ring(const Buf& Force,double Seconds)const{
        int Count=(int(M.size())+7)&~7,T=N(Seconds);Ste Out(T);if(!Count)return Out;
        std::vector<float> Mem(Count*8+8);float* P=(float*)((uintptr_t(Mem.data())+31)&~uintptr_t(31));
        float *C=P,*S=P+Count,*Re=P+2*Count,*Im=P+3*Count,*AL=P+4*Count,*BL=P+5*Count,*AR=P+6*Count,*BR=P+7*Count;
        for(int i=0;i<int(M.size());i++){const Mode& X=M[i];double W=TAU*X.F/SR,D=std::exp(-6.9078/(X.T60*SR));C[i]=float(D*std::cos(W));S[i]=float(D*std::sin(W));
            AL[i]=float(X.L*std::sin(X.Turn));BL[i]=float(X.L*std::cos(X.Turn));AR[i]=float(X.R*std::sin(X.Turn));BR[i]=float(X.R*std::cos(X.Turn));}
        int F=int(Force.size());
        for(int t=0;t<T;t++){__m256 X=_mm256_set1_ps(t<F?Force[t]:0.f),SumL=_mm256_setzero_ps(),SumR=SumL;
            for(int i=0;i<Count;i+=8){__m256 c=_mm256_load_ps(C+i),s=_mm256_load_ps(S+i),r=_mm256_load_ps(Re+i),m=_mm256_load_ps(Im+i);
                __m256 nr=_mm256_add_ps(_mm256_fmsub_ps(r,c,_mm256_mul_ps(m,s)),X),ni=_mm256_fmadd_ps(r,s,_mm256_mul_ps(m,c));_mm256_store_ps(Re+i,nr);_mm256_store_ps(Im+i,ni);
                SumL=_mm256_fmadd_ps(nr,_mm256_load_ps(AL+i),_mm256_fmadd_ps(ni,_mm256_load_ps(BL+i),SumL));SumR=_mm256_fmadd_ps(nr,_mm256_load_ps(AR+i),_mm256_fmadd_ps(ni,_mm256_load_ps(BR+i),SumR));}
            alignas(32) float A[8],B[8];_mm256_store_ps(A,SumL);_mm256_store_ps(B,SumR);Out.L[t]=A[0]+A[1]+A[2]+A[3]+A[4]+A[5]+A[6]+A[7];Out.R[t]=B[0]+B[1]+B[2]+B[3]+B[4]+B[5]+B[6]+B[7];}
        int Z=std::min(T/10,N(.06));for(int i=0;i<Z;i++){float G=float(ease((i+.5)/Z));Out.L[T-1-i]*=G;Out.R[T-1-i]*=G;} // never cut off in the middle of a swing
        return Out;}
};
inline void quiet(){_MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON);_mm_setcsr(_mm_getcsr()|0x0040);} // no denormals

// ---- files
struct Clip{int Rate=48000;std::vector<float> L,R;};
inline bool readWav(const std::string& Path,Clip& Out){
    FILE* F=std::fopen(Path.c_str(),"rb");if(!F)return false;char Id[4];uint32_t Len;uint16_t Kind=0,Ch=0,Bits=0;uint32_t Rate=0;std::fseek(F,12,SEEK_SET);bool Ok=false;
    while(std::fread(Id,1,4,F)==4&&std::fread(&Len,4,1,F)==1){
        if(!std::memcmp(Id,"fmt ",4)){std::vector<uint8_t> H(std::max<uint32_t>(Len,16));std::fread(H.data(),1,Len,F);std::memcpy(&Kind,&H[0],2);std::memcpy(&Ch,&H[2],2);std::memcpy(&Rate,&H[4],4);std::memcpy(&Bits,&H[14],2);if(Len&1)std::fseek(F,1,SEEK_CUR);}
        else if(!std::memcmp(Id,"data",4)&&Ch){int B=Bits/8,Fr=int(Len/(B*Ch));std::vector<uint8_t> D(size_t(Fr)*B*Ch);Fr=int(std::fread(D.data(),B*Ch,Fr,F));Out.Rate=int(Rate);Out.L.resize(Fr);Out.R.resize(Fr);
            auto At=[&](int i,int c){const uint8_t* P=&D[(size_t(i)*Ch+c)*B];if(B==2)return float(int16_t(P[0]|P[1]<<8)/32768.);if(B==3)return float((int32_t(uint32_t(P[0])<<8|uint32_t(P[1])<<16|uint32_t(P[2])<<24)>>8)/8388608.);if(Kind==3){float X;std::memcpy(&X,P,4);return X;}int32_t X;std::memcpy(&X,P,4);return float(X/2147483648.);};
            for(int i=0;i<Fr;i++){Out.L[i]=At(i,0);Out.R[i]=Ch>1?At(i,1):Out.L[i];}Ok=true;break;}
        else std::fseek(F,long(Len+(Len&1)),SEEK_CUR);}
    std::fclose(F);return Ok;}
inline bool writeWav(const std::string& Path,const std::vector<int16_t>& X,uint32_t Rate=48000){
    FILE* F=std::fopen(Path.c_str(),"wb");if(!F)return false;uint32_t D=uint32_t(X.size()*2),R=36+D,S=16,B=Rate*4;uint16_t K=1,C=2,A=4,Q=16;
    std::fwrite("RIFF",1,4,F);std::fwrite(&R,4,1,F);std::fwrite("WAVEfmt ",1,8,F);std::fwrite(&S,4,1,F);std::fwrite(&K,2,1,F);std::fwrite(&C,2,1,F);std::fwrite(&Rate,4,1,F);std::fwrite(&B,4,1,F);std::fwrite(&A,2,1,F);std::fwrite(&Q,2,1,F);
    std::fwrite("data",1,4,F);std::fwrite(&D,4,1,F);std::fwrite(X.data(),2,X.size(),F);return std::fclose(F)==0;}

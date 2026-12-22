// Things that ring, rub and break. Parts are given in millimetres; their partials follow from size and material.
#pragma once
#include "sound.h"

struct Stuff{double C,Loss;}; // speed of a wave along a thin bar in m/s, and how fast the material itself eats sound
constexpr Stuff Steel{5100,.0022},Iron{4600,.007},Brass{3450,.0019},Bronze{3500,.0008},Copper{3700,.0035},Glass{5200,.0017},Wood{4300,.017},Stone{4000,.014},Clay{4600,.007},Bone{3300,.022};
inline double hold(Stuff S,double F,double Hold){return 1/(1/Hold+S.Loss*F/2.2);} // T60 of a partial in a part that is held or bolted

// Free bar: bending in two planes, twisting, stretching. Thick bars bend stiffer than the thin-bar rule says.
inline Body bar(Rng& C,Stuff S,double L,double W,double H,double Hold,double Tilt=0,int Count=44){
    Body B;L/=1000;W/=1000;H/=1000;double At=C.u(.08,.42);auto Put=[&](double F,double G){F*=C.about(1,.012);if(F<15000)B.add(F,C.about(hold(S,F,Hold),.28),C.sign()*G*std::pow(F/1000,Tilt)*C.u(.45,1.1),C.u(-.12,.12),C.u(0,TAU));};
    for(int k=1;k<14;k++){double R=std::pow((2*k+1)/3.0112,2),Place=std::fabs(std::cos(k*PI*At));for(double D:{W,H})Put(1.028*D/(L*L)*S.C*R/std::sqrt(1+4*std::pow(k*D/L,2)),.25+Place);}
    for(int k=1;k<8;k++){Put(k*S.C*.6*std::min(1.,1.6*H/W)/(2*L),.35);Put(k*S.C/(2*L),.22);}
    std::sort(B.M.begin(),B.M.end(),[](const Mode& A,const Mode& Z){return A.F<Z.F;});if(int(B.M.size())>Count)B.M.resize(Count);return B;}
// Sheet: receiver walls, magazine sides, doors, plates.
inline Body plate(Rng& C,Stuff S,double A,double W,double H,double Hold,double Tilt=0,int Count=56,double Top=14000){
    Body B;A/=1000;W/=1000;H/=1000;double X=C.u(.12,.44),Y=C.u(.12,.44);std::vector<std::array<double,3>> All;
    for(int m=1;m<30;m++)for(int n=1;n<30;n++){double F=.476*S.C*H*(std::pow(m/A,2)+std::pow(n/W,2));if(F<Top)All.push_back({F,double(m),double(n)});}
    std::sort(All.begin(),All.end());int Step=std::max(1,int(All.size())/Count);
    for(size_t i=0;i<All.size()&&int(B.M.size())<Count;i+=(i<size_t(Count)/3?1:Step)){double F=All[i][0]*C.about(1,.022);double G=std::fabs(std::sin(All[i][1]*PI*X)*std::sin(All[i][2]*PI*Y));B.add(F,C.about(hold(S,F,Hold),.3),C.sign()*(.12+G)*std::pow(F/1000,Tilt),C.u(-.16,.16),C.u(0,TAU));}
    return B;}
// Thin tube open at one end: cartridge cases, pipes, cups. Its wall breathes in 2, 3, 4 lobes, each in two slightly different directions.
inline Body tube(Rng& C,Stuff S,double R,double H,double L,double Hold,double Tilt=0){
    Body B;R/=1000;H/=1000;L/=1000;double Base=S.C/TAU*H/std::sqrt(12.)/(R*R);
    for(int n=2;n<9;n++){double F=Base*n*(n*n-1)/std::sqrt(n*n+1.);for(int m=0;m<4;m++){double G=F*std::sqrt(1+std::pow(m*2.1*R/L*(1+2./n),2));for(int d=0;d<2;d++)B.add(G*(1+d*C.u(.004,.019))*C.about(1,.006),C.about(hold(S,G,Hold),.25),C.sign()*std::pow(G/4000,Tilt)*C.u(.4,1)/(1+m*.7),C.u(-.2,.2),C.u(0,TAU));}}
    double Bend=.89*S.C*1.35*2*R/(L*L);for(int k=1;k<6;k++){double F=Bend*std::pow((2*k+1)/3.0112,2)/std::sqrt(1+4*std::pow(k*2*R/L,2));B.add(F,hold(S,F,Hold),C.sign()*.5*std::pow(F/4000,Tilt)/k,0,C.u(0,TAU));}
    return B;}
// Chunk with no clear shape: stones, castings, wood blocks. Partials crowd together with height.
inline Body lump(Rng& C,Stuff S,double Size,double Hold,double Tilt=0,int Count=40){
    Body B;double F0=.5*S.C/(Size/1000)*.55;for(int k=0;k<Count;k++){double F=F0*std::pow(1+k*C.u(.75,1.2),.52);if(F>16000)break;B.add(F,C.about(hold(S,F,Hold),.35),C.sign()*C.u(.3,1)*std::pow(F/F0,Tilt),C.u(-.12,.12),C.u(0,TAU));}return B;}

// ---- contacts
inline void knock(Buf& F,double At,double Push,double Width){ // one touch: same push whatever the hardness, softer is only duller
    int O=N(At),W=std::max(2,N(Width));for(int i=0;i<W&&O+i<int(F.size());i++)if(O+i>=0)F[O+i]+=float(Push*2/W*std::pow(std::sin(PI*(i+.5)/W),2));}
inline void clack(Rng& C,Buf& F,double At,double Push,double Width,int Chatter=3,double Spread=.0014){ // metal never meets once
    knock(F,At,Push,Width);double T=At,P=Push;for(int i=0;i<Chatter;i++){T+=C.about(Spread,.5);P*=C.u(.28,.72);knock(F,T,P*C.sign(),Width*C.u(.7,1.3));}}
inline void bounce(Rng& C,Buf& F,double At,double Push,double Width,double Gap,double Keep,int Count){for(int i=0;i<Count;i++){knock(F,At,Push,Width*C.u(.8,1.25));At+=Gap*C.about(1,.1);Gap*=Keep;Push*=Keep*C.u(.75,1.05);}}
template<class Rate> Buf grit(Rng& C,double Seconds,Rate PerSecond,double Steep=2.2,double Wide=.00004,double Widest=.0002){ // many small touches, few big ones
    Buf F(N(Seconds));double T=0;while(true){double R=std::max(3.,double(PerSecond(T)));T-=std::log(1-C.u())/R;if(T>=Seconds)break;if(PerSecond(T)<=3)continue;knock(F,T,C.sign()*C.power(.02,1,Steep),C.u(Wide,Widest));}return F;}
template<class Rate> Buf slips(Rng& C,double Seconds,Rate PerSecond,double Loose=.12,double Width=.00025){ // stick and slip: each let-go is a small tooth
    Buf F(N(Seconds));double T=.0005;while(T<Seconds){double R=std::max(4.,double(PerSecond(T)));knock(F,T,C.about(.6,.3),Width*C.u(.7,1.4));T+=C.about(1/R,Loose);}return F;}
inline Buf bubble(Rng& C,double F,double Rise,double Seconds){double Ph=0,D=.13*F/3.26+.0072*std::pow(F/3.26,1.5),G=C.u(.6,1);return draw(Seconds,[&](double T){Ph+=TAU*F*(1+Rise*T*D)/SR;return G*std::sin(Ph)*std::exp(-D*T)*std::min(1.,T*4000);});}

// ---- noise drawn over time and frequency
template<class F> Buf paint(const Buf& X,F Level,int Size=1024){ // Level(seconds, hertz) as amplitude
    int C=int(X.size()),Hop=Size/2;const Fft& T=Fft::of(Size);Buf Out(C),A(Size),B(Size),W(Size),G(Size/2+1);for(int i=0;i<Size;i++)W[i]=float(std::sin(PI*(i+.5)/Size));
    const int Points=36;double Lg[Points],Hz[Points];for(int p=0;p<Points;p++)Hz[p]=20*std::pow(2400.,p/(Points-1.));
    for(int O=-Hop;O<C;O+=Hop){for(int i=0;i<Size;i++){int k=O+i;A[i]=k>=0&&k<C?X[k]*W[i]:0;B[i]=0;}double Now=std::max(0.,(O+Hop)/SR);for(int p=0;p<Points;p++)Lg[p]=std::max(0.,double(Level(Now,Hz[p])));
        for(int i=0;i<=Size/2;i++){double P=std::log(std::max(20.,i*SR/Size)/20)/std::log(2400.)*(Points-1);int p=std::min(Points-2,int(P));G[i]=float(mix(Lg[p],Lg[p+1],std::min(1.,P-p)));}G[0]=0;
        T.run(A.data(),B.data());for(int i=0;i<=Size/2;i++){A[i]*=G[i];B[i]*=G[i];if(i&&i<Size/2){A[Size-i]*=G[i];B[Size-i]*=G[i];}}T.run(A.data(),B.data(),true);
        for(int i=0;i<Size;i++){int k=O+i;if(k>=0&&k<C)Out[k]+=A[i]*W[i];}}
    return Out;}
template<class F> Buf paint(Rng& C,double Seconds,F Level,int Size=1024){return paint(hiss(C,Seconds),Level,Size);}
template<class F> Ste paint2(Rng& C,double Seconds,F Level,double Low=.95,double High=.35,int Size=1024){ // two ears: agree in the bass, drift apart in the treble, never opposed
    auto Share=[=](double Hz){return mix(Low,High,ease(std::log2(Hz/140)/5));};
    Buf M=paint(C,Seconds,[&](double T,double Hz){return Level(T,Hz)*std::sqrt(Share(Hz));},Size),A=paint(C,Seconds,[&](double T,double Hz){return Level(T,Hz)*std::sqrt(1-Share(Hz));},Size),B=paint(C,Seconds,[&](double T,double Hz){return Level(T,Hz)*std::sqrt(1-Share(Hz));},Size);
    for(size_t i=0;i<M.size();i++){A[i]+=M[i];B[i]+=M[i];}return Ste(std::move(A),std::move(B));}
inline Buf wander(Rng& C,double Seconds,double Hz){Bq A=Bq::lp(Hz,.6),B=A;Buf X(N(Seconds));for(int i=0;i<int(SR/Hz);i++)B(A(C.w()));double G=std::sqrt(SR/Hz/2.2);for(float& S:X)S=float(B(A(C.w()))*G);return X;} // slow drift, about unit size
inline double band(double F,double Lo,double Hi,double Skirt=2){return 1/std::sqrt((1+std::pow(Lo/std::max(F,1.),2*Skirt))*(1+std::pow(F/Hi,2*Skirt)));}
inline double peakAt(double F,double Mid,double Octaves){double X=std::log2(std::max(F,1.)/Mid)/Octaves;return std::exp(-.5*X*X);}

// ---- small helpers shared by the recipes
inline Buf sumOf(Ste X){for(int i=0;i<X.n();i++)X.L[i]=.5f*(X.L[i]+X.R[i]);return std::move(X.L);}
// A loop is cut from a longer take: what follows its end is blended over its start, shifted until the waves agree.
inline Ste loopOf(const Ste& X,double Seconds,double Fade,double Search=0){
    int S=N(Seconds)&~7,F=N(Fade),K=std::min(N(Search),X.n()-S-F-8);double Top=-1;int Best=0;auto Agree=[&](int d){double A=0,B=1e-12,D=1e-12;for(int i=0;i<F;i+=5){double U=X.L[i]+X.R[i],V=X.L[S+d+i]+X.R[S+d+i];A+=U*V;B+=U*U;D+=V*V;}return A/std::sqrt(B*D);};
    for(int d=0;d<=std::max(0,K);d+=8){double A=Agree(d);if(A>Top){Top=A;Best=d;}}S+=Best;Ste O(S);double Same=clamp(Top,0,1); // alike waves are mixed by amplitude, strangers by power
    for(int i=0;i<S;i++){O.L[i]=X.L[i];O.R[i]=X.R[i];}for(int i=0;i<F;i++){double A=ease((i+.5)/F),In=mix(std::sqrt(A),A,Same),Out=mix(std::sqrt(1-A),1-A,Same);O.L[i]=float(X.L[i]*In+X.L[S+i]*Out);O.R[i]=float(X.R[i]*In+X.R[S+i]*Out);}return O;}
inline Buf thump(Rng& C,double Hz,double Drop,double Tau,double Soft=.002,double Dirt=.35){ // something heavy arrives: a sinking push with a rough edge
    double Ph=C.u(0,.5);Pole A(Hz*3.2),B(Hz*5);return draw(Tau*9,[&](double T){Ph+=TAU*Hz*(1+Drop*std::exp(-T/(Tau*.35)))/SR;return hump(T,Soft,Tau)*(std::sin(Ph)+Dirt*4*B(A(C.w()))*std::exp(-T/(Tau*.6)));});}
inline Body link(Rng& C,double Size=1){ // 42 mm of 6 mm steel wire: free it would ring above hearing; held by its neighbours it gives short, crowded clicks
    Body B;double F=C.u(1900,3600)/Size;const double R[]={1,1.31,1.74,2.2,2.71,3.4,4.3};for(int i=0;i<7;i++)for(int d=0;d<2;d++)B.add(F*R[i]*C.about(1,.05)*(1+d*C.u(.01,.05)),C.about(.021/std::sqrt(R[i]),.35),C.sign()*C.u(.3,1),0,C.u(0,TAU));return B;}
// Many links meeting: Rate(t) touches a second, Force(t) how hard. Half of what is heard is the knock itself, thrown out by the sudden stop.
template<class R,class F> Ste rattle(Rng& C,double Seconds,R Rate,F Force,double Size=1,double Wide=.35,double Steep=1.9,int Links=9){
    Ste O(Seconds);for(int k=0;k<Links;k++){Buf G=grit(C,Seconds,[&](double T){return Rate(T)/Links;},Steep,.00004,.00022);shape(G,Force);Buf X=sumOf(link(C,Size*C.about(1,.12)).ring(G,Seconds));sum(X,through(G,{Bq::hp(900),Bq::lp(9000)}),0,7);O.add(X,0,1,C.u(-Wide,Wide));}return O;}
template<class F> Buf round(const Buf& X,F Do){Buf Y(X);Y.insert(Y.end(),X.begin(),X.end());Do(Y);return Buf(Y.begin()+X.size(),Y.end());} // filters and desks meet a loop already warmed up

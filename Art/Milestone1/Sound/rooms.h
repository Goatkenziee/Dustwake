// Places, built from the plan of Saint Cecilia. The early part of a room is computed: every mirror image of the gun behind every wall,
// with what each surface eats per octave and how late it reaches each ear. Where the images get too dense to tell apart, noise takes
// over with the level and the decay the images had.
#pragma once
#include "matter.h"

using Octaves=std::array<double,8>;                 // 63 125 250 500 1k 2k 4k 8k
constexpr Octaves Tile{.01,.01,.015,.02,.02,.025,.03,.035},Plaster{.18,.15,.11,.07,.06,.05,.05,.06},Lino{.02,.02,.03,.03,.03,.03,.03,.04},Doors{.32,.30,.24,.18,.15,.13,.12,.12},
    Brick{.02,.03,.03,.035,.04,.05,.07,.09},Concrete{.01,.01,.015,.02,.025,.03,.035,.04},Sheet{.34,.30,.20,.13,.10,.09,.09,.11},Snow{.22,.38,.60,.76,.86,.91,.94,.95},Sky{1,1,1,1,1,1,1,1};
inline double airLoss(double Hz){return .5*std::pow(Hz/1000,1.6);} // dB per 100 m on a dry day
struct Space{
    double Size[3],Gun[3],Ear[3];Octaves Wall[6]; // walls: x low, x high, y low, y high, floor, ceiling; the listener looks along x
    double Rough;                                 // share of each reflection that is broken up
    double Focus=1;                               // a vault throws the first ceiling echo back stronger
    double Eaten=0;                               // extra absorption for everything standing in the room
    double Ends=1;                                // a long room carries the first echo off its end walls like a pipe
};
// Eight bands of sparse taps per ear, joined through gentle crossovers at the end.
struct Taps{
    Buf L[8],R[8];explicit Taps(int C){for(int b=0;b<8;b++){L[b].resize(C);R[b].resize(C);}}
    void put(double At,double Side,const Octaves& G){static const double Shade[8]={0,.03,.07,.13,.24,.38,.5,.58};double Late=.00066*Side*.5;int A=N(At+Late),B=N(At-Late),C=int(L[0].size());for(int b=0;b<8;b++){double S=Shade[b]*Side;if(A<C)L[b][A]+=float(G[b]*(S>0?1-S:1));if(B<C)R[b][B]+=float(G[b]*(S<0?1+S:1));}}
    Ste join(){int C=int(L[0].size());Ste Out(C);const double Cut[7]={88,177,354,707,1414,2828,5657};for(int b=0;b<8;b++)for(int e=0;e<2;e++){Buf& X=e?R[b]:L[b];if(b)for(int p=0;p<2;p++)run(X,Bq::hp(Cut[b-1]));if(b<7)for(int p=0;p<2;p++)run(X,Bq::lp(Cut[b]));sum(e?Out.R:Out.L,X);X=Buf();}return Out;}
};
inline Ste trace(Rng& C,const Space& S,double Seconds,double From,double Split,double Tail=1){ // From: leave out what comes sooner. Split: images hand over to noise
    Taps T(N(Seconds));double Reach=std::min(Seconds,Split*1.5)*AIR;double Lg[6][8];for(int w=0;w<6;w++)for(int b=0;b<8;b++)Lg[w][b]=.5*std::log(std::max(1e-6,1-std::min(.999,S.Wall[w][b]+(S.Wall[w][b]<.9?S.Eaten:0))));
    static const double Mid[8]={63,125,250,500,1000,2000,4000,10000};int K[3];for(int a=0;a<3;a++)K[a]=int(Reach/(2*S.Size[a]))+1;
    std::vector<std::array<double,8>> Energy(int(Reach/AIR/.03)+2);for(auto& E:Energy)E.fill(0);
    for(int i=-K[0];i<=K[0];i++)for(int j=-K[1];j<=K[1];j++)for(int k=-K[2];k<=K[2];k++)for(int p=0;p<8;p++){
        int P[3]={p&1,p>>1&1,p>>2&1},M[3]={i,j,k},Hits=0;double D[3],Lo[8]={};for(int a=0;a<3;a++){D[a]=(1-2*P[a])*S.Gun[a]+2*M[a]*S.Size[a]-S.Ear[a];int A=std::abs(M[a]-P[a]),B=std::abs(M[a]);Hits+=A+B;for(int b=0;b<8;b++)Lo[b]+=A*Lg[2*a][b]+B*Lg[2*a+1][b];}
        if(!Hits)continue;double Way=std::sqrt(D[0]*D[0]+D[1]*D[1]+D[2]*D[2]);if(Way>Reach||Way/AIR<From)continue;int Up=std::abs(k);
        double Time=Way/AIR*C.about(1,(.0016+.0085*S.Rough)*std::min(Hits,6)),Hand=1-ease(Time,Split*.6,Split*1.5),Along=std::abs(M[0]-P[0])+std::abs(M[0]),G0=(Hits==1&&Up==1?S.Focus:Along==1&&Hits<9?S.Ends:1)/std::max(1.,Way);Octaves G;for(int b=0;b<8;b++){G[b]=G0*std::exp(Lo[b])*std::pow(10,-airLoss(Mid[b])*Way/2000);Energy[std::min(Energy.size()-1,size_t(Time/.03))][b]+=G[b]*G[b];G[b]*=std::sqrt(Hand);}
        double Whole=std::pow(1-S.Rough,Hits),Side=D[1]/Way;Octaves A=G;for(double& X:A)X*=Whole;T.put(Time,Side,A);
        int Parts=std::min(5,1+Hits);for(int n=0;n<Parts;n++){Octaves B=G;double Q=std::sqrt((1-Whole*Whole)/Parts)*C.sign();for(double& X:B)X*=Q;T.put(Time-std::log(1-C.u()*.98)*.0004*(Hits+2),clamp(Side+C.g()*.25,-1,1),B);}}
    if(Seconds>Split*.6&&Tail>0){ // read level and decay of every band off the images, go on with noise
        int B0=std::max(1,int(Split*.35/.03)),B1=std::max(B0+3,int(Split*1.4/.03));B1=std::min(B1,int(Energy.size())-1);
        for(int b=0;b<8;b++){double Sx=0,Sy=0,Sxx=0,Sxy=0;int n=0;for(int i=B0;i<B1;i++){double X=(i+.5)*.03,Y=std::log(Energy[i][b]+1e-20);Sx+=X;Sy+=Y;Sxx+=X*X;Sxy+=X*Y;n++;}double Slope=std::min(-1.2,(n*Sxy-Sx*Sy)/(n*Sxx-Sx*Sx)),Base=(Sy-Slope*Sx)/n;
            double Same=std::sqrt(mix(.92,.24,b/7.)),Own=std::sqrt(1-Same*Same);for(int i=N(Split*.5);i<N(Seconds);i++){double t=i/SR,H=std::sqrt(ease(t,Split*.6,Split*1.5));if(H<=0)continue;double G=std::exp(.5*(Base+Slope*t))/std::sqrt(.03*SR)*H*Tail;if(G<1e-7)break;double Z=C.w()*Same;T.L[b][i]+=float(G*(Z+C.w()*Own));T.R[b][i]+=float(G*(Z+C.w()*Own));}}}
    return T.join();}

// The Throat and the wards: 60.8 by 4.4 by 4.2 m, vaulted, glazed tile and old plaster. Sound runs up and down it and comes back from the far doors.
// Beds, niches and hanging tubes break up two thirds of it. Between bare walls every echo would come 12.8 ms after the last, and that is a drum, not a hall.
inline Space throat(Rng& C,double Along){return {{60.8,4.4,4.2},{Along,2.2+C.u(-.7,.7),1.5},{Along-.35,2.2+C.u(-.5,.5),1.68},{Doors,Doors,Tile,Tile,Lino,Plaster},.44,1.35,.047,1.7};}
inline Ste hall(Rng& C,double Seconds,int Take){Ste R=trace(C,throat(C,Take%2?C.u(27,33):C.u(9,13)),Seconds,.004,.42);R.eq({Bq::hp(60)});return R;}
// The Stacks: 80 by 76 by 21 m, sheet steel over concrete. The roof answers first, the racks only scatter, everything beyond is dark.
inline Ste nave(Rng& C,double Seconds){
    Space S{{79.4,76,21},{C.u(24,34),38+C.u(-3,3),1.5},{0,38+C.u(-2,2),1.68},{Sheet,Sheet,Sheet,Sheet,Concrete,Sheet},.30,2.9,.055};S.Ear[0]=S.Gun[0]-.4;Ste R=trace(C,S,Seconds,.03,.75);
    Ste H=paint2(C,Seconds,[&](double T,double Hz){double Rt=5.2*(Hz<250?1.05:1)/(1+std::pow(Hz/3300,1.3));return ease(T,.02,.30)*std::pow(10,-(60/Rt+3.43*airLoss(Hz)*.7)*T/20)*band(Hz,55,2600,.9)*(1+.7*peakAt(Hz,170,1.1));},.92,.24,2048); // racks, trusses and belts fill the gaps between the walls' answers
    double A=0,B=0;for(int i=N(.3);i<N(1.1)&&i<R.n();i++){A+=R.L[i]*R.L[i]+R.R[i]*R.R[i];B+=H.L[i]*H.L[i]+H.R[i]*H.R[i];}R.add(H,0,.9*std::sqrt(A/std::max(B,1e-20)));
    Taps Racks(N(.4));for(int n=1;n<5;n++)for(int s=0;s<2;s++)for(int k=0;k<9;k++){double D=19.6*n+C.u(-1.4,3.4)*(k>0),G=.20*std::pow(.4,n-1)/D*C.u(.3,1);Octaves O;for(int b=0;b<8;b++)O[b]=G*(b<2?.4:b<6?1:.6);Racks.put(D/AIR+std::fabs(C.g())*.004*n,(s?1:-1)*C.u(.6,.95),O);}R.add(Racks.join());R.eq({Bq::hp(34)});return R;}
// Thousands of jars in the racks, each with the few notes a glass cylinder has. They ring along and go on when the hall is done.
inline Ste jars(Rng& C,const Buf& Hit,double Seconds,int Count=78){
    Ste Out(Seconds);Buf X=through(Hit,{Bq::hp(380),Bq::lp(6500)});for(int Row=0;Row<5;Row++){Body B;for(int j=0;j<Count/5;j++){double Size=C.about(1,.10),Pan=C.u(-.85,.85);for(int n=2;n<6;n++){double F=522/(Size*Size)*(n==2?1:n==3?2.83:n==4?5.42:8.77)*C.about(1,.012),G=std::pow(.62,n-2)*C.u(.2,1);B.add(F,(n==2?3.4:n==3?3.8:n==4?2.7:1.6)*C.about(1,.2),G,Pan,C.u(0,TAU));B.add(F*(1+C.u(.0012,.005)),(n==2?3.4:3.4)*C.about(1,.2),G*.7,Pan,C.u(0,TAU));}}
        Out.add(B.ring(X,Seconds),.05+Row*.052+C.u(0,.02),1);}
    Out.draw([](double T){return ease(T,.05,1.3);});return Out;}
// The Court under snow: brick on four sides, nothing above, and a floor that swallows everything but the bass.
inline Ste court(Rng& C,double Seconds){Space S{{34,18.8,40},{C.u(11,20),C.u(7,12),1.5},{0,0,1.68},{Brick,Brick,Brick,Brick,Snow,Sky},.42,1,.58};S.Ear[0]=S.Gun[0]-.4;S.Ear[1]=S.Gun[1]+.1;return trace(C,S,Seconds,.012,Seconds*3,0);}
// First returns for the dry shot: only what stands within arm's reach of any place.
inline Ste near1(Rng& C,double Seconds=.075){Space S=throat(C,30);S.Rough=.22;Ste R=trace(C,S,Seconds,.004,1,0);R.draw([&](double T){return 1-ease(T,.02,Seconds);});R.eq({Bq::hp(130),Bq::high(5000,-4)});return R;}

// Three hundred metres off: walls and yards hand the sound to one another, and it rolls. Waves of soft noise that swell and sink, darker with every step.
inline Ste far(Rng& C,double Seconds){
    std::vector<std::array<double,3>> Waves;double T=0;for(int i=0;i<8;i++){T+=C.u(.09,.24)*(1+i*.16);Waves.push_back({T,std::exp(-T*1.35)*C.u(.45,1),.045+.10*T});}
    Ste R=paint2(C,Seconds,[&](double T,double Hz){double Roll=.30*std::exp(-T*1.9)*ease(T,-.002,.02);for(auto& W:Waves){double X=(T-W[0])/W[2];Roll+=.55*W[1]*(X<0?std::exp(-2.2*X*X):std::exp(-.55*X*X));}
        return Roll*std::pow(10,-3.43*airLoss(Hz)*T/20)*band(Hz,62,2300*std::exp(-T*.8)+240,1.1);},.96,.40,2048);
    double E=0;for(int i=0;i<R.n();i++)E+=R.L[i]*R.L[i];R.gain(.55/std::sqrt(std::max(E,1e-12)));R.L[0]+=.8f;R.R[0]+=.8f;return R;}
inline Buf distant(const Buf& X,double Metres){return paint(X,[=](double,double Hz){return std::pow(10,-airLoss(Hz)*Metres/2000)*band(Hz,48,5200,1);},512);} // what the air takes on the straight way

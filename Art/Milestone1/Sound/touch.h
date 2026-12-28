// Everyday contact: cloth, straps, crushed grit, broken glass, drops. Used by the courier, the hands and the building.
#pragma once
#include "bank.h"
#include "desk.h"
#include "rooms.h"

inline Body shard(Rng& C,double Size=60){return plate(C,Glass,Size*C.u(.8,1.5),Size*C.u(.6,1.1),C.u(2.4,3.6),C.u(.05,.13),-.15,14,17000);}
// Broken glass moving: When(t) weighs how much of it moves at t; Hard is how strongly the biggest piece is hit.
template<class W> Ste shards(Rng& C,double Seconds,int Count,W When,double Size=62,double Wide=.55,double Ring=1){
    Ste O(Seconds);double Top=0;for(int i=0;i<64;i++)Top=std::max(Top,double(When(Seconds*i/64)));if(Top<=0)return O;
    for(int k=0;k<Count;k++){double T;do T=C.u(0,Seconds*.96);while(C.u()*Top>When(T));Buf F(N(.012));clack(C,F,.0002,1,C.u(.00002,.00007),C.pick(3),.0016);Body B=shard(C,Size*C.about(1,.32));for(Mode& M:B.M)M.T60*=Ring;double G=C.power(.08,1,1.5);O.add(level(B.ring(F,.16*Ring),1),T,G,C.u(-Wide,Wide));}
    return O;}
// Sand and splinters between a sole and a floor. The grains themselves ring far above hearing: what sounds is the crack and the slab it stands on.
template<class W> Ste crush(Rng& C,double Seconds,double Rate,W When,double Low=1500,double High=9000,double Wide=.4){
    Ste O(Seconds);for(int k=0;k<4;k++){Buf G=grit(C,Seconds,[&](double T){return Rate*.25*When(T);},1.8,.00003,.00016);O.add(level(lump(C,Stone,C.u(170,360),.007,-.1,18).ring(G,Seconds),1),0,.6,C.u(-Wide,Wide));sum(O.L,level(through(G,{Bq::hp(Low),Bq::lp(High)}),1),0,.22);sum(O.R,level(through(G,{Bq::hp(Low),Bq::lp(High)}),1),0,.22);}
    O.draw(When);return O;}
// The walls next to you, for everything done by hand and foot: Gain against the peak of the sound itself. Works on the groups added since From.
inline void walls(Bank& B,size_t From,double Gain,double Seconds=.075){for(size_t g=From;g<B.G.size();g++)if(!B.G[g].Loop){auto M=B.G[g].Make;B.G[g].Make=[=](Rng& C,int i){Ste X=M(C,i);double P=X.peak();X.size(X.n()+N(Seconds));return X.add(level(through(sumOf(X),near1(C,Seconds),X.n()),P*Gain*C.u(.8,1.25)));};}}
// The building answers everybody the same way: three spots in the wards, two in the Stacks, worked out once. Only the guns get rooms of their own.
template<size_t K,class F> std::array<Ste,K> spots(F Make){std::array<Ste,K> A;for(size_t k=0;k<K;k++){Rng C(7001+k*31);A[k]=Make(C,int(k));}return A;}
inline const Ste& wards(int i=0){static const auto R=spots<3>([](Rng& C,int k){return hall(C,2.6,k);});return R[size_t(i)%3];}
inline const Ste& stacks(int i=0){static const auto R=spots<2>([](Rng& C,int){return nave(C,4.6);});return R[size_t(i)%2];}
// The room behind a sound: Room answers what the middle of it says, Gain against its peak, More seconds longer than the sound was.
inline Ste placed(Ste X,const Ste& Room,double Gain,double More){double P=X.peak(),L=X.n()/SR+More;X.size(N(L));Ste A=through(sumOf(X),Room,X.n());A.draw([=](double T){return 1-ease(T,L-More*.75,L);});return X.add(level(A,P*Gain));}
// Canvas and webbing: noise that catches on its own threads.
template<class W> Ste cloth(Rng& C,double Seconds,W When,double Low=700,double High=5200,double Rough=1){
    Ste X=paint2(C,Seconds,[&](double T,double Hz){return When(T)*band(Hz,Low,High,1.3);},.92,.45,512);Buf A=wander(C,Seconds,55),B=wander(C,Seconds,300);X.draw([&,i=0](double)mutable{int k=std::min(i++,int(A.size())-1);return std::exp(Rough*(.55*A[k]+.45*B[k])-.3*Rough);});return X;}
inline Ste buckle(Rng& C,double Size=26){Buf F(N(.03));clack(C,F,.0003,1,.00006,2+C.pick(2),.004);Body B=bar(C,Steel,Size*C.about(1,.15),7,2.6,.05,-.2,16);B.add(bar(C,Brass,Size*.7,5,3,.05,-.2,10),.6);return level(B.ring(F,.18),1);}
inline Ste jar(Rng& C,double Hold=.12,double Size=46){Buf F(N(.03));clack(C,F,.0003,1,.00009,1+C.pick(3),.007);return level(tube(C,Glass,Size*C.about(1,.08),4.2,150,Hold,-.3).ring(F,Hold*2.2+.1),1);} // a specimen jar in a padded pocket
inline Ste drops(Rng& C,double Seconds,int Count,double Mid,double From,double Tau,double Wide=.4){Ste O(Seconds);for(int i=0;i<Count;i++){double T=From-std::log(1-C.u()*.98)*Tau;Buf B=bubble(C,C.about(Mid,.55),C.u(.02,.14),.07);O.add(B,T,C.power(.08,1,1.5),C.u(-Wide,Wide));}return O;}
inline Buf bump(Rng& C,double Low,double High,double Tau,double Soft=.003){return level(paint(C,Tau*7,[=](double T,double Hz){return hump(T,Soft,Tau*(1+.6*Low/std::max(Hz,20.)))*band(Hz,Low,High,1.7);},512),1);} // a body or a sack arrives: weight without a note
inline Ste spring(Rng& C,double L=.12,double F0=1500,double F1=4400){Buf F=slips(C,L,[=](double T){return glide(90,230,T/L);},.2,.0001);shape(F,[=](double T){return std::pow(1-T/L,1.6);});Body B;for(int k=0;k<14;k++)B.add(glide(F0,F1,k/13.)*C.about(1,.03),C.u(.03,.09),C.sign()*C.u(.3,1),C.u(-.2,.2),C.u(0,TAU));return level(B.ring(F,L+.06),1);}
// The bell of the Carillon. Strike note D3, minor third above it, hum an octave below; every partial is split in two that beat.
inline Body bell(Rng& C,double Strike=146.83,double Long=1,double Crack=0){
    const double R[]={.5,1,1.2,1.5,2,2.52,2.63,3.01,3.98,4.16,5.05,5.38,6.2,6.9,8.1,9.4,10.9,12.6},T[]={13,7.5,7,3.6,4.2,2.6,2.2,2.4,1.7,1.2,1.1,.8,.7,.6,.45,.36,.3,.22},G[]={.70,.75,1,.50,1.1,.44,.40,.74,.66,.40,.48,.36,.34,.28,.26,.2,.17,.14};
    Body B;for(int k=0;k<18;k++)for(int d=0;d<2;d++){double F=Strike*R[k]*C.about(1,k<5?.0012:.006);B.add(F+(d?C.u(.25,.7)*(1+k*.22+Crack*5):0),T[k]*Long*C.about(1,.12)/(1+Crack*2),G[k]*(d?.72:1)*C.about(1,.12),(d?.22:-.22)*(k?1:0),C.u(0,TAU));}return B;}
// Burning gas or oil: a roar that never stands still, with a jet in it.
template<class F> Ste flame(Rng& C,double L,F Amount,double Jet=.5){
    Buf A=wander(C,L,7),B=wander(C,L,27),D=wander(C,L,95);auto At=[&](const Buf& X,double T){return double(X[std::min(int(T*SR),int(X.size())-1)]);};
    Ste O=paint2(C,L,[&](double T,double Hz){double Up=std::exp(.40*At(A,T)*(Hz<900?1:.5));return Amount(T)*Up*(band(Hz,62,430,1.45)+.075*Jet*band(Hz,1500,7200,1.3));},.93,.35,1024);O.draw([&,k=0](double)mutable{int i=std::min(k++,int(B.size())-1);return std::exp(.42*B[i]+.30*D[i]);});
    Buf G=grit(C,L,[&](double T){return 26*Amount(T);},1.7,.00005,.0004);O=level(O,1);O.add(level(lump(C,Wood,520,.012,-.3,20).ring(G,L),1),0,.13);O.add(level(through(G,{Bq::hp(900),Bq::lp(9000)}),1),0,.10);return level(O,1);}

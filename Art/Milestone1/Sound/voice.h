// Voices: two folds that open and shut, breath through the gap, and a throat whose hollows move.
#pragma once
#include "matter.h"

using Hollows=std::array<double,5>; // the five formants in Hz
constexpr Hollows Ah{760,1180,2600,3500,4500},Oh{470,820,2500,3400,4400},Oo{330,680,2300,3300,4300},Ee{310,2150,2900,3600,4600},Eh{560,1750,2550,3500,4500},Mm{260,1050,2150,3200,4200},Scream{1150,1750,3150,4000,5000};
inline Hollows between(const Hollows& A,const Hollows& B,double T){Hollows H;for(int i=0;i<5;i++)H[i]=A[i]*std::pow(B[i]/A[i],T);return H;}
struct Singer{
    double Breath=.12,Strain=.3,Size=1,Rough=0,Shake=.006;   // air in the tone, pressed or slack folds, length of the throat, growl, unsteadiness
    double Nose=0;                                          // mouth shut
};
// Pitch(t) in Hz, Loud(t) 0 to 1, Mouth(t) the hollows
template<class P,class A,class V> Buf sing(Rng& C,const Singer& S,double Seconds,P Pitch,A Loud,V Mouth){
    int Count=N(Seconds);Buf X(Count);Svf F[5];const double Wide[5]={75,95,140,230,320},Gain[5]={1,.75,.42,.28,.18};double Ph=C.u(),Last=0,Jit=0,Shim=1,Sub=0;Buf Drift=wander(C,Seconds,2.2),Tremor=wander(C,Seconds,6);
    double Open=mix(.72,.42,S.Strain),Peak=Open*mix(.62,.80,S.Strain);Pole Soft(mix(1500,5200,S.Strain));
    for(int i=0;i<Count;i++){double T=i/SR;if(!(i&31)){Hollows H=Mouth(T);for(int k=0;k<5;k++){double f=H[k]/S.Size,b=Wide[k]*(1+S.Breath*1.5)*(1+(k==0?S.Nose*.8:0));F[k].set(f,f/b);}}
        double L=Loud(T),Hz=Pitch(T)*(1+S.Shake*Drift[i]+S.Shake*.5*Tremor[i]+Jit);Ph+=Hz/SR;if(Ph>=1){Ph-=1;Jit=C.g()*(.004+.05*S.Rough);Shim=1+C.g()*(.04+.35*S.Rough);Sub=1-Sub;}
        double W=Ph<Peak?.5*(1-std::cos(PI*Ph/Peak)):Ph<Open?std::cos(PI*.5*(Ph-Peak)/(Open-Peak)):0;W*=Shim*(1-S.Rough*.55*Sub);double Push=(W-Last)*SR/9000;Last=W;
        double In=L*(Soft(Push)+S.Breath*(.18+W)*C.w()*.55*(.4+L)),Y=0;for(int k=0;k<5;k++){F[k].step(In);Y+=(k&1?-1:1)*Gain[k]*(1-S.Nose*(k?.75:0))*F[k].Band*F[k].k;}
        X[i]=float(Y);}
    return X;}
// Breath alone: air rushing past a throat.
template<class A,class V> Buf breath(Rng& C,double Seconds,A Loud,V Mouth,double Size=1){
    int Count=N(Seconds);Buf X(Count);Svf F[5];const double Gain[5]={.55,1,.8,.55,.4};Buf W=wander(C,Seconds,30);Pole Dull(6500);for(int i=0;i<Count;i++){double T=i/SR;if(!(i&31)){Hollows H=Mouth(T);for(int k=0;k<5;k++)F[k].set(H[k]/Size,3.2+k);}
        double In=Dull(C.w())*Loud(T)*std::exp(.28*W[i]),Y=.10*In;for(int k=0;k<5;k++){F[k].step(In);Y+=Gain[k]*F[k].Band*F[k].k;}X[i]=float(Y);}return X;}

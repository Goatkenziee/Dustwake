// Rubbed strings. The wheel drags the string along until it slips, once per turn of the wave: that is the whole secret of the sound.
#pragma once
#include "pipes.h"

struct Wire{ // two waves on one string, meeting where the wheel touches
    Line Nut{.02},Bridge{.02};double Dull=0,Slip=0,Place=.11;
    // Hz of the string, speed of the wheel, how hard it is pressed (0 lifted, 1 choking), how long the string keeps its sound, how bright it is, a blow from outside
    double step(double Hz,double Speed,double Press,double Keep=.965,double Bright=.45,double Hit=0){
        double Whole=SR/Hz-(1-Bright)/Bright;double A=Bridge.get(std::max(1.,Whole*Place-1)),B=Nut.get(std::max(1.,Whole*(1-Place)-1));Dull+=Bright*(A*Keep-Dull);double FromBridge=-Dull,FromNut=-B*.998;
        double D=Speed-(FromBridge+FromNut),G=std::fabs((D+.001)*(5-4*Press))+.75;G=1/(G*G*G*G);Slip+=.75*(clamp(G,.01,.98)-Slip);double V=D*Slip*clamp(Press*12,0,1)+Hit; // grip falls off steeply once it slides, and comes back late
        Nut.put(FromBridge+V);Bridge.put(FromNut+V);return A;}
};
// A wire on the wheel for a while. Pitch, Speed and Press may move; rosin makes the pull uneven; Strike is the key arriving on the wire.
template<class P,class S,class G> Buf rub(Rng& C,double Seconds,P Pitch,S Speed,G Press,double Bright=.45,double Keep=.965,double Rosin=1,double Strike=0){
    Wire W;W.Place=C.u(.085,.13);Buf Slow=wander(C,Seconds,2.3),Fast=wander(C,Seconds,60),X(N(Seconds));Pole Grain(4200);
    for(int i=0;i<int(X.size());i++){double T=i/SR,V=Speed(T)*(1+.04*Slow[i]+Rosin*(.03*Fast[i]+.13*Grain(C.w())));X[i]=float(W.step(Pitch(T)*(1+.0012*Slow[i]),V,Press(T),Keep,Bright,Strike>0&&T<.0012?Strike*std::pow(std::sin(PI*T/.0012),2):0));}return X;}
// The sound box: always the same one, cracked, the size of a cello, lacquered wood over a big hollow.
inline const Body& box(){static const Body B=[]{Rng C(4711);Body X=plate(C,Wood,760,420,4.6,.11,-.22,70,7000);X.add(94,.20,1.6);X.add(97.5,.16,-1.1);X.add(187,.11,.9);X.add(plate(C,Wood,300,210,3.2,.07,-.1,40,8000),.5);return X;}();return B;}
inline Buf boxed(const Buf& X,double Dry=.55,double Wet=1){Ste R=box().ring(X,X.size()/SR);Buf Y=sumOf(std::move(R));double A=rms(X),B=rms(Y);for(size_t i=0;i<Y.size();i++)Y[i]=float(Y[i]*Wet*(B>0?A/B:0)+X[i]*Dry);return Y;}
// The loose foot of the bridge, the dog: it lifts, falls back and barks once per wave when the pull is strong enough.
template<class F> Buf dog(Rng& C,const Buf& X,F Loose,double Low=700){
    double E=0,Y=0,V=0;Buf O(X.size());for(size_t i=0;i<X.size();i++){double T=i/SR;E=std::max(double(std::fabs(X[i])),E*.9996);double Pull=E>1e-6?X[i]/E:0,Th=1-Loose(T);double Over=Pull-Th;V+=(Over>0?Over*.05:-.012)-V*.004;Y+=V*.12;if(Y<0){O[i]=float(-V*E*(1+.3*C.w()));Y=0;V*=-.25;}}
    run(O,Bq::hp(Low));run(O,Bq::bell(1900,.8,6));run(O,Bq::lp(7500));return O;}
// The same sound at a speed that changes while it plays.
template<class F> Ste warp(const Ste& X,double Seconds,F Speed,bool Round=true,double From=0){
    Ste O(Seconds);double P=From*SR;int C=X.n();for(int i=0;i<O.n();i++){int I=int(P);double T=P-I;auto At=[&](const Buf& B,int k){int j=I+k;if(Round)j=(j%C+C)%C;return j>=0&&j<C?double(B[j]):0.;};auto Get=[&](const Buf& B){double a=At(B,-1),b=At(B,0),c=At(B,1),d=At(B,2);return b+.5*T*(c-a+T*(2*a-5*b+4*c-d+T*(3*(b-c)+d-a)));};
        O.L[i]=float(Get(X.L));O.R[i]=float(Get(X.R));P+=Speed(i/SR);if(Round&&P>=C)P-=C;}return O;}

// Air columns: a stopped organ pipe blown by powder gas, and a reed that slams shut.
#pragma once
#include "matter.h"

struct Line{ // a delay that may be read between samples
    Buf X;int At=0;explicit Line(double Longest):X(Fft::fit(N(Longest)+8)){}
    void put(double V){At=(At+1)&(int(X.size())-1);X[At]=float(V);}
    double get(double Samples)const{int M=int(X.size())-1,I=int(Samples);double F=Samples-I;auto V=[&](int k){return double(X[(At-I-k)&M]);};double B=V(0),C=V(1);if(I<1)return B+(C-B)*F;double A=V(-1),D=V(2);return B+.5*F*(C-A+F*(2*A-5*B+4*C-D+F*(3*(B-C)+D-A)));}
};
// Pitch(t) in Hz, Wind(t) the pressure that is left. Excite is what hits the pipe from outside.
template<class P,class W> Buf stopped(Rng& C,const Buf& Excite,double Seconds,P Pitch,W Wind,double Keep=.978,double Dull=2100){
    Line L(.05);Pole Lp(Dull),Soft(1500);Bq Dc=Bq::hp(24);Buf X(N(Seconds));double Jet=0;for(int i=0;i<int(X.size());i++){double T=i/SR,D=SR/(2*Pitch(T))-1.8;double Back=L.get(D),R=-Lp(Back)*Keep,Air=Wind(T);
        Jet+=.22*(R*1.6-Jet);double In=(i<int(Excite.size())?Excite[i]*.06:0)+Air*(.045*std::tanh(1.8*Jet)+.16*C.w());L.put(clamp(Dc(R+In),-3,3));X[i]=float(Back+.12*Air*Soft(C.w()));}return X;}
// A clarinet in the simplest honest form: a reed that opens and shuts against the wave coming back down the bore.
template<class P,class M> Buf reed(Rng& C,double Seconds,P Pitch,M Mouth,double Stiff=.34,double Leak=0,double Dull=4200,const Buf* Hit=nullptr){
    Line L(.05);Pole Lp(Dull);double Slow=0;Bq Dc=Bq::hp(30);Buf X(N(Seconds));for(int i=0;i<int(X.size());i++){double T=i/SR,D=SR/(2*Pitch(T))-1.4,Blow=Mouth(T);double Back=-.95*Lp(L.get(D));if(Leak>0)Back=mix(Back,-.8*L.get(D*.327),Leak*.42);
        double Pm=Blow*(1+.09*C.w())+(Hit&&i<int(Hit->size())?(*Hit)[i]:0),Diff=Back-Pm,Open=clamp(.72-Stiff*Diff,-1,1);Slow+=.35*(Open-Slow);double In=Pm+Diff*Slow;L.put(clamp(Dc(In),-4,4));X[i]=float(In-Back*.4);}return X;}

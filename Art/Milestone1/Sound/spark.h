// Electricity. A discharge is never one click: a leader feels its way, forks, then the stroke lands. Each fork has its own tiny crack.
#pragma once
#include "matter.h"

inline void stroke(Buf& X,double At,double G,double Us){int O=N(At);double T=Us*1e-6;for(int i=0;O+i<int(X.size());i++){double x=i/SR/T;if(x>9)break;if(O+i>=0)X[O+i]+=float(G*(1-x)*std::exp(-x));}} // a very small explosion
inline void discharge(Rng& C,Buf& X,double At,double G){
    int Forks=2+int(G*16*C.u(.5,1.2));for(int i=0;i<Forks;i++){double Left=double(Forks-i)/Forks,T=At-C.power(.00004,.0042,1.35)*Left;stroke(X,T,G*C.power(.04,.5,1.6)*C.sign(),C.u(9,38));}
    stroke(X,At,G,C.u(26,60)+G*70);stroke(X,At+C.u(.0004,.0012),G*C.u(.2,.5),C.u(40,150));for(int i=0;i<Forks/2;i++)stroke(X,At+C.power(.0002,.011,1.5),G*C.power(.02,.3,1.5)*C.sign(),C.u(10,45));}
// Rate(t) strokes a second. Mains gathers them on the peaks of a 100 Hz supply, the way a real arc strikes again every half cycle.
template<class Rate> Buf arcs(Rng& C,double Seconds,Rate PerSecond,double Mains=.7,double Steep=1.75,double Least=.03){
    Buf X(N(Seconds));double T=0;while(true){double R=std::max(1.5,double(PerSecond(T)));T+=C.power(.12/R,9/R,1.45);if(T>=Seconds)break;if(PerSecond(T)<=1.5)continue;double At=T;if(C.u()<Mains){double Half=std::floor(T*100)+.5;At=(Half+C.g()*.09)/100;}if(At>.0045||C.u()<.5)discharge(C,X,std::max(.0002,At),C.power(Least,1,Steep));}
    return X;}
// The hum of the thing: two supplies, 100 and 120 Hz, that never agree, bent until they buzz.
inline Buf hum(Rng& C,double Seconds,double Bite=2.2,double Second=.5,double Base=100,bool Round=false){
    double P[24],A[12];for(double& p:P)p=C.u(0,TAU);for(int k=0;k<12;k++)A[k]=std::pow(k+1,-.9)*(k%2?1:.7);Buf D=wander(C,Seconds,7);const double Wide=Round?0:.12;auto Wave=[&](double T){double S=0;for(int k=0;k<12;k++){S+=A[k]*std::sin(TAU*Base*(k+1)*T+P[k]);if(Second>0)S+=Second*A[k]*std::sin(TAU*Base*1.2*(k+1)*T+P[k+12]);}return S;};
    const int One=N(5/Base);Buf X(One);for(int i=0;i<One;i++)X[i]=float(Wave(i/SR));return draw(Seconds,[&,i=0](double)mutable{int k=std::min(i,int(D.size())-1);double S=X[size_t(i++)%One];return curve(S*Bite*(1+Wide*D[k])*.5,.35);});} // both supplies repeat every five turns of the slower one
// Ionised air: treble that breathes with the supply.
template<class F> Ste fizz(Rng& C,double Seconds,F Amount,double Low=3800,double High=13000,double Mains=.6){
    Ste X=paint2(C,Seconds,[&](double T,double Hz){return Amount(T)*band(Hz,Low,High,1.3);},.6,.18,256);Buf M=wander(C,Seconds,38);X.draw([&](double T){int i=std::min(int(T*SR),int(M.size())-1);return mix(1,1.7*std::pow(std::fabs(std::sin(TAU*50*T)),3),Mains)*std::exp(.5*M[i]);});return X;}

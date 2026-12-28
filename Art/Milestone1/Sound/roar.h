// A real shot, whole. What makes a bang a gunshot is not its first fifty milliseconds but the half second of torn air and answering land behind
// it. A microphone beside the gun has that thirty decibels down; an ear, and every big game, has it right behind the crack. Here each band of the
// recording is lifted or held until its level falls the way it should. Nothing is made up: all of it is the recording's own noise.
#pragma once
#include "source.h"

using Line=std::vector<std::array<double,2>>;                 // ms after the shot, dB under the band's own top
struct Course{Line Low,Body,Mid,High,Air;};                   // up to 140, 600, 2500, 7000 Hz, and above
inline double along(const Line& L,double Ms){if(Ms<=L[0][0])return L[0][1];for(size_t i=1;i<L.size();i++)if(Ms<L[i][0])return mix(L[i-1][1],L[i][1],(Ms-L[i-1][0])/(L[i][0]-L[i-1][0]));return L.back()[1];}
inline void both(Buf& X,Bq F){run(X,F);std::reverse(X.begin(),X.end());run(X,F);std::reverse(X.begin(),X.end());} // there and back: nothing moves in time
inline std::array<Buf,5> split(const Buf& X){std::array<Buf,5> B;Buf Rest=X;const double Cut[4]={140,600,2500,7000};for(int i=0;i<4;i++){B[i]=Rest;both(B[i],Bq::lp(Cut[i]));for(size_t k=0;k<Rest.size();k++)Rest[k]-=B[i][k];}B[4]=Rest;return B;} // the parts add up to the whole again
inline Buf smooth(const Buf& X,int W){int C=int(X.size());Buf Y(C);W=std::max(1,W);std::vector<double> S(C+1,0.);for(int p=0;p<2;p++){const Buf& From=p?Y:X;for(int i=0;i<C;i++)S[i+1]=S[i]+From[i];Buf Z(C);for(int i=0;i<C;i++){int A=std::max(0,i-W),B=std::min(C,i+W+1);Z[i]=float((S[B]-S[A])/(B-A));}Y=std::move(Z);}return Y;}
inline Buf decibels(const Buf& X,const Buf& Y,double Ms){Buf E(X.size());for(size_t i=0;i<X.size();i++)E[i]=X[i]*X[i]+Y[i]*Y[i];E=smooth(E,N(Ms*.0005));for(float& V:E)V=float(10*std::log10(V+1e-13));return E;}
// Long stretches the whole fall. Tone: dB per band. Lift: the most a quiet stretch may be raised.
inline Ste roar(const Ste& X,const Course& C,double Long=1,std::array<double,5> Tone={},double Lift=34){
    const int At=N(shelf::Lead),n=X.n();auto L=split(X.L),R=split(X.R);Ste O(n);const Line* Way[5]={&C.Low,&C.Body,&C.Mid,&C.High,&C.Air};const double Win[5]={18,9,5,3,2};
    for(int b=0;b<5;b++){Buf E=decibels(L[b],R[b],Win[b]);float Top=-200;for(int i=At;i<At+N(.03)&&i<n;i++)Top=std::max(Top,E[i]);
        for(int i=0;i<n;i++){double Ms=(i-At)*1000./SR,G=clamp(along(*Way[b],Ms/Long)+Top-E[i],-24,Lift);E[i]=float(Ms<-1.5?std::min(0.,G):G);}E=smooth(E,N(.0007));
        for(int i=0;i<n;i++){float G=float(dB(E[i]+Tone[b]));O.L[i]+=L[b][i]*G;O.R[i]+=R[b][i]*G;}}
    return O;}
// The same, but the gun says how loud each of its bands is and how each of them goes. The recording gives the grain and nothing else: pressed into one
// shape, eleven guns are one gun (scratchpad figure: two of them differed by 6 dB, two shots of the same one already by 4).
inline Ste mould(const Ste& X,const Course& C,const std::array<double,5>& Top,double Long,double Lift=40){
    constexpr double Loose=.3;                                       // so much of its own fall the recording keeps: what is quite even is no shot any more
    const int At=N(shelf::Lead),n=X.n();auto L=split(X.L),R=split(X.R);Ste O(n);const Line* Way[5]={&C.Low,&C.Body,&C.Mid,&C.High,&C.Air};const double Win[5]={16,8,4,2.4,1.6};
    for(int b=0;b<5;b++){Buf E=decibels(L[b],R[b],Win[b]);float Most=-200;for(int i=At;i<At+N(.03)&&i<n;i++)Most=std::max(Most,E[i]);
        for(int i=0;i<n;i++){const double Ms=(i-At)*1000./SR,Want=Top[b]+mix(along(*Way[b],std::max(0.,Ms/Long)),double(E[i]-Most),Loose),G=clamp(Want-E[i],Top[b]-Most-26,Top[b]-Most+Lift);E[i]=float(Ms<-1.2?std::min(Top[b]-Most,G):G);}E=smooth(E,N(.0006));
        for(int i=0;i<n;i++){float G=float(dB(E[i]));O.L[i]+=L[b][i]*G;O.R[i]+=R[b][i]*G;}}
    return O;}
inline void drive(Ste& X,double Hard){double T=X.peak(),K=1/std::tanh(Hard);if(T<=0)return;for(auto* B:{&X.L,&X.R})for(float& S:*B)S=float(std::tanh(S/T*Hard)*K);} // pressed against the ceiling: loud without being tall
inline void closer(Ste& X,double Width){for(int i=0;i<X.n();i++){float M=.5f*(X.L[i]+X.R[i]),S=.5f*(X.L[i]-X.R[i])*float(Width);X.L[i]=M+S;X.R[i]=M-S;}}

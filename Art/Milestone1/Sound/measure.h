// What the ear cannot tell us here, numbers must. All readings are taken on the finished 48 kHz audio.
#pragma once
#include "sound.h"

struct Reading{
    double Seconds=0,Peak=-200,Lufs=-200,Crest=0,Attack=0,Drop20=0,Drop40=0,Centroid=0,Dc=0,Start=0,Corr=1,CorrMin=1,Seam=0;
    std::array<double,10> Oct{};   // 31.5 Hz to 16 kHz, dB, loudest octave = 0
};
struct Ear{ // K weighting for loudness
    Bq S=Bq::make(1.53512485958697,-2.69169618940638,1.19839281085285,1,-1.69065929318241,.73248077421585),H=Bq::make(1,-2,1,1,-1.99004745483398,.99007225036621);
    double operator()(double X){return H(S(X));}
};
inline double loudness(const Buf& L,const Buf& R,int Window=19200){ // momentary maximum, LUFS
    int C=int(L.size());Ear A,B;std::vector<double> Sum(C+1,0.);for(int i=0;i<C;i++){double X=A(L[i]),Y=B(R[i]);Sum[i+1]=Sum[i]+X*X+Y*Y;}
    double Top=0;for(int i=0;i<=C;i+=240)Top=std::max(Top,Sum[std::min(C,i+Window)]-Sum[i]);if(C<Window)Top=std::max(Top,Sum[C]);
    return Top>0?-.691+10*std::log10(Top/Window):-200;}
inline std::vector<double> envelope(const Buf& L,const Buf& R,int Window,int Hop){
    std::vector<double> E;int C=int(L.size());std::vector<double> Sum(C+1,0.);for(int i=0;i<C;i++)Sum[i+1]=Sum[i]+.5*(double(L[i])*L[i]+double(R[i])*R[i]);
    for(int i=0;i<C;i+=Hop){int A=std::max(0,i-Window/2),B=std::min(C,i+Window/2+1);E.push_back(std::sqrt((Sum[B]-Sum[A])/(B-A)));}return E;}
inline std::array<double,10> octaves(const Buf& L,const Buf& R,int From,int To,bool Absolute=false){
    To=std::min(To,int(L.size()));From=std::min(From,std::max(0,To-1));int C=std::max(1,To-From),S=Fft::fit(std::max(C,4096));Buf A(S),B(S);for(int i=0;i<C;i++){A[i]=L[From+i];B[i]=R[From+i];}
    Fft::of(S).run(A.data(),B.data());std::array<double,10> O{};
    for(int i=1;i<S/2;i++){double F=i*48000./S;int K=int(std::floor(std::log2(F/31.5)+.5));if(K<0||K>9)continue;double P=(double(A[i])*A[i]+double(B[i])*B[i]+double(A[S-i])*A[S-i]+double(B[S-i])*B[S-i]);O[K]+=P;}
    double Top=0;for(double X:O)Top=std::max(Top,X);for(double& X:O)X=10*std::log10(std::max(X/(Absolute?double(S)*C*2:std::max(Top,1e-30)),1e-12));return O;}
inline double centroid(const Buf& L,const Buf& R){
    int C=int(L.size()),S=Fft::fit(std::max(C,4096));Buf A(S),B(S);std::copy(L.begin(),L.end(),A.begin());std::copy(R.begin(),R.end(),B.begin());Fft::of(S).run(A.data(),B.data());
    double P=0,Q=0;for(int i=1;i<S/2;i++){double W=double(A[i])*A[i]+double(B[i])*B[i]+double(A[S-i])*A[S-i]+double(B[S-i])*B[S-i],F=i*48000./S;P+=W;Q+=W*F;}return P>0?Q/P:0;}
inline double together(const Buf& L,const Buf& R,int A,int B){double X=0,Y=0,Z=0;for(int i=A;i<B;i++){X+=double(L[i])*R[i];Y+=double(L[i])*L[i];Z+=double(R[i])*R[i];}return X/std::sqrt(std::max(Y*Z,1e-24));}
// A click is a corner in the wave: how sharp the corner at the join is, against the sharpest one the loop has anyway.
inline double seam(const Buf& X){
    int C=int(X.size());auto At=[&](int i){return double(X[(i%C+C)%C]);};auto Corner=[&](int i){return std::fabs(At(i-1)*3-At(i-2)*3+At(i-3)-At(i));};
    double Join=0,Usual=1e-7;for(int i=-3;i<=4;i++)Join=std::max(Join,Corner(i));std::vector<double> All;for(int i=48;i<C-48;i++)All.push_back(Corner(i));
    if(!All.empty()){size_t K=size_t(All.size()*.999);std::nth_element(All.begin(),All.begin()+K,All.end());Usual=std::max(Usual,All[K]);}return Join/(Usual+2./32768);}
inline Reading measure(const Buf& L,const Buf& R,bool Loop=false){
    Reading Z;int C=int(L.size());if(!C)return Z;Z.Seconds=C/48000.;double Top=0,Mean=0;int At=0;
    for(int i=0;i<C;i++){double P=std::max(std::fabs(L[i]),std::fabs(R[i]));if(P>Top){Top=P;At=i;}Mean+=L[i]+R[i];}
    Z.Peak=toDb(Top);Z.Dc=std::fabs(Mean/(2.*C));Z.Lufs=loudness(L,R);
    double Quiet=std::max(Top*dB(-50),dB(-72));int First=0;while(First<C&&std::max(std::fabs(L[First]),std::fabs(R[First]))<Quiet)First++;Z.Start=First/48.;
    auto Fast=envelope(L,R,24,6),Slow=envelope(L,R,480,48);
    size_t K=size_t(std::max_element(Fast.begin(),Fast.end())-Fast.begin()),J=K;while(J>0&&Fast[J]>Fast[K]*.1)J--;size_t I=J;while(I<K&&Fast[I]<Fast[K]*.9)I++;Z.Attack=(I-J)*.125;
    size_t M=size_t(std::max_element(Slow.begin(),Slow.end())-Slow.begin());auto Down=[&](double D){size_t E=Slow.size()-1;while(E>M&&Slow[E]<Slow[M]*dB(-D))E--;return double(E-M);};Z.Drop20=Down(20);Z.Drop40=Down(40);
    int End=std::min(C,int((M+Z.Drop40+1)*48));Z.Crest=Z.Peak-toDb(std::sqrt((std::pow(rms(L,0,End),2)+std::pow(rms(R,0,End),2))/2));
    Z.Centroid=centroid(L,R);Z.Oct=octaves(L,R,0,C);Z.Corr=together(L,R,0,C);double Loud=*std::max_element(Slow.begin(),Slow.end());
    for(int i=0;i+2400<=C;i+=1200){double E=std::sqrt((std::pow(rms(L,i,i+2400),2)+std::pow(rms(R,i,i+2400),2))/2);if(E>Loud*dB(-36))Z.CorrMin=std::min(Z.CorrMin,together(L,R,i,i+2400));}
    if(Loop)Z.Seam=std::max(seam(L),seam(R));(void)At;return Z;}
// Two takes heard side by side: mean difference in dB over 26 bands and 12 ms steps, where either of them is audible.
inline std::vector<float> portrait(const Buf& L,const Buf& R){
    std::vector<float> P;const Fft& F=Fft::of(1024);int C=int(L.size());Buf A(1024),B(1024);
    for(int O=0;O<C;O+=576){for(int i=0;i<1024;i++){float W=float(.5-.5*std::cos(TAU*i/1024));A[i]=O+i<C?(L[O+i]+R[O+i])*W*.5f:0;B[i]=0;}F.run(A.data(),B.data());
        for(int b=0;b<26;b++){double Lo=60*std::pow(300.,b/26.),Hi=60*std::pow(300.,(b+1)/26.);int X=std::max(1,int(Lo/46.875)),Y=std::max(X+1,int(Hi/46.875));double S=0;for(int i=X;i<Y&&i<512;i++)S+=double(A[i])*A[i]+double(B[i])*B[i];P.push_back(float(10*std::log10(S/(Y-X)+1e-12)));}}
    return P;}
inline double apart(const std::vector<float>& A,const std::vector<float>& B){
    float Top=-200;for(float X:A)Top=std::max(Top,X);for(float X:B)Top=std::max(Top,X);float Floor=Top-60;double S=0;int K=0;size_t C=std::max(A.size(),B.size());
    for(size_t i=0;i<C;i++){float X=i<A.size()?std::max(A[i],Floor):Floor,Y=i<B.size()?std::max(B[i],Floor):Floor;if(X<=Floor&&Y<=Floor)continue;S+=std::fabs(X-Y);K++;}return K?S/K:0;}
inline double alike(const Buf& A,const Buf& B){ // best match of the waves at any offset, 1 = the same
    int S=Fft::fit(int(std::max(A.size(),B.size()))*2);Buf X(S),Y(S),U(S),V(S);std::copy(A.begin(),A.end(),X.begin());std::copy(B.begin(),B.end(),U.begin());const Fft& F=Fft::of(S);F.run(X.data(),Y.data());F.run(U.data(),V.data());
    for(int i=0;i<S;i++){float Re=X[i]*U[i]+Y[i]*V[i],Im=Y[i]*U[i]-X[i]*V[i];X[i]=Re;Y[i]=Im;}F.run(X.data(),Y.data(),true);double Top=0;for(float Z:X)Top=std::max(Top,double(Z));
    double P=0,Q=0;for(float Z:A)P+=double(Z)*Z;for(float Z:B)Q+=double(Z)*Z;return Top/std::sqrt(std::max(P*Q,1e-24));}
inline Buf half(const Buf& X,bool Round=false,double Edge=22000){ // 96 to 48 kHz; Round treats the take as a loop
    static const std::vector<float> H=[&]{std::vector<float> K(127);double S=0;for(int i=0;i<127;i++){double T=i-63,W=.42+.5*std::cos(PI*T/64)+.08*std::cos(TAU*T/64),F=2*Edge/SR;K[i]=float((T==0?F:std::sin(PI*F*T)/(PI*T))*W);S+=K[i];}for(float& V:K)V/=float(S);return K;}();
    int C=int(X.size()),M=C/2;Buf Y(M);
    for(int i=0;i<M;i++){int O=2*i-63;float S=0;if(O>=0&&O+127<=C){const float* P=&X[O];for(int k=0;k<127;k++)S+=P[k]*H[k];}else for(int k=0;k<127;k++){int j=O+k;if(Round)j=(j%C+C)%C;if(j>=0&&j<C)S+=X[j]*H[k];}Y[i]=S;}return Y;}

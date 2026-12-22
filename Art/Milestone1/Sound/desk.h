// The mixing desk: shaping, saturation, compression in bands, limiting, and settling a take at its level.
#pragma once
#include "measure.h"

inline void limit(Ste& X,double Ceiling,double Look=.0012,double Release=.07){ // looks ahead, never passes the ceiling
    int C=X.n(),W=std::max(1,N(Look));std::vector<float> G(C),M(C);for(int i=0;i<C;i++){float P=std::max(std::fabs(X.L[i]),std::fabs(X.R[i]));G[i]=P>Ceiling?float(Ceiling/P):1.f;}
    std::vector<int> Q(C+1);int H=0,T=0;for(int i=C-1;i>=0;i--){while(T>H&&G[Q[T-1]]>=G[i])T--;Q[T++]=i;while(Q[H]>i+W)H++;M[i]=G[Q[H]];}
    float R=float(1-std::exp(-1/(Release*SR))),S=C?M[0]:1;for(int i=0;i<C;i++){S=std::min(M[i],S+(1-S)*R);G[i]=S;}
    double Sum=double(G.empty()?1:G[0])*(W+1);for(int i=0;i<C;i++){Sum+=G[i]-(i>W?G[i-W-1]:G[0]);float K=float(Sum/(W+1));X.L[i]*=K;X.R[i]*=K;}}
inline void warm(Buf& X,double Drive,double Bias=.12){double T=0;Pole D(18);for(float& S:X){double Y=curve(S*Drive,Bias);T=D(Y);S=float(Y-T);}scale(X,1/std::max(.2,std::tanh(Drive)));}
inline void warm(Ste& X,double Drive,double Bias=.12){warm(X.L,Drive,Bias);warm(X.R,Drive,Bias);}
inline void punch(Buf& X,double Front,double Rest,double Fast=.0012,double Slow=.03){ // lift or press the attack and what follows it
    double A=0,B=0,Fa=std::exp(-1/(Fast*SR)),Sa=std::exp(-1/(Slow*SR)),Re=std::exp(-1/(.12*SR));for(float& S:X){double P=std::fabs(S);A=P>A?P+(A-P)*Fa:P+(A-P)*Re;B=P>B?P+(B-P)*Sa:P+(B-P)*Re;double K=(A+1e-6)/(B+1e-6);S*=float(clamp(K>1?std::pow(K,Front):std::pow(K,-Rest),.2,4));}}
inline void even(Buf& X,double Amount,double Ms){ // pulls loud and quiet stretches together
    double E=0,K=std::exp(-1/(Ms*1e-3*SR)),P=peak(X);if(P<=0)return;std::vector<float> G(X.size());for(size_t i=0;i<X.size();i++){E=std::max(double(std::fabs(X[i])),E*K);G[i]=float(E);}E=0;for(size_t i=X.size();i-->0;){E=std::max(double(G[i]),E*K);X[i]*=float(std::pow(E/P+.015,-Amount));}}
inline void squeeze(Ste& X,double Threshold,double Ratio,double Attack,double Release,double Makeup){
    double E=0,Up=std::exp(-1/(Attack*SR)),Dn=std::exp(-1/(Release*SR)),T=dB(Threshold),M=dB(Makeup);for(int i=0;i<X.n();i++){double P=std::max(std::fabs(X.L[i]),std::fabs(X.R[i]));E=P+(E-P)*(P>E?Up:Dn);float G=float((E>T?std::pow(E/T,1/Ratio-1):1)*M);X.L[i]*=G;X.R[i]*=G;}}
inline void bands(Ste& X,double Low,double High,std::array<double,3> Press,std::array<double,3> Gain){ // three bands, each pressed by its own ratio
    Ste B[3]={X,X,X};for(int p=0;p<2;p++){B[0].eq({Bq::lp(Low)});B[1].eq({Bq::hp(Low),Bq::lp(High)});B[2].eq({Bq::hp(High)});}
    double Fast[3]={.012,.004,.0015},Slow[3]={.16,.09,.05};for(int b=0;b<3;b++)squeeze(B[b],-18,Press[b],Fast[b],Slow[b],Gain[b]);
    for(int i=0;i<X.n();i++){X.L[i]=B[0].L[i]+B[1].L[i]+B[2].L[i];X.R[i]=B[0].R[i]+B[1].R[i]+B[2].R[i];}}
inline void narrow(Ste& X,double Most=.62,bool Round=false){ // the sides never outgrow the middle, so the two ears never pull against each other; once slowly for the tails, once fast for what follows a click
    int C=X.n();std::vector<float> G(C);for(double Window:{.02,.004}){int W=N(Window);double M=0,S=0,K=std::exp(-1./W);for(int p=0;p<(Round?2:1);p++)for(int i=0;i<C;i++){double A=X.L[i]+X.R[i],B=X.L[i]-X.R[i];M=A*A+(M-A*A)*K;S=B*B+(S-B*B)*K;G[i]=S>M*Most*Most?float(std::sqrt(M*Most*Most/S)):1.f;}
        for(int i=0;i<C;i++){int j=std::min(C-1,i+W/2);if(Round)j=(i+W/2)%C;float A=.5f*(X.L[i]+X.R[i]),B=.5f*(X.L[i]-X.R[i])*std::min(G[i],G[j]);X.L[i]=A+B;X.R[i]=A-B;}}}
struct Final{Buf L,R;};
inline Final down(const Ste& X,bool Round){return {half(X.L,Round),half(X.R,Round)};}
// Push a take into the ceiling until it is as loud as asked, no further than the drive allows.
inline Ste settle(const Ste& X,double Peak,double Lufs,double Most=24){
    double Top=X.peak();if(Top<=0)return X;double Lo=0,Hi=Most;Ste Best;auto Try=[&](double Drive){Ste Y=X;Y.gain(dB(Drive)/Top);for(auto* C:{&Y.L,&Y.R})for(float& S:*C){float A=std::fabs(S);if(A>.7f)S=std::copysign(.7f+.3f*std::tanh((A-.7f)/.3f),S);}limit(Y,dB(Peak));Final F=down(Y,false);Best=std::move(Y);return loudness(F.L,F.R);};
    if(Try(0)>=Lufs)return Best;if(Try(Hi)<=Lufs)return Best;for(int i=0;i<7;i++){double Mid=(Lo+Hi)/2;(Try(Mid)<Lufs?Lo:Hi)=Mid;}Try((Lo+Hi)/2);return Best;}

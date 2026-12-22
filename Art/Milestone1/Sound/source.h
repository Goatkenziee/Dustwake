// Recorded layers. WAV files in Saved/Sound/source/<Group>/<Layer>/ take the place of the made layer of that name.
// <Group> is a take group such as CinderShot, or just the gun, Cinder, for all of its groups.
#pragma once
#include "measure.h"
#include <atomic>
#include <filesystem>

namespace shelf {
inline std::string Root="Saved/Sound/source";inline std::atomic<int> Used{0};
constexpr double Lead=.0012; // where the transient lies in every stretch taken from the shelf
inline const std::vector<std::string>& files(const std::string& Place){
    static std::map<std::string,std::vector<std::string>> Known;static std::mutex Door;std::lock_guard<std::mutex> Hold(Door);auto It=Known.find(Place);if(It!=Known.end())return It->second;
    std::vector<std::string> F;std::error_code E;for(auto& X:std::filesystem::directory_iterator(Root+"/"+Place,E)){auto S=X.path().extension().string();if(S==".wav"||S==".WAV")F.push_back(X.path().generic_string());}
    std::sort(F.begin(),F.end());return Known[Place]=F;}
inline float read(const Buf& X,double P){ // eight point windowed sinc
    int I=int(std::floor(P));double S=0;for(int k=-3;k<=4;k++){int j=I+k;if(j<0||j>=int(X.size()))continue;double T=P-j,W=std::cos(PI*T/9);S+=X[j]*(std::fabs(T)<1e-9?1:std::sin(PI*T)/(PI*T))*W*W;}return float(S);}
inline int front(const Buf& L,const Buf& R){double Top=std::max(peak(L),peak(R));for(size_t i=0;i<L.size();i++)if(std::max(std::fabs(L[i]),std::fabs(R[i]))>Top*.25)return int(i);return 0;}
// One recording at another speed, its transient at Lead. The takes of a group walk through all files before one comes back. Empty if there is none.
inline Ste take(const std::string& Place,int Index,double Speed,double Seconds,bool Whole=false){ // Whole: a long swell without a transient, from the beginning of the file
    const auto& F=files(Place);Clip W;if(F.empty()||!readWav(F[size_t(Index)*11%F.size()],W)||W.L.empty())return Ste();
    double Step=W.Rate/SR*Speed;int From=Whole?0:front(W.L,W.R),To=Whole?0:N(Lead);Ste Out(Seconds);if(Step>1.02)for(Buf* X:{&W.L,&W.R})for(int p=0;p<2;p++)run(*X,Bq::lp(.46*W.Rate/Step,.7,W.Rate));
    for(int i=0;i<Out.n();i++){double P=From+(i-To)*Step;Out.L[i]=read(W.L,P);Out.R[i]=read(W.R,P);}Used++;return Out;}
}
// Transient on transient, same length, same loudness, same band as the made layer; each take differs in pitch and tone.
inline Ste layer(const std::string& Gun,const std::string& Kind,const std::string& Name,int Take,Rng& C,Ste Made,double Low,double High,double Speed=1){
    std::string Place=Gun+Kind+"/"+Name;if(shelf::files(Place).empty())Place=Gun+"/"+Name;double Seconds=Made.n()/SR;Ste Rec=shelf::take(Place,Take,Speed*C.about(1,.012),Seconds);if(!Rec.n())return Made;
    int Move=shelf::front(Made.L,Made.R)-N(shelf::Lead),Count=Made.n();Ste Out(Count);for(int i=0;i<Count;i++){int j=i-Move;if(j>=0&&j<Count){Out.L[i]=Rec.L[j];Out.R[i]=Rec.R[j];}}
    Out.eq({Bq::hp(Low),Bq::lp(High),Bq::bell(C.about(1500,.5),.8,C.u(-1.5,1.5))});int E=N(.004);for(int i=0;i<E&&i<Count;i++){float G=float(i)/E;Out.L[Count-1-i]*=G;Out.R[Count-1-i]*=G;}
    auto Loud=[](const Ste& X){return loudness(half(X.L),half(X.R));};double A=Loud(Made),B=Loud(Out);if(B>-150)Out.gain(dB(A-B));return Out;}
inline Buf layer(const std::string& Gun,const std::string& Kind,const std::string& Name,int Take,Rng& C,const Buf& Made,double Low,double High,double Speed=1){Ste X=layer(Gun,Kind,Name,Take,C,Ste(Made,Made),Low,High,Speed);return Take&1?X.R:X.L;} // one microphone, so the middle stays solid

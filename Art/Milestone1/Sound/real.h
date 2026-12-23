// Real contacts inside the made sounds. shelf.py cuts them out of free recordings into Saved/Sound/source; here is how they get into a take.
// The recording leads: it has the dirt no model has. The model below it gives weight, and keeps two shots of the same recording apart.
#pragma once
#include "bank.h"
#include "source.h"
#include "matter.h"

namespace real {
inline bool have(const char* Place){return !shelf::files(Place).empty();}
inline Ste one(Rng& C,const char* Place,int Index,double Lo,double Hi,double Seconds,double Low=40){ // one contact, its hardest moment at shelf::Lead. Nothing if there are no recordings.
    if(!have(Place))return Ste();Ste X=shelf::take(Place,Index,C.u(Lo,Hi),Seconds);if(!X.n())return X;X.eq({Bq::hp(Low),Bq::bell(C.about(1700,.4),.8,C.u(-2,2))});
    int E=N(.006);for(int i=0;i<E&&i<X.n();i++){float G=float(i)/E;X.L[X.n()-1-i]*=G;X.R[X.n()-1-i]*=G;}return level(X,1);}
inline void wrap(Ste& O,const Ste& X,double At,double Gain,double Pan=0){double A=(clamp(Pan,-1,1)+1)*PI/4;float GL=float(Gain*std::cos(A)*1.41421),GR=float(Gain*std::sin(A)*1.41421);const int K=O.n();for(int i=0,j=N(At)%K;i<X.n();i++,j=j+1==K?0:j+1){O.L[j]+=X.L[i]*GL;O.R[j]+=X.R[i]*GR;}} // into a loop: over the end and in again at the front
struct Layer{const char* Place;double Gain,Lo=.95,Hi=1.06,After=0,Low=40;int Only=-1;}; // Only: this layer belongs to one take of the group
// Lays recordings over a group that has been written down already. Made: how much of the model stays. After: seconds behind the model's own transient.
inline void lay(Bank& B,const char* Name,double Made,std::vector<Layer> Real,int Count=0){
    for(Group& G:B.G)if(G.Name==Name&&!G.Loop){bool Any=false;for(auto& R:Real)Any|=have(R.Place);if(!Any)return;if(Count)G.Count=Count;auto Old=G.Make;
        G.Make=[=](Rng& C,int i){Ste O=level(Old(C,i),Made);double At=std::max(0.,shelf::front(O.L,O.R)/SR-shelf::Lead),Seconds=O.n()/SR;
            for(auto& R:Real){if(R.Only>=0&&R.Only!=i)continue;double T=At+R.After;if(Seconds-T>.03)O.add(one(C,R.Place,i,R.Lo,R.Hi,Seconds-T,R.Low),T,R.Gain,C.u(-.12,.12));}return O;};}}
// A long recording under a loop: a stretch of it, folded into itself so that nobody hears where it begins again.
inline void lend(Bank& B,const char* Name,double Made,const char* Place,double Gain,double Lo=.96,double Hi=1.03,double Fold=.6){
    for(Group& G:B.G)if(G.Name==Name&&G.Loop&&have(Place)){auto Old=G.Make;std::string At=Place;G.Make=[=](Rng& C,int i){Ste O=level(Old(C,i),Made);double S=O.n()/SR;Ste X=shelf::take(At,i,C.u(Lo,Hi),S+Fold+.05,true);if(!X.n())return O;
        for(Buf* Y:{&X.L,&X.R})run(*Y,Bq::hp(34));X=level(loopOf(X,S,Fold),1);for(int k=0;k<O.n()&&k<X.n();k++){O.L[k]+=X.L[k]*float(Gain);O.R[k]+=X.R[k]*float(Gain);}return O;};}}
// Many of them, one after the other, so many a second. In a loop whatever rings over the end comes in again at the front.
template<class Rate,class Loud> Ste pour(Rng& C,const char* Place,double Seconds,Rate Many,Loud G,double Lo,double Hi,double Long,bool Loop=false,double Wide=.4,double Low=60){
    Ste O(Seconds);if(!have(Place))return O;const int K=int(shelf::files(Place).size()),Count=O.n();double T=C.u(0,.012);
    while(T<Seconds){double R=Many(T);if(R<1){T+=.004;continue;}double A=G(T)*C.power(.22,1,1.25);if(A>.004){Ste X=one(C,Place,C.pick(K),Lo,Hi,Long,Low);X.draw([&](double t){return 1-ease(t,Long*.45,Long);});double P=(C.u(-Wide,Wide)+1)*PI/4;float GL=float(A*std::cos(P)*1.41421),GR=float(A*std::sin(P)*1.41421);
            for(int i=0,j=N(T);i<X.n();i++,j++){if(j>=Count){if(!Loop)break;j-=Count;}O.L[j]+=X.L[i]*GL;O.R[j]+=X.R[i]*GR;}}T+=C.about(1/R,.28);}
    return level(O,1);}
}

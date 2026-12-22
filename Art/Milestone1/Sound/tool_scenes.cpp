// PROGRAM=scenes ./build.sh [name]   mixes finished takes the way the game would and draws what comes out
#include "draw.h"
#include "source.h"
#include "tune.h"
#include <windows.h>
#undef far
#undef near

struct Scene{
    std::string Name;Buf L,R;Scene(std::string Title,double Seconds):Name(std::move(Title)),L(size_t(Seconds*48000)),R(L.size()){}
    // Speed may change while it plays; a loop runs for Hold seconds, everything else once
    Scene& play(const std::string& Take,double At,double Db=0,double Pan=0,Shape Speed=nullptr,double Hold=0,Shape Loud=nullptr){
        Clip W;if(!readWav("Saved/Sound/wav/"+Take+".wav",W)){std::printf("missing %s\n",Take.c_str());return *this;}int C=int(W.L.size());double P=0,A=(clamp(Pan,-1,1)+1)*PI/4,GL=dB(Db)*std::cos(A)*1.41421,GR=dB(Db)*std::sin(A)*1.41421;
        for(int i=0,O=int(At*48000);O+i<int(L.size());i++){double T=i/48000.;if(Hold>0?T>=Hold:P>=C-2)break;if(P>=C)P-=C;int I=int(P);double F=P-I,E=(Loud?Loud(T):1)*(Hold>0?std::min({1.,T/.012,(Hold-T)/.04}):1);auto Get=[&](const Buf& B){auto V=[&](int k){int j=I+k;return Hold>0?double(B[(j%C+C)%C]):j>=0&&j<C?double(B[j]):0.;};double a=V(-1),b=V(0),c=V(1),d=V(2);return b+.5*F*(c-a+F*(2*a-5*b+4*c-d+F*(3*(b-c)+d-a)));};
            L[O+i]+=float(Get(W.L)*GL*E);R[O+i]+=float(Get(W.R)*GR*E);P+=Speed?Speed(T):1;}return *this;}
    Tile2 finish(){for(auto* C:{&L,&R})for(float& S:*C){float A=std::fabs(S);if(A>.82f)S=std::copysign(.82f+.18f*std::tanh((A-.82f)/.18f),S);} // the game's own soft ceiling
        std::vector<int16_t> P(L.size()*2);for(size_t i=0;i<L.size();i++){P[2*i]=int16_t(clamp(L[i]*32767,-32767,32767));P[2*i+1]=int16_t(clamp(R[i]*32767,-32767,32767));}writeWav("Saved/Sound/scenes/"+Name+".wav",P);Reading Z=measure(L,R);char S[160];std::snprintf(S,160,"%.1f dB  %.1f LUFS  crest %.0f  cen %.0f  cor %.2f",Z.Peak,Z.Lufs,Z.Crest,Z.Centroid,Z.Corr);std::printf("%-14s %5.1f s  %s\n",Name.c_str(),Z.Seconds,S);return {Name,S,L,R,Z.Seconds};}
};
int main(int Args,char** Arg){
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);std::filesystem::create_directories("Saved/Sound/scenes");std::string Want=Args>1?Arg[1]:"";std::vector<Tile2> T;auto Do=[&](const char* Name,double Seconds,auto Fill){if(!Want.empty()&&Want!=Name)return;Scene S(Name,Seconds);Fill(S);T.push_back(S.finish());};
    auto n=[](const char* G,int i){return std::string(G)+"_"+std::to_string(i);};
    Do("scream",4,[&](Scene& S){for(int i=0;i<6;i++)S.play(n("VielleString",i),0,-3,0,[](double){return 2.;},4);});
    Do("vielle",17,[&](Scene& S){double At=.2;const double Quarter=.40;S.play("VielleDrone_0",0,-2,0,nullptr,6.35);int k=0;for(const Beat& B:Tune){if(k++>=11)break;S.play(n("VielleNote",B.Note),At,-2);At+=B.Length*Quarter;}
        S.play("VielleStop_0",At,-2);S.play("VielleHum_0",1.4,-6,.1);double Q=At+3.1;S.play("VielleCreak_1",Q-1.2,-4,.2);S.play("VielleRise_0",Q,0);double R=Q+1.28;for(int i=0;i<6;i++)S.play(n("VielleString",i),R,-3,0,[](double T){return 2.02-.06*std::sin(T*3.1);},i<2?1.6:2.6+.1*i,[](double T){return ease(T,-.05,.05);});
        for(int i=0;i<5;i++)S.play(n("VielleGallop",i%4),R+.1+i*.36,-3+i*.8,.3-.1*i);S.play("VielleSpit_1",R+1.0,0);S.play("VielleSnap_0",R+1.6,0,-.2);S.play("VielleSnap_1",R+1.62,-2,.2);S.play("VielleJam_0",R+2.5,0);});
    if(!T.empty())sheet("Saved/Sound/work/scenes",T,Want.empty()?2:1,Want.empty()?640:1200,70,Want.empty()?230:420);}

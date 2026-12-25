// The letters. A machine with a cloth ribbon that somebody types on who cannot speak, the sheet itself, a tape with an old man's breath on it,
// and the organ in the chapel, which has not had wind for years. The typewriter and the paper are recordings (shelf.py, Type/...).
#include "bank.h"
#include "real.h"
#include "desk.h"
#include "touch.h"
#include "tune.h"
#include "voice.h"

namespace {
using real::one;
double at(const Buf& X,double T){return X[std::min(int(T*SR),int(X.size())-1)];}
// One pipe. A sheet of air leaves the slot, hits the lip and has to find its note: first the mouth hisses, then the octave speaks, then the pipe itself.
// Reed: a tongue of brass under a narrow cone, all its harmonics and a little late. Wind(t) is what the bellows still give.
template<class W> Ste pipe(Rng& C,double Hz,double From,double To,double L,W Wind,int Kind,double Pan){
    const int K=std::max(1,std::min(Kind==2?22:Kind==1?5:11,int(10500/Hz)));double Ph[22],G[22];for(int k=0;k<K;k++){Ph[k]=C.u(0,TAU);const double n=k+1;
        G[k]=Kind==2?std::pow(n,-.62)*std::exp(-n*Hz/6200):Kind==1?(k%2?.05:1)/std::pow(n,1.9):(k==0?1:k==1?.62:std::pow(n,-1.45))*std::exp(-n*Hz/5200);G[k]*=C.about(1,.18);}
    const double Speak=C.about(Kind==2?.060:14./Hz+.018,.12),Off=C.u(-.0016,.0016);Buf X(N(L)),Drift=wander(C,L,1.3),Tremble=wander(C,L,9),Hiss=paint(C,L,[=](double,double f){return peakAt(f,Hz*2.1,.55)+.5*peakAt(f,Hz*5.2,.7)+.05*band(f,700,5200,1.5);},512);
    double P=0;const double Loud=rms(Hiss)>0?1/rms(Hiss):0;
    for(int i=0;i<int(X.size());i++){const double T=i/SR,In=T-From,Out=T-To;if(In<0)continue;const double Air=Wind(T),Own=ease(In,0,Speak*3)*(1-ease(Out,0,.11));if(Own<=0&&Out>0)break;
        P+=TAU*Hz*(1+Off+.011*(Air-1)+.0011*Drift[i]+.0006*Tremble[i])/SR;double Y=0;
        for(int k=0;k<K;k++){const double Late=k==0?ease(In,Speak*.6,Speak*3.4):k==1?ease(In,0,Speak*1.4)*(1+.9*std::exp(-In/(Speak*1.6))):ease(In,Speak*.4,Speak*2.6);Y+=G[k]*Late*std::sin((k+1)*P+Ph[k]);}
        const double Chiff=Loud*Hiss[i]*(.10*std::exp(-In/(Speak*1.1))*ease(In,0,.004)+(Kind==2?.004:.016));X[i]=float((Y*std::pow(std::max(Air,0.),1.35)+Chiff*Air)*Own);}
    Ste O(L);O.add(level(X,1),0,1,Pan);return O;}
// Leather, a beam and a sigh: somebody treads the bellows of a chest that has holes.
Ste bellows(Rng& C,double L,double When,double Hard){
    Ste O(L);O.add(level(paint(C,L,[=](double T,double Hz){return hump(T-When,.28,.45)*(band(Hz,90,900,1.5)+.18*band(Hz,1300,5200,1.6));},1024),1),0,.55*Hard,-.2);
    Body Beam=bar(C,Wood,1500,90,70,.10,-.45,22);Buf F=slips(C,.5,[](double T){return 26+30*T;},.3,.0012);shape(F,[](double T){return std::sin(PI*clamp(T/.5,0,1));});O.add(level(Beam.ring(F,.9),1),When,.34*Hard,.15);O.add(level(thump(C,58,.7,.05,.004,.6),1),When+.52,.45*Hard);return O;}
// The same sound from a tape that does not run evenly.
template<class F> Buf spool(const Buf& X,double L,F Speed){Buf O(N(L));double P=0;for(int i=0;i<int(O.size());i++){const int I=int(P);if(I+1>=int(X.size()))break;const double T=P-I;O[i]=float(X[I]*(1-T)+X[I+1]*T);P+=Speed(i/SR);}return O;}
Ste paper(Rng& C,int i,double L){Ste O(L);O.add(one(C,"Type/Sheet",i,.92,1.06,L-.05,180),0,1);return O;}
}

void mail(Bank& B){
    const size_t First=B.G.size();
    // A few words on the machine, as fast as a hand that has nothing else to speak with. Whole runs of a recording: a rhythm nobody could make up.
    B.set("TypeRun",6,-17.5,-16,[](Rng& C,int i){Ste X=one(C,"Type/Run",i,.985,1.015,.62,90);X.eq({Bq::bell(2600,1.,2.5)});return level(X,1);});
    // The end of a line: the bell the carriage strikes, and the carriage going home on its rail.
    B.set("TypeBell",1,-19,-17,[](Rng& C,int){Ste O(1.45);Body E;const double R[]={1,2.74,5.18,8.1};for(int k=0;k<4;k++)for(int d=0;d<2;d++)E.add(2380*R[k]*(1+d*.0021),(.95-.2*k)/(1+k*.4),(k?.42/k:1)*C.about(1,.1),d?.1:-.1,C.u(0,TAU));Buf H(N(.004));knock(H,.0002,1,.00006);O.add(level(E.ring(H,1.2),1),0,.85);O.add(one(C,"Type/Bell",0,1.18,1.2,.7,900),0,.24);
        Buf F(N(.55));for(double T=.30;T<.52;T+=.0112*C.about(1,.08))knock(F,T,.6+.4*ease(T,.3,.5),.00009);knock(F,.545,3.2,.0003);Body Rail=bar(C,Steel,310,14,8,.05,-.3,20);O.add(level(Rail.ring(F,.75),1),0,.62,.2);O.add(level(thump(C,130,.5,.02,.002,.5),1),.545,.35);return O;});
    // A sheet is unfolded, and held to the light.
    B.set("Sheet",3,-19,-17,[](Rng& C,int i){return paper(C,i*2-(i==2),.85);});
    // The tape in the quiet room: a key goes down, a motor finds its speed, then hiss, hum, and somebody who takes a breath. He has a voice, but not much of it.
    B.set("TapePlay",1,-15,-14,[](Rng& C,int){const double L=8.8;Ste O(L);Buf K(N(.05));clack(C,K,.0003,1,.0002,3,.006);O.add(level(bar(C,Bone,46,22,9,.03,-.3,16).ring(K,.16),1),0,.8);O.add(bump(C,110,800,.010,.001),.004,.8);
        auto Turn=[](double T){return ease(T,.05,.75);};double P=0,Q=0;Buf W=wander(C,L,5),M=draw(L,[&](double T){P+=TAU*49.6*Turn(T)/SR;Q+=TAU*413*Turn(T)/SR;return Turn(T)*(.7*std::sin(P)+.42*std::sin(2*P+.4)+.24*std::sin(4*P)+.05*std::sin(Q+.5*std::sin(P)));});O.add(level(M,1),0,.10);
        O.add(level(paint(C,L,[=](double T,double Hz){return Turn(T)*(band(Hz,900,7200,1.2)+.12*band(Hz,120,500,1.4));},512),1),0,.085);
        // Words nobody can make out from the other side of the door: his, low and tired, with long gaps.
        struct Beat{double T,L,Hz;const Hollows *A,*B;};static const Beat Say[]={{1.35,.24,108,&Eh,&Ee},{1.62,.20,112,&Ee,&Eh},{1.86,.42,99,&Ee,&Ah},  {3.05,.16,104,&Ah,&Ee},{3.23,.28,110,&Oo,&Oo},{3.55,.22,102,&Ah,&Oh},{3.80,.36,92,&Oh,&Oo},  {4.75,.18,106,&Ah,&Eh},{4.96,.26,111,&Oo,&Ee},{5.26,.24,100,&Eh,&Ah},{5.54,.44,88,&Ah,&Oh},  {6.72,.26,103,&Eh,&Eh},{7.02,.22,98,&Eh,&Mm},{7.28,.62,82,&Oh,&Mm}};
        auto Now=[&](double T)->const Beat*{for(auto& b:Say)if(T>=b.T-.02&&T<b.T+b.L+.05)return &b;return nullptr;};double Hz=104;Singer Old{.42,.16,1.10,.30,.013,.05};
        Buf V=sing(C,Old,L,[&](double T){if(auto* b=Now(T))Hz+=(b->Hz*(1.04-.12*(T-b->T)/b->L)-Hz)*.0016;return Hz;},[&](double T){auto* b=Now(T);if(!b)return 0.;double x=clamp((T-b->T)/b->L,0,1);return std::pow(std::sin(PI*std::pow(x,.75)),.8);},[&](double T){auto* b=Now(T);if(!b)return Mm;return between(*b->A,*b->B,ease(clamp((T-b->T)/b->L,0,1),.2,.9));});
        Buf A=breath(C,L,[](double T){return hump(T-1.02,.12,.16)+.8*hump(T-2.72,.14,.16)+.8*hump(T-4.42,.14,.16)+hump(T-6.30,.20,.20)+.7*hump(T-8.05,.1,.5);},[](double){return Ah;},1.08);V=level(V,1);sum(V,level(A,1),0,.30);
        run(V,Bq::hp(230));run(V,Bq::hp(260));run(V,Bq::bell(1350,1.1,5));run(V,Bq::lp(3300));run(V,Bq::lp(3900));warm(V,2.1,.18);V=level(V,1);O.add(level(spool(V,L,[&](double t){return .02+.98*Turn(t)*(1+.0022*at(W,t)+.0016*std::sin(TAU*1.9*t));}),1),0,.9);
        Buf E(N(.05));clack(C,E,.0003,1,.00016,3,.005);O.add(level(bar(C,Bone,46,22,9,.03,-.3,16).ring(E,.16),1),L-.30,.7);O.draw([=](double t){return 1-ease(t,L-.16,L);});return placed(O,wards(1),.10,.5);});
    // The organ. Two treads, the wind comes up, a pedal that is felt before it is heard, then the nursery's first bars from the reed, and at the end every key that will go down. One pipe is missing: it only breathes.
    B.set("OrganPlay",1,-5,-4,[](Rng& C,int){const double L=12.4,D4=293.66;auto Hz=[=](int Semi){return D4*std::pow(2,Semi/12.);};Buf Sag=wander(C,L,1.1);
        auto Wind=[&](double T){return ease(T,.55,1.5)*(1-.055*ease(T,4.55,4.95)-.02*std::sin(TAU*.62*T))*(1+.018*at(Sag,T))*(1-.80*ease(T,8.4,11.2));};Ste O(L);O.add(bellows(C,L,.05,1),0,.30);O.add(bellows(C,L,1.05,.8),0,.22);O.add(bellows(C,L,3.6,.7),0,.15);
        O.add(pipe(C,Hz(-24),.95,8.7,L,Wind,1,0),0,.62);O.add(pipe(C,Hz(-24)*1.0035,1.1,8.7,L,Wind,0,.1),0,.34);O.add(pipe(C,Hz(-12),1.35,8.65,L,Wind,0,-.3),0,.30);
        // It asks. The tune of the thing upstairs, slower.
        static const int Tune_[]={0,7,3, 5,1};static const double When[]={1.75,2.28,2.81,3.34,4.22,4.62};for(int k=0;k<5;k++){for(int r=0;r<4;r++)O.add(pipe(C,Hz(Tune_[k])*(r==0?1:r==1?2.0015:r==2?3.002:3.998),When[k]+.003*r,When[k+1]+.05,L,Wind,0,r&1?-.3:.25),0,r==0?.36:r==1?.24:r==2?.09:.13);O.add(pipe(C,Hz(Tune_[k])*.9992,When[k],When[k+1]+.04,L,Wind,2,.1),0,.07);}
        // And everything at once: seven keys down, five pipes to a key, each an octave or a fifth above the last. The note that would make it whole has no pipe.
        static const int Chord[]={-12,-5,0,3,7,12,15};static const double Rank[]={1,2.0012,3.0031,3.9985,6.0052},Loud[]={1,.72,.34,.46,.20};int n=0;for(int s:Chord){for(int r=0;r<5;r++)O.add(pipe(C,Hz(s)*Rank[r],4.62+.016*n+.004*r,8.45+C.u(0,.22),L,Wind,0,clamp(-.66+.2*n+(r&1?.18:-.18),-.9,.9)),0,.26*Loud[r]);O.add(pipe(C,Hz(s),4.63+.016*n,8.40+C.u(0,.2),L,Wind,2,.4-.12*n),0,.085);n++;}
        O.add(level(paint(C,L,[=](double T,double f){return ease(T,4.6,4.8)*(1-ease(T,8.2,8.8))*peakAt(f,Hz(10),.3);},512),1),0,.05,.6);
        for(int k=0;k<2;k++)O.add(pipe(C,Hz(-24+(k?7:0))*(k?1.001:.5),4.60,8.75,L,Wind,k?0:1,k?.2:-.1),0,k?.26:.62);
        Buf Pan=draw(L,[&](double T){return .5*std::sin(TAU*36.71*T)*ease(T,4.6,5.2)*(1-ease(T,8.4,9.2));});O.add(level(Pan,1),0,.20);Ste X=level(O,1);return placed(X,stacks(0),.62,2.2);});B.G.back().Late=900;
    for(size_t g=First;g<B.G.size();g++)if(B.G[g].Name=="TypeBell"||B.G[g].Name=="Sheet"){Bank One;One.G.push_back(B.G[g]);walls(One,0,.08);B.G[g]=One.G[0];}
}

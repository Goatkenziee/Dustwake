// The Choir: borrowed people who sing, a bell that walks, a furnace that breathes. Everything they do is a little too exact.
#include "bank.h"
#include "real.h"
#include "desk.h"
#include "spark.h"
#include "touch.h"
#include "voice.h"

namespace {
constexpr double D4=293.66;
inline double key(double Semitones){return D4*std::pow(2,Semitones/12);}
struct Throat{double Breath=.30,Strain=.22,Rough=0,Whisper=.35;};
// Three people behind white faces. Pitch, Loud and Mouth are asked for each of them; porcelain rings a little in front of every mouth.
template<class P,class A,class V> Ste trio(Rng& C,double L,const Throat& T0,P Pitch,A Loud,V Mouth){
    Ste O(L);const double Size[3]={1.02,.90,1.13},Pan[3]={0,-.42,.42},Gain[3]={1,.82,.86};for(int v=0;v<3;v++){Singer S;S.Breath=T0.Breath*C.about(1,.15);S.Strain=T0.Strain;S.Rough=T0.Rough;S.Size=Size[v]*C.about(1,.015);S.Shake=.0028;
        Buf X=sing(C,S,L,[&](double T){return Pitch(v,T);},[&](double T){return Loud(v,T);},[&](double T){return Mouth(v,T);}),W=breath(C,L,[&](double T){return Loud(v,T);},[&](double T){return Mouth(v,T);},Size[v]);X=level(X,1);sum(X,level(W,1),0,T0.Whisper);
        for(Bq F:{Bq::hp(130),Bq::bell(1320*C.about(1,.03),3,5),Bq::bell(2750*C.about(1,.03),3.5,4),Bq::high(7000,-6)})run(X,F);O.add(X,0,Gain[v],Pan[v]);}
    return level(O,1);}
Ste crack(Rng& C,double Size=150){Buf F(N(.06));clack(C,F,.0003,1,.00005,5,.0045);return level(plate(C,Clay,Size,Size*.7,3.4,.035,-.2,40,14000).ring(F,.2),1);} // porcelain
Ste vertebra(Rng& C){Buf F(N(.03));clack(C,F,.0003,1,.00022,2,.003);Ste O=level(bar(C,Bone,62,16,13,.014,-.25,16).ring(F,.12),1);O.add(level(plate(C,Brass,46,30,2,.03,-.3,20).ring(F,.15),1),0,.35);O.add(bump(C,170,700,.006),0,.5);return level(O,1);}

Ste gears(Rng& C,double L,double From,double Over,double To,double Size=320){auto Turn=[=](double T){double x=T/L;return x<.5?mix(From,Over,ease(x*2)):mix(Over,To,ease(x*2-1));};Buf F=slips(C,L,Turn,.05,.00022),K=slips(C,L,[&](double T){return Turn(T)*.137;},.02,.0005);sum(F,K,0,1.6);shape(F,[=](double T){return ease(T,0,.05)*(1-ease(T,L-.09,L));});Body B=plate(C,Iron,Size,Size*.6,7,.06,-.35,50,7000);B.add(plate(C,Bronze,Size*.5,Size*.4,5,.05,-.3,30,8000),.6);Ste O=level(B.ring(F,L+.1),1);O.add(level(through(F,{Bq::hp(500),Bq::lp(5200)}),1),0,.35);return level(O,1);}

// Fire: turbulence that swells and tears, a hard jet in the middle of it, and small things bursting.
template<class F> Ste flame(Rng& C,double L,F Amount,double Jet=.5){
    Buf A=wander(C,L,7),B=wander(C,L,27),D=wander(C,L,95);auto At=[&](const Buf& X,double T){return double(X[std::min(int(T*SR),int(X.size())-1)]);};
    Ste O=paint2(C,L,[&](double T,double Hz){double Up=std::exp(.40*At(A,T)*(Hz<900?1:.5));return Amount(T)*Up*(band(Hz,62,430,1.45)+.075*Jet*band(Hz,1500,7200,1.3));},.93,.35,1024);O.draw([&,k=0](double)mutable{int i=std::min(k++,int(B.size())-1);return std::exp(.42*B[i]+.30*D[i]);});
    Buf G=grit(C,L,[&](double T){return 26*Amount(T);},1.7,.00005,.0004);O=level(O,1);O.add(level(lump(C,Wood,520,.012,-.3,20).ring(G,L),1),0,.13);O.add(level(through(G,{Bq::hp(900),Bq::lp(9000)}),1),0,.10);return level(O,1);}
Ste leather(Rng& C,double L,double From,double To){Buf F=slips(C,L,[=](double T){return mix(From,To,T/L);},.55,.0009);Buf Q=wander(C,L,9);shape(F,[&](double T){return std::sin(PI*std::min(1.,T/L))*std::exp(.8*Q[std::min(int(T*SR),int(Q.size())-1)]);});Buf X=through(F,{Bq::bp(430,2.2)});sum(X,through(F,{Bq::bp(1150,3)}),0,.6);sum(X,through(F,{Bq::bp(2400,3)}),0,.25);return level(Ste(X,X),1);}
}

void choir(Bank& B){
    const size_t First=B.G.size();
    // Three voices, no words. They begin together to the millisecond, and then one of them is wrong.
    B.set("HostSing",4,-13,-11,[](Rng& C,int i){const double L=3.1;static const double From[4][3]={{0,3,7},{0,0,0},{7,6,3},{-5,2,3}},To[4][3]={{0,3,8},{0,6,-1},{0,-1,-5},{-5,1,3}};auto Vowel=[=](int v,double T){double M=ease(T,.5,1.9);return i==0?between(Oo,Ah,M*.8):i==1?between(Mm,Oh,M):i==2?between(Ah,Oo,M):between(Oh,v==1?Ee:Oo,M*.7);};
        Ste O=trio(C,L,{.34,.18,i==1?.12:0,i==3?.7:.34},[=](int v,double T){double S=mix(From[i][v],To[i][v],ease(T,1.0+.13*v,1.75+.13*v));return key(S-(v==2?12:0))*(1+(v==1?.006:0));},[=](int v,double T){return (.03+.97*ease(T,.0,.34))*(1-ease(T,2.35+.05*v,2.95))*(.75+.25*std::sin(PI*T/L));},Vowel);return placed(O,wards(i),.16,.6);});
    // The white face turns: small joints in even steps, and they all breathe in at once.
    B.set("HostTurn",3,-13,-11,[](Rng& C,int i){Ste O(1.15);int K=3+i%2;double Step=.074+.01*i;for(int k=0;k<K;k++)O.add(vertebra(C),k*Step,1-.12*k,-.1+.06*k);O.add(crack(C),K*Step+.01,.10);const double At=K*Step*.6;for(int v=0;v<3;v++){Buf X=breath(C,.62,[](double T){return ease(T,0,.30)*(1-ease(T,.44,.50))*(1+.4*T);},[](double T){return between(Oh,Ee,ease(T,0,.45));},C.u(.88,1.12));run(X,Bq::hp(320));O.add(level(X,1),At,.42,(v-1)*.45);}return placed(O,wards(i),.07,.35);});
    // One tells the others: two notes, dead straight, then nothing.
    B.set("HostCall",3,-11,-9.5,[](Rng& C,int i){const double L=1.25,Turn=.34+.05*i;const double A[3]={3,1,7},Z[3]={8,8,1};Ste O=trio(C,L,{.16,.62,.16,.16},[=](int v,double T){return key(mix(A[i],Z[i],ease(T,Turn,Turn+.035))-(v==2?12:0))*(1+(v-1)*.003);},[=](int v,double T){return hump(T-.003*v,.012,9)*(1-.35*std::exp(-std::pow((T-Turn)/.02,2)))*(1-ease(T,L-.42,L-.25));},[=](int,double T){return between(Eh,Ah,ease(T,Turn-.05,Turn+.05));});for(Buf* X:{&O.L,&O.R})warm(*X,1.8,.2);return placed(O,wards(i),.22,.75);});
    B.set("HostHurt",4,-9,-7.5,[](Rng& C,int i){const double L=.34+.05*(i%3),S0=2+3*i;Ste O=trio(C,L+.12,{.38,.55,.55,.4},[=](int v,double T){return key(S0-(v==2?12:0)+5*hump(T,.01,.05)-7*ease(T,.08,L)*(v==1?1.3:1)+(i==2&&T>.13?7:0));},[=](int,double T){return hump(T,.004,L*.55)*(1-ease(T,L*.8,L));},[=](int,double T){return between(Ah,Eh,ease(T,0,L));});O.size(N(L+.35));Ste P=crack(C);O.add(P,0,.62);O.add(bump(C,120,560,.012),0,.55);return placed(O,wards(i),.10,.3);});
    // They let go of the note one after the other, and what held them up falls over.
    B.set("HostFall",3,-9,-7.5,[](Rng& C,int i){const double L=2.3;Ste O=trio(C,L,{.42,.25,.3,.5},[=](int v,double T){double t=std::max(0.,T-.10*v);return key((i==1?7:3)-(v==2?12:0)-(9+4*v)*std::pow(t/1.3,1.6));},[=](int v,double T){return ease(T,0,.03)*(1-ease(T,.55+.28*v,.95+.30*v))*(.8+.2*std::sin(TAU*(6-v)*T));},[=](int,double T){return between(Ah,Oo,ease(T,.1,1.2));});O.gain(.8);double At=.86+.08*i;O.add(bump(C,58,300,.030),At,.95);O.add(level(thump(C,70,.5,.03,.004,.8),1),At,.45);O.add(level(cloth(C,.35,[](double T){return hump(T,.004,.06);},300,3600),1),At,.35);O.add(crack(C,190),At+.05,.55,.2);
        Buf F(N(.8));bounce(C,F,.0003,1,.0002,.13,.62,6);O.add(level(tube(C,Bone,9,3,410,.05,-.4).ring(F,.8),1),At+.10,.42,-.25);O.add(level(shards(C,.7,6,[](double T){return std::exp(-T/.2);},40,.5),1),At+.06,.18);return placed(O,wards(i),.13,.6);}); // the rifle, a long reed of bone

    // The bell that walks. Each foot is a tonne of iron, and the bell above it hears every step.
    B.set("BellStep",5,-10.5,-9,[](Rng& C,int i){Ste O(1.7);O.add(level(thump(C,C.u(44,52),.9,.060,.0025,.9),1),0,.80);O.add(bump(C,60,520,.026,.0012),0,.80);Buf F(N(.12));clack(C,F,.0003,1,.0007,3,.012);O.add(level(plate(C,Iron,820,560,26,.16,-.5,50,5000).ring(F,.7),1),0,.62);O.add(level(crush(C,.7,1800,[](double T){return hump(T,.003,.09);},900,6500,.5),1),.004,.26);O.add(level(bell(C,146.83,.35).ring(through(F,{Bq::lp(900)}),1.6),1),.012,.26);
        Buf K(N(.2));for(int k=0;k<3;k++)knock(K,.05+k*C.u(.028,.05),std::pow(.6,k),.0003);O.add(level(bar(C,Iron,260,40,18,.07,-.3,20).ring(K,.4),1),0,.14,i&1?.3:-.3);return placed(O,stacks(),.10,.5);});
    B.set("BellServo",4,-13,-11,[](Rng& C,int i){double L=.62+.12*i;Ste O(L+.35);O.add(gears(C,L,70,C.u(260,380),90),0,.85);O.add(leather(C,L,40,70),0,.12);Buf F(N(.2));for(int k=0;k<3;k++)knock(F,.0003+k*.034,1-.25*k,.00025);O.add(level(plate(C,Iron,300,180,9,.07,-.35,40,8000).ring(F,.3),1),L-.02,.75);O.add(bump(C,80,380,.014),L-.02,.5);return O;});
    // A toll you feel. The same bell, struck three ways; the peal walks 0, 1, 2.
    B.set("BellToll",3,-4,-3,[](Rng& C,int i){const double L=5.2;Ste O(L);Buf F(N(.05));knock(F,.0004,1,i==1?.00080:.00058);knock(F,.0004+C.u(.006,.011),.25,.0004);O.add(level(bell(C,146.83,1,i==2?.10:0).ring(F,L),1),0,1);O.add(level(plate(C,Bronze,900,700,60,.35,-.3,40,7000).ring(F,.8),1),0,.20);O.add(level(thump(C,i==1?41:46,.8,.085,.003,.6),1),0,.75);O.add(bump(C,70,900,.016,.0006),0,.40);warm(O,1.3,.1);Ste R=placed(O,stacks(),.16,0);R.draw([=](double T){return 1-ease(T,2.6,L);});return R;});
    // Something in its hip breaks. It leans, it comes down on its rim, and rolls until it has no more to say.
    B.set("BellFall",1,-3,-2,[](Rng& C,int){const double L=6.4;Ste O(L);Buf S(N(.02));stroke(S,.0004,1,60);O.add(level(plate(C,Steel,500,120,14,.4,-.2,50,11000).ring(S,.9),1),0,.60);O.add(leather(C,.9,30,14),.10,.20);O.add(gears(C,.75,120,60,20,420),.08,.42);
        Buf F(N(.9));clack(C,F,.0004,1,.0011,4,.05);O.add(level(bell(C,146.83,.62,.7).ring(F,4.8),1),1.02,1);O.add(level(thump(C,38,1,.11,.003,.9),1),1.02,1);O.add(level(plate(C,Iron,1400,900,30,.3,-.45,70,6000).ring(F,1.6),1),1.02,.62);O.add(level(crush(C,1.8,3600,[](double T){return hump(T,.004,.32);},500,7000,.55),1),1.02,.34);O.add(bump(C,46,420,.06),1.02,.7);
        Buf Roll(N(3.4));double T=.0,Gap=.36,G=1;while(T<3.2&&Gap>.03){knock(Roll,T+.001,G,.0012);knock(Roll,T+Gap*.46,G*.6,.0009);T+=Gap;Gap*=.87;G*=.86;}O.add(level(bell(C,151,.40,1).ring(Roll,3.6),1),1.62,.55,.15);O.add(level(plate(C,Iron,500,400,16,.1,-.5,40,5000).ring(Roll,3.4),1),1.62,.30,-.15);
        for(int k=0;k<6;k++){Buf W(N(1));bounce(C,W,.0003,1,.00016,C.u(.08,.16),C.u(.6,.75),8);O.add(level(plate(C,Brass,C.u(40,110),C.u(40,110),C.u(3,7),.25,-.2,24).ring(W,1),1),1.15+C.u(0,1.1),C.u(.06,.16),C.u(-.6,.6));}warm(O,1.4,.15);Ste R=placed(O,stacks(),.15,0);R.draw([=](double t){return 1-ease(t,4.4,L);});return R;});

    // The Stoker. Leather draws the air in, iron lets it out again as fire.
    B.set("BellowsIn",2,-13,-11,[](Rng& C,int i){const double L=1.15+.15*i;Ste O(L+.3);auto W=[=](double T){return std::pow(std::sin(PI*clamp(T/L,0,1)),.8)*(.6+.4*T/L);};Buf Q=wander(C,L,22);Ste A=paint2(C,L,[&](double T,double Hz){return W(T)*(.55*band(Hz,170,700+500*T/L,1.6)+peakAt(Hz,430+330*T/L,.20)+.42*peakAt(Hz,1150+560*T/L,.13)+.16*peakAt(Hz,2600+500*T/L,.12));},.92,.4,1024);A.draw([&,k=0](double)mutable{return std::exp(.3*Q[std::min(k++,int(Q.size())-1)]);});O.add(level(A,1),0,.75);O.add(leather(C,L,18,44),0,.42);O.add(leather(C,L*.7,55,30),L*.2,.16,.3);
        Buf F(N(.05));clack(C,F,.0003,1,.0005,2,.006);O.add(level(plate(C,Iron,190,150,8,.05,-.4,30,7000).ring(F,.3),1),L-.03,.60);O.add(bump(C,75,340,.018),L-.03,.55);return O;});
    B.set("BellowsOut",2,-10,-8.5,[](Rng& C,int i){const double L=1.35+.15*i;Ste O(L+.2);auto W=[=](double T){return hump(T,.07,.62)*(1-ease(T,L-.35,L))*1.6;};O.add(flame(C,L,W,.7),0,.95);Ste A=paint2(C,L,[&](double T,double Hz){return W(T)*(.6*band(Hz,240,1500-600*T/L,1.7)+.8*peakAt(Hz,760-260*T/L,.2)+.25*peakAt(Hz,1900-600*T/L,.14));},.92,.35,1024);O.add(level(A,1),0,.42);O.add(leather(C,L*.8,60,26),.02,.18);O.add(level(thump(C,54,.5,.07,.02,.8),1),.03,.42);Buf G=slips(C,L,[=](double T){return 31-9*T/L;},.25,.003);shape(G,W);O.add(level(plate(C,Iron,900,700,5,.25,-.6,50,2500).ring(G,L),1),0,.22);return O;}); // the stove door flutters in the draught
    B.set("TorchStart",2,-7,-5.5,[](Rng& C,int i){Ste O(1.15);Buf A(N(.2));discharge(C,A,.004,.8);discharge(C,A,.055+.012*i,1);O.add(level(through(A,{Bq::hp(700)}),1),0,.30);const double At=.068+.012*i;auto W=[=](double T){double t=T-At;return t<0?0:1.7*hump(t,.028,.12)+.62*ease(t,.05,.3)*(1-ease(T,.95,1.13));};O.add(flame(C,1.14,W,.8),0,1);O.add(level(thump(C,62,.9,.055,.014,1),1),At,.72);O.add(bump(C,90,700,.03,.008),At,.35);return O;});
    B.loop("TorchRun",1,-19,[](Rng& C,int){Ste X=flame(C,2.7,[](double){return 1.;},.95);return loopOf(X,2,.35);});
    // Bones that really broke, a throat that really growled, and iron with weight behind it
    real::lay(B,"HostTurn",.80,{{"Bone/Crack",.75,.92,1.10,.0,120}});real::lay(B,"HostHurt",.85,{{"Bone/Crack",.50,1.05,1.25,.0,150}});real::lay(B,"HostFall",.85,{{"Bone/Crack",.42,.85,.95,.0,120},{"Weight/Drop",.45,.80,.95,.86,40}});
    real::lay(B,"BellowsIn",.70,{{"Growl/Long",.55,.58,.68}});real::lay(B,"BellowsOut",.65,{{"Growl/Long",.75,.50,.60}});
    real::lay(B,"BellStep",.70,{{"Iron/Deep",.42,.80,.95},{"Weight/Drop",.60,.62,.78}});real::lay(B,"BellFall",.75,{{"Weight/Drop",.8,.55,.62,1.02},{"Iron/Fall",.55,.70,.80,1.10},{"Iron/Deep",.5,.62,.70,1.02}});
    for(size_t g=First;g<B.G.size();g++)if(B.G[g].Name=="BellServo"||B.G[g].Name=="BellowsIn"||B.G[g].Name=="BellowsOut"||B.G[g].Name=="TorchStart"){Bank One;One.G.push_back(B.G[g]);walls(One,0,.10);B.G[g]=One.G[0];}
}

// The satchel. What two busy hands sound like: a zip, foil that tears, cloth that goes round and is pulled tight, a needle, a can, a cell that hums,
// a heart that is started again. And the red flare over whoever did not get up. The recordings lead (shelf.py, Med/...), the models give them weight.
#include "bank.h"
#include "real.h"
#include "desk.h"
#include "spark.h"
#include "touch.h"

namespace {
using real::one;
Ste rub(Rng& C,double L,double Low,double High,double Mid=.4){return level(cloth(C,L,[=](double T){double x=(T/L-Mid)/.24;return std::exp(-x*x);},Low,High,1.1),1);}
// Gas through a nozzle: the recording, thinner and brighter, with the whistle of the hole it comes through.
Ste jet(Rng& C,double L,double Hz,double Bite){Ste X=real::have("Med/Gas")?one(C,"Med/Gas",0,.9,1.1,std::min(L,1.9)):Ste(L);if(X.n()<N(L))X.size(N(L));X.eq({Bq::hp(Hz*.35),Bq::bell(Hz,1.6,Bite),Bq::bell(Hz*2.3,2.2,Bite*.6)});return level(X,1);}
}

void mend(Bank& B){
    const size_t First=B.G.size();
    B.set("MedOpen",3,-17,-15,[](Rng& C,int i){Ste O(.62);O.add(one(C,"Loot/Zip",i,1.12,1.35,.42,200),0,.72);O.add(rub(C,.34,400,4200),.16,.42);O.add(one(C,"Med/Foil",i,.95,1.1,.40),.25,.50,C.u(-.2,.2));O.add(buckle(C,24),.02,.16);return O;});
    B.set("MedTear",3,-14,-12.5,[](Rng& C,int i){Ste O(.56);O.add(one(C,"Med/Tear",i,.94,1.08,.5),0,1);if(i==2)O.add(one(C,"Med/Foil",3,1.1,1.2,.3),.02,.5);O.add(rub(C,.2,600,5000,.3),.0,.22);return O;});
    // One turn round the arm: the hand goes under, the roll comes over, the cloth lies down on itself.
    B.set("MedWrap",5,-19,-17,[](Rng& C,int i){Ste O(.56);const double L=.40+.03*(i%3);O.add(rub(C,L,340,3400,.46),0,.80,-.15);O.add(rub(C,L*.7,900,6200,.5),.07,.34,.2);O.add(one(C,"Med/Cloth",i,.86,1.06,.44),.03,.95,C.u(-.2,.2));O.add(one(C,"Med/Cloth",i+3,1.1,1.3,.22),L*.62,.35);O.add(level(bump(C,120,700,.022,.004),1),L*.78,.16);return O;});
    // Pulled tight. Old cloth creaks before it gives.
    B.set("MedPull",2,-16,-14.5,[](Rng& C,int i){Ste O(.60);Buf F=slips(C,.34,[](double T){return glide(70,320,T/.34);},.16,.00016);shape(F,[](double T){return std::pow(T/.34,1.4)*(1-ease(T,.29,.34));});Body Br;for(int k=0;k<9;k++)Br.add(420*std::pow(1.42,k)*C.about(1,.05),.020,1/(1+k*.4),C.u(-.2,.2),C.u(0,TAU));O.add(level(Br.ring(F,.05),1),.02,.42);O.add(one(C,"Med/Cloth",i+2,.9,1,.2),0,.55);O.add(rub(C,.36,700,5200,.7),0,.66);O.add(one(C,"Med/Cloth",i+1,1.2,1.4,.24),.28,.75);O.add(level(bump(C,150,900,.018,.002),1),.33,.40);return O;});
    // The needle: a cap off a glass throat, the push through a coat, and the gas behind the plunger.
    B.set("StimCap",2,-15,-13.5,[](Rng& C,int i){Ste O(.24);O.add(one(C,"Med/Cap",i?2:0,1.15,1.35,.2),0,1);O.add(level(jar(C,.03,30),1),.004,.22);return O;});
    B.set("StimJab",2,-10.5,-9,[](Rng& C,int i){Ste O(.95);O.add(level(thump(C,92,.5,.024,.0012,.5),1),0,.75);O.add(level(cloth(C,.10,[](double T){return hump(T,.003,.022);},500,6000),1),0,.50);Buf K(N(.03));clack(C,K,.0003,1,.00007,3,.003);O.add(level(bar(C,Steel,44,7,3,.04,-.2,16).ring(K,.12),1),.012,.42);
        Ste G=jet(C,.62,3300+300*i,5);G.draw([](double T){return ease(T,0,.008)*std::exp(-T/.13)*(1+.35*std::sin(TAU*31*T));});O.add(level(G,1),.022,.55);return O;});
    // The can: the ball first, then a cold stream for as long as one holds it.
    B.set("SprayBall",2,-14,-12.5,[](Rng& C,int i){Ste O(.52);const double At[4]={0,.105,.200,.325};for(int k=0;k<(i?3:4);k++){O.add(one(C,"Med/Ball",k+i,1.12,1.4,.12),At[k]+C.u(0,.015),.8+.2*(k&1),k&1?.15:-.15);O.add(level(bump(C,260,1700,.008,.0006),1),At[k],.22);}return O;});
    B.loop("SprayRun",1,-20,[](Rng& C,int){const double S=1.5;Ste X=jet(C,S+.35,2900,4);Buf W=wander(C,S+.35,7);X.draw([&](double T){return std::exp(.13*W[std::min(int(T*SR),int(W.size())-1)]);});X=loopOf(X,S,.3);return level(X,1);});
    // The plate cell: glass and brass into the vest, a relay, and the hum of something that fills. The game turns the hum up as it does.
    B.set("CellIn",2,-11,-9.5,[](Rng& C,int i){Ste O(.72);O.add(one(C,"MagIn/Real",i,1.2,1.4,.26,200),0,.70);O.add(level(jar(C,.07,38),1),.006,.30);Buf F(N(.05));discharge(C,F,.004,.7);O.add(level(through(F,{Bq::hp(700)}),1),.085,.40);O.add(level(thump(C,74,.6,.034,.002,.4),1),.0,.50);
        Buf H=hum(C,.5,2.4,.4,100);shape(H,[](double T){return ease(T,0,.02)*std::exp(-T/.16);});run(H,Bq::bell(620,1.2,6));run(H,Bq::lp(3200));O.add(level(H,1),.09,.30);return O;});
    B.loop("CellHum",1,-25,[](Rng& C,int){const double S=2;Buf H=hum(C,S,1.9,.35,100,true);Ste O(S);O.add(level(round(H,[](Buf& Y){run(Y,Bq::hp(90));run(Y,Bq::bell(410,1.4,5));run(Y,Bq::lp(1900));}),1),0,.8);
        O.add(draw(S,[](double T){return .035*std::sin(TAU*612*T+1.4*std::sin(TAU*5*T))*(1+.4*std::sin(TAU*3*T))+.012*std::sin(TAU*1224*T+.8*std::sin(TAU*4*T+1));}),0,.6);Buf A=arcs(C,S,[](double){return 16.;},.5);run(A,Bq::hp(2600));O.add(level(A,1),0,.22);return O;});
    // A coil that fills for a second and a half, and then a heart that has to.
    B.set("SpikeWhine",1,-15,-13.5,[](Rng& C,int){const double L=1.55;Ste O(L);double P=0,Q=0;Buf X=draw(L,[&](double T){double F=glide(520,3900,std::pow(T/L,.72));P+=TAU*F/SR;Q+=TAU*F*1.503/SR;return (.8*std::sin(P+1.1*std::sin(Q*.5))+.3*std::sin(Q))*(1+.5*std::sin(TAU*glide(9,44,T/L)*T))*ease(T,0,.12)*(1-ease(T,L-.03,L));});run(X,Bq::hp(420));O.add(level(X,1),0,.20);
        Buf A=arcs(C,L,[=](double T){return glide(10,150,T/L);},.6);run(A,Bq::hp(1700));shape(A,[=](double T){return .3+.7*T/L;});O.add(level(A,1),0,.60);Buf H=hum(C,L,2.6,.5,100);shape(H,[=](double T){return ease(T,0,.05)*(.45+.55*T/L);});run(H,Bq::lp(2400));O.add(level(H,1),0,.42);O.add(one(C,"Med/Cap",1,.9,1,.2),0,.5);return O;});
    B.set("SpikeHit",2,-6.5,-5,[](Rng& C,int i){Ste O(1.35);Buf F(N(.2));discharge(C,F,.002,1);discharge(C,F,.021+.006*i,.8);discharge(C,F,.055,.35);O.add(level(through(F,{Bq::hp(420)}),1),0,.55);O.add(level(thump(C,58,.8,.050,.0014,.8),1),.002,1);O.add(level(bump(C,90,900,.024,.001),1),.004,.55);O.add(level(fizz(C,.24,[](double T){return std::exp(-T/.07);},2400,11000,.8),1),.004,.30);
        O.add(rub(C,.32,380,4200,.3),.05,.40);for(int k=0;k<2;k++){O.add(level(thump(C,k?52:44,.55,.040,.006,.4),1),.62+k*.21,k?.44:.6);O.add(one(C,"Med/Heart",0,.95,1.02,.4,30),.60+k*.21,k?.2:.3);}return O;});
    // The flare: a real one being struck, and how it burns.
    B.set("FlareStrike",1,-8,-6.5,[](Rng& C,int){Ste O(1.5);O.add(one(C,"Flare/Strike",0,.98,1.02,1.17,70),0,1);O.add(level(flame(C,1.4,[](double T){return ease(T,.02,.10)*(1-ease(T,1.0,1.38));},.7),1),.02,.30);O.add(level(bump(C,140,1100,.020,.001),1),0,.40);return O;});
    B.loop("FlareBurn",1,-21,[](Rng& C,int){const double S=2.2;Ste X=jet(C,S-.35<1.8?S-.35:1.8,1900,3);Ste A(S+.4);A.add(X,0,.55);A.add(X,S+.4-X.n()/SR,.55);Buf W=wander(C,S+.4,11);A.draw([&](double T){return std::exp(.24*W[std::min(int(T*SR),int(W.size())-1)]);});if(real::have("Flare/Burn"))A.add(one(C,"Flare/Burn",0,1,1.04,S+.4,140),0,.9);A.add(level(flame(C,S+.4,[](double){return 1.;},.9),1),0,.35);Buf G=arcs(C,S+.4,[](double){return 26.;},0);run(G,Bq::hp(1300));A.add(level(G,1),0,.20);return level(loopOf(A,S,.35),1);});
    for(size_t g=First;g<B.G.size();g++){const std::string& Nm=B.G[g].Name;if(B.G[g].Loop||Nm=="SpikeWhine")continue;Bank One;One.G.push_back(B.G[g]);walls(One,0,.09);B.G[g]=One.G[0];}
}

// What is not screwed down: chairs, crates, drums, beds and bottles that the chain tears out and somebody hurls across the room.
// The recordings lead (shelf.py, Loose/...): boards, sheet iron, glass, falling rubble. The models give them the weight that a small thing in front of a microphone does not have.
#include "bank.h"
#include "real.h"
#include "desk.h"
#include "spark.h"
#include "touch.h"

namespace {
using real::one;
// Something heavy meets a stone floor: the push in the stomach, and the first hard edge of it.
Ste weight(Rng& C,double Hz,double Long,double Edge=.35){Ste O(Long*7+.05);O.add(level(thump(C,Hz*C.about(1,.05),.72,Long,.0016,.5),1),0,1);O.add(level(bump(C,Hz*3.2,Hz*14,.007,.0004),1),0,Edge);return O;}
// It does not lie still after the first blow. How often, how soon, and how much is left each time.
struct Again{double At,Gain;};
std::vector<Again> hops(Rng& C,int Count,double Gap,double Keep){std::vector<Again> L;double T=0,G=1;for(int k=0;k<Count;k++){L.push_back({T,G});T+=Gap*C.about(1,.14);Gap*=C.u(.52,.70);G*=Keep*C.about(1,.15);}return L;}
}

void loose(Bank& B){
    const size_t First=B.G.size();
    // A chair, a crate, a bench: a dull body, then boards against each other.
    B.set("CrashWood",5,-6,-4.5,[](Rng& C,int i){Ste O(1.35);int n=0;for(auto h:hops(C,2+i%2,.19,.42)){
        O.add(one(C,"Loose/WoodLow",i+n*3,.74,.88,.6,45),h.At,h.Gain);O.add(one(C,"Loose/WoodHigh",i*2+n,.84,1.0,.7,120),h.At+.004,.62*h.Gain,C.u(-.2,.2));if(!n)O.add(one(C,"Loose/Crack",i*3,.80,.95,.45,150),h.At+.002,.44);
        O.add(weight(C,82,.034),h.At,.58*h.Gain);n++;}
        Buf F(N(.02));clack(C,F,.0004,1,.0003,3,.004);O.add(level(plate(C,Wood,640,380,20,.05,-.35,46,5200).ring(F,.4),1),.001,.30);return O;});
    // A bed, a trolley, a wheelchair: a frame that rings short, and everything on it that is loose.
    B.set("CrashSteel",5,-5.5,-4,[](Rng& C,int i){Ste O(1.9);int n=0;for(auto h:hops(C,2+i%2,.21,.40)){
        O.add(one(C,"Loose/SteelLow",i+n*2,.78,.92,.6,40),h.At,h.Gain);O.add(one(C,"Loose/SteelHigh",i*2+n*5,.82,.98,1.2,150),h.At+.003,.70*h.Gain,C.u(-.25,.25));O.add(weight(C,74,.036),h.At,.55*h.Gain);n++;}
        O.add(one(C,"Chain/Clang",i,.70,.86,.7,90),.001,.50);O.add(one(C,"Chain/Rattle",i,.80,.95,1.2,260),.05,.30,C.u(-.3,.3));return O;});
    // An empty drum: two hundred litres of air behind a millimetre of steel.
    B.set("CrashDrum",4,-5,-3.5,[](Rng& C,int i){Ste O(1.8);Buf F(N(.03));clack(C,F,.0004,1,.00016,3,.003);Body P=tube(C,Steel,292,1.2,880,.62,-.30);Ste X=P.ring(F,1.5);X.eq({Bq::hp(54),Bq::lp(5200)});
        O.add(level(X,1),0,.62);O.add(one(C,"Loose/Hollow",i,.56,.68,1.2,45),0,.95);O.add(one(C,"Loose/SteelLow",i*2+1,.66,.78,.6,40),.001,.80);O.add(one(C,"Loose/SteelHigh",i*3+2,.78,.90,.6,200),.004,.36);O.add(weight(C,66,.050),0,.80);
        Buf H=draw(1.0,[&](double T){return std::exp(-T/.20)*(std::sin(TAU*88*T)+.6*std::sin(TAU*141*T+1)+.35*std::sin(TAU*233*T));});O.add(level(H,1),.004,.34);
        const double T=C.u(.20,.30);O.add(one(C,"Loose/Hollow",i+2,.64,.76,.8,60),T,.30);O.add(weight(C,78,.03),T,.22);return O;});
    // Cartons, files, a sack of cement: air goes out of it, nothing rings.
    B.set("CrashSoft",3,-9,-7.5,[](Rng& C,int i){Ste O(.95);O.add(one(C,"Loose/Soft",i,.74,.90,.6,45),0,1);O.add(weight(C,70,.040,.2),0,.70);
        O.add(level(cloth(C,.42,[](double T){return hump(T-.01,.02,.10);},260,3800),1),0,.34);O.add(one(C,"Loose/Soft",i+3,.9,1.05,.5,80),.16+.03*i,.30);return O;});
    // A television, a lamp, glassware.
    B.set("CrashFrail",4,-6,-4.5,[](Rng& C,int i){Ste O(1.7);O.add(one(C,"Loose/Glass",i,.86,1.0,.9,120),0,1);O.add(one(C,"Loose/SteelLow",i,.9,1.1,.5,60),0,.55);O.add(one(C,"Loose/Shards",i,.88,1.05,.8,400),.13+C.u(0,.05),.62,.25);
        O.add(one(C,"Loose/Shards",i+1,.95,1.15,.8,500),.34+C.u(0,.08),.36,-.3);O.add(weight(C,88,.026),0,.50);
        Buf D(N(.16));discharge(C,D,.002,1);discharge(C,D,.03,.5);O.add(level(through(D,{Bq::hp(700)}),1),.004,.24);return O;});
    // Wood that gives up.
    B.set("Splinter",3,-4.5,-3,[](Rng& C,int i){Ste O(1.8);for(int k=0;k<4;k++)O.add(one(C,"Loose/Crack",i*5+k*3,.62,.92,.5,70),k*C.u(.014,.036),1-.16*k,C.u(-.3,.3));O.add(one(C,"Loose/WoodLow",i*2,.62,.74,.6,40),0,.95);O.add(weight(C,70,.045),0,.75);
        for(int k=0;k<6;k++)O.add(one(C,"Loose/WoodHigh",i+k*3,.92,1.25,.6,200),.16+k*C.u(.07,.13),.42*std::pow(.80,k),C.u(-.6,.6));return O;});
    // Torn out of where it stood for thirty years: a scrape, a joint that lets go.
    B.set("Tear",3,-10,-8.5,[](Rng& C,int i){Ste O(.85);Buf F=slips(C,.30,[](double T){return glide(60,260,T/.30);},.3,.0002);shape(F,[](double T){return ease(T,0,.02)*(1-ease(T,.18,.30));});
        O.add(level(plate(C,i==1?Wood:Steel,700,420,i==1?20:3,.08,-.35,60,6000).ring(F,.5),1),0,.40);O.add(one(C,"Loose/Squeal",i,.72,.92,.6,120),0,.80);O.add(one(C,"Loose/Crack",i*4,.8,.95,.4,160),.02,.42);O.add(one(C,"Loose/WoodLow",i+4,.7,.85,.5,45),.03,.55);return O;});
    // It leaves: air that something large pushes aside.
    B.set("Heave",3,-11,-9.5,[](Rng& C,int i){Ste O(.80);O.add(one(C,"Loose/Swish",i*3,.42,.54,.8,45),0,1);O.add(one(C,"Loose/Swish",i*3+1,.60,.72,.6,90),.03,.45);O.add(one(C,"Chain/Link",i,.8,.95,.2,200),0,.35);
        O.add(level(cloth(C,.30,[](double T){return hump(T-.02,.05,.07);},90,900),1),0,.45);return O;});
    // On its side it goes on for a while.
    B.loop("RollDrum",1,-19,[](Rng& C,int){const double S=2.6;Buf W=wander(C,S+.6,3.2);Ste O(S);
        if(real::have("Loose/Roll")){Ste X=shelf::take("Loose/Roll",0,.66,S+.65,true);X.eq({Bq::hp(48),Bq::bell(112,1.8,5),Bq::bell(236,2.2,4),Bq::lp(3400)});O.add(level(loopOf(X,S,.5),1),0,1);}
        Buf G=grit(C,S+.6,[](double){return 150.;},1.6,.00008,.0006);Ste R(tube(C,Steel,292,1.2,880,.30,-.30).ring(G,S+.6));for(int i=0;i<R.n();i++){const float K=float(std::exp(.5*W[std::min(i,int(W.size())-1)]));R.L[i]*=K;R.R[i]*=K;}R.eq({Bq::hp(52),Bq::lp(2600)});
        O.add(level(loopOf(R,S,.5),1),0,.55);return level(O,1);});
    // A bottle that goes up: the crack of the steel, the fire behind it, and what comes down again.
    B.loud("Blast",3,-.3,-9.5,[](Rng& C,int i){Ste O(4.2);O.add(one(C,"Loose/Boom",i,.80,.92,3.2,28),0,1);O.add(one(C,"Loose/Boom",i+1,.60,.70,3.2,26),.006,.55);O.add(one(C,"Loose/BoomLow",0,.72,.86,.4,24),0,.85);
        O.add(level(thump(C,44,.85,.11,.0012,.7),1),0,.95);O.add(one(C,"Loose/SteelLow",i*2,.60,.72,.6,40),.001,.60);O.add(one(C,"Loose/Hollow",i,.50,.60,1.2,45),.004,.40);Buf S=hiss(C,.05);shape(S,[](double T){return hump(T,.00006,.006);});run(S,Bq::hp(900));O.add(level(S,1),0,.42);
        O.add(level(flame(C,1.3,[](double T){return hump(T-.02,.05,.28);},.9),1),.01,.42);for(int k=0;k<7;k++)O.add(one(C,k%2?"Loose/Debris":"Loose/Rubble",i*3+k*2,.8,1.1,1.2,140),.42+k*C.u(.10,.20),.26*std::pow(.84,k),C.u(-.7,.7));
        O.add(one(C,"Loose/SteelHigh",i*4+1,.7,.85,1.2,150),.95+C.u(0,.3),.20,C.u(-.5,.5));return O;});
    B.loud("BlastFar",2,-3,-17,[](Rng& C,int i){Ste O(4.6);O.add(one(C,"Loose/BoomFar",0,.86+.08*i,.92+.08*i,4.2,20),0,1);Ste X=one(C,"Loose/Boom",i+1,.50,.58,3.4,24);X.eq({Bq::lp(520),Bq::lp(900)});O.add(level(X,1),.02,.75);O.add(level(thump(C,38,.9,.16,.010,.3),1),.004,.60);return O;});
    // The hole in the bottle.
    B.loop("GasHiss",1,-15,[](Rng& C,int){const double S=1.5;Ste X=real::have("Loose/Gas")?shelf::take("Loose/Gas",0,1.12,S+.32,true):Ste(hiss(C,S+.35),hiss(C,S+.35));X.eq({Bq::hp(700),Bq::bell(3400,1.4,5),Bq::bell(7400,2,4)});Buf W=wander(C,S+.35,14);
        for(int i=0;i<X.n();i++){const float K=float(std::exp(.22*W[std::min(i,int(W.size())-1)]));X.L[i]*=K;X.R[i]*=K;}return level(loopOf(X,S,.3),1);});
    for(size_t g=First;g<B.G.size();g++){if(B.G[g].Loop||B.G[g].Name.rfind("Blast",0)==0)continue;Bank One;One.G.push_back(B.G[g]);walls(One,0,.11,.12);B.G[g]=One.G[0];}
}

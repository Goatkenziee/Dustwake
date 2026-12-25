// The quiet things. A porters' hatch in the floor that opens with a key, and the bell of a courier's bicycle, which says: I am here, and I mean no harm.
// Key, iron and hinge are recordings (shelf.py, Hatch/...), so is the bell on its wheel (Bell/Cycle). The models only give them their weight.
#include "bank.h"
#include "real.h"
#include "desk.h"
#include "strings.h"
#include "touch.h"

namespace {
using real::one;
// A cup of thin brass that a loose washer strikes. Two of them never have quite the same note.
Body cup(Rng& C,double Hz,double Hold){
    Body B;const double R[]={1,2.41,4.08,5.93};
    for(int k=0;k<4;k++)for(int d=0;d<2;d++)B.add(Hz*R[k]*(1+d*C.u(.0015,.0040)),Hold/(1+k*.9),(k?.42/k:1)*C.about(1,.12),C.u(-.14,.14),C.u(0,TAU));
    return B;
}
void swell(Ste& X,double In,double Out){const double L=X.n()/SR;X.draw([=](double T){return ease(T,0,In)*(1-ease(T,L-Out,L));});}
}

void doors(Bank& B){
    const size_t First=B.G.size();
    // Four seconds, the same four the lock takes in the game (Runner.cpp, ActivateLift). The key finds its hole, turns twice, the bolt runs back, one leaf comes up on a dry hinge and leans on its post.
    B.set("HatchOpen",2,-9,-7,[](Rng& C,int i){
        Ste O(4.7);
        O.add(one(C,"Hatch/Key",1,1.30,1.42,.20,420),.16,.20);O.add(one(C,"Hatch/Key",0,1.20,1.30,.24,420),.40,.16,.1);
        for(int k=0;k<2;k++){const double T=.74+.72*k;O.add(one(C,"Hatch/Key",0,.80-.05*k,.86-.05*k,.55,70),T,.92,-.05);O.add(level(thump(C,96,.6,.018,.0014,.5),1),T+.21,.34);}
        O.add(one(C,"Hatch/Iron",0,1.45,1.60,.34,90),1.98,.42);O.add(level(thump(C,64,.7,.034,.002,.5),1),1.99,.40);
        Ste H=one(C,"Hatch/Hinge",i,.60,.66,1.75,70);swell(H,.12,.45);O.add(level(H,1),2.16,.46,.08);
        O.add(one(C,"Hatch/Iron",0,.86,.94,.75,46),3.62,.72);O.add(level(thump(C,52,.72,.046,.002,.55),1),3.62,.62);O.add(one(C,"Chain/Rattle",i,.86,.98,.7,320),3.70,.14,.25);
        return O;});
    // And shut again, over the head of the last one.
    B.set("HatchShut",2,-6,-4.5,[](Rng& C,int i){
        Ste O(2.2);Ste H=one(C,"Hatch/Hinge",i+1,.74,.80,.55,80);swell(H,.03,.18);O.add(level(H,1),0,.30);
        O.add(one(C,"Hatch/Iron",0,.66,.72,1.25,34),.42,1);O.add(level(thump(C,46,.72,.060,.0018,.6),1),.42,.85);O.add(one(C,"Chain/Clang",i+2,.62,.70,.8,60),.425,.40);O.add(one(C,"Chain/Rattle",i+1,.84,.94,.9,300),.50,.16,-.2);
        O.add(one(C,"Hatch/Key",1,.92,1.0,.28,120),1.12,.34);return O;});
    // Two short turns of the thumb. The washers strike two cups in turn, sixteen times a second and never quite evenly.
    B.set("BikeBell",3,-11,-10,[](Rng& C,int i){
        Ste O(2.1);const double Hz=1790*C.about(1,.012);Buf F[2]={Buf(N(1.2)),Buf(N(1.2))};int n=0;
        for(int k=0;k<2;k++){const double Turn=k?.30+.05*i:.24+.03*i;for(double T=k*(.42+.02*i);T<k*(.42+.02*i)+Turn;T+=.0615*C.about(1,.07))clack(C,F[n++&1],T+.0004,(n<3?1.15:.92)*C.about(1,.14),.00012,2,.004);}
        for(int c=0;c<2;c++)O.add(level(cup(C,Hz*(c?1.122:1),.95).ring(F[c],2.05),1),.002,c?.80:1,c?.10:-.10);
        // the real one on its bracket: the wheel that runs, the washers that rattle
        for(int k=0;k<2;k++){Ste X=one(C,"Bell/Cycle",0,.60,.64,.36+.05*k,500);swell(X,.004,.14);O.add(level(X,1),k*(.42+.02*i),.30,.05);}
        return O;});
    // ---- the ropeway. A wire rope as thick as a thumb, six strands round a core: a wheel that rolls along it hums with the strands, and the whole rope carries it.
    // Somebody rings for the car: two strokes on the station's bell, the wire that pulls it, and from up there somebody or something rings back once.
    B.set("RopeCall",2,-10,-9,[](Rng& C,int i){
        Ste O(4.4);O.add(one(C,"Chain/Link",i,.62,.70,.3,160),0,.40);O.add(level(thump(C,120,.5,.016,.0012,.5),1),.004,.22);
        for(int k=0;k<2;k++){const double T=.11+.62*k;O.add(one(C,"Rope/Bell",2+((k+i)&1),.70,.72,2.3,90),T,k?.88:1,-.05);O.add(one(C,"Chain/Rattle",k,1.1,1.25,.3,900),T+.03,.05,.2);}
        Ste Far=one(C,"Rope/Bell",1,.60,.62,2.1,150);for(Buf* Y:{&Far.L,&Far.R})run(*Y,Bq::lp(1500));O.add(level(Far,1),2.05,.20,.45);
        return placed(O,stacks(),.20,1.3);});
    B.loop("RopeRun",1,-22,[](Rng& C,int){
        const double S=4;double P[6];for(double& p:P)p=C.u(0,TAU);
        // the strands under the wheels, two wheels that never agree, and the sheave on the drum
        auto Turn=[&](double T,double K){return TAU*K/S*T;};
        Buf Hum=draw(S,[&](double T){double A=Turn(T,352),D=Turn(T,356),Slow=Turn(T,1);double g=.72+.28*std::sin(Slow+P[0]);return g*(.9*std::sin(A+P[1])+.5*std::sin(2*A+P[2])+.32*std::sin(3*A+.7*std::sin(A)))+(1.1-g)*(.8*std::sin(D+P[3])+.45*std::sin(2*D+P[4])+.25*std::sin(3*D));});warm(Hum,1.7);
        Ste O(S);O.add(level(Hum,1),0,.16);
        Ste Roll=paint2(C,S+.6,[](double,double Hz){return band(Hz,70,620,1.5)+.16*band(Hz,900,3800,1.3);},.9,.45);O.add(level(loopOf(Roll,S,.5),1),0,.34);
        Ste M(S+.7);{Ste X=shelf::take("Rope/Motor",0,.52,1.95,true);for(double T=0;T<S+.7;T+=1.55){Ste Y=X;swell(Y,.35,.35);M.add(Y,T,1);}for(Buf* Y:{&M.L,&M.R}){run(*Y,Bq::hp(48));run(*Y,Bq::lp(1900));}}
        if(M.n())O.add(level(loopOf(M,S,.6),1),0,.42);
        // the pawl on the drum far below, and now and then a dry bearing
        Ste K=real::pour(C,"Chain/Link",S,[](double){return 5.5;},[](double T){return .7+.3*std::sin(TAU*T/4);},.52,.60,.30,true,.25,120);O.add(K,0,.11);
        Ste Q=one(C,"Creak/Real",1,1.05,1.12,.95,500);swell(Q,.10,.35);if(Q.n())real::wrap(O,level(Q,1),1.35,.07,.3);
        return O;});
    // The car runs from the rope on to its rail, strikes the buffer, and hangs there swinging.
    B.set("RopeStop",2,-7,-6,[](Rng& C,int i){
        Ste O(3.4);const double At=.66;Ste R=paint2(C,At+.1,[&](double T,double Hz){return std::pow(clamp(T/At,0.,1.),.5)*(1-ease(T,At,At+.09))*(band(Hz,80,700,1.6)+.2*band(Hz,900,4200,1.3));},.9,.4,512);O.add(level(R,1),0,.30);
        for(int k=0;k<3;k++)O.add(one(C,"Chain/Link",k+i,.60,.72,.25,140),.10+.18*k,.22);
        O.add(one(C,"Rope/Hang",i,.78,.84,2.4,45),At,1);O.add(one(C,"Chain/Clang",i+1,.60,.68,.9,60),At+.004,.55);O.add(level(thump(C,49,.66,.062,.002,.6),1),At,.80);
        for(int k=0;k<3;k++){Ste Q=one(C,"Creak/Real",k,.80,.95,.62,260);swell(Q,.08,.30);if(Q.n())O.add(level(Q,1),At+.42+.68*k,.17/(1+.5*k),k&1?.2:-.2);}
        O.add(one(C,"Chain/Rattle",i,.90,1.0,1.1,300),At+.05,.20,.15);return placed(O,stacks(),.16,1.1);});

    // ---- the paternoster. Cabins on two endless chains that never stop for anybody. First the switch, then the motor takes the chain's slack out link by link.
    B.set("PaterCall",2,-9,-8,[](Rng& C,int i){
        Ste O(4.2);O.add(one(C,"Breaker/Real",i,.74,.80,.8,90),0,1);O.add(level(thump(C,88,.6,.020,.0012,.5),1),.002,.5);
        Ste M=shelf::take("Rope/Motor",0,.42,2.4,true);if(M.n()){swell(M,1.5,.45);for(Buf* Y:{&M.L,&M.R}){run(*Y,Bq::hp(45));run(*Y,Bq::lp(1500));}O.add(level(M,1),.12,.30);}
        double T=.52,Gap=.46;for(int k=0;k<8;k++){O.add(one(C,"Chain/Clang",k+3*i,.46,.54,.9,42),T,.34+.075*k,k&1?.22:-.22);O.add(level(thump(C,58,.6,.034,.002,.5),1),T,.18+.05*k);T+=Gap;Gap*=.86;}
        Ste W=one(C,"Pater/Wood",i,.62,.70,1.3,60);O.add(W,2.35,.30,.1);Ste Q=one(C,"Creak/Real",i,.66,.74,1.6,120);swell(Q,.25,.5);if(Q.n())O.add(level(Q,1),2.3,.26,-.15);
        return placed(O,stacks(),.16,.9);});
    // Four seconds are eight links of the big chain, and one cabin that rubs along its guide on every way round.
    B.loop("PaterRun",1,-21,[](Rng& C,int){
        const double S=4;Ste O(S);Ste G=shelf::take("Pater/Gate",0,.50,S+.75,true);
        if(G.n()){for(Buf* Y:{&G.L,&G.R}){run(*Y,Bq::hp(42));run(*Y,Bq::lp(900));}O.add(level(loopOf(G,S,.65),1),0,.36);}
        for(int k=0;k<8;k++){const double T=.02+k*S/8+C.u(-.012,.012);Ste K=one(C,"Chain/Clang",k,.42,.48,.75,40);K.draw([](double t){return std::exp(-t/.16);});real::wrap(O,level(K,1),T,.40*C.about(1,.16),k&1?.25:-.25);{const Buf D=level(thump(C,54,.6,.030,.002,.5),1);real::wrap(O,Ste(D,D),T,.30);}real::wrap(O,one(C,"Chain/Link",k,.50,.58,.3,200),T+.09,.13,k&1?.3:-.3);}
        for(int k=0;k<2;k++){Ste Q=one(C,"Creak/Real",k+1,.60,.68,1.3,110);swell(Q,.30,.55);if(Q.n())real::wrap(O,level(Q,1),.7+2.05*k,.17,k?.25:-.25);}
        real::wrap(O,one(C,"Pater/Wood",0,.70,.78,1.1,80),3.1,.10,.1);return O;});
    // The brake drags, the chain falls back half a link, and every cabin on it knocks once.
    B.set("PaterStop",2,-8,-7,[](Rng& C,int i){
        Ste O(3.2);Buf X=rub(C,.78,[](double T){return 540-190*T;},[](double){return .16;},[](double T){return .8*ease(T,0,.12)*(1-ease(T,.55,.78));},.55,.95);O.add(level(X,1),0,.12);
        O.add(one(C,"Chain/Clang",i,.44,.50,1.1,38),.70,.85);O.add(level(thump(C,46,.7,.058,.002,.6),1),.70,.85);O.add(one(C,"Pater/Slam",0,.72,.78,1.7,45),.72,.45);
        double T=.98;for(int k=0;k<5;k++){O.add(one(C,"Pater/Wood",k+i,.70,.90,.7,70),T,.34/(1+.45*k),k&1?.35:-.35);T+=C.u(.16,.26);}
        Ste Q=one(C,"Creak/Real",i+1,.62,.70,1.2,130);swell(Q,.2,.5);if(Q.n())O.add(level(Q,1),1.3,.20);return placed(O,stacks(),.15,.9);});
    walls(B,First,.10);
}

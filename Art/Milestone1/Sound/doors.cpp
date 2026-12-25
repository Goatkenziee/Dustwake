// The quiet things. A porters' hatch in the floor that opens with a key, and the bell of a courier's bicycle, which says: I am here, and I mean no harm.
// Key, iron and hinge are recordings (shelf.py, Hatch/...), so is the bell on its wheel (Bell/Cycle). The models only give them their weight.
#include "bank.h"
#include "real.h"
#include "desk.h"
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
    walls(B,First,.10);
}

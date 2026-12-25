// The two machines that came after the guards. The Kettle was the copper of the laundry and is a drum now; the Diapason is the longest pipe of the chapel organ on a surveyor's legs.
// Nothing in here is an engine: one is a hide, copper, cart iron and fire, the other is tin, leather, a theatre lamp and air.
#include "bank.h"
#include "real.h"
#include "desk.h"
#include "pipes.h"
#include "strings.h"
#include "touch.h"

namespace {
using real::one;
constexpr Stuff Tin{2600,.010};                               // three parts tin, one part lead: it rings once and thinks better of it
void swell(Ste& X,double In,double Out){const double L=X.n()/SR;X.draw([=](double T){return ease(T,0,In)*(1-ease(T,L-Out,L));});}
void dull(Ste& X,double Hz){for(Buf* Y:{&X.L,&X.R})run(*Y,Bq::lp(Hz));}
void clear(Ste& X,double Hz){for(Buf* Y:{&X.L,&X.R})run(*Y,Bq::hp(Hz));}

// ---- a slack hide over ninety litres of air. The air under it pulls its partials to 2:3:4:5; the lowest one only pushes air about and is gone at once.
Body hide(Rng& C,double Hz,double Hold){
    Body B;const double R[]={1,1.504,1.983,2.44,2.89,3.34,3.80,4.25},G[]={1,.80,.60,.42,.29,.20,.13,.09};B.add(Hz*.845,Hold*.15,1.15,0,C.u(0,TAU));
    for(int k=0;k<8;k++)for(int d=0;d<2;d++)B.add(Hz*R[k]*C.about(1,.004)*(1+d*C.u(.003,.011)),C.about(Hold/(1+.34*k),.12),C.sign()*G[k]*C.u(.7,1.1),d?.14:-.14,C.u(0,TAU));
    for(int k=0;k<14;k++)B.add(Hz*C.u(2.2,11),Hold*C.u(.05,.12),C.sign()*.17*C.u(.3,1),C.u(-.2,.2),C.u(0,TAU));return B;}
// the copper it is stretched over: two feet across, dented, patched, full of lime
Body copper(Rng& C,double Hold){Body B=tube(C,Copper,310,2.1,250,Hold,-.12);for(Mode& M:B.M)M.L*=.6,M.R*=.6;B.add(plate(C,Copper,420,360,2.0,Hold*.7,-.2,30,3800),.7);return B;}
// One stroke of a felt beater. Hard 0: it lets the beater fall. Hard 1: it means it.
Ste stroke(Rng& C,double Hz,double Hard,double Hold,int i,double Long=0){
    const double L=Long>0?Long:Hold*1.15+.12;Ste O(L);Buf F(N(.05));knock(F,.0004,1,mix(.0054,.0022,Hard));knock(F,.0004+C.u(.0022,.0050),.10+.24*Hard,.0011);
    O.add(level(hide(C,Hz*C.about(1,.006),Hold).ring(F,L),1),0,1);O.add(level(copper(C,.55).ring(F,std::min(L,.8)),1),.0008,.05+.10*Hard);
    Ste R=one(C,"Kettle/Stroke",i,.74,.86,.25,48);if(R.n()){R.draw([](double T){return std::exp(-T/.075);});O.add(level(R,1),0,.55+.45*Hard);}
    O.add(level(bump(C,190,1900,.0085,.0011),1),0,.15+.22*Hard);              // the felt itself
    O.add(level(thump(C,54,.5,.034,.0034,.5),1),0,.18+.52*Hard);return level(O,1);}
// How the beaters gather speed while it warns: the same sum as in Kettle.cpp, UKettleRig::Walk, so that what one sees is what one hears.
std::vector<double> gathers(){std::vector<double> T{0};double Beat=0;for(double t=0;t<1.15;t+=1/960.){const double Every=mix(.21,.058,std::min(1.,t/1.15));Beat+=1/960.;if(Beat>=Every){Beat-=Every;T.push_back(t);}}return T;}

// ---- an open pipe of spotted metal. Tenor C of an eight foot stop: 130.8 hertz, and every partial of it, for it is open at both ends.
constexpr double Note=130.81;
// Over: how far it is blown over, 0 speaks as it was made to, 1 shouts. Wind(t): the pressure behind it.
template<class W,class B_> Buf flue(Rng& C,double Seconds,double Hz,double Over,W Wind,B_ Bend){
    const double G[]={1,.66,.36,.22,.13,.085,.055,.036,.024,.016,.011,.008};double Ph[12],Sl[12];for(int k=0;k<12;k++){Ph[k]=C.u(0,TAU);Sl[k]=C.u(-.0016,.0016);}
    Buf Sway=wander(C,Seconds,9),Rough=wander(C,Seconds,70),X(N(Seconds));Pole Soft(3200);
    for(int i=0;i<int(X.size());i++){const double T=i/SR,P=Wind(T),F=Hz*(1+Bend(T))*(1+.0022*Sway[i]*(.4+Over));double Y=0;
        for(int k=0;k<12;k++){Ph[k]+=TAU*F*(k+1)*(1+Sl[k]*(k>0))/SR;
            // The higher partials need more pressure, and come first: that is the "tst" with which a pipe begins to speak.
            const double Up=std::pow(G[k],1-.45*Over*std::min(1.,P)),Late=k==0?ease(T,0,.030-.018*Over):k==1?ease(T,0,.010):ease(T,0,.004+.002*k);Y+=Up*Late*std::sin(Ph[k]);}
        X[i]=float(P*(Y*(1+.10*(.3+Over)*Rough[i])+Soft(C.w())*(.30+.9*Over)*(.35+std::exp(-T/.020))));}
    return X;}
Ste shot(Rng& C,int i){                                       // everything behind one closed valve, let go at once
    const double L=1.25,Hz=Note*C.about(1,.004);Ste O(L);
    auto Wind=[](double T){return T<.004?T/.004:std::pow(1-clamp((T-.004)/.92,0.,1.),1.35)*(1+.55*std::exp(-T/.045));};
    Buf A=flue(C,L,Hz,1,Wind,[](double T){return .035*std::exp(-T/.030)-.045*ease(T,.30,.95);}),B=flue(C,L,Hz*.5,.75,Wind,[](double T){return .02*std::exp(-T/.05)-.05*ease(T,.3,.95);});
    O.add(level(A,1),0,.80);O.add(level(B,1),0,.62);warm(O,2.6,.16);O=level(O,1);
    // the front of it: a valve as big as a hand, and air that has nowhere to go
    Ste P=one(C,"Loose/Boom",i,.92,1.02,.55,60);if(P.n()){dull(P,3600);P.draw([](double T){return std::exp(-T/.085);});O.add(level(P,1),0,1.10);}
    O.add(level(thump(C,58,1.1,.050,.0008,.7),1),0,.95);O.add(one(C,"HitWood/Real",i,.52,.60,.3,70),0,.32);
    Ste R=paint2(C,.8,[](double T,double Hz){return hump(T,.0012,.075+.10*300/std::max(Hz,300.))*band(Hz,180,5200,1.1);},.9,.4,256);O.add(level(R,1),0,.55);
    return level(O,1);}
// leather that has hung over a stove for thirty years
Ste leather(Rng& C,double L,double Slow,int i){Ste Q=one(C,"Creak/Real",i,.52*Slow,.60*Slow,L,170);swell(Q,L*.22,L*.4);return Q.n()?level(Q,1):Ste(L);}
}

void engines(Bank& B){
    const size_t First=B.G.size();
    // ---------------------------------------------------------------- the Kettle
    // Rolling, two turns of the cage. The ash runs on stone, every rivet of the tyre ticks, and once a turn the scarf joint knocks. The game turns it faster with the cage.
    B.loop("KettleRoll",1,-23,[](Rng& C,int){
        const double S=5.30,One=S/2;Ste O(S);
        {Ste R=shelf::take("Loose/Roll",0,.46,S+.9,true);if(R.n()){clear(R,46);dull(R,900);O.add(level(loopOf(R,S,.7),1),0,.36);}}
        Ste G=paint2(C,S+.6,[](double,double Hz){return band(Hz,60,330,1.6)+.10*band(Hz,900,3000,1.2);},.92,.4);O.add(level(loopOf(G,S,.5),1),0,.09);
        for(int t=0;t<2;t++){
            for(int k=0;k<16;k++){Ste K=one(C,"Chain/Link",k+t*5,.62,.74,.10,300);dull(K,2600);real::wrap(O,K,t*One+k*One/16+C.u(-.008,.008),.12*C.about(1,.3),C.u(-.25,.25));}
            real::wrap(O,one(C,"HitWood/Real",t+2,.50,.56,.35,55),t*One+.31,.42,-.1);const Buf D=level(thump(C,62,.5,.028,.003,.5),1);real::wrap(O,Ste(D,D),t*One+.31,.20);
            Ste Q=one(C,"Creak/Real",t+1,.92,1.0,.55,420);swell(Q,.12,.25);if(Q.n())real::wrap(O,level(Q,1),t*One+1.1,.050,.2);
        }
        return O;});
    // On its round it lets the beaters fall, one after the other, the way somebody drums on a table with two fingers.
    B.set("KettleTap",6,-14,-12.5,[](Rng& C,int i){Ste O=stroke(C,i&1?98.5:104.0,.24+.06*(i%3),.62,i);dull(O,2600);return placed(O,wards(i%3),.10,.4);});
    // It has decided. One stroke like a door that falls shut, and then faster and faster.
    B.loud("KettleWind",2,-5,-15.5,[](Rng& C,int i){
        Ste O(1.95);const auto T=gathers();const int K=int(T.size());
        for(int k=0;k<K;k++){const double H=k?.26+.62*std::pow(double(k)/K,1.3):1;O.add(stroke(C,k&1?98.8:104.2,H,k?.42:1.05,k*5+i*3,k?.55:1.2),T[k],k?.36+.50*k/K:1,k&1?.18:-.18);}
        // the clockwork in it runs up, and the copper begins to sing along
        Ste M=shelf::take("Rope/Motor",0,.78,1.15,true);if(M.n()){swell(M,1.0,.10);clear(M,90);dull(M,2100);O.add(level(M,1),0,.16);}
        Ste S=paint2(C,1.2,[](double T,double Hz){return std::pow(T/1.2,2.4)*(peakAt(Hz,293,.05)+.6*peakAt(Hz,437,.04)+.35*peakAt(Hz,712,.05));},.8,.5);O.add(level(S,1),0,.13);
        return placed(O,wards(i),.16,.8);});
    // It comes. Thirty-six strokes in two seconds and the whole laundry on wheels.
    B.loop("KettleRush",1,-14.5,[](Rng& C,int){
        const double S=36*.056;Ste O(S);for(int k=0;k<36;k++)real::wrap(O,stroke(C,k&1?98.8:104.2,.62+.2*((k%6)==0),.26,k*7,.40),k*.056+C.u(-.003,.003),.40*C.about(1,.10)*((k%6)==0?1.25:1),k&1?.2:-.2);
        {Ste H=shelf::take("Kettle/Horde",0,.96,S+.6,true);if(H.n())O.add(level(loopOf(H,S,.5),1),0,.62);}
        {Ste R=shelf::take("Loose/Roll",0,1.02,S+.6,true);if(R.n()){clear(R,70);dull(R,1500);O.add(level(loopOf(R,S,.5),1),0,.55);}}
        O.add(real::pour(C,"Chain/Clang",S,[](double){return 9.;},[](double){return 1.;},.52,.66,.35,true,.4,120),0,.20);return O;});
    // Both beaters at once. It goes through the floor.
    B.loud("KettleBlow",3,-2,-11,[](Rng& C,int i){
        Ste O(2.2);for(int k=0;k<2;k++)O.add(stroke(C,k?80.5:83.0,1,1.75,i*4+k,2.1),k*.011,1,k?.16:-.16);O.add(level(thump(C,38,.85,.105,.0028,.6),1),0,1.15);
        Ste P=one(C,"Loose/BoomLow",0,.70,.78,.35,34);if(P.n()){dull(P,420);O.add(P,0,.60);}O.add(level(copper(C,1.3).ring([&]{Buf F(N(.03));knock(F,.0004,1,.0011);return F;}(),1.7),1),.002,.20);
        O.add(crush(C,1.1,90,[](double T){return T<.10?0.:std::exp(-(T-.10)/.24);},1300,6500),0,.055);O.add(one(C,"Chain/Rattle",i,.62,.72,1.0,150),.03,.14);
        warm(O,1.7,.10);return placed(O,stacks(i&1),.20,1.8);});
    // The pot goes over: a dry axle, a wave of coals, and the copper that finds its new balance.
    B.set("KettleTip",2,-9,-7.5,[](Rng& C,int i){
        Ste O(2.0);Ste H=one(C,"Hatch/Hinge",i,.72,.80,.62,120);swell(H,.05,.30);O.add(level(H,1),.02,.42);
        O.add(real::pour(C,"Loose/Rubble",.75,[](double T){return T<.08?0.:46*std::exp(-(T-.08)/.24);},[](double T){return std::exp(-T/.35);},.90,1.25,.20,false,.35,260),.10,.40);
        for(int k=0;k<4;k++){Ste G(1.1);Buf F(N(.03));knock(F,.0004,1,.0030);G.add(level(copper(C,.9).ring(F,1.1),1),0,1);dull(G,1500);O.add(G,.34+.30*k,.42/(1+k*.9),k&1?.2:-.2);O.add(level(thump(C,66,.4,.03,.003,.4),1),.34+.30*k,.30/(1+k));}
        Ste A=paint2(C,1.1,[](double T,double Hz){return ease(T,0,.22)*std::exp(-T/.42)*(band(Hz,90,420,1.5)+.13*band(Hz,1600,6000,1.3));},.9,.4,512);O.add(level(A,1),.12,.13);return O;});
    // It has run out of floor: iron, ash, and a gong nobody meant to strike.
    B.loud("KettleCrash",2,-3,-13,[](Rng& C,int i){
        Ste O(2.0);O.add(one(C,"Chain/Clang",i,.44,.50,1.1,45),0,1);O.add(one(C,"Chain/Clang",i+3,.62,.70,.8,90),.013,.55,.2);O.add(one(C,"HitWood/Real",i+3,.60,.68,.55,60),.004,.65,-.2);O.add(level(thump(C,47,.8,.060,.0016,.6),1),0,.95);
        Buf F(N(.03));clack(C,F,.0004,1,.0007,3,.006);O.add(level(copper(C,1.5).ring(F,1.9),1),.004,.52);O.add(stroke(C,90,.8,.8,i,1.0),.018,.55);O.add(one(C,"Chain/Rattle",i,.80,.9,.9,260),.06,.20);return placed(O,wards(i),.18,1.0);});
    // Somebody was in the way.
    B.set("KettleRam",2,-5,-4,[](Rng& C,int i){
        Ste O(1.1);O.add(level(bump(C,60,420,.050,.0024),1),0,1);O.add(level(thump(C,56,.7,.045,.0016,.6),1),0,.85);O.add(one(C,"Chain/Clang",i+1,.56,.64,.7,80),.003,.42);O.add(stroke(C,99,.5,.4,i,.55),.02,.45);O.add(cloth(C,.4,[](double T){return hump(T,.004,.06);}),0,.30);return O;});
    // The hide goes. A drum without a skin is a pot, and it knows.
    B.set("KettleRip",2,-7,-6,[](Rng& C,int i){
        Ste O(1.4);O.add(stroke(C,106,.9,.35,i,.5),0,.75);for(int k=0;k<3;k++){Ste T=shelf::take("Med/Tear",0,.40+.05*k,.42,true);if(T.n()){clear(T,120);dull(T,3300);swell(T,.01,.16);O.add(level(T,1),.012+.11*k,.62/(1+.3*k),k&1?.25:-.25);}}
        Buf F=slips(C,.34,[](double T){return glide(210,38,T/.34);},.35,.0006);O.add(level(lump(C,Wood,240,.018,-.1,22).ring(F,.45),1),.01,.34);O.add(stroke(C,74,.25,.16,i+1,.3),.42,.32);return O;});
    // Two felt heads on a rag.
    B.set("KettleClonk",2,-10,-9,[](Rng& C,int i){Ste O(.9);for(int k=0;k<2;k++){O.add(stroke(C,72+4*k,.35,.10,i+k,.22),k*.03,.7);Buf F(N(.03));knock(F,.0004,1,.0034);Ste G=level(copper(C,.45).ring(F,.7),1);dull(G,1100);O.add(G,k*.03+.004,.5);}O.add(level(bump(C,140,900,.03,.003),1),.002,.4);return O;});
    // The fire is out. The clockwork runs down, the cage finds its lean, and one beater falls once more on its own.
    B.set("KettleCold",1,-7,-6,[](Rng& C,int){
        Ste O(4.4);Ste A=paint2(C,2.4,[](double T,double Hz){return hump(T,.02,.62)*(band(Hz,700,7500,1.2)+.35*band(Hz,140,520,1.5));},.85,.3,512);O.add(level(A,1),0,.42);O.add(level(thump(C,46,.7,.06,.002,.6),1),0,.8);O.add(one(C,"Chain/Clang",2,.46,.50,1.2,44),.01,.75);
        Buf F(N(.03));knock(F,.0004,1,.0014);O.add(level(copper(C,2.0).ring(F,2.4),1),.02,.40);
        double T=.22,Gap=.052;for(int k=0;k<20&&T<3.1;k++){O.add(one(C,"Chain/Link",k,1.25,1.45,.06,900),T,.20*(1-.02*k),.2);T+=Gap;Gap*=1.14;}
        for(int k=0;k<5;k++){const double At=.62+.42*k-.02*k*k;O.add(one(C,"HitWood/Real",k,.52,.60,.35,60),At,.46/(1+k*.8),k&1?.25:-.25);O.add(level(thump(C,58,.4,.03,.003,.5),1),At,.40/(1+k*.8));}
        O.add(stroke(C,99,.20,.75,3,1.0),3.25,.42);return placed(O,wards(1),.13,.7);});

    // ---------------------------------------------------------------- the Diapason
    // The lamp in its nose: carbon rods, a hum of the mains, and a small wheel that turns the pipe from one end of the hall to the other.
    B.loop("PipeHum",1,-27,[](Rng& C,int){
        const double S=4;Ste O(S);{Ste A=shelf::take("Arc/Run",0,.62,S+.7,true);if(A.n()&&A.n()/SR>=S+.6){clear(A,80);dull(A,2600);O.add(level(loopOf(A,S,.6),1),0,.34);}}
        Buf H=draw(S,[&](double T){const double W=TAU*100*T;return .9*std::sin(W)+.5*std::sin(2*W+1)+.30*std::sin(3*W+2)+.22*std::sin(4*W)+.12*std::sin(6*W+.6);});O.add(level(H,1),0,.20);
        for(int k=0;k<22;k++){Ste K=one(C,"Chain/Link",k,1.5,1.8,.05,1400);real::wrap(O,K,k*S/22,.050*((k%11)==0?1.7:1),.1);}
        Ste L=paint2(C,S+.5,[](double T,double Hz){return (1+.4*std::sin(T*5.1))*band(Hz,900,3600,1.4);},.8,.3);O.add(level(loopOf(L,S,.4),1),0,.10);return O;});
    // It has found somebody. The iris snaps to a point, and the pipe says one short word, the way an organ builder taps a key to hear whether it is in tune.
    B.set("PipeFind",2,-6,-5,[](Rng& C,int i){
        Ste O(1.2);for(int k=0;k<3;k++)O.add(one(C,"Chain/Link",k+i*3,1.0,1.15,.09,600),k*.021,.36+.12*k,.12*(k-1));O.add(one(C,"Breaker/Real",i,1.25,1.35,.25,300),.066,.55);
        Buf T=flue(C,.34,Note*(i?1.004:1),.30,[](double T){return ease(T,0,.012)*(1-ease(T,.13,.24));},[](double T){return .05*std::exp(-T/.014);});O.add(level(T,1),.085,.95);
        return placed(O,stacks(i),.22,1.2);});
    // 1.7 seconds: the board falls, the folds open one by one, air is drawn in through a flap, and the pipe begins to whisper. Then .42 of nothing but the lamp and one thin overtone.
    B.set("PipeBreath",2,-8,-7,[](Rng& C,int i){
        const double In=1.70,Held=.42;Ste O(In+Held);O.add(leather(C,1.25,1,i),0,.40,-.1);O.add(leather(C,.9,1.25,i+1),.7,.26,.12);
        for(int k=0;k<6;k++){O.add(level(bump(C,150,1100,.024,.004),1),.10+k*.235,.20+.03*k,k&1?.2:-.2);}
        Ste A=paint2(C,In,[=](double T,double Hz){const double P=T/In,Mid=260*std::pow(7.5,P);return std::pow(P,.8)*(1-ease(T,In-.035,In))*(peakAt(Hz,Mid,.55)+.35*band(Hz,150,900,1.4));},.85,.35,512);O.add(level(A,1),0,.95);
        Buf W=flue(C,In+Held,Note,.12,[=](double T){return T<In?.10+.55*std::pow(T/In,3):.65*(1-ease(T,In,In+.05));},[=](double T){return -.030+.030*std::min(1.,T/In);});for(float& X:W)X*=.6f;O.add(level(W,1),0,.24);
        O.add(one(C,"HitWood/Real",i,.62,.70,.25,90),In,.42);
        Buf Thin=draw(In+Held,[&,Ph=0.](double T)mutable{Ph+=TAU*Note*12*(1+.0015*std::sin(TAU*11*T))/SR;return std::sin(Ph)*ease(T,In-.25,In)*(1-ease(T,In+Held-.02,In+Held))*(1+.4*std::sin(TAU*11*T));});O.add(level(Thin,1),0,.045);return O;});
    // One note. Near it, in the hall, and from the other end of the house.
    B.loud("PipeNote",3,-1,-8.5,[](Rng& C,int i){Ste O=shot(C,i);O.size(N(1.6));return placed(O,wards(i),.16,.5);});
    B.loud("PipeNoteHall",2,-4,-14,[](Rng& C,int i){Ste X=shot(C,i);const double L=4.4;Ste O=through(sumOf(X),stacks(i),N(L));O.draw([=](double T){return 1-ease(T,L-1.6,L);});clear(O,42);return level(O,1);});
    B.loud("PipeNoteFar",2,-7,-19,[](Rng& C,int i){Ste X=shot(C,i+1);dull(X,1150);const double L=3.6;Ste O=through(sumOf(X),stacks(i+1),N(L));O.add(X,0,.22);dull(O,900);O.draw([=](double T){return ease(T,0,.012)*(1-ease(T,L-1.4,L));});clear(O,48);return level(O,1);});
    // The folds hang empty. It takes its time.
    B.set("PipeSag",2,-15,-13,[](Rng& C,int i){Ste O(2.3);O.add(leather(C,1.7,.82,i),.05,.75);for(int k=0;k<5;k++)O.add(level(bump(C,120,800,.03,.005),1),.12+.30*k,.30/(1+.25*k),k&1?.2:-.2);
        Ste A=paint2(C,1.6,[](double T,double Hz){return hump(T,.12,.45)*peakAt(Hz,520-190*T,.7);},.85,.35,512);O.add(level(A,1),.02,.40);return O;});
    // An iron point on tiles, and the ash above it.
    B.set("PipeStep",4,-13,-11.5,[](Rng& C,int i){Ste O(.7);O.add(one(C,"Chain/Link",i,.55,.66,.18,240),0,.55);O.add(one(C,"HitWood/Real",i,.86,.98,.3,120),.004,.60);O.add(level(thump(C,92,.5,.020,.0014,.5),1),0,.38);if(i&1){Ste Q=one(C,"Creak/Real",i,1.1,1.2,.35,400);swell(Q,.06,.18);if(Q.n())O.add(level(Q,1),.08,.12);}return O;});
    // The glass bursts and the rods burn on for a moment without it.
    B.set("PipeBlind",1,-5,-4,[](Rng& C,int i){Ste O(2.2);O.add(one(C,"HitGlass/Real",2,.70,.76,1.2,160),0,1);O.add(one(C,"HitGlass/Real",4,.92,1.0,.9,300),.02,.55,.2);O.add(level(shards(C,1.4,16,[](double T){return T<.16?0.:std::exp(-(T-.16)/.30);},70),1),0,.34);
        Ste A=shelf::take("Arc/Run",0,.95,1.5,true);if(A.n()){Buf W=wander(C,1.5,18);A.draw([&,k=0](double T)mutable{const int j=std::min(k++,int(W.size())-1);return std::exp(-T/.42)*(W[j]>.1?1.:.12);});clear(A,220);O.add(level(A,1),.03,.55);}
        O.add(level(thump(C,120,.6,.014,.0006,.7),1),0,.5);(void)i;return O;});
    // The bellows have a hole as long as a hand. Every breath whistles from now on.
    B.set("PipeTorn",1,-7,-6,[](Rng& C,int){Ste O(2.4);for(int k=0;k<3;k++){Ste T=shelf::take("Med/Tear",0,.44+.05*k,.40,true);if(T.n()){clear(T,140);dull(T,3600);swell(T,.008,.15);O.add(level(T,1),.09*k,.72/(1+.35*k),k&1?.2:-.2);}}
        Ste A=paint2(C,2.0,[](double T,double Hz){return hump(T,.03,.62)*(peakAt(Hz,880-240*T,.20)+.55*peakAt(Hz,1720-420*T,.18)+.4*band(Hz,300,1500,1.3));},.85,.35,512);O.add(level(A,1),.05,.62);O.add(leather(C,1.4,1.1,1),.35,.24);return O;});
    // It falls over its own legs, and what was left in the bellows goes through the pipe.
    B.set("PipeFall",1,-4,-3,[](Rng& C,int){Ste O(4.2);Buf F(N(.04));clack(C,F,.0004,1,.0012,3,.007);Body P=tube(C,Tin,82,2.4,1650,.55,-.1);
        O.add(level(P.ring(F,1.3),1),.42,.85);O.add(level(P.ring(F,1.1),1),.80,.36,.15);O.add(one(C,"Chain/Clang",1,.60,.66,1.0,60),.42,.62);for(int k=0;k<4;k++)O.add(one(C,"HitWood/Real",k,.62,.80,.45,70),.05+.13*k+(k>1?.18:0),.62/(1+.25*k),k&1?.3:-.3);
        O.add(level(thump(C,50,.7,.055,.002,.6),1),.42,.95);O.add(one(C,"HitGlass/Rain",0,.90,1.0,.8,500),.46,.30);
        Buf W=flue(C,3.0,Note,.18,[](double T){return ease(T,0,.25)*std::exp(-T/1.05)*(1+.25*std::sin(TAU*(3.2-.6*T)*T));},[](double T){return -.10*T-.05*T*T;});O.add(level(W,1),.95,.46);O.add(leather(C,1.4,.80,2),1.3,.28);return placed(O,stacks(1),.18,1.0);});
    walls(B,First,.07);
}

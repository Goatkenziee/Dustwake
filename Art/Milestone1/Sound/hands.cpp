// What the hands do to a gun. Every contact is three things: the part rings, the edge clicks, and the weight of hand and stock stands behind it.
#include "bank.h"
#include "source.h"
#include "touch.h"
#include "real.h"

namespace {
Body housing(Rng& C,double Hold=.05){Body B=plate(C,Steel,235,60,1.9,Hold,-.35,44,9000);B.add(plate(C,Steel,150,46,1.2,Hold*.7,-.3,30,8000),.7);B.add(bar(C,Steel,330,12,11,Hold,-.25,18),.35);return B;}
Body magazine(Rng& C){Body B=plate(C,Steel,192,64,.9,.032,-.25,40,9000);B.add(plate(C,Steel,64,26,.9,.025,-.2,16,9000),.5);return B;}
Body lever(Rng& C){return bar(C,Steel,C.about(34,.12),9,4,.028,-.15,18);}
// A real contact out of the recorded hands lies inside every one of ours: heavy ones play it slower.
Ste touch(Rng& C,const Body& B,double Width,int Chatter,double Weight,double Edge,double Tone=175){
    Buf F(N(.12));clack(C,F,.0003,1,Width,Chatter,.0016);Ste O=level(B.ring(F,.4),1);Buf E=through(F,{Bq::hp(1700),Bq::lp(9000)});O.add(level(E,1),0,Edge);O.add(bump(C,Tone*.55,Tone*2.6,.0075,.0007),0,Weight);
    O.add(level(layer("Hands","","Click",C.pick(997),C,Ste(E,E),260,9500,C.about(clamp(1.28-.55*Weight,.62,1.25),.07)),1),0,.85);return level(O,1);}
// Steel drawn along steel: it catches, lets go, catches again, and stays far below the clicks at both ends.
Ste drag(Rng& C,Body B,double L,double From,double To,double Hiss=.5){
    for(Mode& M:B.M)M.T60*=.3;Buf Q=wander(C,L,34),Z=wander(C,L,150);auto W=[&](double T){int i=std::min(int(T*SR),int(Q.size())-1);return ease(T,-.002,L*.25)*(1-ease(T,L*.7,L))*std::exp(.6*Q[i]+.5*Z[i]-.3);};
    Buf F=slips(C,L,[=](double T){return mix(From,To,T/L);},.7,.00016);shape(F,[&](double T){return W(T)*C.u(.1,1);});Buf G=grit(C,L,[](double){return 700.;},1.9,.00005,.00022);shape(G,W);sum(F,G);
    Ste O=level(B.ring(F,L+.05),1);O.add(level(paint2(C,L,[&](double T,double Hz){return W(T)*band(Hz,620,3600,1.5);},.95,.6,256),1),0,Hiss*.6);O.eq({Bq::lp(8500)});return level(O,.42);}
Ste rounds(Rng& C,double L,int Count){Ste O(L+.1);for(int k=0;k<Count;k++){Buf F(N(.01));knock(F,.0002,1,.00006);O.add(level(tube(C,Brass,5.6,.6,39,.035,-.2).ring(F,.08),1),C.u(0,L),C.u(.3,1),C.u(-.25,.25));}return O;} // cartridges shifting in their box
}

void hands(Bank& B){
    const size_t First=B.G.size();
    B.set("MagOut",3,-13,-11,[](Rng& C,int){Ste O(.52);O.add(touch(C,lever(C),.00009,1,.25,.4),0,.42);double T=C.u(.030,.044);O.add(touch(C,housing(C),.00016,3,.45,.35),T,.95);double L=C.u(.060,.095);O.add(drag(C,magazine(C),L,900,520,.6),T+.008,.46);O.add(touch(C,magazine(C),.0004,2,.5,.18,210),T+L+.012,.42);O.add(rounds(C,.09,3),T+L+.015,.10);O.add(level(cloth(C,.2,[](double t){return hump(t,.03,.05);},600,4200),1),T+.03,.10);return O;});
    B.set("MagIn",3,-17,-8,[](Rng& C,int){Ste O(.62);double T=0;for(int k=0;k<2+C.pick(2);k++){O.add(touch(C,magazine(C),.0003,1,.3,.25),T,C.u(.22,.42));T+=C.u(.022,.042);}double L=C.u(.050,.075);O.add(drag(C,magazine(C),L,480,1100,.6),T,.44);T+=L;O.add(touch(C,housing(C,.065),.00022,3,.85,.42,150),T,1);O.add(touch(C,lever(C),.00006,2,.1,.5),T+C.u(.005,.009),.52);O.add(touch(C,magazine(C),.0006,1,.4,.1),T+.002,.35);O.add(rounds(C,.05,3),T+.012,.10);return O;});
    B.set("MagTap",2,-13,-11,[](Rng& C,int){Ste O(.32);Buf P=level(paint(C,.09,[](double T,double Hz){return hump(T,.0006,.010)*band(Hz,190,1700,1);},256),1);O.add(P,0,.62);O.add(touch(C,magazine(C),.0011,2,.9,.08,135),.0006,.9);O.add(touch(C,housing(C),.0005,1,.3,.12),.002,.34);O.add(rounds(C,.04,3),.006,.14);return O;});
    B.set("BoltBack",3,-19,-9,[](Rng& C,int){Ste O(.46);O.add(touch(C,lever(C),.0001,1,.15,.35),0,.36);double L=C.u(.075,.105);O.add(drag(C,housing(C,.035),L,620,1350,.62),.012,.60);O.add(spring(C,L,1900,5200),.012,.10);double T=.012+L;O.add(touch(C,housing(C,.06),.00018,3,.60,.42),T,1);O.add(touch(C,lever(C),.00007,2,.1,.4),T+C.u(.007,.012),.24);return O;});
    B.set("BoltHome",3,-10,-8,[](Rng& C,int){Ste O(.50);O.add(touch(C,lever(C),.00008,1,.1,.4),0,.30);double L=C.u(.026,.036);O.add(drag(C,housing(C,.03),L,1500,2900,.7),.004,.46);O.add(touch(C,housing(C,.07),.00016,4,.95,.46,140),.004+L,1);O.add(touch(C,bar(C,Steel,410,18,18,.09,-.3,20),.0003,1,.2,.1),.005+L,.24);O.add(spring(C,.16,1700,4600),.006+L,.06);return O;});
    // The pump of Vespers: two action bars, a leather grip, and a brass shell on its way
    B.set("PumpBack",3,-10,-8.5,[](Rng& C,int){Ste O(.50);O.add(touch(C,lever(C),.00012,1,.3,.35),0,.42);double L=C.u(.055,.078);Body A=housing(C,.05);A.add(tube(C,Steel,14,1.2,480,.07,-.4),.5);O.add(drag(C,A,L,540,1500,.55),.008,.72);O.add(touch(C,A,.00024,4,1,.36,130),.008+L,1);O.add(touch(C,tube(C,Brass,10.2,.6,64,.05,-.2),.0001,2,0,.2),.012+L,.20);return O;});
    B.set("PumpHome",3,-9.5,-8,[](Rng& C,int){Ste O(.50);double L=C.u(.045,.062);Body A=housing(C,.055);A.add(tube(C,Steel,14,1.2,480,.07,-.4),.5);O.add(touch(C,A,.0004,1,.35,.14),0,.34);O.add(drag(C,A,L,1500,760,.55),.006,.66);O.add(touch(C,A,.0002,4,1.15,.42,118),.006+L,1);O.add(touch(C,lever(C),.00006,2,.1,.5),.012+L,.40);return O;});
    B.set("ShellIn",5,-14,-12,[](Rng& C,int){Ste O(.42);Body S=tube(C,Brass,10.2,.6,64,.045,-.25);O.add(touch(C,S,.00012,2,.25,.3),0,.62);double L=C.u(.055,.10);O.add(drag(C,S,L,420,780,.45),.014,.44);O.add(spring(C,L,1200,3300),.02,.10);double T=.016+L;O.add(touch(C,housing(C,.04),.0002,2,.55,.35),T,.85);O.add(touch(C,lever(C),.00006,1,0,.5),T+C.u(.004,.008),.42);return O;});
    // The straight pull of Knell, one hand, four sounds
    B.set("RifleUp",2,-14,-12,[](Rng& C,int){Ste O(.30);O.add(touch(C,lever(C),.00012,2,.35,.35),0,.80);O.add(drag(C,bar(C,Steel,120,16,16,.03,-.3,20),.05,700,500,.4),.008,.36);O.add(touch(C,housing(C,.04),.0003,1,.5,.2),.060,.60);return O;});
    B.set("RifleBack",2,-12,-10,[](Rng& C,int){Ste O(.46);double L=C.u(.10,.13);Body A=bar(C,Steel,190,18,18,.05,-.3,24);A.add(housing(C,.04),.6);O.add(touch(C,A,.0003,1,.3,.2),0,.36);O.add(drag(C,A,L,640,1150,.7),.004,.70);O.add(touch(C,housing(C,.07),.0002,3,.9,.36,135),.004+L,1);return O;});
    B.set("RifleHome",2,-12,-10,[](Rng& C,int){Ste O(.46);double L=C.u(.085,.11);Body A=bar(C,Steel,190,18,18,.05,-.3,24);A.add(housing(C,.04),.6);O.add(drag(C,A,L,1000,620,.7),0,.62);O.add(touch(C,tube(C,Brass,6,.8,54,.05,-.2),.0001,1,0,.3),L*.45,.24);O.add(touch(C,housing(C,.07),.00022,2,.85,.34,140),L,1);return O;});
    B.set("RifleDown",2,-12,-10,[](Rng& C,int){Ste O(.36);O.add(drag(C,bar(C,Steel,120,16,16,.03,-.3,20),.04,500,900,.4),0,.34);O.add(touch(C,housing(C,.08),.00018,3,.8,.45,160),.040,1);O.add(touch(C,bar(C,Steel,640,21,21,.4,-.3,14),.0004,1,0,.05),.042,.10);return O;});B.G.back().Late=9; // the tines hear it too; the slide before the click is soft
    B.set("DryClick",3,-16,-14,[](Rng& C,int){Ste O(.22);O.add(touch(C,lever(C),.0002,0,.2,.2),0,.20);O.add(touch(C,housing(C,.03),.00008,2,.35,.55),C.u(.006,.010),1);O.add(touch(C,bar(C,Steel,380,17,17,.08,-.2,16),.0001,0,0,.1),.009,.14);return O;});
    B.set("Raise",3,-18,-16,[](Rng& C,int i){Ste O(.60);double L=C.u(.26,.36);auto W=[=](double T){return std::exp(-std::pow((T-L*.4)/(L*.24),2));};O.add(level(cloth(C,L+.15,W,480,4200,1.1),1),0,.70);O.add(buckle(C),C.u(.03,.08),.22,.3);O.add(touch(C,housing(C,.04),.0009,1,.9,.08,150),L*.72,.62);O.add(touch(C,lever(C),.0001,1,0,.4),L*.72+C.u(.01,.03),.20);if(i==1)O.add(rounds(C,.05,2),L*.74,.12);return O;});
    B.set("Lower",3,-20,-18,[](Rng& C,int){Ste O(.60);double L=C.u(.28,.40);auto W=[=](double T){return std::exp(-std::pow((T-L*.35)/(L*.26),2));};O.add(level(cloth(C,L+.15,W,380,3400,1.1),1),0,.80);O.add(touch(C,housing(C,.03),.0014,1,.9,.05,140),C.u(.02,.05),.40);O.add(buckle(C),L*.6,.20,-.3);return O;});
    B.set("Rattle",4,-19,-17,[](Rng& C,int){Ste O(.46);int K=4+C.pick(3);double T=0;for(int k=0;k<K;k++){int W=C.pick(3);O.add(touch(C,W==0?housing(C,.03):W==1?magazine(C):lever(C),C.u(.00012,.0005),1,.4,.25),T,C.u(.25,1),C.u(-.15,.15));T+=C.about(.034,.5);}O.add(rounds(C,.12,4),.01,.14);O.add(level(cloth(C,.25,[](double t){return hump(t,.03,.06);},700,4000),1),0,.20);return O;});
    B.set("Tick",4,-26,-24,[](Rng& C,int i){Ste O(.40);int K=1+i%2;for(int k=0;k<K;k++){Buf F(N(.004));knock(F,.0002,1,.00004);knock(F,.0002+C.u(.0008,.0022),.4,.00003);Body B=bar(C,Steel,C.u(40,80),C.u(8,14),2.6,.05,-.45,20);B.add(plate(C,Steel,C.u(70,120),40,1.6,.035,-.35,40,13000),.8);O.add(level(B.ring(F,.2),1),k*C.u(.06,.13),k?.5:1,C.u(-.2,.2));}return O;}); // hot steel letting go of its heat
    // Real magazines, bolts and pumps on top. The names on the left are folders that shelf.py fills.
    real::lay(B,"MagOut",.40,{{"MagOut/Real",1,.94,1.05}},4);real::lay(B,"MagIn",.42,{{"MagIn/Real",1,.93,1.04}},5);real::lay(B,"MagTap",.55,{{"MagTap/Real",1,.92,1.02}});
    real::lay(B,"BoltBack",.40,{{"BoltBack/Real",1,.95,1.06}});real::lay(B,"BoltHome",.42,{{"BoltHome/Real",1,.94,1.05}});
    real::lay(B,"PumpBack",.38,{{"PumpBack/Real",1,.92,1.03}});real::lay(B,"PumpHome",.38,{{"PumpHome/Real",1,.92,1.03}});real::lay(B,"ShellIn",.38,{{"ShellIn/Real",1,.94,1.08}});
    real::lay(B,"RifleBack",.45,{{"BoltBack/Real",.9,.80,.90}});real::lay(B,"RifleHome",.45,{{"BoltHome/Real",.9,.80,.90}});real::lay(B,"DryClick",.45,{{"DryClick/Real",1,.9,1.1}},4);
    walls(B,First,.11);
}

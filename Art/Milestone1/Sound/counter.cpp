// Badges, the radio, and the few sounds the screen makes. The screen is a post office: keys, switches, a counter, a till.
#include "bank.h"
#include "real.h"
#include "desk.h"
#include "spark.h"
#include "strings.h"
#include "touch.h"

namespace {
Body enamel(Rng& C){ // five centimetres of struck copper with glass melted on: it rings high and short, and the pin behind it chatters
    Body B;const double R[]={1,1.03,1.73,2.33,2.38,3.41,3.9,4.7},F=3150*C.about(1,.03);for(int k=0;k<8;k++)for(int d=0;d<2;d++)B.add(F*R[k]*(1+d*C.u(.002,.009)),C.about(.24/(1+k*.32),.2),C.u(.4,1)/(1+k*.28),C.u(-.15,.15),C.u(0,TAU));B.add(bar(C,Steel,38,1.4,1.4,.05,-.2,12),.25);return B;}
Ste press(Rng& C,double Weight,double Tone){ // a key of the counter: bakelite, a leaf spring, a brass stop
    Ste O(.16);Buf F(N(.03));clack(C,F,.0003,1,.00016,2,.004);O.add(level(bar(C,Bone,34,18,7,.020,-.4,18).ring(F,.1),1),0,1);O.add(level(bar(C,Brass,46,9,2.2,.045,-.2,18).ring(F,.13),1),0,.45);O.add(level(through(F,{Bq::hp(1500),Bq::lp(8000)}),1),0,.4);O.add(bump(C,Tone*.6,Tone*2.6,.006,.0006),0,Weight);return level(O,1);}
Ste crackle(Rng& C,double L,double Rate,double Low=420,double High=2900){Buf X(N(L));double T=.002;while(T<L-.02){discharge(C,X,T+.004,C.power(.03,1,1.7));T-=std::log(1-C.u())/Rate;}run(X,Bq::hp(Low));run(X,Bq::lp(High));return Ste(X,X);}
Buf ether(Rng& C,double L,double Low=330,double High=2700){Buf X=paint(C,L,[=](double,double Hz){return band(Hz,Low,High,3)*(1+.8*peakAt(Hz,1250,.5));});return X;}
Buf headset(Buf X){return through(std::move(X),{Bq::hp(310),Bq::hp(280),Bq::bell(1150,1.2,6),Bq::bell(2250,2,4),Bq::lp(3600),Bq::lp(4200)});} // the little horn in the headset
}

void counter(Bank& B){
    const size_t First=B.G.size();
    B.set("BadgeDrop",2,-11,-9.5,[](Rng& C,int i){Ste O(1.25);Body E=enamel(C);Buf F(N(1));bounce(C,F,.0004,1,.00005,.155+.03*i,.58,4);double T=.36+.05*i,Gap=.050,G=.20;while(T<.95&&Gap>.007){knock(F,T,G,.00005);T+=Gap;Gap*=.87;G*=.92;}O.add(level(E.ring(F,1.15),1),0,.9);O.add(level(lump(C,Clay,300,.022,-.3,28).ring(F,1),1),0,.34);O.add(bump(C,240,1400,.005,.0005),0,.4);return O;}); // it spins itself to rest
    B.set("BadgeTake",2,-13,-11.5,[](Rng& C,int i){Ste O(.55);Buf F(N(.2));clack(C,F,.0004,1,.00005,2,.006);knock(F,.088+.02*i,.45,.00006);Body E=enamel(C);for(Mode& M:E.M)M.T60*=.45;O.add(level(E.ring(F,.35),1),0,.9);O.add(crush(C,.09,1500,[](double T){return hump(T,.004,.03);},1400,9000,.2),0,.16);O.add(level(cloth(C,.3,[](double T){return hump(T,.05,.07);}),1),.07,.34);O.add(bump(C,190,900,.006,.0006),.002,.4);return O;});
    // Eleven tonnes on a disc of copper: the lever, the fall, the blow, the frame that answers, the plate let go.
    B.set("BadgeStamp",2,-4,-3,[](Rng& C,int i){Ste O(1.75);const double At=.24+.03*i;Body Fr=plate(C,Iron,1300,700,48,.34,-.45,70,6000);Fr.add(bar(C,Steel,900,130,130,.5,-.4,24),.7);Buf L(N(.1));clack(C,L,.0003,1,.0003,2,.012);O.add(level(bar(C,Steel,420,34,18,.12,-.3,26).ring(L,.3),1),0,.20);O.add(level(cloth(C,At,[=](double T){return ease(T,.02,At);},200,2600,.4),1),.01,.10);
        Buf F(N(.12));clack(C,F,.0004,1,.00045,4,.007);O.add(level(Fr.ring(F,1.2),1),At,.95);O.add(level(thump(C,49,.7,.062,.0018,.9),1),At,.95);O.add(bump(C,75,800,.018,.0008),At,.85);O.add(level(through(F,{Bq::hp(1600),Bq::lp(9000)}),1),At,.40);O.add(level(enamel(C).ring(F,.35),1),At+.003,.22);Buf R(N(.05));clack(C,R,.0003,1,.0004,3,.01);O.add(level(Fr.ring(R,.5),1),At+.42,.17);O.add(spring(C,.11,520,2200),At+.36,.10);warm(O,1.5,.12);return placed(O,wards(i),.10,.5);});

    // The carrier opens: relay, a breath of ether, a voice could come now. And shuts, with the tail every old set has.
    B.set("RadioOpen",2,-14,-13,[](Rng& C,int i){Ste O(.42);O.add(press(C,.4,320),0,.55);const double L=.30;Buf X=ether(C,L);double P=0;for(int n=0;n<int(X.size());n++){double T=n/SR;P+=TAU*(1900*std::exp(-T/.035)+(i?660:590))/SR;X[n]=float(X[n]*(1.5*std::exp(-T/.018)+.42)+.16*std::sin(P)*std::exp(-T/.05));}shape(X,[=](double T){return ease(T,0,.003)*(1-ease(T,L*.55,L));});X=headset(X);warm(X,1.8,.15);O.add(level(X,1),.022,.9);O.add(level(crackle(C,.2,60),1),.02,.25);return O;});
    B.set("RadioClose",2,-14,-13,[](Rng& C,int i){Ste O(.40);const double L=.17+.03*i;Buf X=ether(C,L);shape(X,[=](double T){return ease(T,0,.004)*(1+.9*ease(T,L*.55,L*.8))*(1-ease(T,L*.93,L));});X=headset(X);warm(X,2,.15);O.add(level(X,1),0,.85);Buf K(N(.03));stroke(K,.0006,1,300);O.add(level(headset(K),1),L,.6);O.add(press(C,.35,260),L+.012,.5);return O;});
    B.loop("RadioBed",1,-32,[](Rng& C,int){const double S=2;Buf W=wander(C,S+.7,3),X=ether(C,S+.7);shape(X,[&](double T){return std::exp(.35*W[std::min(int(T*SR),int(W.size())-1)]);});Ste A(X,X);A=level(A,1);A.add(level(crackle(C,S+.7,16),1),0,.5);Ste O=loopOf(A,S,.45);O=level(O,1);Buf H=hum(C,S,2,0,100,true);O.add(level(round(H,[](Buf& Y){run(Y,Bq::hp(240));run(Y,Bq::lp(1200));}),1),0,.12);
        O.add(draw(S,[](double T){return .035*std::sin(TAU*1420*T+3.2*std::sin(TAU*T/2)+1.1*std::sin(TAU*3*T/2+1));}),0,1);for(Buf* X0:{&O.L,&O.R})*X0=round(*X0,[](Buf& Y){Y=headset(Y);warm(Y,1.6,.1);});return O;}); // hiss, a mains hum, and a far carrier drifting by

    B.set("UiMove",2,-20,-18.5,[](Rng& C,int i){Ste O(.07);Buf F(N(.02));clack(C,F,.0003,1,.00007,1,.0025);O.add(level(bar(C,Bone,i?21:24,9,4,.012,-.3,14).ring(F,.05),1),0,1);O.add(level(through(F,{Bq::hp(1900),Bq::lp(7000)}),1),0,.35);return O;});
    B.set("UiPick",2,-15,-14,[](Rng& C,int i){Ste O(.24);O.add(press(C,.75,i?210:240),0,1);Ste U=press(C,.2,380);O.add(U,.062+.008*i,.30);return O;});
    B.set("UiBack",1,-17,-16,[](Rng& C,int){Ste O(.2);O.add(press(C,.25,420),0,.55);O.add(press(C,.6,190),.045,.8);return O;});
    B.set("UiDeny",1,-14,-13,[](Rng& C,int){Ste O(.42);for(int k=0;k<2;k++){O.add(bump(C,95,460,.013,.0012),k*.112,.8);Buf F(N(.03));clack(C,F,.0003,1,.0006,3,.006);O.add(level(plate(C,Iron,150,90,5,.05,-.5,26,4000).ring(F,.2),1),k*.112,.7);}Buf H=hum(C,.2,3.2,.7,100);shape(H,[](double T){return ease(T,0,.006)*(1-ease(T,.13,.19));});run(H,Bq::bell(700,1.2,6));run(H,Bq::lp(2600));O.add(level(H,1),.004,.26);return O;}); // the bolt does not move, and the coil complains
    // The till: drawer catch, wheels of the counter, coins, one stroke of the bell.
    B.set("UiMoney",2,-13,-12,[](Rng& C,int i){Ste O(.95);O.add(press(C,.7,200),0,.8);for(int k=0;k<5+2*i;k++)O.add(press(C,.05,500),.045+k*.021,.16*C.u(.7,1));Body E;const double Rr[]={1,1.006,2.71,2.73,5.1,8.0};for(int k=0;k<6;k++)E.add((i?2349.3:2093)*Rr[k],k<2?.75:k<4?.38:.18,k<2?1-.3*k:k<4?.5:.3,C.u(-.1,.1),C.u(0,TAU));Buf F(N(.02));knock(F,.0003,1,.00009);O.add(level(E.ring(F,.7),1),.205+.04*i,.42);Buf K(N(.4));bounce(C,K,.0004,1,.00004,.052,.8,6);O.add(level(enamel(C).ring(K,.5),1),.075,.30,.15);return O;});
    real::lay(B,"RadioOpen",.75,{{"Radio/Burst",.55,.98,1.05,.018}});real::lay(B,"RadioClose",.75,{{"Radio/Burst",.50,.98,1.05,.004}});real::lend(B,"RadioBed",.60,"Radio/Long",.55);
    for(size_t g=First;g<B.G.size();g++)if(B.G[g].Name=="BadgeDrop"||B.G[g].Name=="BadgeTake"){Bank One;One.G.push_back(B.G[g]);walls(One,0,.12);B.G[g]=One.G[0];}
}

// Ten guns and the Choir's rifle. Each shot is a real one, whole: crack, boom and the half second of torn air behind them, brought up to where an ear
// beside the gun has it (roar.h). A second, slower real shot carries the weight, the crack of a fast rifle sits on the front. Nothing in here rings or hums:
// a tone behind a bang turns it into a drum. The place it is fired in is computed from the plan of the map (rooms.h).
//   How it is judged: a trained sound recogniser has to call it gunfire, alone and out of the game's own mix (Art/Milestone1/Sound/judge.py).
#include "bank.h"
#include "desk.h"
#include "real.h"
#include "roar.h"
#include "rooms.h"
#include "source.h"
#include "spark.h"
#include "touch.h"

namespace {
struct Load{
    const char* Name;
    double Speed,Long;              // of the leading recording: how fast it runs, and how much its fall is stretched
    std::array<double,5> Tone;      // dB for lows, body, middle, highs, air
    double Under,Slow;              // the heavy shot below: level and speed
    double Snap;                    // the crack of a fast rifle on the front
    double Hard;                    // how far it is pressed against the ceiling
    double Hall;                    // seconds of the shot the rooms get to hear
};
const Load Cinder {"Cinder", 1.02, .82,{ 1.5, 1.5, 0, 1, 0}, .55,.62, .34, 2.9, .34};
const Load Vespers{"Vespers", .94,1.10,{ 3,   2,   0, 0, 0}, .70,.56, .26, 3.0, .50};
const Load Knell  {"Knell",   .97,1.30,{ 2,   1,   0, 2, 2}, .60,.60, .50, 2.8, .55};
const Load Wren   {"Wren",   1.10, .62,{ 0,   1,   1, 0, 0}, .34,.74, .20, 2.6, .24};
const Load Rush   {"Rush",   1.03, .66,{ 1,   1.5, 1, 1, 0}, .46,.70, .30, 2.8, .24};
const Load Timmy  {"Timmy",   .95, .74,{ 3,   3,   0,-1,-1}, .62,.60, .20, 3.0, .30};
const Load Oxide  {"Oxide",   .92,1.05,{ 3,   1,   0, 2, 2}, .70,.55, .42, 3.0, .45};
const Load Shrike {"Shrike", 1.12, .56,{ .5,  1.5, 1, 1, 0}, .40,.72, .26, 2.8, .22};
const Load Tocsin {"Tocsin",  .93,1.00,{ 3,   2,   0, 1, 0}, .72,.58, .40, 3.0, .42};
const Load Litany {"Litany",  .98,1.00,{ 2.5, 2.5, 0, 0, 0}, .62,.60, .30, 3.0, .46};
const Load Prism  {"Prism",   .95,1.15,{ 3.5, 2.5, 0, 0, 1}, .80,.52, .46, 3.2, .52};
const Load Lance  {"Lance",   .99,1.25,{ 2.5, 1,   0, 2, 3}, .62,.58, .64, 2.9, .55};
const Load Reed   {"Reed",    .97, .86,{ 0,   1,   1,-2,-4}, .45,.66, .18, 2.8, .34};
const Course Fall{{{0,0},{40,-2},{150,-10},{300,-22},{600,-44},{1500,-72}},{{0,0},{60,-3},{200,-10},{500,-24},{900,-42},{1500,-72}},{{0,0},{40,-6},{200,-14},{500,-28},{900,-46},{1500,-72}},
    {{0,0},{20,-8},{150,-18},{400,-32},{800,-54},{1500,-80}},{{0,0},{10,-8},{100,-22},{300,-40},{600,-64},{1500,-84}}};

Load vary(Rng& C,Load P){P.Speed=C.about(P.Speed,.016);P.Slow=C.about(P.Slow,.03);P.Long=C.about(P.Long,.06);for(double& V:P.Tone)V+=C.u(-1.1,1.1);P.Under*=dB(C.u(-1,1));P.Snap*=dB(C.u(-1.5,1.5));return P;}
Ste report(Rng& C,const Load& P,int Take,double Seconds){ // everything that leaves the gun
    const std::string Gun=P.Name;Ste X=shelf::take(Gun+"/Whole",Take,P.Speed,Seconds);if(!X.n())return Ste(Seconds);if(Take&1)std::swap(X.L,X.R);X=level(roar(X,Fall,P.Long,P.Tone),1);
    Ste Low=shelf::take(Gun+"/Whole",Take+1,P.Slow,Seconds);Low=level(roar(Low,Fall,P.Long*1.05,{3,0,-14,-40,-60}),1);closer(Low,.35);X.add(Low,.0004,P.Under);
    Ste Edge=shelf::take("Snap/Whole",Take+2,C.u(.97,1.1),.05);if(Edge.n()){Edge.eq({Bq::hp(2200),Bq::hp(2200)});Edge.draw([](double T){return 1-ease(T,.010,.045);});X.add(level(Edge,1),0,P.Snap);}
    closer(X,.75);X.eq({Bq::hp(30)});drive(X,P.Hard);X.draw([=](double T){return (1+.8*std::exp(-std::max(0.,T-shelf::Lead)/.0028))*(1-ease(T,Seconds*.72,Seconds));});return level(X,1);}
using Near=std::function<void(Rng&,Ste&,int)>;
Ste shot(Rng& C,Load P,int Take,double Seconds,const Near& Hands){P=vary(C,P);Ste O=report(C,P,Take,Seconds);if(Hands)Hands(C,O,Take);return O;}
void steel(Rng& C,Ste& O,const char* Place,int Take,double At,double Gain,double Lo=.95,double Hi=1.08){if(real::have(Place)&&At+.05<O.n()/SR)O.add(real::one(C,Place,Take,Lo,Hi,std::min(.4,O.n()/SR-At),300),At,Gain,C.u(-.1,.15));} // a recorded piece of the action
Buf inside(Rng& C,const Load& P,int Take){Ste X=report(C,P,Take,P.Hall*1.5);X.draw([&](double T){return 1-ease(T,P.Hall*.6,P.Hall*1.5);});Buf M(X.n());for(int i=0;i<X.n();i++)M[i]=.5f*(X.L[i]+X.R[i]);return level(M,1);} // what the walls get to hear
Ste land(Rng& C,const Load& P,int Take,double Seconds,double Low,double High){ // the land's own answer to a real shot, without the shot: that one is played beside it
    Ste X=shelf::take(std::string(P.Name)+"/Tail",Take,P.Speed*C.about(1,.02),Seconds);if(!X.n())return X;X.eq({Bq::hp(Low),Bq::lp(High)});X.draw([=](double T){return ease(T,.006,.030)*(1-ease(T,Seconds*.62,Seconds));});return level(X,1);}
Ste begin(Ste T,const Buf& Dry){return T.add(Dry,0,T.peak()*.022);} // the direct sound stays in, far down, so that room and shot start on the same sample
Ste outdoors(Rng& C,Load P,int Take,double Seconds){P=vary(C,P);Buf X=inside(C,P,Take);Ste T=through(through(X,{Bq::high(6000,-4)}),court(C,Seconds),N(Seconds)),Real=land(C,P,Take,Seconds,45,9000);if(Real.n()){T=level(T,.50);T.add(Real,0,1);}return begin(T,X);}
Ste indoors(Rng& C,Load P,int Take,double Seconds){P=vary(C,P);Buf X=inside(C,P,Take);return begin(through(X,hall(C,Seconds,Take),N(Seconds)),X);}
Ste vast(Rng& C,Load P,int Take,double Seconds){ // the Stacks: roof, racks, darkness
    P=vary(C,P);Buf X=inside(C,P,Take);Ste T=level(through(X,nave(C,Seconds),N(Seconds)),1),Real=land(C,P,Take+1,Seconds,40,5200);if(Real.n())T.add(Real,0,.55);return begin(T,X);}
Ste farther(Rng& C,Load P,int Take,double Seconds){ // three hundred metres off: the crack, then the boom, then the land
    P=vary(C,P);Ste X=shelf::take(std::string(P.Name)+"/Distance",Take,P.Speed,Seconds);if(!X.n()){X=report(C,P,Take,Seconds);}
    double Away=C.u(210,300);X.L=distant(X.L,Away);X.R=distant(X.R,Away);Buf M(N(.5));for(int i=0;i<int(M.size());i++)M[i]=float(.5*(X.L[i]+X.R[i])*(1-ease(i/SR,.3,.5)));Ste Roll=through(M,far(C,Seconds),N(Seconds));
    X=level(X,.42);X.add(level(Roll,1),0,.8);X.eq({Bq::low(190,6)});X.draw([](double t){return ease(t,-.004,.005);});return X;}

// Other crews, other floors. Through means what lies between: 0 corridors and shut doors, 1 the big hall, 2 the open yard.
struct Round{const Load* Gun;double At,Gain;};
Ste elsewhere(Rng& C,std::vector<Round> Fight,int Through,double Seconds){
    Buf X(N(Seconds));int n=0;for(auto& R:Fight){Load P=vary(C,*R.Gun);Ste One=shelf::take(std::string(P.Name)+"/Distance",n++*3,P.Speed,1.1);if(!One.n())One=report(C,P,n,1.1);Buf M=sumOf(level(One,1));shape(M,[](double T){return 1-ease(T,.35,1.05);});sum(X,M,R.At,R.Gain*dB(C.u(-1.5,1.5)));}
    X=distant(X,Through==2?320:170);if(Through==0)X=through(X,{Bq::lp(620,.6),Bq::bell(210,.8,5),Bq::bell(92,1.1,4)});if(Through==1)X=through(X,{Bq::lp(1500,.6),Bq::bell(130,.8,4)});
    Ste Room=Through==0?wards():Through==1?stacks():far(C,2.6),Wet=level(through(X,Room,N(Seconds)),1);Ste O(X,X);O=level(O,1);O.add(Wet,0,Through==0?.30:Through==1?.36:.42);O.draw([=](double T){return ease(T,-.004,.004)*(1-ease(T,Seconds-.8,Seconds));});return O;}

void family(Bank& B,const Load& P,double Seconds,double Loudness,Near Hands,bool Shots=true){
    std::string Gun=P.Name;if(Shots)B.loud(Gun+"Shot",6,-1,Loudness,[=](Rng& C,int i){return shot(C,P,i,Seconds,Hands);});
    B.loud(Gun+"Air",2,-9,-20.5,[=](Rng& C,int i){return outdoors(C,P,i,2.0);});B.loud(Gun+"Hall",2,-8,-17,[=](Rng& C,int i){return indoors(C,P,i,2.2);});
    B.loud(Gun+"Nave",2,-9,-17.5,[=](Rng& C,int i){return vast(C,P,i,5);});B.loud(Gun+"Far",2,-11,-23,[=](Rng& C,int i){return farther(C,P,i,2.7);});}
}

void guns(Bank& B){
    // CINDER. A burst of three from a short rifle. The bolt runs between the rounds.
    family(B,Cinder,1.15,-12.5,[](Rng& C,Ste& O,int i){steel(C,O,"BoltBack/Real",i,.016,.07);steel(C,O,"BoltHome/Real",i,.044,.06);});
    // VESPERS. Twelve gauge: the widest, longest and lowest of them all.
    family(B,Vespers,1.7,-11.5,nullptr);
    // KNELL. One heavy rifle round: a crack that hurts, and a boom that rolls away for a second and a half.
    family(B,Knell,2.1,-11.5,nullptr);
    // WREN. A small charge out of a folded steel box.
    family(B,Wren,.85,-14,[](Rng& C,Ste& O,int i){steel(C,O,"BoltBack/Real",i+1,.012,.06,1.05,1.2);steel(C,O,"BoltHome/Real",i+1,.036,.05,1.05,1.2);});
    // RUSH-9. Cloth ripped along the thread.
    family(B,Rush,.80,-14,[](Rng& C,Ste& O,int i){steel(C,O,"BoltBack/Real",i+2,.009,.05,1.15,1.3);steel(C,O,"BoltHome/Real",i+2,.029,.04,1.15,1.3);});
    // TIMMY II. Slow heavy rounds from a drum: a push more than a crack.
    family(B,Timmy,1.0,-13.2,[](Rng& C,Ste& O,int i){steel(C,O,"BoltBack/Real",i,.013,.07,.88,.98);steel(C,O,"BoltHome/Real",i,.038,.06,.88,.98);});
    // OXIDE. A real shot first; then the green fire that stays in the air, and copper that spits.
    B.loud("OxideShot",6,-1,-12.5,[](Rng& C,int i){Load P=vary(C,Oxide);Ste O=report(C,P,i,1.45);
        auto Hang=[](double T){return .9*hump(T-.02,.05,.30)+.12*hump(T,.1,.6);};O.add(level(fizz(C,1.4,Hang,2600,12000,.55),1),.008,.075);Buf A=arcs(C,1.4,[&](double T){return 30+700*Hang(T);},.55,2.3,.02);shape(A,Hang);O.add(level(through(A,{Bq::hp(1500)}),1),.008,.095,-.12);
        Buf Q=arcs(C,1.4,[&](double T){return 20+420*Hang(T);},.4,2.3,.02);shape(Q,Hang);O.add(level(through(Q,{Bq::hp(2000)}),1),.02,.07,.3);return O;});
    family(B,Oxide,1,0,nullptr,false);
    B.set("OxideCharge",2,-12,-10,[](Rng& C,int i){const double S=i?.95:.80;Ste O(S+.12);double P=0,Q=0,F0=C.about(620,.04);Buf J=wander(C,S+.12,180);auto Fill=[=](double T){return clamp(T/S,0,1);}; // the coil fills: whine up, glass begins to sing, and it holds its breath
        Buf W=draw(S+.12,[&,k=0](double T)mutable{double X=Fill(T),F=F0*std::pow(7.2,1-std::pow(1-X,1.7))*(1+.010*J[k++]);P+=TAU*F/SR;Q+=TAU*F*1.507/SR;double H=std::fabs(std::sin(TAU*50*T));return (.12+.88*std::pow(X,1.4))*ease(T,-.002,.012)*(1-ease(T,S+.02,S+.11))*curve(1.4*(std::sin(P)+.45*std::sin(Q)+.3*std::sin(2.01*P))*(.55+.6*H),.3);});O.add(level(W,1),0,.55);
        Buf R=arcs(C,S+.1,[&](double T){return 14+900*std::pow(Fill(T),3);},.6,2,.02);O.add(level(through(R,{Bq::hp(900)}),1),0,.42);Buf H=hum(C,S+.12,3);shape(H,[&](double T){return std::pow(Fill(T),1.6)*(1-ease(T,S+.02,S+.1));});O.add(level(H,1),0,.34);Buf G(H);O.add(level(tube(C,Glass,30,3,118,.5,-.4).ring(through(G,{Bq::hp(1200)}),S+.12),1),0,.16);O.add(level(fizz(C,S+.12,[&](double T){return std::pow(Fill(T),2);},3000,12000,.6),1),0,.20);
        Buf F(N(.03));clack(C,F,.0004,1,.00012,3);O.add(level(plate(C,Copper,60,30,2,.04,-.3,30).ring(F,.2),1),0,.30);return O;});
    B.set("OxideVent",3,-11,-9,[](Rng& C,int){Ste O(1.25);double T=.0004;for(int k=0;k<6;k++){Buf F(N(.03));clack(C,F,.0003,1,.00014,2);Body V=plate(C,Copper,C.about(66,.1),26,1.4,.05,-.25,26,11000);V.add(bar(C,Steel,30,6,2,.03,-.2,10),.5);O.add(level(V.ring(F,.25),1),T,C.u(.6,1)*.62,(k%2?1:-1)*.22);O.add(bump(C,190,700,.006,.0006),T,.22);T+=C.about(.031,.22);} // six vents, one after the other, then it breathes out
        Ste X=paint2(C,1.2,[](double t,double Hz){double A=hump(t-.012,.02,.16)+.22*hump(t-.05,.08,.30);return A*band(Hz,900+1700*std::exp(-t/.10),9500*std::exp(-t/.7)+900,1.2);},.9,.35,512);Buf M=wander(C,1.2,70);X.draw([&,k=0](double)mutable{return std::exp(.32*M[std::min(k++,int(M.size())-1)]);});O.add(level(X,1),0,.62);Buf D=drops(C,.9,16,2600,.12,.22).L;O.add(level(D,1),0,.07);Buf A=arcs(C,.8,[](double t){return 60*std::exp(-t/.2);},.6,2.1,.03);O.add(level(through(A,{Bq::hp(1500)}),1),0,.12);return O;});
    B.set("OxideTrail",3,-14,-12,[](Rng& C,int){Ste O(1.3);auto W=[](double T){return .75*hump(T,.002,.07)+.6*hump(T-.02,.06,.26);};O.add(level(fizz(C,1.25,W,2600,11000,.7),1),0,.62); // the green line hangs in the air, frays and drops off in sparks
        for(int k=0;k<4;k++){Buf A=arcs(C,1.2,[&](double T){return 18+320*W(T);},.6,2.2,.02);shape(A,W);O.add(level(through(A,{Bq::hp(1300)}),1),0,.34,(k-1.5)*.4);}Buf H=hum(C,1.2,2.8,.6);shape(H,W);O.add(level(through(H,{Bq::hp(260),Bq::lp(2400)}),1),0,.09);Buf S=hiss(C,1.2);Svf F;double F0=C.u(2500,3100);for(int i=0;i<int(S.size());i++){double T=i/SR;if(!(i&15))F.set(F0*std::pow(.45,T/.8),9);F.step(S[i]);S[i]=float(F.Band*W(T));}O.add(level(S,1),0,.16);return O;});
    B.set("GreenHit",4,-5,-3.5,[](Rng& C,int){Ste O(1.15);Buf A(N(.9));discharge(C,A,.0055,1);double T=.0055;for(int k=0;k<4+C.pick(4);k++){T+=.01+C.g()*.0006;discharge(C,A,T,C.u(.2,.6)*std::pow(.75,k));}Buf L=through(A,{Bq::lp(1100)});warm(A,3);O.add(level(A,1),0,.85);O.add(level(L,1),0,.60);O.add(level(thump(C,92,1.1,.022,.0008,.6),1),.005,.55); // copper splashes, burns through what it hit, and drips
        Ste Z=fizz(C,1.1,[](double t){return hump(t-.005,.002,.10)+.10*hump(t-.05,.05,.3);},2300,10000,.6);O.add(level(Z,1),0,.40);Buf G=grit(C,.5,[](double t){return 900*std::exp(-t/.06);},1.8,.00004,.0002);O.add(level(plate(C,Copper,24,14,1.2,.04,-.1,14,16000).ring(G,.5),1),.006,.20,.15);O.add(level(drops(C,1,26,1700,.05,.16,.5),1),0,.16);Buf R=arcs(C,1,[](double t){return 20+260*std::exp(-t/.14);},.7,2.2,.02);O.add(level(through(R,{Bq::hp(1100)}),1),.02,.20,-.2);return O;});
    // SHRIKE. A sewing machine that has learned another trade: small quick reports, and the needle bar goes up and down between them.
    family(B,Shrike,.72,-14,[](Rng& C,Ste& O,int i){steel(C,O,"Stitch/Real",i,.006,.10,.95,1.1);steel(C,O,"BoltBack/Real",i+1,.010,.05,1.2,1.36);steel(C,O,"Stitch/Real",i+3,.030,.08,1.1,1.25);});
    // Its hand wheel runs on after the burst: the works, without a shot.
    B.loud("ShrikeRun",3,-9,-24,[](Rng& C,int i){Ste O(1.5);double T=.01,Gap=.050;for(int k=0;T<1.25;k++){steel(C,O,"Stitch/Real",i+k,T,.9*std::exp(-T/.55)*C.u(.8,1.1),.92,1.12);T+=Gap;Gap*=1.055;}O.draw([](double t){return 1-ease(t,1.0,1.45);});return O;});
    // TOCSIN. A heavy round, and under it the escapement of a tower clock falling on by two teeth.
    family(B,Tocsin,1.5,-12.2,[](Rng& C,Ste& O,int i){steel(C,O,"BoltBack/Real",i,.024,.10,.78,.88);steel(C,O,"Clockwork/Real",i,.050,.17,.74,.9);steel(C,O,"BoltHome/Real",i,.082,.09,.78,.88);});
    B.loud("TocsinTrain",4,-7,-22,[](Rng& C,int i){Ste O(.42);steel(C,O,"Clockwork/Real",i,.004,1,.72,.86);steel(C,O,"Clockwork/Real",i+2,.052,.55,.85,1);return O;});
    // LITANY. Twelve gauge again, shorter and harder than the VESPERS. The drum that turns on is a sound of its own, because it comes after the shot.
    family(B,Litany,1.45,-11.8,nullptr);
    B.loud("LitanyDrum",4,-6,-20,[](Rng& C,int i){Ste O(.46);steel(C,O,"BoltBack/Real",i,.004,.55,.72,.82);steel(C,O,"Clockwork/Real",i,.036,.60,.62,.74);steel(C,O,"Ratchet/Real",i,.05,.50,.9,1.05);steel(C,O,"BoltHome/Real",i,.128,.95,.70,.80);return O;});
    // PRISM. The biggest shell there is, with a fuse behind it that bursts: the report, the glass that goes with it, shards that rain, and current that has nowhere to go.
    auto Burst=[](Rng& C,Ste& O,int i,double Much,double High){
        if(real::have("HitGlass/Real")){Ste G=real::one(C,"HitGlass/Real",i,.86*High,1.04*High,.8,500);G.eq({Bq::hp(900),Bq::hp(900)});O.add(level(G,1),.003,.24*Much,C.u(-.25,.25));}
        if(real::have("HitGlass/Rain"))O.add(level(real::one(C,"HitGlass/Rain",i+1,.95,1.15,.8,900),1),.080,.11*Much,C.u(-.4,.4));
        if(real::have("Arc/Real")){Ste A=real::one(C,"Arc/Real",i,.9,1.1,.6,400);O.add(level(A,1),.005,.22*Much,C.u(-.2,.2));}
        Buf Z=arcs(C,.7,[](double T){return 520*std::exp(-T/.13)+10;},.6,2.1,.02);shape(Z,[](double T){return std::exp(-T/.20);});O.add(level(through(Z,{Bq::hp(1500)}),1),.010,.13*Much,.15);};
    family(B,Prism,1.7,-11,[=](Rng& C,Ste& O,int i){Burst(C,O,i,1,1);});
    // The shutter is closed: a rifle's crack, a seam of air ripped open from here to there, and the glass rings after it.
    B.loud("LanceShot",4,-1,-11,[=](Rng& C,int i){Load P=vary(C,Lance);Ste O=report(C,P,i,2.0);Ste R=fizz(C,.9,[](double T){return hump(T-.004,.002,.10)+.28*hump(T-.06,.05,.30);},900,9000,.7);O.add(level(R,1),.002,.30);Burst(C,O,i+2,.75,1.25);
        Buf F(N(.05));discharge(C,F,.002,1);O.add(level(tube(C,Glass,58,3.4,150,.9,-.35).ring(F,1.6),1),.004,.085,-.15);return level(O,1);});
    // It fills: a transformer behind a door, sparks that look for a way out, and a glass that begins to sing. The game turns it up while the shutter closes.
    B.loop("PrismHum",1,-19,[](Rng& C,int){const double S=1.9,L=S+.35;Ste A(L);if(real::have("Arc/Run")){Ste X=real::one(C,"Arc/Run",0,1,1.02,L,180);X.size(N(L));A.add(level(X,1),0,.55);Ste Y=real::one(C,"Arc/Run",2,1,1.02,L,60);Y.size(N(L));A.add(level(Y,1),0,.42);}
        Buf H=hum(C,L,2.8,.5,100);run(H,Bq::bell(410,1.2,6));run(H,Bq::bell(1230,1.6,5));run(H,Bq::lp(4200));A.add(level(H,1),0,.50);
        Buf N_=hiss(C,L),W=wander(C,L,16);Body G=tube(C,Glass,46,3.6,150,.5,-.2);Ste Sing=G.ring(N_,.4);Sing.size(N(L));Sing.draw([&](double T){return std::exp(.4*W[std::min(int(T*SR),int(W.size())-1)]);});A.add(level(Sing,1),0,.34);
        Buf Q=arcs(C,L,[](double){return 38.;},.55);run(Q,Bq::hp(1500));A.add(level(Q,1),0,.26);return level(loopOf(A,S,.35),1);});
    // Three copper flaps on each side let the heat out, and the glass ticks while it cools.
    B.set("PrismVent",3,-13,-11.5,[](Rng& C,int i){Ste O(1.5);double T=.001;for(int k=0;k<3;k++){Buf F(N(.03));clack(C,F,.0003,1,.00014,2);Body V=plate(C,Copper,C.about(52,.1),24,1.2,.05,-.25,26,11000);O.add(level(V.ring(F,.22),1),T,C.u(.6,1)*.60,(k%2?1:-1)*.25);O.add(bump(C,210,700,.006,.0006),T,.20);T+=C.about(.034,.2);}
        if(real::have("Med/Gas")){Ste G=real::one(C,"Med/Gas",i,.8,.95,.8,900);G.draw([](double t){return ease(t,0,.02)*std::exp(-t/.22);});O.add(level(G,1),.02,.42);}
        for(double t:{.16,.30,.52,.71,1.02,1.27})O.add(jar(C,.02,22),t*C.about(1,.08),.16*std::exp(-t*.8),C.u(-.3,.3));return O;});
    // Eight fuses in a frame go home: brass, bakelite, and glass that touches glass.
    B.set("PrismCell",2,-9,-7.5,[](Rng& C,int i){Ste O(.6);O.add(real::one(C,"MagIn/Real",i+1,.95,1.08,.3,200),0,.75);for(int k=0;k<3;k++)O.add(level(jar(C,.05,28+4*k),1),.010+.017*k,.20*std::pow(.7,k),C.u(-.2,.2));Buf F(N(.05));discharge(C,F,.004,.6);O.add(level(through(F,{Bq::hp(900)}),1),.09,.22);return O;});
    // REED. The Choir's rifle: an old long gun with a tired barrel, duller than ours.
    family(B,Reed,1.25,-13,[](Rng& C,Ste& O,int i){steel(C,O,"BoltBack/Real",i+3,.020,.09,.8,.9);});
    // Fights that are not yours. A player should be able to tell the gun, the number of rounds and roughly the way.
    B.loud("FarShot",6,-13,-25,[](Rng& C,int i){switch(i){
        case 0:return elsewhere(C,{{&Cinder,0,1},{&Cinder,.058,.95},{&Cinder,.116,1},{&Cinder,.83,.9},{&Cinder,.888,.95},{&Cinder,.946,.9}},0,2.9);
        case 1:return elsewhere(C,{{&Vespers,0,1},{&Vespers,.86,.9}},1,3.2);
        case 2:return elsewhere(C,{{&Knell,0,1}},2,2.8);
        case 3:{std::vector<Round> F;for(int k=0;k<11;k++)F.push_back({&Rush,k*.0605,C.u(.75,1)});return elsewhere(C,F,0,2.4);}
        case 4:return elsewhere(C,{{&Reed,0,.9},{&Reed,.31,.8},{&Wren,.74,.9},{&Wren,.90,1},{&Wren,1.03,.9},{&Wren,1.21,.8}},1,3.1);
        default:return elsewhere(C,{{&Reed,0,.8},{&Cinder,.42,1},{&Cinder,.478,1},{&Cinder,.536,.9},{&Reed,1.18,.6}},2,3.2);}});
}

// Thirteen guns and the Choir's rifle. Each shot begins as a real one, whole, and is then pressed into a shape that only this gun has (roar.h, mould): how
// loud each band is and how it falls. On top lies one part nobody else has, loud enough to know it by. A second, slower real shot carries the weight, the crack of a fast rifle sits on the front. Nothing in here rings or hums:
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
    double Speed,Long;              // of the leading recording, and how much the fall below is stretched
    std::array<double,5> Top;       // dB for lows, body, middle, highs, air at the shot
    Course Way;                     // and how each of them falls: this is what one tells a gun by
    double Under,Slow;              // a heavier shot below: level and speed
    double Snap;                    // the crack of a fast rifle on the front
    double Click,Soft;              // how far the very first moment stands out, and how many ms it takes to come
    double Hard;                    // how far it is pressed against the ceiling
    double Hall;                    // seconds of the shot the rooms get to hear
};
// Slow, round, heavy: a fist on a wooden door, sixteen times a second would be a lie, so it takes its time.
const Load Timmy  {"Timmy",    .80,2.3,{  3,  4, -3, -9,-14},{{{0,0},{34,-1},{74,-9},{115,-24},{210,-42},{700,-72}},{{0,0},{26,-2},{62,-11},{110,-25},{220,-42},{700,-72}},{{0,0},{8,-6},{40,-17},{100,-31},{300,-52},{800,-76}},{{0,0},{4,-8},{30,-23},{100,-42},{500,-74}},{{0,0},{3,-10},{30,-31},{100,-52},{400,-80}}},.60,.56,.05,.45,1.3,2.6,.22};
// Thin and dry, all middle and highs, gone before one has turned round.
const Load Wren   {"Wren",   1.24,2.3,{-10,-3.5, 1.5, 0,-3},{{{0,0},{12,-6},{36,-26},{110,-54},{500,-80}},{{0,0},{10,-4},{32,-17},{75,-34},{240,-62},{600,-80}},{{0,0},{9,-5},{32,-19},{76,-36},{240,-62},{600,-80}},{{0,0},{6,-6},{24,-17},{66,-34},{200,-62},{500,-80}},{{0,0},{4,-6},{18,-16},{56,-34},{160,-62},{400,-80}}},.10,.80,.30,1.1,0,2.2,.16};
// Current, not powder. The little bang is only the door it comes through.
const Load Rush   {"Rush",   1.10,2.2,{ -3,  2,  0, -4,-7},{{{0,0},{14,-4},{34,-18},{80,-42},{400,-80}},{{0,0},{12,-4},{30,-17},{66,-34},{220,-64},{500,-80}},{{0,0},{7,-5},{26,-18},{60,-34},{200,-64},{500,-80}},{{0,0},{5,-4},{22,-14},{52,-30},{160,-60},{400,-80}},{{0,0},{5,-4},{20,-13},{48,-28},{140,-58},{400,-80}}},.24,.66,.16,.7,0,3.0,.16};
// Hard and forward: three planks breaking in a fire.
const Load Cinder {"Cinder", 1.00,2.2,{  0,  1,  2,  0,-4},{{{0,0},{40,-2},{105,-12},{200,-30},{500,-58},{1000,-80}},{{0,0},{30,-3},{92,-14},{190,-28},{460,-50},{1000,-76}},{{0,0},{12,-4},{70,-15},{180,-28},{460,-50},{1000,-76}},{{0,0},{6,-5},{40,-15},{130,-29},{400,-54},{900,-78}},{{0,0},{4,-7},{30,-18},{110,-34},{360,-60},{800,-80}}},.42,.64,.55,.9,0,3.0,.30};
// A church door thrown shut. Nearly no crack, and it takes two thirds of a second to leave the room.
const Load Vespers{"Vespers", .82,1.5,{  6,  4, -3, -9,-15},{{{0,-2},{16,0},{90,-2},{210,-8},{420,-20},{800,-40},{1500,-72}},{{0,0},{60,-3},{190,-11},{430,-24},{850,-44},{1500,-74}},{{0,0},{12,-6},{110,-18},{400,-33},{850,-54},{1500,-78}},{{0,0},{10,-9},{90,-24},{380,-42},{900,-70}},{{0,0},{8,-11},{70,-29},{300,-50},{800,-80}}},.80,.50,.06,.25,2.4,2.8,.60};
// A whip first. The boom needs a moment to catch up with it, and then it rolls away over the roofs.
const Load Knell  {"Knell",  1.06,1.7,{ -3,  0,  1,  4, 3},{{{0,-14},{9,-9},{20,0},{130,-4},{420,-13},{1000,-31},{2000,-64}},{{0,-6},{14,0},{70,-6},{300,-17},{900,-35},{2000,-68}},{{0,0},{6,-5},{40,-14},{220,-24},{800,-42},{1900,-72}},{{0,0},{3,-4},{18,-14},{90,-23},{340,-36},{900,-58},{1600,-78}},{{0,0},{2.4,-5},{14,-17},{80,-28},{300,-44},{900,-70}}},.55,.58,.95,1.5,0,2.6,.60};
// Hollow in the middle: a blow in the stomach and a tear in the air, and nothing between them.
const Load Oxide  {"Oxide",   .92,1.8,{  6,  4, -3, -2,-2},{{{0,-3},{14,0},{120,-1},{250,-8},{480,-23},{900,-48},{1500,-76}},{{0,0},{40,-5},{150,-14},{400,-30},{900,-56},{1500,-78}},{{0,0},{10,-7},{90,-18},{360,-32},{900,-58},{1500,-78}},{{0,0},{8,-5},{80,-12},{260,-22},{700,-44},{1400,-76}},{{0,0},{8,-5},{80,-12},{260,-22},{700,-44},{1400,-76}}},.70,.55,.42,.8,0,3.0,.50};
// Hardly a gun at all: a needle that goes through tin.
const Load Shrike {"Shrike", 1.26,3.0,{ -9, -3,  0,  1,-2},{{{0,0},{10,-8},{28,-28},{80,-56},{300,-80}},{{0,0},{8,-5},{22,-18},{54,-36},{170,-64},{400,-80}},{{0,0},{6,-6},{20,-20},{50,-38},{150,-64},{400,-80}},{{0,0},{5,-6},{17,-18},{44,-36},{130,-64},{300,-80}},{{0,0},{4,-7},{14,-19},{38,-38},{110,-66},{300,-80}}},0,1,.20,1.2,0,2.2,.14};
// The blow of a tower clock: iron on iron, with the powder behind it.
const Load Tocsin {"Tocsin",  .80,1.8,{  3,  3,  0, -5,-9},{{{0,0},{60,-1},{135,-9},{240,-24},{520,-50},{1100,-78}},{{0,0},{44,-3},{130,-13},{260,-27},{560,-50},{1100,-78}},{{0,0},{12,-6},{90,-18},{260,-32},{600,-56},{1100,-78}},{{0,0},{6,-7},{60,-21},{220,-38},{600,-66},{1000,-80}},{{0,0},{4,-9},{44,-25},{180,-46},{500,-76}}},.66,.56,.22,.7,0,2.8,.36};
// Blunt. A mattress dropped down a stairwell: everything at once, and then the room is dry again.
const Load Litany {"Litany",  .78,2.0,{  5,  6, -2, -9,-15},{{{0,-2},{12,0},{46,-1},{92,-10},{160,-27},{330,-52},{800,-80}},{{0,0},{34,-2},{80,-12},{145,-28},{320,-52},{800,-80}},{{0,0},{14,-6},{60,-19},{130,-35},{300,-58},{700,-80}},{{0,0},{9,-10},{44,-28},{110,-48},{300,-76}},{{0,0},{7,-12},{36,-34},{90,-56},{240,-80}}},.86,.52,.04,.2,3.0,3.2,.26};
const Load Prism  {"Prism",   .92,2.0,{  3,  2, -2,  1, 1},{{{0,0},{70,-2},{170,-9},{340,-22},{700,-44},{1500,-76}},{{0,0},{40,-4},{150,-14},{400,-30},{900,-54},{1500,-76}},{{0,0},{12,-6},{110,-18},{400,-33},{900,-56},{1500,-78}},{{0,0},{8,-5},{90,-15},{300,-27},{800,-52},{1500,-78}},{{0,0},{8,-5},{90,-15},{300,-27},{800,-52},{1500,-78}}},.70,.52,.40,.7,0,3.0,.50};
const Load Lance  {"Lance",  1.02,2.4,{  1,  1,  0,  1, 2},{{{0,-10},{16,0},{110,-5},{360,-17},{900,-38},{2000,-76}},{{0,-4},{12,0},{70,-7},{300,-20},{900,-42},{2000,-76}},{{0,0},{8,-4},{70,-13},{300,-25},{900,-46},{2000,-78}},{{0,0},{6,-3},{60,-11},{260,-22},{800,-44},{1900,-78}},{{0,0},{6,-3},{60,-11},{260,-22},{800,-44},{1900,-78}}},.60,.58,.70,1.0,0,2.8,.55};
// VIGIL. One big slow round out of a lever gun, clean, with air round it.
const Load Vigil  {"Vigil",   .90,1.8,{  4,  3,  1,  0,-3},{{{0,-3},{12,0},{80,-2},{180,-10},{380,-25},{800,-48},{1500,-78}},{{0,0},{44,-3},{160,-13},{380,-27},{800,-48},{1500,-78}},{{0,0},{9,-5},{80,-16},{300,-29},{760,-50},{1500,-78}},{{0,0},{5,-5},{50,-16},{220,-29},{660,-52},{1400,-78}},{{0,0},{4,-7},{40,-20},{180,-36},{560,-62},{1200,-80}}},.60,.58,.50,1.0,0,2.7,.44};
// HARROW. A steam hammer: it does not crack, it works.
const Load Harrow {"Harrow",   .92,2.6,{  2,  2,  2, -1,-4},{{{0,0},{40,-1},{82,-8},{130,-22},{260,-44},{700,-76}},{{0,0},{30,-2},{74,-10},{130,-23},{280,-44},{700,-76}},{{0,0},{12,-5},{56,-14},{120,-27},{280,-48},{700,-78}},{{0,0},{6,-6},{40,-17},{110,-33},{300,-58},{700,-80}},{{0,0},{4,-8},{32,-21},{96,-40},{280,-68},{600,-80}}},.62,.58,.30,.8,0,3.2,.24};
// COMPLINE. A cough behind a hand. Felt keeps the top of it, and what is left over is iron going to and fro.
const Load Compline{"Compline",.90,1.5,{ -1,  1,  1,-13,-24},{{{0,-3},{6,0},{26,-5},{58,-22},{120,-48},{400,-80}},{{0,-2},{5,0},{22,-6},{52,-22},{110,-42},{300,-68},{600,-80}},{{0,-2},{4,0},{16,-7},{42,-22},{90,-40},{260,-66},{600,-80}},{{0,-4},{5,0},{16,-9},{40,-25},{90,-44},{240,-68},{500,-80}},{{0,-4},{5,0},{14,-10},{36,-28},{80,-48},{200,-72},{400,-80}}},.22,.52,0,0,1.7,1.4,.10};
const Load Reed   {"Reed",    .97,1.3,{ -2,  2,  1, -5,-10},{{{0,0},{40,-2},{130,-10},{260,-22},{520,-44},{1200,-74}},{{0,0},{50,-3},{160,-11},{400,-26},{800,-46},{1300,-74}},{{0,0},{30,-6},{140,-16},{400,-30},{800,-50},{1300,-76}},{{0,0},{14,-9},{100,-23},{340,-42},{800,-70}},{{0,0},{8,-11},{70,-29},{260,-54},{600,-80}}},.42,.66,.10,.4,.8,2.6,.32};

Load vary(Rng& C,Load P){P.Speed=C.about(P.Speed,.018);P.Slow=C.about(P.Slow,.03);for(double& V:P.Top)V+=C.u(-.9,.9);P.Under*=dB(C.u(-1,1));P.Snap*=dB(C.u(-1.2,1.2));return P;}
Ste report(Rng& C,const Load& P,int Take,double Seconds){ // everything that leaves the gun
    const std::string Gun=P.Name;Ste X=shelf::take(Gun+"/Whole",Take,P.Speed,Seconds);if(!X.n())return Ste(Seconds);if(Take&1)std::swap(X.L,X.R);X=mould(X,P.Way,P.Top,P.Long);const double Own=X.peak();X=level(X,1);
    if(P.Under>0){Ste Low=shelf::take(Gun+"/Whole",Take+1,P.Slow,Seconds);auto T=P.Top;for(double& V:T)V-=P.Top[0];T[1]=-3;T[2]=-18;T[3]=-44;T[4]=-60;Low=level(mould(Low,P.Way,T,P.Long),1);closer(Low,.35);X.add(Low,.0004,P.Under);}
    if(P.Snap>0){Ste Edge=shelf::take("Snap/Whole",Take+2,C.u(.97,1.1),.05);if(Edge.n()){Edge.eq({Bq::hp(2200),Bq::hp(2200)});Edge.draw([](double T){return 1-ease(T,.008,.034);});X.add(level(Edge,1),0,P.Snap);}}
    closer(X,.75);X.eq({Bq::hp(30)});drive(X,P.Hard);const double Lead=shelf::Lead;(void)Own;
    X.draw([=](double T){return (1+P.Click*std::exp(-std::max(0.,T-Lead)/.0026))*(P.Soft>0?mix(.22,1,ease(T,Lead-.0004,Lead+P.Soft*.001)):1)*(1-ease(T,Seconds*.72,Seconds));});return level(X,1);}
using Near=std::function<void(Rng&,Ste&,int)>;
Ste shot(Rng& C,Load P,int Take,double Seconds,const Near& Hands){P=vary(C,P);Ste O=report(C,P,Take,Seconds);if(Hands)Hands(C,O,Take);return O;}
void steel(Rng& C,Ste& O,const char* Place,int Take,double At,double Gain,double Lo=.95,double Hi=1.08){if(real::have(Place)&&At+.05<O.n()/SR)O.add(real::one(C,Place,Take,Lo,Hi,std::min(.4,O.n()/SR-At),300),At,Gain,C.u(-.1,.15));} // a recorded piece of the action
// The part nobody else has, and loud enough to be heard behind the bang: at a tenth of the shot, as it was, it is only there on paper.
// Eight tenths of what an ear would like, or the recogniser no longer hears a gun but a workshop.
constexpr double Much=.8;
void mark(Rng& C,Ste& O,const char* Place,int Take,double At,double Gain,double Lo,double Hi,double Long,double Cut=200,double Dark=0){Gain*=Much;const double Left=O.n()/SR-At;if(!real::have(Place)||Left<.02)return;Ste X=real::one(C,Place,Take,Lo,Hi,std::min(Long,Left),Cut);if(!X.n())return;if(Dark>0)X.eq({Bq::lp(Dark)});X.draw([=](double T){return 1-ease(T,Long*.5,Long);});O.add(level(X,1),At,Gain,C.u(-.10,.12));}
template<class X> void own(Ste& O,const X& A,double At,double Gain,double Pan=0){if(!At||At<O.n()/SR)O.add(level(A,1),At,Gain*Much,Pan);}
// Gas through a narrow gap: a hiss with one pitch, that falls or climbs.
Buf pipe(Rng& C,double Seconds,double From,double To,double Tau,double Narrow,double Up,double Down){Buf S=hiss(C,Seconds);Svf F;for(int i=0;i<int(S.size());i++){const double T=i/SR;if(!(i&15))F.set(To+(From-To)*std::exp(-T/Tau),Narrow);F.step(S[i]);S[i]=float(F.Band*hump(T,Up,Down));}return S;}
Buf inside(Rng& C,Load P,int Take){for(double& V:P.Top)V*=.55;P.Under*=.7;Ste X=report(C,P,Take,P.Hall*1.5);X.draw([&](double T){return 1-ease(T,P.Hall*.6,P.Hall*1.5);});Buf M(X.n());for(int i=0;i<X.n();i++)M[i]=.5f*(X.L[i]+X.R[i]);return level(M,1);} // what the walls get to hear
Ste land(Rng& C,const Load& P,int Take,double Seconds,double Low,double High){ // the land's own answer to a real shot, without the shot: that one is played beside it
    Ste X=shelf::take(std::string(P.Name)+"/Tail",Take,P.Speed*C.about(1,.02),Seconds);if(!X.n())return X;X.eq({Bq::hp(Low),Bq::lp(High)});X.draw([=](double T){return ease(T,.006,.030)*(1-ease(T,Seconds*.62,Seconds));});return level(X,1);}
Ste begin(Ste T,const Buf& Dry){return T.add(Dry,0,T.peak()*.022);} // the direct sound stays in, far down, so that room and shot start on the same sample
Ste outdoors(Rng& C,Load P,int Take,double Seconds){P=vary(C,P);Buf X=inside(C,P,Take);Ste T=through(through(X,{Bq::high(6000,-4)}),court(C,Seconds),N(Seconds)),Real=land(C,P,Take,Seconds,45,9000);if(Real.n()){T=level(T,.50);T.add(Real,0,1);}return begin(T,X);}
// The punch belongs to the gun, not to its echo: what comes back from the walls is thinned out below Hz, a fifth of it stays. Otherwise the boom covers every crack.
Ste lean(const Ste& X,double Hz){Ste Y=X;Y.eq({Bq::hp(Hz)});Y.add(X,0,.2);return Y;}
Ste indoors(Rng& C,Load P,int Take,double Seconds){P=vary(C,P);Buf X=inside(C,P,Take);Ste T=level(lean(through(X,hall(C,Seconds,Take),N(Seconds)),330),1),Real=land(C,P,Take,Seconds,300,9000);
    if(Real.n()){Real.draw([](double t){return std::exp(-t/.21);});T.add(level(Real,1),0,.62);}return begin(T,X);} // the first third of a second of a real shot's answer runs along with it: real air between calculated walls
Ste vast(Rng& C,Load P,int Take,double Seconds){ // the Stacks: roof, racks, darkness
    P=vary(C,P);Buf X=inside(C,P,Take);Ste T=level(lean(through(X,nave(C,Seconds),N(Seconds)),480),1),Real=land(C,P,Take+1,Seconds,240,5200);if(Real.n())T.add(level(Real,1),0,.85);return begin(T,X);}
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

void family(Bank& B,const Load& P,double Seconds,double Loudness,Near Hands,bool Shots=true,double Down=0){
    std::string Gun=P.Name;if(Shots)B.loud(Gun+"Shot",6,-1,Loudness,[=](Rng& C,int i){return shot(C,P,i,Seconds,Hands);});
    B.loud(Gun+"Air",2,-9,-20.5-Down,[=](Rng& C,int i){return outdoors(C,P,i,2.0);});B.loud(Gun+"Hall",2,-8,-17-Down,[=](Rng& C,int i){return indoors(C,P,i,2.2);});
    B.loud(Gun+"Nave",2,-9,-17.5-Down,[=](Rng& C,int i){return vast(C,P,i,5);});B.loud(Gun+"Far",2,-11,-23-Down,[=](Rng& C,int i){return farther(C,P,i,2.7);});}
}

void guns(Bank& B){
    // CINDER. Three planks that crack in a fire, and the embers that go on for half a second.
    family(B,Cinder,1.15,-12.5,[](Rng& C,Ste& O,int i){mark(C,O,"Timber/Crack",i,.0095,.30,1.05,1.3,.13,420);steel(C,O,"BoltHome/Real",i,.040,.12);if(real::have("Timber/Snap"))own(O,real::pour(C,"Timber/Snap",.9,[](double T){return T<.06?0.:95*std::exp(-(T-.06)/.30);},[](double T){return std::exp(-T/.34);},1.2,2.1,.05,false,.5,900),0,.20);
        own(O,fizz(C,.8,[](double T){return hump(T-.02,.03,.20);},1800,9000,.6),0,.10);});
    // VESPERS. Twelve gauge under a vault: thunder comes in behind it, and iron somewhere below gives way.
    family(B,Vespers,1.9,-11.5,[](Rng& C,Ste& O,int i){mark(C,O,"Iron/Deep",i,.012,.28,.52,.62,.7,45,620);mark(C,O,"Thunder/Real",i,.052,.48,.86,.98,1.8,30,820);});
    // KNELL. The whip, the roof that answers, and far behind both a bell that has been woken.
    family(B,Knell,2.3,-11.5,[](Rng& C,Ste& O,int i){mark(C,O,"Thunder/Real",i+1,.095,.26,1.10,1.24,2.1,90,2600);mark(C,O,"Snap/Whole",i,.0142,.26,.9,1,.05,2400);
        Buf F(N(.05));clack(C,F,.0004,1,.0009,1);Ste G=bell(C,C.about(98,.01),1.1).ring(F,2.1);G.eq({Bq::hp(90),Bq::high(3200,-6)});G.draw([](double T){return ease(T,.03,.20)*(1-ease(T,1.3,2.1));});own(O,G,.100,.075,-.1);});
    // WREN. A folded steel box, a puff, and a bird in it: gas that leaves through a slit.
    family(B,Wren,.85,-14,[](Rng& C,Ste& O,int i){mark(C,O,"HitSheet/Real",i,.0085,.24,1.55,1.85,.045,800);const double F0=C.u(4700,5600)*(i%3==2?.84:1);own(O,pipe(C,.16,F0,F0*.62,.030,15,.0025,.024),.012,.24,C.u(-.1,.1));if(i%2)own(O,pipe(C,.12,F0*1.2,F0*.9,.02,17,.002,.014),.036,.14,.1);steel(C,O,"BoltHome/Real",i+1,.028,.17,1.45,1.7);});
    // COMPLINE. A cough into a felt hat. The breath comes out of the front of the carrier, the bolt goes home, and the brass has heard it.
    family(B,Compline,.70,-18.5,[](Rng& C,Ste& O,int i){mark(C,O,"HitCloth/Real",i,.0050,.40,.78,.92,.07,110,3000);own(O,pipe(C,.20,C.u(1500,1800),620,.050,1.3,.004,.034),.003,.42,C.u(-.08,.08));steel(C,O,"BoltBack/Real",i,.014,.26,1.25,1.42);steel(C,O,"BoltHome/Real",i+2,.046,.42,1.28,1.5);
        Buf F(N(.03));clack(C,F,.0004,1,.0006,1);Ste G=tube(C,Brass,22,1.2,157,.07,-.4).ring(through(F,{Bq::lp(3800)}),.5);own(O,G,.007,.10,-.1);},true,7);
    // RUSH-9. Copper bobbins let go of what they hold. No bolt, no brass: current.
    family(B,Rush,.80,-14,[](Rng& C,Ste& O,int i){mark(C,O,"Arc/Real",i,.0050,.54,1.25,1.6,.06,900);mark(C,O,"Arc/Real",i+1,.0200,.34,1.7,2.1,.05,1500);Buf H=hum(C,.2,3.6,.7,200);shape(H,[](double T){return hump(T-.004,.006,.022);});own(O,through(H,{Bq::hp(300),Bq::lp(6000)}),0,.30);Buf Q=arcs(C,.3,[](double T){return 1500*std::exp(-T/.035)+40*std::exp(-T/.1);},.5,2.2,.02);own(O,through(Q,{Bq::hp(1700)}),.004,.34,C.u(-.2,.2));});
    // What the bobbins sound like as long as the finger stays there.
    B.loop("RushWhine",1,-23,[](Rng& C,int){const double S=1.6,L=S+.3;Ste A(L);Buf J=wander(C,L,14);double P=0;Buf W=draw(L,[&,k=0](double)mutable{P+=TAU*(1240*(1+.006*J[std::min(k++,int(J.size())-1)]))/SR;return curve(1.6*(std::sin(P)+.4*std::sin(1.5*P)+.3*std::sin(2.99*P)),.2);});A.add(level(W,1),0,.30);if(real::have("Arc/Run")){Ste X=real::one(C,"Arc/Run",0,1.1,1.14,L,300);X.size(N(L));A.add(level(X,1),0,.55);}Buf H=hum(C,L,2.8,.5,200);run(H,Bq::hp(380));A.add(level(H,1),0,.34);return level(loopOf(A,S,.3),1);});
    // TIMMY II. A fist on a door: wood, a heavy bolt that slaps home, and the drum that rattles along.
    family(B,Timmy,1.0,-13.2,[](Rng& C,Ste& O,int i){mark(C,O,"HitWood/Real",i,.0120,.36,.58,.68,.13,55,1900);mark(C,O,"Chain/Link",i*3,.022,.14,.78,.92,.05,500);mark(C,O,"BoltHome/Real",i,.040,.44,.58,.66,.16,220);});
    // OXIDE. Something falls through the floor of the sound, and above it the air tears green.
    B.loud("OxideShot",6,-1,-12.5,[](Rng& C,int i){Load P=vary(C,Oxide);Ste O=report(C,P,i,1.45);mark(C,O,"Arc/Real",i,.0060,.46,.62,.78,.5,220);mark(C,O,"Arc/Real",i+2,.0480,.30,.95,1.2,.4,600);
        // High voltage, no toy: nothing in it slides down a scale. The air tears twice, then the copper hums for as long as the green hangs there (OxideTrail).
        auto Hang=[](double T){return .9*hump(T-.02,.03,.24)+.12*hump(T,.1,.5);};Buf A=arcs(C,1.4,[&](double T){return 30+900*Hang(T);},.55,2.3,.02);shape(A,Hang);own(O,through(A,{Bq::hp(1300)}),.008,.24,-.12);
        Buf Q=arcs(C,1.4,[&](double T){return 20+520*Hang(T);},.4,2.3,.02);shape(Q,Hang);own(O,through(Q,{Bq::hp(1900)}),.02,.18,.3);Buf H=hum(C,1.3,3.2,.6,100);shape(H,[](double T){return hump(T-.035,.05,.26);});own(O,through(H,{Bq::hp(85),Bq::lp(3000)}),0,.20);return level(O,1);});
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
    family(B,Shrike,.72,-14,[](Rng& C,Ste& O,int i){const double Up=i&1?1.26:.98;mark(C,O,"Stitch/Real",i*2,.0110,.46,Up,Up*1.05,.060,450);mark(C,O,"Snip/Real",i,.022,.24,1.25,1.5,.05,1300);mark(C,O,"Stitch/Real",i*2+5,.036,.34,Up*1.18,Up*1.24,.045,700);});
    // Its hand wheel runs on after the burst: the works, without a shot.
    B.loud("ShrikeRun",3,-9,-24,[](Rng& C,int i){Ste O(1.5);double T=.01,Gap=.050;for(int k=0;T<1.25;k++){steel(C,O,"Stitch/Real",i+k,T,.9*std::exp(-T/.55)*C.u(.8,1.1),.92,1.12);T+=Gap;Gap*=1.055;}O.draw([](double t){return 1-ease(t,1.0,1.45);});return O;});
    // TOCSIN. A heavy round, and under it the escapement of a tower clock falling on by two teeth.
    family(B,Tocsin,1.5,-12.2,[](Rng& C,Ste& O,int i){mark(C,O,"Anvil/Real",i,.0340,.44,.58,.66,.10,210,3600);mark(C,O,"Iron/Deep",i,.010,.26,.8,.95,.3,60,1200);mark(C,O,"Clockwork/Real",i,.064,.38,.74,.9,.15,260);mark(C,O,"Ratchet/Real",i,.098,.24,.85,1,.2,260);});
    B.loud("TocsinTrain",4,-7,-22,[](Rng& C,int i){Ste O(.42);steel(C,O,"Clockwork/Real",i,.004,1,.72,.86);steel(C,O,"Clockwork/Real",i+2,.052,.55,.85,1);return O;});
    // LITANY. Twelve gauge again, shorter and harder than the VESPERS. The drum that turns on is a sound of its own, because it comes after the shot.
    family(B,Litany,1.2,-11.8,[](Rng& C,Ste& O,int i){mark(C,O,"Iron/Deep",i+2,.010,.38,.62,.74,.20,40,820);mark(C,O,"Weight/Drop",i,.020,.36,.70,.86,.18,40,760);});
    B.loud("LitanyDrum",4,-6,-20,[](Rng& C,int i){Ste O(.46);steel(C,O,"BoltBack/Real",i,.004,.55,.72,.82);steel(C,O,"Clockwork/Real",i,.036,.60,.62,.74);steel(C,O,"Ratchet/Real",i,.05,.50,.9,1.05);steel(C,O,"BoltHome/Real",i,.128,.95,.70,.80);return O;});
    // PRISM. The biggest shell there is, with a fuse behind it that bursts: the report, the glass that goes with it, shards that rain, and current that has nowhere to go.
    auto Burst=[](Rng& C,Ste& O,int i,double Much,double High){
        if(real::have("HitGlass/Real")){Ste G=real::one(C,"HitGlass/Real",i,.86*High,1.04*High,.8,500);G.eq({Bq::hp(900),Bq::hp(900)});O.add(level(G,1),.003,.24*Much,C.u(-.25,.25));}
        if(real::have("HitGlass/Rain"))O.add(level(real::one(C,"HitGlass/Rain",i+1,.95,1.15,.8,900),1),.080,.11*Much,C.u(-.4,.4));
        if(real::have("Arc/Real")){Ste A=real::one(C,"Arc/Real",i,.9,1.1,.6,400);O.add(level(A,1),.005,.22*Much,C.u(-.2,.2));}
        Buf Z=arcs(C,.7,[](double T){return 520*std::exp(-T/.13)+10;},.6,2.1,.02);shape(Z,[](double T){return std::exp(-T/.20);});O.add(level(through(Z,{Bq::hp(1500)}),1),.010,.13*Much,.15);};
    family(B,Prism,1.7,-11,[=](Rng& C,Ste& O,int i){mark(C,O,"Ice/Real",i,.0080,.26,.9,1.1,.4,500);Burst(C,O,i,1.1,1);});
    // The shutter is closed: a rifle's crack, a seam of air ripped open from here to there, and the glass rings after it.
    B.loud("LanceShot",4,-1,-11,[=](Rng& C,int i){Load P=vary(C,Lance);Ste O=report(C,P,i,2.0);Ste R=fizz(C,.9,[](double T){return hump(T-.004,.002,.10)+.28*hump(T-.06,.05,.30);},900,9000,.7);own(O,R,.004,.26);mark(C,O,"Arc/Real",i,.0070,.36,1.3,1.6,.3,900);Burst(C,O,i+2,.64,1.25);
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
    // VIGIL. A railway signal that shoots: one big round, the wire hums after it, and the little bell in the box says that it went through.
    family(B,Vigil,1.7,-12,[](Rng& C,Ste& O,int i){mark(C,O,"Arc/Real",i,.0100,.30,.85,1.05,.22,500);mark(C,O,"Type/Bell",0,.052,.14,1.36,1.42,1.0,1100);Buf Q=arcs(C,.6,[](double T){return 360*std::exp(-T/.09);},.5,2.2,.02);own(O,through(Q,{Bq::hp(1600)}),.012,.13,.15);});
    // The lever goes down and comes up again: a breaker, a tooth, a spring. Then the lamp behind the glass turns green.
    B.set("VigilLever",3,-8,-6.5,[](Rng& C,int i){Ste O(.62);mark(C,O,"Breaker/Real",i,.004,.80,.74,.84,.16,120);mark(C,O,"Ratchet/Real",i,.030,.42,.86,1,.2,160);mark(C,O,"CaseStone/Real",i,.110,.16,.8,.95,.2,600);mark(C,O,"Ratchet/Real",i+2,.235,.40,1.02,1.16,.18,200);mark(C,O,"Breaker/Real",i+1,.300,1,.92,1.04,.2,120);mark(C,O,"BoltHome/Real",i,.304,.45,.72,.82,.2,160);return O;});
    B.set("VigilGreen",2,-16,-14,[](Rng& C,int i){Ste O(.7);mark(C,O,"Type/Bell",0,.004,.7,1.62,1.68,.6,1300);Buf F(N(.02));discharge(C,F,.001,1);O.add(level(through(F,{Bq::hp(1200)}),1),.002,.35);Buf H=hum(C,.6,2.4,.5,100);shape(H,[](double T){return hump(T,.02,.16);});O.add(level(through(H,{Bq::hp(200),Bq::lp(2600)}),1),0,.22);(void)i;return O;});
    // HARROW. Steam and iron: every round is a blow on the anvil and a puff out of the valve.
    family(B,Harrow,.95,-12.6,[](Rng& C,Ste& O,int i){mark(C,O,"HitMachine/Real",i,.0120,.36,.60,.72,.13,110,3400);mark(C,O,"Iron/Deep",i,.0100,.26,.74,.88,.12,60,900);own(O,pipe(C,.3,2600,1500,.05,1.6,.010,.032),.026,.30,C.u(-.15,.15));mark(C,O,"BoltHome/Real",i+1,.050,.26,.70,.80,.14,200);});
    // Its flywheel and the valves, as long as it runs and for a moment longer.
    B.loop("HarrowRun",1,-21,[](Rng& C,int){const double S=2.1,L=S+.4;Ste A(L);Ste X=shelf::take("Steam/Chuff",0,1.55,L,true);if(X.n()){X.eq({Bq::hp(140)});A.add(level(X,1),0,.75);}Buf H=hum(C,L,2.2,.5,58);run(H,Bq::lp(900));A.add(level(H,1),0,.34);Buf Z=hiss(C,L),W=wander(C,L,9);for(size_t i=0;i<Z.size();i++)Z[i]*=float(std::exp(.5*W[std::min(i,W.size()-1)]));run(Z,Bq::hp(1500));run(Z,Bq::lp(6500));A.add(level(Z,1),0,.16);return level(loopOf(A,S,.38),1);});
    // Too hot: five valves open one after the other, and it screams.
    B.set("HarrowVent",2,-9,-7.5,[](Rng& C,int i){Ste O(1.9);double T=.002;for(int k=0;k<5;k++){mark(C,O,"Breaker/Real",k+i,T,.5,1.0,1.3,.12,200);O.add(level(pipe(C,.9,2300+240*k,1300,.4,2.2,.02,.20),1),T,.30,(k%2?1:-1)*.25);T+=C.about(.058,.15);}Ste X=shelf::take("Steam/Whistle",i,.92,1.7,true);if(X.n()){X.draw([](double t){return ease(t,.02,.16)*std::exp(-std::max(0.,t-.35)/.38);});O.add(level(X,1),.10,.30);}return O;});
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

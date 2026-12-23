// Seven guns. What the powder does comes from recordings, two different ones per shot, moved off their own pitch; what makes the gun ours is
// built on top of them: shock, chest, weight, mechanism and its voice. The place it is fired in is computed from the plan of the map.
#include "bank.h"
#include "desk.h"
#include "pipes.h"
#include "rooms.h"
#include "source.h"
#include "spark.h"
#include "touch.h"

namespace {
struct Load{
    const char* Name;
    double Speed,Slow,Under,Keep;      // recordings: speed of the lead, speed and level of the one under it, ms they last before the room takes over
    double Edge,Hard;                  // the hard front: level, and where it begins in Hz
    double Size,Knit;int Knots;        // made blast: ms the pressure holds, ms over which its close echoes die, how many there are
    double Snap,Length;                // the bullet's own shock, and how long it is in microseconds
    double Gas,Top,End,Fall,Long,Tear; // jet: level, first and last brightness in Hz, ms of the rush, ms of the breath, 0 smooth to 1 torn
    double Chest,Tone,Stay;            // the push in the ribs: level, Hz, ms
    double Sub,Deep;                   // weight under it: level, Hz
    double Drive;                      // how hard the desk leans on it
};
const Load Cinder {"Cinder", 1.05,.70,.42, 78, .50,2600, .55,5.5,15, .24,210, .22,12500,1700,15, 55,.25,  .17,122,30, .26,55, 1.9};
const Load Vespers{"Vespers", .86,.52,.62,120, .42,2300,1.55, 9,20, .12,380, .30, 9500, 800,26,120,.10,  .24, 78,64, .46,43, 2.2};
const Load Knell  {"Knell",   .92,.58,.55,105, .72,2700,1.10, 8,26, .50,320, .30,15000,1100,22,130,.30,  .20, 88,55, .46,41, 2.4};
const Load Wren   {"Wren",   1.12,.90,.20, 56, .40,3000, .36,3.4,10, .20,170, .12,14000,2500, 8, 28,.12,  .09,172,18, .09,64, 1.7};
const Load Rush   {"Rush",   1.10,.88,.18, 50, .50,3200, .30,3.0,10, .18,150, .40,15500,3600,13, 24,.90,  .08,156,16, .10,62, 1.9};
const Load Timmy  {"Timmy",   .96,.72,.42, 70, .44,2700, .52,4.5,13, .18,205, .15,12000,1900,11, 40,.18,  .17,132,26, .22,55, 1.9};
const Load Oxide  {"Oxide",   .94,.64,.45, 82, .60,2600, .80, 8,20, .45,420, .40,12500,2700,32, 70,.65,  .19, 96,40, .38,47, 2.6};
const Load Reed   {"Reed",    .98,.72,.34, 72, .30,2600, .50,5.0,12, .16,240, .18, 8500,1300,12, 60,.30,  .16,112,28, .20,52, 1.9};

Load vary(Rng& C,Load P){for(double* V:{&P.Keep,&P.Size,&P.Knit,&P.Length,&P.Top,&P.End,&P.Fall,&P.Long,&P.Stay})*V=C.about(*V,.09);for(double* V:{&P.Speed,&P.Slow})*V=C.about(*V,.018);P.Tone=C.about(P.Tone,.035);P.Deep=C.about(P.Deep,.04);for(double* V:{&P.Under,&P.Edge,&P.Snap,&P.Gas,&P.Chest,&P.Sub})*V*=dB(C.u(-1.3,1.3));P.Knots+=C.pick(5)-2;return P;}

Buf crack(Rng& C,const Load& P){ // the shock of the round, the same again off the ground, and torn air behind it
    Buf X(N(.034));auto Wave=[&](double At,double G,double Len){int O=N(At),W=std::max(5,N(Len));for(int i=0;i<=W&&O+i<int(X.size());i++)X[O+i]+=float(G*(1-2.*i/W));};
    double L=P.Length*1e-6,T=shelf::Lead;Wave(T,1,L);Wave(T+C.u(.0006,.0013),.66,L*1.15);for(int i=0;i<5;i++)Wave(T+C.u(.0015,.009),C.u(.08,.3)*C.sign(),L*C.u(1,2));
    Buf H=hiss(C,.034);shape(H,[&](double t){return hump(t-T,.00004,.0022)+.25*hump(t-T,.0006,.006);});run(H,Bq::hp(1700));run(H,Bq::bell(C.u(3400,5200),.7,5));sum(X,H,0,.34);return X;}
Buf blast(Rng& C,const Load& P){ // pressure goes up at once, falls through zero, and pulls back; close things answer for a few milliseconds
    Buf X(N(.16));auto Push=[&](double At,double G,double Ms,double Soft){int O=N(At);double T=Ms/1000;for(int i=0;O+i<int(X.size());i++){double t=i/SR,x=t/T;if(x>11)break;X[O+i]+=float(G*(1-x)*std::exp(-x)*(Soft>0?1-std::exp(-t/Soft):1));}};
    double T0=shelf::Lead;Push(T0,1,P.Size,0);Push(T0+C.u(.0009,.0018),.72,P.Size*1.2,.00002);
    for(int i=0;i<P.Knots;i++){double T=-std::log(1-C.u()*.97)*P.Knit/1000;Push(T0+.0011+T,C.u(.35,1)*.8*std::exp(-T*1000/(P.Knit*1.5))*(C.u()<.72?1:-1),P.Size*C.u(.55,2.6),.00003+T*.012);}return X;}
Buf gas(Rng& C,const Load& P,double Seconds){ // a jet: bright while it is fast, dull as it slows, never even
    Buf X=hiss(C,Seconds),M=wander(C,Seconds,240),Q=wander(C,Seconds,1500);Svf F,H;double Fall=P.Fall/1000,Long=P.Long/1000;
    for(int i=0;i<int(X.size());i++){double t=i/SR;if(!(i&15)){F.set(P.End+(P.Top-P.End)*std::exp(-t/(Fall*1.5)),.62);H.set(110+500*std::exp(-t/.004),.7);}
        double E=hump(t-shelf::Lead,.0004,Fall)+.2*hump(t-shelf::Lead,.004,Long),Torn=mix(1,1.9*std::pow(std::fabs(double(Q[i])),1.9),P.Tear);F.step(X[i]*E*std::exp(.55*M[i])*Torn);H.step(F.Low);X[i]=float(H.High);}return X;}
Buf chest(Rng& C,const Load& P,double Seconds){double Ph=C.u(0,.6),Ps=C.u(0,1);return draw(Seconds,[&](double T){double t=T-shelf::Lead;if(t<0)return 0.;double F=P.Tone*(.82+.85*std::exp(-t/.012)+.34*std::exp(-t/.05));Ph+=TAU*F/SR;Ps+=TAU*F*1.53/SR;return hump(t,.0011,P.Stay*.00082)*(std::sin(Ph)+.42*std::sin(Ps)*std::exp(-t/.03));});}
Buf weight(const Load& P,double Seconds=.2){double Ph=0;return draw(Seconds,[&](double T){Ph+=TAU*P.Deep*(1+.45*std::exp(-T/.018))/SR;return hump(T,.0045,.027)*std::sin(Ph);});}

struct Report{Buf Crack,Body,Side,Dry;}; // Side: what the second microphone heard, for a little width
Report report(Rng& C,const Load& P,int Take,double Seconds=.34){ // everything that leaves the gun at once, in the middle
    Report R;std::string Gun=P.Name;R.Crack=level(crack(C,P),1);Buf Made=level(blast(C,P),1);Made.resize(N(Seconds));
    Ste Lead=shelf::take(Gun+"/Body",Take,P.Speed,Seconds),Under=shelf::take(Gun+"/Body",Take+3,P.Slow,Seconds),Edge=shelf::take(Gun+(shelf::files(Gun+"/Crack").empty()?"/Body":"/Crack"),Take+1,P.Speed*C.u(1.02,1.12),Seconds);
    auto Hold=[&](double T){return 1-ease(T,P.Keep*.45e-3,P.Keep*1.15e-3);};bool Flip=Take&1;R.Side=Buf(N(Seconds));
    if(Lead.n()){Buf A=level(Flip?Lead.R:Lead.L,1),B=level(Flip?Under.L:Under.R,1),E=level(Flip?Edge.L:Edge.R,1);R.Side=level(Flip?Lead.L:Lead.R,1);for(int p=0;p<2;p++)run(B,Bq::lp(620));B=level(B,1);run(E,Bq::hp(P.Hard));E=level(E,1);
        R.Body=A;sum(R.Body,B,0,P.Under);sum(R.Body,E,0,P.Edge);shape(R.Body,Hold);run(R.Side,Bq::hp(500));shape(R.Side,Hold);sum(R.Body,through(Made,{Bq::lp(1800)}),0,.16);}
    else{R.Body=Made;sum(R.Body,level(gas(C,P,Seconds),1),0,.8);}
    R.Body=level(R.Body,1);shape(R.Body,[](double T){return 1+.85*std::exp(-std::max(0.,T-shelf::Lead)/.0022);});sum(R.Body,level(gas(C,P,Seconds),1),C.u(0,.0003),P.Gas);sum(R.Body,level(chest(C,P,Seconds),1),C.u(0,.0012),P.Chest);
    Buf X(R.Body);sum(X,R.Crack,0,P.Snap);punch(X,.10,.06);warm(X,P.Drive);shape(X,[&](double T){return 1-ease(T,Seconds*.55,Seconds);});R.Dry=level(X,1);return R;}
void strike(Rng& C,Ste& Out,const Body& Part,double At,double G,double Width,int Chatter=3,double Pan=0,double Seconds=.28){ // one piece of steel arriving on another
    Buf F(N(.03));clack(C,F,.0002,1,Width,Chatter);Ste R=level(Part.ring(F,Seconds),1);Buf Tick=level(through(F,{Bq::hp(1500)}),.4);sum(R.L,Tick);sum(R.R,Tick);if(Pan!=0)for(int i=0;i<R.n();i++){R.L[i]*=float(1-Pan);R.R[i]*=float(1+Pan);}Out.add(R,At,G);}

Body action(Rng& C,double Long,double High,double Wall,double Hold){ // receiver walls, magazine, spring and stock, struck through the bolt
    Body B=plate(C,Steel,Long,High,Wall,Hold,-.25,44,9000);B.add(plate(C,Steel,Long*.62,High*.8,Wall*.62,Hold*.7,-.3,30,7000),.7);B.add(bar(C,Steel,Long*1.4,11,11,Hold,-.2,18),.35);B.add(bar(C,Steel,Long*.5,20,18,Hold*.45,-.6,10),.16);return B;}
using Near=std::function<void(Rng&,Ste&,const Report&,const Load&,int)>;
Ste shot(Rng& C,Load P,int Take,double Seconds,double Walls,const Near& Mechanism,const Near& Voice){
    P=vary(C,P);Ste Out(Seconds);Report R=report(C,P,Take);Out.add(R.Dry,0,1);for(int i=0;i<int(R.Side.size())&&i<Out.n();i++){Out.L[i]+=.13f*R.Side[i];Out.R[i]-=.13f*R.Side[i];}Out.add(weight(P),shelf::Lead+C.u(0,.002),P.Sub);
    Ste M(Seconds);Mechanism(C,M,R,P,Take);Out.add(layer(P.Name,"Shot","Mechanism",Take,C,M,180,18000));if(Voice)Voice(C,Out,R,P,Take);
    Out.add(level(through(R.Dry,near1(C),N(Seconds)),1),0,Walls*dB(C.u(-1.5,1.5)));bands(Out,150,2600,{1.9,1.8,1.7},{0,0,.5});return Out;}
Ste land(Rng& C,const Load& P,int Take,double Seconds,double Low,double High){ // the land's own answer to a real shot, without the shot: that one is played beside it
    Ste X=shelf::take(std::string(P.Name)+"/Tail",Take,P.Speed*C.about(1,.02),Seconds);if(!X.n())return X;X.eq({Bq::hp(Low),Bq::lp(High)});X.draw([=](double T){return ease(T,.006,.030)*(1-ease(T,Seconds*.62,Seconds));});return level(X,1);}
Ste begin(Ste T,const Report& R){return T.add(R.Dry,0,T.peak()*.022);} // the direct sound stays in, far down, so that room and shot start on the same sample
Ste outdoors(Rng& C,Load P,int Take,double Seconds){P=vary(C,P);Report R=report(C,P,Take);Buf X=through(R.Dry,{Bq::high(6000,-4)});sum(X,weight(P),0,P.Sub*.6);Ste T=through(X,court(C,Seconds),N(Seconds)),Real=land(C,P,Take,Seconds,45,9000);if(Real.n()){T=level(T,.50);T.add(Real,0,1);}return begin(T,R);}
Ste indoors(Rng& C,Load P,int Take,double Seconds){P=vary(C,P);Report R=report(C,P,Take);Buf X=R.Dry;sum(X,weight(P),0,P.Sub*.4);return begin(through(X,hall(C,Seconds,Take),N(Seconds)),R);}
Ste vast(Rng& C,Load P,int Take,double Seconds){ // the Stacks: roof, racks, darkness, and at last the jars
    P=vary(C,P);Report R=report(C,P,Take);Buf X=R.Dry;sum(X,weight(P),0,P.Sub*.9);Ste T=through(X,nave(C,Seconds),N(Seconds)),J=jars(C,R.Dry,Seconds);double A=0;for(int i=N(1.2);i<N(1.6);i++)A=std::max(A,double(std::fabs(T.L[i])));double B=0;for(int i=N(1.2);i<N(1.6);i++)B=std::max(B,double(std::fabs(J.L[i])));T.add(J,0,.30*A/std::max(B,1e-9));Ste Real=land(C,P,Take+1,Seconds,40,5200);if(Real.n()){T=level(T,1);T.add(Real,0,.55);}return begin(T,R);}
Ste farther(Rng& C,Load P,int Take,double Seconds){ // three hundred metres off: the crack, then the boom, then the land
    P=vary(C,P);Ste X=shelf::take(std::string(P.Name)+"/Distance",Take,P.Speed,Seconds);if(!X.n()){Report R=report(C,P,Take);X=Ste(R.Dry,R.Dry);X.size(N(Seconds));}
    double Away=C.u(210,300);X.L=distant(X.L,Away);X.R=distant(X.R,Away);Buf M(N(.5));for(int i=0;i<int(M.size());i++)M[i]=float(.5*(X.L[i]+X.R[i])*(1-ease(i/SR,.3,.5)));sum(M,weight(P),.02,P.Sub*.35*peak(M));Ste Roll=through(M,far(C,Seconds),N(Seconds));
    X=level(X,.42);X.add(level(Roll,1),0,.8);X.eq({Bq::low(190,6)});X.draw([](double t){return ease(t,-.004,.005);});return X;}

// Other crews, other floors. Through means what lies between: 0 corridors and shut doors, 1 the big hall, 2 the open yard.
struct Round{const Load* Gun;double At,Gain;};
Ste elsewhere(Rng& C,std::vector<Round> Fight,int Through,double Seconds){
    Buf X(N(Seconds));int n=0;for(auto& R:Fight){Load P=vary(C,*R.Gun);Ste One=shelf::take(std::string(P.Name)+"/Distance",n++*3,P.Speed,1.1);if(!One.n()){Report Q=report(C,P,n);One=Ste(Q.Dry,Q.Dry);}Buf M=sumOf(level(One,1));shape(M,[](double T){return 1-ease(T,.35,1.05);});sum(X,M,R.At,R.Gain*dB(C.u(-1.5,1.5)));}
    X=distant(X,Through==2?320:170);if(Through==0)X=through(X,{Bq::lp(620,.6),Bq::bell(210,.8,5),Bq::bell(92,1.1,4)});if(Through==1)X=through(X,{Bq::lp(1500,.6),Bq::bell(130,.8,4)});
    Ste Room=Through==0?wards():Through==1?stacks():far(C,2.6),Wet=level(through(X,Room,N(Seconds)),1);Ste O(X,X);O=level(O,1);O.add(Wet,0,Through==0?.30:Through==1?.36:.42);O.draw([=](double T){return ease(T,-.004,.004)*(1-ease(T,Seconds-.8,Seconds));});return O;}

void family(Bank& B,const Load& P,double Seconds,double Walls,double Loudness,Near Mechanism,Near Voice=nullptr,bool Shots=true){
    std::string Gun=P.Name;if(Shots)B.loud(Gun+"Shot",6,-1,Loudness,[=](Rng& C,int i){return shot(C,P,i,Seconds,Walls,Mechanism,Voice);});
    B.loud(Gun+"Air",2,-9,-20.5,[=](Rng& C,int i){return outdoors(C,P,i,2.0);});B.loud(Gun+"Hall",2,-8,-17,[=](Rng& C,int i){return indoors(C,P,i,2.2);});
    B.loud(Gun+"Nave",2,-9,-17.5,[=](Rng& C,int i){return vast(C,P,i,5);});B.loud(Gun+"Far",2,-11,-23,[=](Rng& C,int i){return farther(C,P,i,2.7);});}
}

void guns(Bank& B){
    // CINDER. Rounds 0 and 3 open a burst, 1 and 4 sit inside it, 2 and 5 close it and let the firebox ring.
    family(B,Cinder,.85,.34,-13,[](Rng& C,Ste& O,const Report&,const Load&,int){strike(C,O,action(C,240,62,1.8,.075),C.u(.0135,.0165),.17,.00016,4,.08);strike(C,O,action(C,225,58,1.9,.06),C.u(.041,.0455),.15,.00011,3,.1);},
        [](Rng& C,Ste& O,const Report& R,const Load&,int i){double Last=i%3==2?1:i%3?.5:.62;Body J=tube(C,Steel,30,1.5,180,.30,-.55);J.add(plate(C,Steel,170,58,1.3,.24,-.4,40,6000),.8);Ste K=level(J.ring(R.Dry,.8),1);K.draw([&](double T){return ease(T,.002,.012);});O.add(K,0,.060*Last);
            Buf F=wander(C,.7,24);Buf W=paint(C,.7,[&](double T,double Hz){return hump(T-.012,.02,.075+.05*Last)*band(Hz,150,900,1.2)*(1+1.4*peakAt(Hz,240,.35));},2048);for(size_t k=0;k<W.size();k++)W[k]*=float(std::exp(.5*F[k]));O.add(level(W,1),0,.13*Last);});
    // VESPERS. The pipe over the magazine speaks last: hot gas makes it sharp, and it sinks as it cools.
    family(B,Vespers,1.45,.36,-12.5,[](Rng& C,Ste& O,const Report&,const Load&,int){strike(C,O,action(C,210,72,2.4,.09),C.u(.02,.026),.13,.0004,3,.08);strike(C,O,bar(C,Steel,420,24,24,.12),C.u(.004,.007),.07,.0003,2);},
        [](Rng& C,Ste& O,const Report& R,const Load&,int){double F=146.8*C.about(1,.006),Hot=C.u(.20,.27);Buf X=stopped(C,R.Dry,1.4,[&](double T){return F*(1+Hot*std::exp(-T/.10));},[&](double T){return hump(T-.004,.010,.13);});O.add(level(X,1),.003,.050);
            Buf Y=stopped(C,R.Dry,1.2,[&](double T){return F*1.498*(1+Hot*std::exp(-T/.08));},[&](double T){return .8*hump(T-.006,.012,.08);});O.add(level(Y,1),.006,.018);});
    // KNELL. Two tines, a minor third apart, each swinging in two planes that slowly beat: far behind the shot, one only notices when it is gone.
    family(B,Knell,2.35,.38,-12,[](Rng& C,Ste& O,const Report&,const Load&,int){strike(C,O,bar(C,Steel,640,21,21,.16),C.u(.003,.006),.09,.0003,2);strike(C,O,action(C,260,54,2.6,.08),C.u(.028,.045),.06,.0002,4,-.08);},
        [](Rng& C,Ste& O,const Report&,const Load&,int){const double Ratio[]={1,2,6.267,17.55,34.4},Hold[]={1.1,.40,.55,.28,.12},Gain[]={1,.20,.55,.36,.15};double Base=293.66*C.about(1,.002);for(int k=0;k<2;k++)for(int m=0;m<5;m++)for(int p=0;p<2;p++){
                double F=Base*(k?1.2:1)*Ratio[m]*(1+p*C.u(.0016,.0034)),Ph=C.u(0,TAU),D=6.9078/(Hold[m]*C.u(.85,1.1)),G=Gain[m]*(p?.6:1),Bend=m<2?.013:.006,Wave=0,Drop=std::exp(-1/(.16*SR)),Now=1,Fade=std::exp(-D/SR),E=G;Buf X(N(2.3));for(float& S:X){Ph+=TAU*F*(1+Bend*Now)/SR;if(Ph>TAU)Ph-=TAU;Now*=Drop;E*=Fade;Wave=std::sin(Ph);S=float(E*Wave);}
                O.add(X,.0016,.026,k?.16:-.16);}});
    // WREN. Nothing wasted: a small charge, a bird-bone handguard that knocks, a wire stock that tings.
    family(B,Wren,.55,.24,-14.5,[](Rng& C,Ste& O,const Report& R,const Load&,int){strike(C,O,action(C,170,44,1.3,.05),C.u(.0095,.0125),.16,.00012,3,.08);strike(C,O,action(C,160,42,1.4,.045),C.u(.034,.040),.13,.00008,3,.1);strike(C,O,lump(C,Bone,120,.035,-.3,26),C.u(.001,.002),.14,.0005,2);
            Body W=bar(C,Steel,240,6,6,.17,-.3,14);Ste K=level(W.ring(R.Dry,.4),1);K.draw([](double T){return ease(T,.004,.02);});O.add(K,0,.04);});
    // RUSH-9. Cloth ripped along the thread: the jet is torn into shreds, and brass chatters in the glass above it.
    family(B,Rush,.48,.22,-14.5,[](Rng& C,Ste& O,const Report&,const Load&,int){strike(C,O,action(C,150,40,1.1,.035),C.u(.0075,.0095),.17,.0001,4,.08);strike(C,O,action(C,140,38,1.2,.03),C.u(.027,.032),.15,.00007,4,.1);
            Buf F(N(.12));for(int i=0;i<9;i++)knock(F,C.u(.004,.075),C.power(.08,.6,1.6),C.u(.00003,.00008));O.add(level(tube(C,Glass,32,3.5,210,.05).ring(F,.3),1),0,.05);});
    // TIMMY II. Slow heavy rounds from a drum: a push more than a crack, the bolt behind it, and the drum answers like a biscuit tin.
    family(B,Timmy,.68,.28,-14,[](Rng& C,Ste& O,const Report&,const Load&,int){strike(C,O,action(C,205,56,1.6,.06),C.u(.0115,.0145),.17,.00014,4,.08);strike(C,O,action(C,195,52,1.7,.05),C.u(.036,.041),.14,.0001,3,.1);strike(C,O,tube(C,Steel,58,1.1,62,.08,-.4),C.u(.002,.005),.05,.0004,3,-.06);});
    // OXIDE. The crack comes with the flash, and with it a copper arc, a ring in the glass, and green fire that stays in the air. It whines before the shot only while it is being charged.
    B.loud("OxideShot",6,-1,-13,[](Rng& C,int i){const double On=shelf::Lead+.0002;Load P=vary(C,Oxide);Ste O(1.45);
        double At=On-shelf::Lead;Report R=report(C,P,i);Buf Flat=gas(C,P,.2);shape(Flat,[&](double T){return T<.034?1:std::exp(-(T-.034)/.011);});Buf D=R.Dry;sum(D,level(Flat,1),0,.34);warm(D,1.5);D=level(D,1);O.add(D,At,1);for(int k=0;k<int(R.Side.size());k++){int j=k+N(At);if(j<O.n()){O.L[j]+=.13f*R.Side[k];O.R[j]-=.13f*R.Side[k];}}O.add(weight(P),On+.001,P.Sub);
        Ste M(1.4);{Buf A=arcs(C,.30,[](double T){return 900*std::exp(-T/.09)+30;},.75,1.5,.05);A=level(A,1);M.add(through(A,{Bq::hp(700)}),.004,.42,.05);Body Cu=plate(C,Copper,96,58,1.6,.05,-.35,60,12000);Cu.add(tube(C,Copper,15,2,74,.06,-.4),.4);M.add(level(Cu.ring(A,.5),1),.004,.17);}
        O.add(layer("Oxide","Shot","Mechanism",i,C,M,180,18000),On);
        {Buf H(N(.012));clack(C,H,.0004,1,.0001,4);O.add(level(tube(C,Glass,30,3,118,1.15,-.35).ring(H,1.3),1),On+.006,.11);}
        {auto Hang=[](double T){return .9*hump(T-.02,.05,.36)+.12*hump(T,.1,.8);};O.add(level(fizz(C,1.4,Hang,3400,12000,.55),1),On+.01,.19);Buf A=arcs(C,1.4,[&](double T){return 26+420*Hang(T);},.55,2.3,.02);shape(A,Hang);O.add(level(through(A,{Bq::hp(1900),Bq::bell(5200,.8,5)}),1),On+.012,.21,-.12);Buf Q=arcs(C,1.4,[&](double T){return 16+300*Hang(T);},.4,2.3,.02);shape(Q,Hang);O.add(level(through(Q,{Bq::hp(2400)}),1),On+.03,.14,.3);}
        O.add(level(through(D,near1(C),N(1.4)),1),At,.32*dB(C.u(-1.5,1.5)));bands(O,150,2600,{1.9,1.8,1.6},{0,0,.5});return O;});
    family(B,Oxide,1,0,0,nullptr,nullptr,false);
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
    // REED. The Choir's rifle: a small charge blown through a split clarinet.
    family(B,Reed,.95,.30,-13.5,[](Rng& C,Ste& O,const Report&,const Load&,int){strike(C,O,plate(C,Brass,180,46,1.4,.11,-.2,40,7000),C.u(.012,.018),.12,.00014,4,.08);strike(C,O,lump(C,Wood,160,.05,-.2,30),C.u(.002,.004),.15,.0006,2);},
        [](Rng& C,Ste& O,const Report& R,const Load&,int i){const double Tone[]={233,220,247,208,233,196};double F=Tone[i%6]*C.about(1,.012),Long=C.u(.10,.15),Growl=C.u(27,36);Buf Hit=through(R.Dry,{Bq::lp(2500)});scale(Hit,.5);auto Blow=[=](double Hard,double End){return [=](double T){return Hard*ease(T,-.0005,.001)*(1+.13*std::sin(TAU*Growl*2*T))*(T<End?1:std::exp(-(T-End)/.05));};};
            Buf X=reed(C,.5,[&](double T){return F*(1+.30*std::exp(-T/.020)-.34*ease(T,Long*.6,Long*2.4))*(1+.03*std::sin(TAU*Growl*T));},Blow(.68,Long),.42,0,5200,&Hit),Y=reed(C,.3,[&](double T){return F*3.03*(1+.12*std::exp(-T/.03));},Blow(.70,.045),.42,0,8000,&Hit);
            even(X,.7,14);even(Y,.6,8);Buf Z=level(X,1);sum(Z,level(Y,1),.001,.45);warm(Z,2.4,.3);for(Bq K:{Bq::hp(170),Bq::bell(1150,1.3,6),Bq::bell(2700,1.6,5),Bq::lp(8200)})run(Z,K);shape(Z,[&](double T){return ease(T,.001,.006)*(T<Long?1:std::exp(-(T-Long)/.06));});O.add(level(Z,1),.0015,.15);});
    // Fights that are not yours. A player should be able to tell the gun, the number of rounds and roughly the way.
    B.loud("FarShot",6,-13,-25,[](Rng& C,int i){switch(i){
        case 0:return elsewhere(C,{{&Cinder,0,1},{&Cinder,.058,.95},{&Cinder,.116,1},{&Cinder,.83,.9},{&Cinder,.888,.95},{&Cinder,.946,.9}},0,2.9);
        case 1:return elsewhere(C,{{&Vespers,0,1},{&Vespers,.86,.9}},1,3.2);
        case 2:return elsewhere(C,{{&Knell,0,1}},2,2.8);
        case 3:{std::vector<Round> F;for(int k=0;k<11;k++)F.push_back({&Rush,k*.0605,C.u(.75,1)});return elsewhere(C,F,0,2.4);}
        case 4:return elsewhere(C,{{&Reed,0,.9},{&Reed,.31,.8},{&Wren,.74,.9},{&Wren,.90,1},{&Wren,1.03,.9},{&Wren,1.21,.8}},1,3.1);
        default:return elsewhere(C,{{&Reed,0,.8},{&Cinder,.42,1},{&Cinder,.478,1},{&Cinder,.536,.9},{&Reed,1.18,.6}},2,3.2);}});
}

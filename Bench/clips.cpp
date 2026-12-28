// Simple movements of our own for the stand-in, under the names of the mannequin clips the game asks for: stance, walk and jog in
// eight directions, jump, reload, fall. They let the bench and the browser preview see bodies that step instead of glide.
#include "bench.h"
#include "bones.inl"
#include "Carry.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
namespace {
typedef TArray<FTransform> Pose;
FVector V(Own::P3 p){return FVector(p.x,p.y,p.z);}
double Smooth(double a,double b,double x){const double t=std::clamp((x-a)/(b-a),0.,1.);return t*t*(3-2*t);}
double Lerp(double a,double b,double t){return a+(b-a)*t;}
struct Doll{
    const FReferenceSkeleton& Sk;Pose Bind,P;std::map<std::string,int> Id;
    explicit Doll(const FReferenceSkeleton& S):Sk(S){Bind=S.P;for(int i=0;i<Bind.Num();i++)if(S.GetParentIndex(i)>=0)Bind[i]=Bind[i]*Bind[S.GetParentIndex(i)];for(int i=0;i<S.B.Num();i++)Id[Bench::Narrow(*S.B[i].Name.ToString())]=i;P=Bind;}
    int I(const std::string& n)const{return Id.at(n);} FVector At(const std::string& n)const{return P[I(n)].GetLocation();}
    void Turn(const std::string& n,double Tip,double Yaw,double Roll){Carry::Turn(P,Sk,I(n),FQuat(FVector::UpVector,FMath::DegreesToRadians(Yaw))*FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Tip))*FQuat(FVector::RightVector,FMath::DegreesToRadians(Roll)));}
    void Shift(const FVector& d){for(int i=1;i<P.Num();i++)P[i].AddToTranslation(d);}
    // Two straight bones to a goal, knee ahead. The foot keeps its own pitch and heading.
    void Leg(int Side,const FVector& Goal,double Pitch,double Yaw,const FVector& Knee){
        const std::string s=Side?"_r":"_l";const Carry::FArm A{I("thigh"+s),I("calf"+s),I("foot"+s)};
        const FQuat Q=FQuat(FVector::UpVector,FMath::DegreesToRadians(Yaw))*FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Pitch))*Bind[A.End].GetRotation();const FVector Pole=Knee;
        Carry::Limb(P,Sk,A,FTransform(Q,Goal),&Pole);
    }
    void Bend(const std::string& n,double Deg){const int i=I(n);const FQuat Q=P[i].GetRotation();const FVector Axis=Q.RotateVector(FVector(0,0,1));Carry::Turn(P,Sk,i,FQuat(Axis,FMath::DegreesToRadians(Deg)));}
    void Fingers(int Side,double Grip,double Trigger){const std::string s=Side?"_r":"_l";const double k=-1;for(const char* f:{"index","middle","ring","pinky"}){const bool T=Side&&!std::strcmp(f,"index");const double g=T?Trigger:Grip;Bend(std::string(f)+"_01"+s,k*46*g);Bend(std::string(f)+"_02"+s,k*52*g);Bend(std::string(f)+"_03"+s,k*30*g);}Bend("thumb_02"+s,k*16*Grip);Bend("thumb_03"+s,k*26*Grip);}
    // Both hands on a gun held to the shoulder, looking ahead.
    FTransform Hold(double Tip=0){
        const FQuat Out(FVector::UpVector,HALF_PI); // gun space x ahead -> y ahead
        const FVector Chest=At("spine_05");const FQuat Sight=Out*FQuat(FVector::RightVector,FMath::DegreesToRadians(-Tip));
        const FTransform Gun(Sight,Chest+Out.RotateVector(FVector(-8.58,14.28,8.32))+Sight.RotateVector(FVector(29,0,-3.5)));
        return Gun;
    }
    void Arms(const FTransform& Gun,const FTransform& Left,double Grip=1){
        const FVector PR(-.6,-.2,-1),PL(.55,-.1,-1);
        Carry::Limb(P,Sk,{I("upperarm_r"),I("lowerarm_r"),I("hand_r")},Carry::Right()*Gun,&PR);
        Carry::Limb(P,Sk,{I("upperarm_l"),I("lowerarm_l"),I("hand_l")},Left*Gun,&PL);
        Fingers(1,1,.62);Fingers(0,Grip,Grip);
    }
    Pose Local()const{Pose O=P;for(int i=O.Num()-1;i>=0;i--){const int u=Sk.GetParentIndex(i);if(u>=0)O[i]=P[i].GetRelativeTransform(P[u]);}return O;}
};
const FTransform& Fore(){static const FTransform T=Carry::Left(27);return T;}
void Stand(Doll& D,double Breath,double Low=5){
    D.Shift(FVector(0,0,-Low+.35*Breath));D.Turn("pelvis",-4,0,0);D.Turn("spine_02",-3+.4*Breath,0,0);D.Turn("spine_04",-2+.5*Breath,0,0);D.Turn("neck_01",6,0,0);
    D.Leg(0,FVector(15,7,9),0,-6,FVector(.25,1,0));D.Leg(1,FVector(-16,-13,9),0,22,FVector(-.45,1,0));
}
// One cycle: the left foot lands at 0, the right half a cycle later. Way is where the body goes; Reach is what one cycle covers.
void Gait(Doll& D,double T,const FVector& Way,double Reach,bool Fast){
    const double On=Fast?.40:.60,Sway=std::sin(2*PI*T),Two=std::cos(4*PI*T);const double Ahead=Way.Y,Over=Way.X;
    const double Drop=Fast?7.5:3.5;D.Shift(FVector((Fast?1.4:2.2)*std::sin(2*PI*T+.4),Fast?1.5*Ahead:0,-Drop+(Fast?3.2*std::cos(4*PI*(T-.07)-PI):1.5*std::cos(4*PI*T-PI)*1.)));
    D.Turn("pelvis",-(Fast?7:3)*Ahead,(Fast?7:5)*std::cos(2*PI*T)*Ahead,(Fast?4:2)*Over+1.6*Sway);
    D.Turn("spine_02",-1.5*Two*.4,-(Fast?6:4)*std::cos(2*PI*T)*Ahead,0);D.Turn("spine_04",-2,-(Fast?5:3)*std::cos(2*PI*T)*Ahead,-1.2*Sway);D.Turn("neck_01",(Fast?6:3),2*std::cos(2*PI*T)*Ahead,0);
    for(int s=0;s<2;s++){
        double t=T+.5*s;t-=std::floor(t);const double Side=s?-1:1,Wide=(Fast?8.5:10.5)+std::abs(Over)*2;const FVector Rest(Side*Wide,-3,9);FVector G=Rest;double Tip=0;
        const double Half=Reach*On*.5;
        if(t<On){const double u=t/On;G+=Way*Lerp(Half,-Half,u);const double Off=Smooth(Fast?.55:.62,1,u);G.Z+=Off*(Fast?9:7.5);G.Y+=Off*2*Ahead;Tip=Ahead>=0?-Off*38*std::max(.35,Ahead)+(1-Smooth(0,.16,u))*(Fast?4:15)*std::max(0.,Ahead):Off*6;if(Ahead<-.3){G.Z+=(1-Smooth(0,.2,u))*2.5;Tip-=(1-Smooth(0,.25,u))*16;}}
        else{const double u=(t-On)/(1-On);const double x=u-std::sin(2*PI*u)/(2*PI)*.55;G+=Way*Lerp(-Half,Half,x);const double Up=std::sin(PI*std::pow(u,.85));G.Z+=(Fast?9:7.5)*(1-Smooth(0,.45,u))+Up*(Fast?(Ahead>.3?27:13):(Ahead>.3?9:7));Tip=Ahead>.3?-38*(1-Smooth(.05,.75,u))*Ahead+Smooth(.6,1,u)*(Fast?4:15)*Ahead-(Fast?22:6)*Up*Ahead:-14*Up;if(std::abs(Over)>.6)G.X+=Side*Up*2.5;}
        D.Leg(s,G,-Tip*-1,Side*-5,FVector(Side*.12+Over*.1,1,0));
    }
}
typedef std::function<void(Doll&,double)> Move;
struct Take{double Long;bool Loop;Move Make;};
const std::map<std::string,Take>& Takes(){
    static const std::map<std::string,Take> All=[]{
        std::map<std::string,Take> o;
        o["MF_Rifle_Idle_ADS"]={2.6,true,[](Doll& D,double t){const double b=std::sin(2*PI*t);Stand(D,b);D.Arms(D.Hold(.4*b),Fore());}};
        const struct{const char* n;double x,y;} Ways[]={{"Fwd",0,1},{"Fwd_Right",-.7071,.7071},{"Right",-1,0},{"Bwd_Right",-.7071,-.7071},{"Bwd",0,-1},{"Bwd_Left",.7071,-.7071},{"Left",1,0},{"Fwd_Left",.7071,.7071}};
        for(auto& w:Ways){const FVector Way(w.x,w.y,0);
            o[std::string("MF_Rifle_Walk_")+w.n]={1.03,true,[Way](Doll& D,double t){Gait(D,t,Way,178,false);D.Arms(D.Hold(),Fore());}};
            o[std::string("MF_Rifle_Jog_")+w.n]={.72,true,[Way](Doll& D,double t){Gait(D,t,Way,300,true);D.Arms(D.Hold(-4),Fore());}};}
        auto Air=[](double Tuck,double Split){return [Tuck,Split](Doll& D,double){D.Shift(FVector(0,0,-2));D.Turn("pelvis",-6-6*Tuck,0,0);D.Turn("spine_03",-6*Tuck,0,0);D.Leg(0,FVector(11,16*Split-4,14+34*Tuck),-14,-4,FVector(.15,1,0));D.Leg(1,FVector(-12,-20*Split-6,18+22*Tuck),-38,8,FVector(-.2,1,0));D.Arms(D.Hold(-6),Fore());};};
        o["MM_Rifle_Jump_Start"]={.35,false,Air(.25,.8)};o["MM_Rifle_Jump_Apex"]={.6,false,Air(1,.7)};o["MM_Rifle_Jump_Fall_Loop"]={.8,true,Air(.45,.5)};
        o["MM_Rifle_Jump_Fall_Land"]={.4,false,[](Doll& D,double t){Stand(D,0,5+24*(1-Smooth(.1,1,t))*Smooth(0,.12,t+.05));D.Arms(D.Hold(),Fore());}};
        // The left hand's way in gun space, timed to the magazine and the knob in ARunner::PlaceParts.
        o["MM_Rifle_Reload"]={2.2,false,[](Doll& D,double t){
            Stand(D,std::sin(3*t));const FTransform Gun=D.Hold(-9*Smooth(.03,.12,t)*(1-Smooth(.78,.92,t)));
            const FTransform AtWell=Carry::Magazine().Inverse()*FTransform(Arsenal::Well);auto Off=[&](FVector d){FTransform T=AtWell;T.AddToTranslation(d);return T;};
            const FTransform Knob(FQuat(FVector::UpVector,-.5)*Fore().GetRotation(),Arsenal::Knob+FVector(-4,-10,-1));
            const std::pair<double,FTransform> Keys[]={{0,Fore()},{.04,Fore()},{.145,AtWell},{.185,Off({-1,0,-3})},{.235,Off({-3,-6,-17})},{.32,Off({-20,-10,-34})},{.40,Off({-4,-5,-19})},{.452,Off({0,0,-4})},{.482,AtWell},{.56,AtWell},{.65,Knob},{.70,[&]{FTransform K=Knob;K.AddToTranslation(FVector(-5.2,0,0));return K;}()},{.735,Knob},{.88,Fore()},{1.01,Fore()}};
            FTransform H=Keys[0].second;for(size_t i=1;i<std::size(Keys);i++)if(t<=Keys[i].first){H=Keys[i-1].second;H.BlendWith(Keys[i].second,float(Smooth(0,1,(t-Keys[i-1].first)/(Keys[i].first-Keys[i-1].first))));break;}
            D.Arms(Gun,H,t>.13&&t<.8?.8:1);D.Turn("neck_01",-7*Smooth(.05,.2,t)*(1-Smooth(.5,.7,t)),0,0);}};
        o["MM_Death_Front_01"]={1.5,false,[](Doll& D,double t){
            const double Kneel=Smooth(0,.38,t),Fall=Smooth(.28,.86,t);
            D.Shift(FVector(6*Fall,-4*Kneel-40*Fall,-46*Kneel-36*Fall));D.Turn("pelvis",12*Kneel+62*Fall,9*Fall,-6*Fall);D.Turn("spine_02",-14*Kneel*(1-Fall)+4*Fall,0,5*Fall);D.Turn("spine_04",-12*Kneel*(1-Fall)+6*Fall,8*Fall,0);D.Turn("neck_01",-24*Kneel*(1-Fall)-8*Fall,24*Fall,0);
            D.Leg(0,FVector(17+7*Fall,Lerp(6,38,Fall),Lerp(9,7,Fall)),Lerp(0,34,Fall),-14*Fall,FVector(.35,1,.6*Fall));D.Leg(1,FVector(-14-6*Fall,Lerp(-26,20,Fall),Lerp(14,8,Fall)),Lerp(-36,30,Fall),20*Fall,FVector(-.45,1,.9*Fall));
            const FVector C=D.At("spine_04");const FVector PR(-1,-.3,-.2),PL(1,-.3,-.2);const double g=Smooth(.18,.8,t);
            const FTransform Gun=D.Hold();FTransform HR=Carry::Right()*Gun,HL=Fore()*Gun;
            const FTransform LR(FQuat(FVector::UpVector,.6)*FQuat(FVector::RightVector,.5)*D.Bind[D.I("hand_r")].GetRotation(),FVector(C.X-50,C.Y+6,Lerp(60,7,Smooth(.3,.9,t)))),LL(FQuat(FVector::UpVector,-.9)*FQuat(FVector::RightVector,-.5)*D.Bind[D.I("hand_l")].GetRotation(),FVector(C.X+44,C.Y+30,Lerp(60,7,Smooth(.3,.9,t))));
            HR.BlendWith(LR,float(g));HL.BlendWith(LL,float(g));Carry::Limb(D.P,D.Sk,{D.I("upperarm_r"),D.I("lowerarm_r"),D.I("hand_r")},HR,&PR);Carry::Limb(D.P,D.Sk,{D.I("upperarm_l"),D.I("lowerarm_l"),D.I("hand_l")},HL,&PL);D.Fingers(1,Lerp(1,.35,g),.4);D.Fingers(0,Lerp(1,.35,g),Lerp(1,.35,g));}};
        return o;}();
    return All;
}
}
void Bench::Skeleton(FReferenceSkeleton& R){
    const auto& J=Own::joints();TArray<FTransform> W;
    for(auto& j:J){const FTransform T(FRotationMatrix::MakeFromXY(V(j.x),V(j.y)).ToQuat(),V(j.p));W.Add(T);R.B.Add({FName(std::wstring(j.name.begin(),j.name.end()).c_str()),j.up});R.P.Add(j.up<0?T:T.GetRelativeTransform(W[j.up]));}
}
void Bench::Learn(UAnimSequence* A,const std::string& Name){
    auto it=Takes().find(Name);if(it==Takes().end())return;const Take& T=it->second;const int N=std::max(2,int(T.Long*30)+1);
    A->Long_=float(T.Long);A->Frames_.resize(size_t(N));
    for(int k=0;k<N;k++){Doll D(A->S_->R);T.Make(D,double(k)/(N-1));A->Frames_[size_t(k)]=D.Local();}
    // Neighbouring frames must turn the short way.
    for(int k=1;k<N;k++)for(int i=0;i<A->Frames_[size_t(k)].Num();i++){FTransform& t=A->Frames_[size_t(k)][i];FQuat q=t.GetRotation();if((q|A->Frames_[size_t(k-1)][i].GetRotation())<0)t.SetRotation(FQuat(-q.X,-q.Y,-q.Z,-q.W));}
}

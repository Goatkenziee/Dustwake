#include "Nurse.h"
#include "Relay.h"
#include "Physic.h"
#include "Carry.h"
#include "Crew.h"
#include "Forged.h"
#include "Foundry.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"
using namespace Physic;

// ---------------------------------------------------------------------------------------- a hand on its way
namespace {
// One moment: where the thing in the hand is, where its front looks (away from the palm), and where its top is (the thumb).
struct FMoment{double T;FVector At,Front,Top;};
FTransform Lies(const FVector& Front,const FVector& Top,const FVector& At){return FTransform(FRotationMatrix::MakeFromXZ(Front.GetSafeNormal(),Top.GetSafeNormal()).ToQuat(),At);}
// Through all four without stopping. Two moments at the same place are a stop.
FVector Through(const FVector& A,const FVector& B,const FVector& C,const FVector& E,double Ta,double Tb,double Tc,double Te,double T){
    const double L=FMath::Max(1e-5,Tc-Tb),U=FMath::Clamp((T-Tb)/L,0.,1.),U2=U*U,U3=U2*U;
    FVector M=(C-A)*(L/FMath::Max(1e-5,Tc-Ta)),N=(E-B)*(L/FMath::Max(1e-5,Te-Tb));
    if(A.Equals(B,1e-3)||B.Equals(C,1e-3))M=FVector::ZeroVector;if(C.Equals(E,1e-3)||B.Equals(C,1e-3))N=FVector::ZeroVector;
    return B*(2*U3-3*U2+1)+M*(U3-2*U2+U)+C*(3*U2-2*U3)+N*(U3-U2);
}
FTransform Walk(const FMoment* S,int32 N,double T){
    int32 i=0;while(i<N-2&&T>S[i+1].T)i++;
    const auto &A=S[FMath::Max(0,i-1)],&B=S[i],&C=S[i+1],&E=S[FMath::Min(N-1,i+2)];
    // The turns go the same way, as quaternions on one side of the sphere: axis by axis a hand would flip over where front and top cross.
    FQuat Q[4]={Lies(A.Front,A.Top,A.At).GetRotation(),Lies(B.Front,B.Top,B.At).GetRotation(),Lies(C.Front,C.Top,C.At).GetRotation(),Lies(E.Front,E.Top,E.At).GetRotation()};
    for(int32 k:{0,2})if((Q[k].X*Q[1].X+Q[k].Y*Q[1].Y+Q[k].Z*Q[1].Z+Q[k].W*Q[1].W)<0)Q[k]=FQuat(-Q[k].X,-Q[k].Y,-Q[k].Z,-Q[k].W);
    if((Q[3].X*Q[2].X+Q[3].Y*Q[2].Y+Q[3].Z*Q[2].Z+Q[3].W*Q[2].W)<0)Q[3]=FQuat(-Q[3].X,-Q[3].Y,-Q[3].Z,-Q[3].W);
    const FVector V=Through(FVector(Q[0].X,Q[0].Y,Q[0].Z),FVector(Q[1].X,Q[1].Y,Q[1].Z),FVector(Q[2].X,Q[2].Y,Q[2].Z),FVector(Q[3].X,Q[3].Y,Q[3].Z),A.T,B.T,C.T,E.T,T),W=Through(FVector(Q[0].W,0,0),FVector(Q[1].W,0,0),FVector(Q[2].W,0,0),FVector(Q[3].W,0,0),A.T,B.T,C.T,E.T,T);
    return FTransform(FQuat(V.X,V.Y,V.Z,W.X).GetNormalized(),Through(A.At,B.At,C.At,E.At,A.T,B.T,C.T,E.T,T));
}
// The forearm that is being mended: a place on it, the way to the elbow, up, and away from whoever looks down on it.
struct FWound{
    FVector Wrist,Way,Up,Off;
    FWound(const FVector& Elbow,const FVector& W):Wrist(W),Way((Elbow-W).GetSafeNormal()){Up=(FVector::UpVector-Way*(Way|FVector::UpVector)).GetSafeNormal();Off=Way^Up;}
    FVector At(double Far) const{return Wrist+Way*Far;}                       // so far from the wrist
    FVector Out(double Turn) const{return Up*FMath::Cos(Turn)+Off*FMath::Sin(Turn);}      // 0 on top of it, a quarter turn is the far side
};
constexpr double Mid=-.61,Swing=1.22,FirstTurn=-1.75;                    // the hand cannot turn all the way round: it leans with the roll and comes back underneath
constexpr double ArmR=4.9,RollR=3.1;
double Place_(double Laid){return 9.2+1.9*Laid;}                                      // from the wrist to the middle of so many turns
double Wide(double Turn){return 10.4+.9*(1-FMath::Cos(Turn-Mid));}                    // the roll stays so far from the bone: far enough that one sees the cloth it pulls
FTransform Round(const FWound& W,double Turn,double Laid){return Lies(-W.Out(Mid+Swing*FMath::Sin(Turn-Mid)),W.Way,W.At(Place_(Laid))+W.Out(Turn)*Wide(Turn));}
double Pulse(double T,double At,double In,double Out_){return Carry::Ease(At-In,At,T)*(1-Carry::Ease(At,At+Out_,T));}
}
FNurse::FNurse(ARunner* R){}
FNurse::~FNurse(){}
bool FNurse::Slung() const{return Kind>=0&&Kind!=Cell&&!(Kind==Spray&&Someone);}
int32 FNurse::Thing() const{return Kind<0||Kind==Hands?0:Kind<=Field?1:Kind==Stim?2:Kind==Heart?5:Kind==Spray?3:4;}
bool FNurse::Seen() const{
    return Kind>=0&&Kind!=Hands&&Age>Grab-.02f&&T<(Kind==Cell?.66f:Kind==Stim?.885f:Kind<=Field?.96f:2.f);
}
float FNurse::Slack(bool LeftHand) const{
    if(Kind<0)return 1;
    if(!LeftHand)return Kind>=Hands?.94f:.30f;
    if(Kind==Hands)return .94f;
    const double In=Carry::Ease(.08,.21,Age),Put=Kind==Cell?Carry::Ease(.62,.72,T):Kind==Stim?Carry::Ease(.86,1.02,T):0;          // they close round it in the satchel
    return float(1-In*(1-Put));
}
int32 FNurse::Laid() const{
    if(Kind<0||Kind>Field)return 0;
    const auto W=Wind(Kind);const double Turn=(double(T)-W.From)/(W.To-W.From)*W.Turns;
    return FMath::Clamp(FMath::FloorToInt32(Turn+.38),0,W.Turns);                     // a turn counts as soon as its cloth lies on top, where one looks
}
// ---------------------------------------------------------------------------------------- the right hand: it holds still
FTransform FNurse::Right(bool Own) const{
    auto Wrist=[](const FVector& Fingers,const FVector& Back,const FVector& At){return FTransform(Carry::Open(false,Fingers.GetSafeNormal(),Back.GetSafeNormal()),At);};
    if(Kind>=Hands){
        // Flat on whoever lies there, with the weight behind it. At the end it pulls.
        const double In=Carry::Ease(.0,.07,T),Rise=Kind==Hands?Carry::Ease(.90,1,T):0,Push=Kind==Hands?FMath::Sin(Age*8.2)*(1-Rise):.25*FMath::Sin(Age*31);
        const FVector Down=Own?FVector(24,17,-46):FVector(12,24,-58),There=Own?FVector(37,6.5,-19.5):FVector(35,8,-47);
        return Wrist(FVector(.93,-.22,-.30),FVector(.28,.05,.95),FMath::Lerp(Down,There,In)+FVector(.5,0,-1)*Push*.9+FVector(-7,0,9)*Rise);
    }
    double In,Shake=0;FVector Jerk=FVector::ZeroVector;
    const double Up_=Carry::Ease(.14,.47,Age);
    if(Kind==Spray)In=Up_;
    else if(Kind==Stim){In=Up_*(1-.34*Carry::Ease(.80,1,T));Jerk=FVector(.7,.2,-1.3)*Pulse(T,Stuck+.022,.02,.12);}
    else{
        const auto W=Wind(Kind);In=Up_*(1-.34*Carry::Ease(.88,1,T));
        const double On=Carry::Ease(W.From,W.From+.05,T)*(1-Carry::Ease(W.To,W.To+.03,T)),Turn=FirstTurn+2*PI*W.Turns*(T-W.From)/(W.To-W.From);
        Jerk=FVector(.42*FMath::Sin(Turn),0,.36*FMath::Cos(Turn))*On+FVector(-1.1,-1.5,.9)*Pulse(T,W.To+.062,.018,.07);Shake=Carry::Ease(W.To+.03,W.To+.06,T)*(1-Carry::Ease(W.To+.09,W.To+.13,T));
    }
    const FVector Down=Own?FVector(24,20,-47):FVector(9,26,-60),There=Own?Kind==Stim?FVector(43,-9,-11.5):Kind==Spray?FVector(40.5,-6,-15.5):FVector(38.9,-8.3,-5.5):FVector(34,-4,-27);
    const FVector Fingers=FMath::Lerp(FVector(.55,-.25,-.80),Own?FVector(.42,-.88,.16):FVector(.80,-.58,.12),In),Back=FMath::Lerp(FVector(.45,.85,.05),Own?FVector(-.30,-.02,.95):FVector(-.12,.08,.98),In);
    return Wrist(Fingers,Back,FMath::Lerp(Down,There,In)+(Jerk+FVector(.12,.1,.1)*Shake*FMath::Sin(Age*74))*In);
}
// ---------------------------------------------------------------------------------------- the left hand: it does the work
FTransform FNurse::Hold(bool Own,const FVector& Elbow,const FVector& W_) const{
    const FWound W(Elbow,W_);auto By=[Own](const FVector& Mine,const FVector& Theirs){return Own?Mine:Theirs;};
    const FVector Bag=By(FVector(14,-15,-25),FVector(11,-19,-50)),BagFront(.10,.90,.38),BagTop(.72,-.42,.54);const double S1=Kind==Spray?1:Grab/Of(Kind>=Hands?int32(Spike):Kind).Takes;
    if(Kind<=Field){
        // Out of the satchel, the paper off with the teeth, round and round the arm, tight, and away.
        const auto G=Wind(Kind);const double Off=Torn(Kind),Span=G.To-G.From;const int32 N=G.Turns;auto Turn=[&](double U){return FirstTurn+2*PI*(U-G.From)/Span*N;};
        if(T>G.From&&T<G.To)return Round(W,Turn(T),First+(T-G.From)/Span*N);
        if(T<=G.From){
            const FVector Mouth=By(FVector(17.5,-3.5,-9.3),FVector(12,-3,-9.5));const auto A=Round(W,FirstTurn,First),B=Round(W,Turn(G.From+.03),First+.03/Span*N);
            const FMoment S[]={{0,Bag,BagFront,BagTop},{S1,Bag+FVector(-1,1,-2),BagFront,BagTop},{Off-.010,Mouth,FVector(.25,.93,-.25),FVector(-.75,.35,.50)},{Off+.026,Mouth+FVector(4.5,-6,-2.5),FVector(.55,.80,-.05),FVector(-.60,.62,.30)},
                {G.From,A.GetLocation(),A.GetUnitAxis(EAxis::X),A.GetUnitAxis(EAxis::Z)},{G.From+.03,B.GetLocation(),B.GetUnitAxis(EAxis::X),B.GetUnitAxis(EAxis::Z)}};
            return Walk(S,6,T);
        }
        const auto A=Round(W,Turn(G.To),First+N),B=Round(W,Turn(G.To-.03),First+N-.03/Span*N);const FVector From=A.GetLocation(),Tight=From-W.Off*9+W.Up*2-W.Way*4,X=A.GetUnitAxis(EAxis::X),Z=A.GetUnitAxis(EAxis::Z);
        const FMoment S[]={{G.To-.03,B.GetLocation(),B.GetUnitAxis(EAxis::X),B.GetUnitAxis(EAxis::Z)},{G.To,From,X,Z},{G.To+.045,From-W.Off*4+W.Up,X,Z},{G.To+.062,Tight,X,Z},{G.To+.10,Tight+W.Up*.4,X,Z},{1.02,FMath::Lerp(Tight,Bag,.62)+FVector(6,3,1),BagFront,BagTop},{1.12,Bag,BagFront,BagTop}};
        return Walk(S,7,T);
    }
    if(Kind==Stim){
        // The thumb goes down once: the cap jumps off and the glass lights up. Down a second time, in the arm.
        auto Fist=[](const FVector& Top,const FVector& Ahead){return Top^Ahead;};const FVector Out=FVector(-.25,-.30,.92).GetSafeNormal(),Ahead(.74,.62,.26),Front=Fist(Out,Ahead);
        const FVector Ready=By(FVector(33,-7.5,-6.5),FVector(30,-8,-24)),Top_(-.10,-.30,.95),Show=Fist(Top_,FVector(.80,.58,.08));const double Slant=FMath::Sqrt(FMath::Max(.25,1-FMath::Square(Out|W.Way)));const FVector In=W.At(17)+Out*(ArmR/Slant+9.7);
        const FMoment S[]={{0,Bag,BagFront,BagTop},{S1,Bag+FVector(-1,1,-1),BagFront,BagTop},{Uncapped-.04,Ready,Show,Top_},{Uncapped+.06,Ready+FVector(-1,0,1.2),Show,Top_},
            {.575,In+Out*5+FVector(-1.5,-1,0),Front,Out},{Stuck-.030,In+Out*8.5+FVector(-1,0,0),Front,Out},{Stuck,In,Front,Out},{.82,In-Out*.4,Front,Out},{.90,In+Out*7+FVector(-1,-5,0),Front,Out+FVector(0,-.35,0)},{1.02,In+Out*4+FVector(3,-17,-3),FVector(-.2,.9,.3),FVector(.35,-.75,.55)},{1.1,In+Out*4+FVector(3,-17,-3),FVector(-.2,.9,.3),FVector(.35,-.75,.55)}};
        return Walk(S,11,T);
    }
    if(Kind==Cell){
        // Up into the light once, to see that the glass is whole. Then under the coat.
        const FVector Look=By(FVector(31,-6.5,-9.3),FVector(31,-7,-30)),Chest=By(FVector(17,-1.5,-20),FVector(17,-2,-35));
        const FMoment S[]={{0,Bag,BagFront,BagTop},{S1,Bag+FVector(-1,1,-1),BagFront,BagTop},{.27,Look+FVector(0,-1.5,-1.5),FVector(-.62,.78,.05),FVector(.10,.12,.98)},{.44,Look+FVector(-1,1,.5),FVector(-.86,.50,.05),FVector(.12,.20,.97)},
            {.555,Chest+FVector(3.5,-.5,1),FVector(-.55,.60,.58),FVector(-.62,.10,.77)},{.60,Chest+FVector(-2.5,0,-1),FVector(-.55,.60,.58),FVector(-.66,.10,.74)},{.72,Chest+FVector(-2.8,0,-1.2),FVector(-.55,.60,.58),FVector(-.66,.10,.74)},{1.02,FMath::Lerp(Chest,Bag,.45),FVector(-.2,.85,.5),FVector(.1,.05,.95)},{1.1,Bag,BagFront,BagTop}};
        return Walk(S,9,T);
    }
    if(Kind==Spray){
        const double In=Carry::Ease(Grab,.42,Age),Rattle=Carry::Ease(.33,.40,Age)*(1-Carry::Ease(.53,.63,Age)),Go=Carry::Ease(.52,.74,Age);
        const FVector Ready_=By(FVector(30,-7,-7),FVector(27,-9,-27));FVector To,Front,Top;
        if(Someone){To=By(FVector(37,-5,-9),FVector(40,-6,-20))+FVector(0,1.6,1.1)*FMath::Sin(Age*4.4);Front=FVector(1,.10+.10*FMath::Sin(Age*4.4),-.06);Top=FVector(.05,.05,1);}
        else{                                              // from the left and above, up and down the arm: one sees the mist and what it does
            const FVector Out=FVector(-.10,-.72,.68).GetSafeNormal();const double Way=5.5*FMath::Sin((Age-.7)*4.4);To=W.At(14+Way)+Out*(ArmR+12);Front=-Out+W.Way*(.10*FMath::Cos((Age-.7)*4.4));Top=FVector(0,.68,.72);
        }
        const FVector Shaking=FVector(.25,.1,1)*(3.1*FMath::Sin(Age*37)*Rattle);
        return Lies(FMath::Lerp(FMath::Lerp(BagFront,FVector(.55,.80,.0),In),Front,Go),FMath::Lerp(FMath::Lerp(BagTop,FVector(.12,-.10,.98),In),Top,Go),FMath::Lerp(FMath::Lerp(Bag,Ready_,In),To,Go)+Shaking);
    }
    // A spike for somebody else's heart: up, while the coil fills, and down with everything one has.
    const FVector Up_=By(FVector(33,-5,-6),FVector(30,-8,-26)),Heart_=By(FVector(37,1.5,-11.5),FVector(35,2,-37));const FVector Front(.05,.95,.12),Top(-.22,-.12,.97);const FVector Tremble=FVector(.16,.12,.1)*(FMath::Sin(Age*61)*Carry::Ease(.3,.88,T));
    const FMoment S[]={{0,Bag,BagFront,BagTop},{S1,Bag+FVector(-1,1,-1),BagFront,BagTop},{.36,Up_+FVector(0,0,1),Front,Top},{.90,Up_+FVector(-1.5,-.5,3),Front,Top},{.985,Heart_,Front,FVector(-.10,-.05,.99)},{1.01,Heart_,Front,FVector(-.10,-.05,.99)}};
    auto P=Walk(S,6,T);P.AddToTranslation(Tremble);return P;
}
FTransform FNurse::Left(bool Own,const FVector& Elbow,const FVector& Wrist) const{
    if(Kind==Hands){
        // Over the other one, and both of them lean on it.
        const double In=Carry::Ease(.0,.07,T),Rise=Carry::Ease(.90,1,T),Push=FMath::Sin(Age*8.2-.25)*(1-Rise);
        const FVector Down=Own?FVector(22,-17,-46):FVector(12,-24,-58),There=Own?FVector(36,-1.5,-16.5):FVector(34,-1,-44.5);
        return FTransform(Carry::Open(true,FVector(.90,.40,-.20).GetSafeNormal(),FVector(.22,-.10,.97).GetSafeNormal()),FMath::Lerp(Down,There,In)+FVector(.5,0,-1)*Push*.9+FVector(-7,0,9)*Rise);
    }
    // The hand goes with the thing, not the thing with the hand.
    const int32 Which=Kind==Hands?0:Thing();
    return Carry::OnThing(Which).Wrist()*Hold(Own,Elbow,Wrist);
}
// ---------------------------------------------------------------------------------------- the clock
void FNurse::Tick(ARunner& R,float D){
    const int32 Was=Kind;
    if(R.Tending&&R.Active&&R.Fading<=0){
        Kind=R.Tending-1;Age=R.TendAge;T=Kind==Spray?FMath::Min(1.f,Age/Of(Spray).Takes):FMath::Clamp(Age/Of(Kind).Takes,0.f,1.f);
        if(Kind==Spray)Someone=R.InFront()!=nullptr;
    }else if(R.Recovery>0&&R.Active&&R.Fading<=0){
        Kind=R.Rescue==2?Heart:Hands;Age+=D;T=FMath::Clamp(R.Recovery,0.f,1.f);
    }else if(R.Feel.Tend<.02f||R.Fading>0)Kind=-1;                                  // the last movement stays until the hands are back at the gun
    Fly(D);if(Kind!=Was){Lit=false;Gone=Bare=false;Puff=0;if(Kind>=Hands)Age=0;if(Kind>=0&&Kind<=Field){First=Kind==Field?0:1;Before=Turns;Turns=0;}}
    if(Kind>=0&&Kind<=Field)Turns=FMath::Max(Turns,Laid());
    // What stays on for the rest of the raid. Whoever was bandaged before one looked has two turns of it.
    Worn=R.Active?R.Bands:0;if(Kind<0)Turns=Worn?FMath::Max(2,Turns):0;
    if(Kind<0&&Kit[0].Main.IsValid())Hide(false);
    if(Kind<0&&Kit[1].Main.IsValid())Hide(true);
    if(Kind==Cell&&T>.60f&&!Lit){
        Lit=true;const FVector At=R.Mine()?R.ViewOrigin()+R.GetControlRotation().RotateVector(FVector(17,0,-24)):R.GetActorLocation()+R.GetActorForwardVector()*24+FVector(0,0,22);
        for(TActorIterator<ADistrict> I(R.GetWorld());I;++I){I->LightAt(At,DW::C(0x58C8FF),21000,230,.34f);break;}
    }
    if(Kind==Spray&&R.Tending&&Age>Mist&&(Puff+=D)>.04f){
        Puff=0;const bool Own=Kit[1].Main.IsValid()&&Kit[1].Main->IsVisible();
        if(auto* Can=Kit[Own?1:0].Main.Get()){
            const FTransform X=Can->GetComponentTransform();FVector A=X.TransformPosition(FVector(1.4,0,7.3)),B=X.TransformPosition(FVector(17,0,6.6));if(Own){A=R.Seen(A);B=R.Seen(B);}
            for(TActorIterator<ADistrict> I(R.GetWorld());I;++I){I->Emit(A,B,15,0);break;}
        }
    }
}
// ---------------------------------------------------------------------------------------- the things
namespace {
const TCHAR* Called(int32 K){return K<=Field?TEXT("Roll"):K==Stim?TEXT("Stim"):K==Spray?TEXT("Can"):K==Cell?TEXT("Cell"):TEXT("Spike");}
UStaticMesh* Of_(const TCHAR* Name){return Forged::Piece(TEXT("Meds"),Name);}
UStaticMeshComponent* Loose(ARunner& R,bool Near){
    auto* M=Crew::Hang(Near?R.GetRootComponent():static_cast<USceneComponent*>(R.GetMesh()),nullptr,FTransform::Identity,Near?FName(NAME_None):FName(TEXT("hand_l")));
    if(Near){M->SetAbsolute(true,true,true);M->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);M->SetCastShadow(false);}else M->SetCullDistance(3400);
    M->SetVisibility(false);return M;
}
// A plain stand-in for as long as the workshop's things have not been brought into the project: a cylinder of the right size.
FTransform Dress(UStaticMeshComponent* M,int32 K){
    if(auto* Fine=Of_(Called(K))){
        M->SetStaticMesh(Fine);
        if(auto* Skin=Forged::Skin(M)){Skin->SetVectorParameterValue(TEXT("Core"),K==Cell?FLinearColor(.10f,.52f,1.f):FLinearColor(1.f,.045f,.03f));Skin->SetScalarParameterValue(TEXT("Power"),K==Cell?1.6f:.9f);}
        return FTransform::Identity;
    }
    M->SetStaticMesh(DW::Shape(K==Cell?0:1));M->SetMaterial(0,DW::Surface(M,K==Cell?0x4FB8E8:K<=Field?0x151416:K==Stim?0x8E1E16:0x2A2C26,K==Cell?1:3));
    return FTransform(FQuat::Identity,FVector::ZeroVector,K==Cell?FVector(.026,.09,.13):K<=Field?FVector(.062,.062,.06):K==Spray?FVector(.052,.052,.14):FVector(.025,.025,.17));
}
}
// What has been used up goes over the shoulder. It flies in the real world, whichever pair of hands threw it.
void FNurse::Throw(ARunner& R,const FTransform& From,bool Own,bool Cap){
    auto& F=Flung[Cap];auto* M=F.Mesh.Get();if(!M){M=Crew::Hang(R.GetRootComponent(),nullptr,FTransform::Identity,NAME_None);M->SetAbsolute(true,true,true);F.Mesh=M;}
    FVector Size(1);if(!Cap)Size=Dress(M,Stim).GetScale3D();else if(auto* Fine=Of_(TEXT("Cap")))M->SetStaticMesh(Fine);else return;
    if(auto* Skin=Forged::Skin(M))Skin->SetScalarParameterValue(TEXT("Power"),0);
    M->SetRelativeScale3D(Size);M->SetWorldLocationAndRotation(Own?R.Seen(From.GetLocation()):From.GetLocation(),From.GetRotation());M->SetVisibility(true);
    F.Course=FRotator(0,R.GetControlRotation().Yaw,0).RotateVector(Cap?FVector(150,75,60):FVector(35,-235,95))+R.GetVelocity();F.Aloft=0;
}
void FNurse::Fly(float D){
    for(auto& F:Flung){
        auto* M=F.Mesh.Get();if(!M||!M->IsVisible())continue;
        if((F.Aloft+=D)>.95f){M->SetVisibility(false);continue;}
        F.Course.Z-=980*D;const FQuat Spin(FVector(.2,.9,.4).GetSafeNormal(),D*17);M->SetWorldLocationAndRotation(M->GetComponentLocation()+F.Course*D,(Spin*M->GetComponentQuat()).GetNormalized());
    }
}
void FNurse::Make(ARunner& R,bool Near){
    auto& K=Kit[Near?1:0];if(K.Main.IsValid())return;
    K.Main=Loose(R,Near);K.Cap=Loose(R,Near);K.Tail=Loose(R,Near);K.Tail->SetAbsolute(true,true,true);
    if(auto* Cap=Of_(TEXT("Cap")))K.Cap->SetStaticMesh(Cap);
    if(auto* Tail=Of_(TEXT("Tail")))K.Tail->SetStaticMesh(Tail);else{K.Tail->SetStaticMesh(DW::Shape(0));K.Tail->SetMaterial(0,DW::Surface(K.Tail.Get(),0x151416,3));}
}
void FNurse::Hide(bool Near){auto& K=Kit[Near?1:0];for(auto* M:{K.Main.Get(),K.Cap.Get(),K.Tail.Get()})if(M)M->SetVisibility(false);if(Near)for(auto& W:Wrap)if(auto* M=W.Get())M->SetVisibility(false);}
void FNurse::Place(ARunner& R,bool Near,const FTransform& Hand,const FTransform& Fore,const FTransform& End){
    if(!Near){
        // Bandages others see: right forearm, left upper arm, both thighs. The right upper arm is kept free, it says which crew this is. Sizes measured on the clothes.
        static const struct{const TCHAR* Bone;FVector At,Size;}Sits[Bands]={{TEXT("lowerarm_r"),FVector(-12.5,1,.9),FVector(1)},{TEXT("upperarm_l"),FVector(20,.2,-3.5),FVector(1.05,1.26,1.62)},{TEXT("thigh_l"),FVector(30,0,-2.8),FVector(1.35,1.68,1.6)},{TEXT("thigh_r"),FVector(-30,0,2.8),FVector(1.35,1.68,1.6)}};
        const int32 Now=R.GetMesh()->IsVisible()?FMath::Min(Worn,Bands):0;
        for(int32 i=0;i<Bands;i++){
            if(i<Now&&!Band[i].IsValid())if(auto* Mesh=Of_(TEXT("Band"))){Band[i]=Crew::Hang(R.GetMesh(),Mesh,FTransform(FQuat::Identity,Sits[i].At,Sits[i].Size),FName(Sits[i].Bone));Band[i]->SetCullDistance(5200);}
            if(auto* M=Band[i].Get())if(M->IsVisible()!=(i<Now))M->SetVisibility(i<Now);
        }
    }else{
        // One's own forearm: the cloth is there as far as it has been wound.
        const bool Anew=Kind>=0&&Kind<=Field;const int32 Now=!R.Arms||!R.Arms->IsVisible()?0:Anew?(Age>.21f?Turns:Before):Worn?FMath::Max(2,Turns):0,From=Now>=Wraps?0:1;      // the old one is off before the arm comes back into the picture
        for(int32 i=0;i<Wraps;i++){
            const bool On=i>=From&&i<From+Now;
            if(On&&!Wrap[i].IsValid()&&R.Arms)if(auto* Mesh=Forged::Body(TEXT("Meds"),*FString::Printf(TEXT("Wrap%d"),i))){
                auto* M=NewObject<UPoseableMeshComponent>(&R);M->SetupAttachment(R.GetRootComponent());M->SetAbsolute(true,true,true);M->SetSkinnedAssetAndUpdate(Mesh);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetGenerateOverlapEvents(false);
                M->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);M->SetCastShadow(false);M->SetForcedLOD(1);M->SetBoundsScale(3.f);M->RegisterComponent();Wrap[i]=M;
            }
            auto* M=Wrap[i].Get();if(!M)continue;
            if(M->IsVisible()!=On)M->SetVisibility(On);
            if(On&&M->BoneSpaceTransforms.Num()==R.Arms->BoneSpaceTransforms.Num()){M->BoneSpaceTransforms=R.Arms->BoneSpaceTransforms;M->SetWorldTransform(R.Arms->GetComponentTransform());M->RefreshBoneTransforms(nullptr);}
        }
    }
    if(Kind<0)return;
    if(!Near&&R.Mine()&&!R.GetMesh()->IsVisible()){if(Kit[0].Main.IsValid())Hide(false);return;}
    Make(R,Near);auto& K=Kit[Near?1:0];const bool On=Seen();
    if(K.Is!=Kind){K.Is=Kind;const FTransform Fit=Kind==Hands?FTransform::Identity:Dress(K.Main.Get(),Kind);K.Main->SetRelativeScale3D(Fit.GetScale3D());}
    if(Kind==Stim&&T>=.885f&&!Gone&&R.Tending){Gone=true;Throw(R,K.Main->GetComponentTransform(),Near,false);}
    if(Kind==Stim&&T>=Uncapped&&!Bare&&R.Tending){Bare=true;Throw(R,K.Main->GetComponentTransform(),Near,true);}
    K.Main->SetVisibility(On);
    const int32 Which=Kind==Hands?0:Thing();const FTransform In=Carry::OnThing(Which).Wrist().Inverse();const FVector Size=K.Main->GetRelativeScale3D();
    // The roll gets thinner with every turn, and turns as it gives its cloth away.
    const bool Cloth=Kind<=Field;const auto G=Cloth?Wind(Kind):FWind{0,1,1};const double Part=Cloth?FMath::Clamp((T-G.From)/(G.To-G.From),0.f,1.f):0.;
    FTransform Lies_=FTransform(Cloth?FQuat(FVector::UpVector,-Part*G.Turns*2*PI*1.5):FQuat::Identity,FVector::ZeroVector,Size)*In;
    const FTransform There=Lies_*Hand;
    if(Near)K.Main->SetWorldTransform(There);else K.Main->SetRelativeTransform(Lies_);
    if(auto* M=On?Forged::Skin(K.Main.Get()):nullptr)M->SetScalarParameterValue(TEXT("Power"),Kind==Stim?1.1f*float(1-Carry::Ease(Stuck+.02,Stuck+.17,T)):Kind==Cell?1.7f+.5f*FMath::Sin(Age*23):Kind==Heart?.25f+3.2f*T*T:.9f);
    const bool Capped=Kind==Stim&&On&&T<Uncapped&&K.Cap->GetStaticMesh();K.Cap->SetVisibility(Capped);if(Capped){if(Near)K.Cap->SetWorldTransform(In*Hand);else K.Cap->SetRelativeTransform(In);}
    // The stretched piece between the arm and the roll. It leaves the arm where the last turn ends and runs under the roll.
    const bool Pulled=Cloth&&On&&T>G.From+.015f&&T<G.To+.10f;K.Tail->SetVisibility(Pulled);
    if(Pulled){
        const FVector Roll=There.GetLocation(),W=End.GetLocation(),Way=(Fore.GetLocation()-W).GetSafeNormal();const double Far=(Roll-W)|Way;const FVector C=W+Way*Far,Out=Roll-C;const double L=FMath::Max(ArmR+RollR+.2,Out.Length());
        const FVector U=Out.GetSafeNormal(),S=(U^Way).GetSafeNormal();const double Beta=FMath::Acos(FMath::Clamp((ArmR+RollR)/L,0.,1.));
        // Behind the roll, seen in the way it goes round.
        const FVector Normal=(U*FMath::Cos(Beta)+S*FMath::Sin(Beta)).GetSafeNormal(),A=C+Normal*(ArmR+.3),B=Roll-Normal*(RollR*(1-.16*Part));const FVector Run=B-A;const double Long=FMath::Max(.5,Run.Length());
        K.Tail->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXZ(Run/Long,Normal).ToQuat(),K.Tail->GetStaticMesh()==Of_(TEXT("Tail"))?A:(A+B)*.5,K.Tail->GetStaticMesh()==Of_(TEXT("Tail"))?FVector(Long*.1,1,1):FVector(Long*.01,.046,.0012)));
    }
}

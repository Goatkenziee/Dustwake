#include "Works.h"
#include "Relay.h"
#include "Arsenal.h"
#include "Carry.h"
#include "Crew.h"
#include "Weight.h"

namespace {
FGunWorks::EMove MoveOf(const FString& Name){
    if(Name==TEXT("Trigger"))return FGunWorks::Trigger;
    if(Name==TEXT("Selector"))return FGunWorks::Selector;
    if(Name==TEXT("Witness"))return FGunWorks::Level;
    if(Name==TEXT("Vents"))return FGunWorks::Vents;
    if(Name==TEXT("Pump"))return FGunWorks::Pump;
    if(Name==TEXT("Spine"))return FGunWorks::Spine;
    if(Name==TEXT("Wheel"))return FGunWorks::Wheel;
    if(Name==TEXT("Pinion"))return FGunWorks::Train;
    if(Name==TEXT("Takeup"))return FGunWorks::Lift;
    if(Name==TEXT("Hammer"))return FGunWorks::Hammer;
    if(Name==TEXT("Iris"))return FGunWorks::Leaf;
    if(Name==TEXT("Focus"))return FGunWorks::Dial;
    if(Name==TEXT("Lamp"))return FGunWorks::Lens;
    if(Name==TEXT("Lever"))return FGunWorks::Lever;
    if(Name==TEXT("Signal"))return FGunWorks::Arm;
    if(Name==TEXT("Needle"))return FGunWorks::Needle;
    if(Name.StartsWith(TEXT("Tube")))return FGunWorks::Pipe;
    return FGunWorks::Still;
}
// Out and back inside one beat: 0 closed, 1 all the way open.
double Beat(double T,double Go,double Open,double Come,double Shut){return Carry::Ease(Go,Open,T)*(1-Carry::Ease(Come,Shut,T));}
constexpr double Reach=5.8;                                    // the travel of a bolt, centimetres
}
// Another gun, or the first one. Parts it does not have are put away and used again by the next.
void FGunWorks::Dress(ARunner& R,int32 v,int32 Gun){
    FView& V=View[v];
    V.Set=Has(Gun)?Forged::Of(Arsenal::Set(Gun)):nullptr;
    V.Column=V.Iron=nullptr;
    int32 Next=0;
    if(V.Set){
        USceneComponent* Base=v?R.ViewGear.Get():R.Held.Get();
        for(int32 i=0;i<V.Set->Num;i++){
            const Forged::FPart& P=V.Set->Parts[i];
            const FString Name(P.Name);
            if(Name==TEXT("Body")||Name==TEXT("Mag")||Name==TEXT("Bolt"))continue;
            auto* Mesh=Forged::Piece(V.Set->Name,P.Name);
            if(!Mesh)continue;
            if(!V.Rest.IsValidIndex(Next)){
                FHung New;New.Part=Crew::Hang(Base,nullptr);
                if(v){New.Part->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);New.Part->SetCastShadow(false);New.Part->SetForcedLodModel(1);}
                else New.Part->SetCullDistance(2600);
                New.Part->SetVisibility(Base->IsVisible());
                V.Rest.Add(New);
            }
            FHung& H=V.Rest[Next++];
            H.Part->EmptyOverrideMaterials();H.Part->SetStaticMesh(Mesh);H.Part->SetHiddenInGame(false);
            H.Of=&P;H.Move=MoveOf(Name);if(H.Move==Wheel&&V.Set->Find(TEXT("Pinion")))H.Move=Train;      // geared to something: it goes by teeth
            H.Part->SetRelativeTransform(FTransform(P.Turn,P.At));
            if(H.Move==Level){
                V.Column=Forged::Skin(H.Part);
                if(V.Column)V.Column->SetVectorParameterValue(TEXT("Core"),V.Set->Flame);
            }
            if(H.Move==Lens||H.Move==Pipe)if(auto* M=Forged::Skin(H.Part))M->SetVectorParameterValue(TEXT("Core"),V.Set->Flame);
        }
        V.Iron=Forged::Skin(R.Shell[v]);
        if(V.Iron)V.Iron->SetVectorParameterValue(TEXT("Core"),V.Set->Flame);
    }
    for(int32 i=Next;i<V.Rest.Num();i++){V.Rest[i].Part->SetHiddenInGame(true);V.Rest[i].Of=nullptr;}
    Pull=0;Since=9;Heat=0;Flash=0;Dry=false;Clear=ClearRate=0;Was=R.Feel.Blowback;Spin=SpinRate=0;Shots=0;
}
void FGunWorks::Tick(ARunner& R,float D){
    Since+=D;
    if(R.Feel.Blowback>Was+.0001f){
        const bool Heavy=R.GunId()==Arsenal::Hammer;
        Since=0;Flash=1;Shots++;SpinRate=Heavy?FMath::Lerp(SpinRate,900.f,.16f):FMath::Lerp(SpinRate,46.f/FMath::Max(.03f,R.FireGap()),.42f);      // 46 degrees with every stitch. The flywheel comes up slowly
        Heat=FMath::Min(1.f,Heat+(R.Prism()?.20f:R.Kit==4?.045f:R.Tool==3||R.Kit==1?.016f:R.Kit==2?.13f:R.Tool==0?.030f:.09f));
    }
    Was=R.Feel.Blowback;
    Spin=FMath::Fmod(Spin+SpinRate*D,360.f);SpinRate*=FMath::Exp(-D*(R.GunId()==Arsenal::Hammer?.42f:Since>.12f?1.55f:.3f));if(SpinRate<4)SpinRate=0;
    Heat*=FMath::Exp(-D*(Since>.5f?.21f:.05f));if(R.GunId()==Arsenal::Hammer)Heat=FMath::Max(Heat*.5f,R.Boil);
    // Green means go. The arm drops when the lever is home and a round lies behind it, and swings a little before it hangs still.
    if(R.GunId()==Arsenal::Box){
        const float Go=R.Reload>0?(R.LoadPhase()>.83f?1.f:0.f):R.Magazine>0&&Since>Arsenal::Lever.Upped?1.f:0.f;
        for(float Rest_=FMath::Min(D,.1f);Rest_>0;Rest_-=1/120.f){const float H=FMath::Min(Rest_,1/120.f);ClearRate+=((Go-Clear)*(Go>0?520.f:1500.f)-ClearRate*(Go>0?15.f:40.f))*H;Clear=FMath::Clamp(Clear+ClearRate*H,-.08f,1.25f);}
    }
    Flash*=FMath::Exp(-D*9.f);
    if(R.Reload>0||R.Magazine>0)Dry=false;
    else if(Since<.2f)Dry=R.Kit!=2&&R.Tool!=1&&R.Tool!=2;      // pump, bolt action and copper gun do not stay open
    // The finger lies along the guard and only goes to the trigger when it means it.
    auto* PC=Cast<ARelayPilot>(R.Controller);
    const bool Squeeze=R.Active&&R.Reload<=0&&(Since<.11f||R.Squeezed||(PC&&R.Mine()&&PC->WasFiring&&!R.Prism()));
    Pull=FMath::Lerp(Pull,Squeeze?1.f:R.Zoom||R.Aiming?.30f:.08f,1.f-FMath::Exp(-D*(Squeeze?48.f:20.f)));
    Safe=FMath::Lerp(Safe,R.RunBlend>.5f?1.f:0.f,1.f-FMath::Exp(-D*9.f));
    // What stands in the glass sinks with every round, and swings a little when the gun is moved.
    const float T=R.LoadPhase();
    const float Want=R.Reload>0?(T<.17f?FMath::Clamp(float(R.Magazine)/FMath::Max(1,R.MagSize()),0.f,1.f):T<.49f?0.f:1.f):FMath::Clamp(float(R.Magazine)/FMath::Max(1,R.MagSize()),0.f,1.f);
    const float Step=FMath::Min(D,.033f);
    FillRate+=((Want-Fill)*150.f-FillRate*15.f)*Step+(R.Swings?float(R.Swings->Rate.X*.030-R.Swings->Speed.X*.014)*Step:0.f);
    Fill=FMath::Clamp(Fill+FillRate*Step,0.f,1.04f);
}
double FGunWorks::Slide(const ARunner& R) const{
    const double T=R.LoadPhase();
    const double Load=R.Reload>0?Beat(T,.655,.705,.710,.742):0;
    if(!R.Kit&&R.Tool==2)return FMath::Max(Beat(Since,Arsenal::Bolt.Back,Arsenal::Bolt.Backed,Arsenal::Bolt.Home,Arsenal::Bolt.Homed),Load)*7.4;
    if(!R.Kit&&R.Tool==1)return FMath::Max(Beat(Since,0,.022,.030,.075)*.55,Load)*Reach;
    if(R.GunId()==Arsenal::Box)return Levered(R)*Reach;         // the wire over the wheel draws it
    if(R.Prism())return Load*Reach;                             // nothing in it goes back and forth. The knob turns the current off while the fuses are changed
    const double Gap=!R.Kit&&R.Tool==0?.058:R.FireGap(),Open=FMath::Min(.026,Gap*.40),Shut=FMath::Min(.080,Gap*.96);
    double Back=Beat(Since,0,Open,Open+.004,Shut)*.80;
    if(Dry)Back=FMath::Max(Back,.80*Carry::Ease(0,.02,Since));
    if(R.Reload>0&&R.Magazine<=0&&R.Kit!=2)Back=FMath::Max(Back,.80*(1-Carry::Ease(.710,.735,T)));
    return FMath::Max(Back,Load)*Reach;
}
double FGunWorks::Drum(const ARunner& R) const{
    // The number on its left side says what is left. It moves on while the slide comes home, and a fresh drum begins at six.
    if(R.Reload>0&&R.LoadPhase()>.2f)return 0;
    const int32 Gone=FMath::Max(0,R.MagSize()-R.Magazine);
    return -60.*(Gone-(Gone&&Since<.3f?1-Carry::Ease(.055,.165,Since):0.));
}
double FGunWorks::Turned(const ARunner& R) const{
    if(R.Kit||R.Tool!=2)return 0;
    const double T=R.LoadPhase();
    return FMath::Max(Beat(Since,Arsenal::Bolt.Up,Arsenal::Bolt.Upped,Arsenal::Bolt.Down,Arsenal::Bolt.Downed),R.Reload>0?Beat(T,.635,.660,.742,.775):0.);
}
double FGunWorks::Pumped(const ARunner& R) const{
    if(R.Kit||R.Tool!=1)return 0;
    const double T=R.LoadPhase();
    const Forged::FPart* P=View[0].Set?View[0].Set->Find(TEXT("Pump")):nullptr;      // as far as the slide of this gun really goes
    return (P?P->Travel:7.)*FMath::Max(Beat(Since,Arsenal::Pump.Back,Arsenal::Pump.Backed,Arsenal::Pump.Home,Arsenal::Pump.Homed),R.Reload>0?Beat(T,.655,.705,.712,.765):0.);
}
double FGunWorks::Levered(const ARunner& R) const{
    if(R.GunId()!=Arsenal::Box)return 0;
    constexpr auto L=Arsenal::Lever;const double T=R.LoadPhase();
    return R.Reload>0?Beat(T,.680,.742,.765,.815):Beat(Since,L.Down,L.Downed,L.Up,L.Upped);
}
FTransform FGunWorks::Pulled(const ARunner& R,const FTransform& Hand) const{
    const double A=Levered(R);const Forged::FPart* P=A>.001&&View[0].Set?View[0].Set->Find(TEXT("Lever")):nullptr;if(!P)return Hand;
    // The handle goes down in an arc. The palm goes with it, the wrist follows most of the way.
    const FVector Axis=P->Turn.RotateVector(P->Axis);const double Far=FMath::DegreesToRadians(P->Angle*A);
    return FTransform(FQuat(Axis,Far*.72)*Hand.GetRotation(),P->At+FQuat(Axis,Far).RotateVector(Hand.GetLocation()-P->At));
}
double FGunWorks::Bolting(const ARunner& R) const{
    if(R.Kit||R.Tool!=2||!View[0].Set||!View[0].Set->Find(TEXT("Bolt")))return 0;
    return FMath::Max(Beat(Since,Arsenal::Bolt.Up-.12f,Arsenal::Bolt.Up,Arsenal::Bolt.Downed,Arsenal::Bolt.Downed+.15f),R.Reload>0?Beat(R.LoadPhase(),.560,.635,.775,.860):0.);
}
FTransform FGunWorks::Palm(const ARunner& R) const{
    const FTransform Round=Carry::OnGrip().Wrist();
    const double Up=Turned(R),W=Bolting(R);
    const Forged::FSet* Set=View[0].Set;
    const Forged::FPart* P=W>.001?Set->Find(TEXT("Bolt")):nullptr;
    if(!P)return Round;
    // The palm sits in the origin of the gun. It closes over the ball of the handle and goes where the handle goes.
    const FQuat Lift(FVector::ForwardVector,FMath::DegreesToRadians(P->Angle*Up));
    const FVector Ball=P->At+Lift.RotateVector(Set->Knob-P->At)+P->Axis*Slide(R);
    const FTransform There=Round*FTransform(FQuat(FVector::ForwardVector,FMath::DegreesToRadians(-38-24*Up)),Ball+FVector(-1.2,.8,.4));
    FTransform Out=Round;Out.BlendWith(There,W);
    Out.AddToTranslation(FVector(-1.5,2.2,1.1)*4*W*(1-W));       // round the stock, not through it
    return Out;
}
void FGunWorks::Place(ARunner& R,int32 v){
    FView& V=View[v];
    if(!V.Set||!R.MagPart[v]||!R.KnobPart[v])return;
    const float T=R.LoadPhase();
    // Magazine: down out of the well first, then with the hand that took it.
    if(const auto* P=V.Set->Find(TEXT("Mag"))){
        FTransform Mag(P->Turn,P->At);
        const double Out=R.Reload>0?Carry::Ease(.150,.185,T)*(1-Carry::Ease(.455,.480,T)):0.;
        if(Out>0)Mag.BlendWith(Carry::OnMagazine(R.GunId()).Wrist().Inverse()*R.Feel.Left,Out);
        // The palm that makes sure of it.
        if(R.Reload>0)Mag.AddToTranslation(FVector(0,0,.35)*Beat(T,.520,.535,.540,.580)*-1);
        if(R.GunId()==9)Mag=FTransform(FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Drum(R))),Arsenal::Axle)*FTransform(-Arsenal::Axle)*Mag;      // about its own axis
        R.MagPart[v]->SetRelativeTransform(Mag);
    }
    if(const auto* P=V.Set->Find(TEXT("Bolt"))){
        const FQuat Up(FVector::ForwardVector,FMath::DegreesToRadians(P->Angle*Turned(R)));
        R.KnobPart[v]->SetRelativeTransform(FTransform(P->Turn*Up,P->At+P->Axis*Slide(R)*(R.Tool==2&&!R.Kit?1:P->Travel/Reach)));
    }
    const float Beating=R.Timmy()&&R.AnimalStage()==3?.80f+.20f*FMath::Sin(9.f*R.GetWorld()->GetTimeSeconds()):1.f;
    for(FHung& H:V.Rest){
        if(!H.Of)continue;
        const Forged::FPart& P=*H.Of;
        switch(H.Move){
        case Trigger:H.Part->SetRelativeRotation(P.Turn*FQuat(P.Axis,FMath::DegreesToRadians(P.Angle*Pull)));break;
        case Selector:H.Part->SetRelativeRotation(P.Turn*FQuat(P.Axis,FMath::DegreesToRadians(-P.Angle*Safe)));break;
        case Level:H.Part->SetRelativeScale3D(FVector(FMath::Max(.004f,Fill),1,1));break;
        case Lever:H.Part->SetRelativeRotation(P.Turn*FQuat(P.Axis,FMath::DegreesToRadians(P.Angle*Levered(R))));break;
        case Arm:H.Part->SetRelativeRotation(P.Turn*FQuat(P.Axis,FMath::DegreesToRadians(P.Angle*Clear)));break;
        case Needle:{const double Now=R.GetWorld()->GetTimeSeconds();H.Part->SetRelativeRotation(P.Turn*FQuat(P.Axis,FMath::DegreesToRadians(P.Angle*FMath::Clamp(.03+.93*R.Boil+(.006+.018*R.Boil)*FMath::Sin(Now*37)+.05*Flash*(1-R.Boil),0.,1.02))));break;}
        case Pipe:if(auto* M=Forged::Skin(H.Part)){
            // One after the other they fill with fire. Two are a warning, five are too many.
            const int32 k=P.Name[4]-TEXT('0');const double Now=R.GetWorld()->GetTimeSeconds();const float Full=FMath::Clamp(R.Boil*5-k,0.f,1.f);
            M->SetScalarParameterValue(TEXT("Power"),.045f+Full*(1.10f+.14f*FMath::Sin(Now*19+k*2.1)+.10f*FMath::Sin(Now*43+k))+(R.Shriek>0?.5f*Full*FMath::Sin(Now*61+k*1.7):0.f)+.50f*Flash*(.35f+Full));}break;
        case Vents:if(R.GunId()==Arsenal::Hammer){
            // Shut until it boils. Then they fly open, one after the other, and rattle until the steam is out.
            const double Late=.058*(FMath::RoundToInt32((P.At.X-31.6)/7.4)*2+(P.At.Y>0?1:0)),Age=Arsenal::Steams-R.Shriek;
            const double Open=R.Shriek>0?Carry::Ease(Late,Late+.07,Age)*(1-Carry::Ease(Arsenal::Steams-.24,Arsenal::Steams-.04,Age))*(1-.10*FMath::Abs(FMath::Sin(Age*41+Late*30))):.05*R.Boil*R.Boil;
            H.Part->SetRelativeRotation(P.Turn*FQuat(P.Axis,FMath::DegreesToRadians(P.Angle*Open)));break;
        }else{
            // The copper gun breathes out after every shot. The flaps open from front to back, and stay ajar while the iron is hot.
            const double Late=.012*FMath::Max(0.,(39.-P.At.X)*.4);
            const double Open=FMath::Max(Beat(Since,.012+Late,.060+Late,.40+Late,.86+Late),.22*Heat);
            H.Part->SetRelativeRotation(P.Turn*FQuat(P.Axis,FMath::DegreesToRadians(P.Angle*Open)));
            break;}
        case Pump:H.Part->SetRelativeLocation(P.At+P.Axis*Pumped(R));break;
        case Leaf:case Dial:H.Part->SetRelativeRotation(P.Turn*FQuat(P.Axis,FMath::DegreesToRadians(P.Angle*R.Iris)));break;
        case Lens:if(auto* M=Forged::Skin(H.Part);M&&R.GunId()==Arsenal::Box){
            // The lamp of the signal box burns while the line is clear. It catches with a flutter, like every flame.
            const double Now=R.GetWorld()->GetTimeSeconds();const float On=FMath::SmoothStep(.50f,.90f,Clear);
            M->SetScalarParameterValue(TEXT("Power"),.03f+On*(1.05f+.05f*FMath::Sin(Now*13)+(Clear>1.02f?.45f:0.f)));
        }else if(M){
            // The wire never goes out as long as there is a fuse. It fills while the shutter closes, trembles when it is full, and sinks after the word to a dull red.
            const float On=R.Reload>0?T<.17f?1-T/.17f:T<.72f?0.f:Carry::Ease(.72,.82,T):R.Magazine>0?1.f:0.f,Full=R.Iris>.99f?.16f*FMath::Sin(R.GetWorld()->GetTimeSeconds()*71):0.f;
            M->SetScalarParameterValue(TEXT("Power"),On*(.30f*(1-FMath::Exp(-Since*2.6f))+1.5f*R.Iris*R.Iris+Full)+2.4f*Flash+.05f);}break;
        case Wheel:H.Part->SetRelativeRotation(P.Turn*FQuat(P.Axis,FMath::DegreesToRadians(Spin+(R.Reload>0?12*Slide(R):0.))));break;
        case Train:{const double T0=Since;H.Part->SetRelativeRotation(P.Turn*FQuat(P.Axis,FMath::DegreesToRadians(P.Angle*FMath::Max(0.,Shots-FMath::Exp(-T0*62)*FMath::Cos(T0*95)))));break;}      // two teeth, and it swings back a little
        case Lift:{const double Gap=R.FireGap();H.Part->SetRelativeLocation(P.At+P.Axis*P.Travel*Beat(Since,0,.22*Gap,.34*Gap,.92*Gap));break;}
        case Hammer:{
            // It falls, and the slide on its way back pushes it up again. On an empty drum it stays where it fell.
            double Down=Beat(Since,0,.012,.055,.125);if(R.Magazine<=0)Down=FMath::Max(Down,R.Reload>0?1-Carry::Ease(.655,.705,T):Carry::Ease(0.,.012,Since));
            H.Part->SetRelativeRotation(P.Turn*FQuat(P.Axis,FMath::DegreesToRadians(P.Angle*Down)));break;}
        case Spine:{
            // The flux spine comes up from below with the left hand and snaps on under the barrel.
            const float C=1.f-R.Feel.ClipTime/.59f,Seat=R.CoilSeat(),Away=1.f-Seat;
            const float Snap=FMath::Exp(-FMath::Square((C-.72f)*20.f));
            H.Part->SetHiddenInGame(!R.Timmy()||Seat<.003f);
            H.Part->SetRelativeLocationAndRotation(P.At+FVector(-9*Away,-11*Away+.29*Snap,-21*Away),P.Turn*FRotator(-16*Away,-12*Away,21*Away).Quaternion());
            if(auto* M=Forged::Skin(H.Part)){M->SetVectorParameterValue(TEXT("Core"),FLinearColor(.16f,.95f,.72f));M->SetScalarParameterValue(TEXT("Power"),R.RelayDrive?.85f+.12f*Beating+.35f*R.Kick:.08f);}
            break;}
        default:break;
        }
    }
    if(V.Column){
        // Timmy off the lead: the amber turns to fire as the hits add up.
        const float Wild=R.Timmy()?R.AnimalStage()/3.f:0.f;
        V.Column->SetVectorParameterValue(TEXT("Core"),FMath::Lerp(V.Set->Flame,FLinearColor(1.f,.085f,.02f),Wild*.85f));
        V.Column->SetScalarParameterValue(TEXT("Power"),(.75f+.35f*Wild+(Arsenal::Burns(R.GunId())>1?1.6f:.35f)*Flash)*Beating);
    }
    if(V.Iron)V.Iron->SetScalarParameterValue(TEXT("Heat"),FMath::Square(Heat));
}

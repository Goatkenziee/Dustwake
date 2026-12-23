// The stand-in's own movements: bodies step on the floor, keep their limbs and hold the gun with both hands.
#include "stage.h"
#include "Carry.h"
#include "Animation/AnimSequence.h"
using namespace Stage;
TEST(doll_steps_and_holds_the_gun){
    Raid R;R.Join(true);R.Man(0)->Enter(0,0,0,1,0,false);R.Run(.6);auto* M=R.Man(0);auto* B=M->GetMesh();
    EXPECT(B->GetNumBones()==87);EXPECT(M->Clips.Num()>20);
    double Low=1e9,High=-1e9,Grip=0;
    auto Look=[&]{const double Floor=M->GetActorLocation().Z-M->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();for(const TCHAR* f:{TEXT("ball_l"),TEXT("ball_r")}){const double z=B->GetSocketLocation(FName(f)).Z-Floor;Low=std::min(Low,z);High=std::max(High,z);}
        const FTransform Gun=M->Held->GetComponentTransform();Grip=std::max(Grip,FVector::Dist((Carry::OnGrip().Wrist()*Gun).GetLocation(),B->GetSocketLocation(TEXT("hand_r"))));};
    M->Held->SetVisibility(true,true);R.Run(1);Look();EXPECT(Low>-3&&High<8);
    M->GetCharacterMovement()->MaxWalkSpeed=414;
    for(int i=0;i<90;i++){M->AddMovementInput(M->GetActorForwardVector(),1);R.Run(1/30.);Look();}
    Note=Text("feet between %.1f and %.1f cm above the floor, right hand at most %.1f cm off the grip",Low,High,Grip);
    EXPECT(Low>-6);EXPECT(High>9&&High<60);EXPECT(Grip<3);
}

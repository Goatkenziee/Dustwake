// The stand-in's own ray test against its slower but independent sweep of a thin ball, in the hospital with everybody in it.
#include "stage.h"
using namespace Stage;
TEST(rays_agree_with_sweeps){
    Stage::Raid R(NM_ListenServer,true,TEXT("?Bots=1"));R.Join(true);auto* M=R.Man(0);M->Enter(0,0,0,1,0,false);R.Run(2);
    FRandomStream Dice(77);int32 Hits=0,Off=0,Lost=0;const FCollisionQueryParams Q(NAME_None,false);
    for(int32 i=0;i<1500;i++){const auto& Room=Site::Rooms[Dice.RandRange(0,59)];const FVector A(Dice.FRandRange(Room.X0,Room.X1),Dice.FRandRange(Room.Y0,Room.Y1),Dice.FRandRange(Room.Z0+20,Room.Z1-20)),D=Dice.GetUnitVector(),B=A+D*Dice.FRandRange(300,5200);
        FHitResult a,b;const bool x=R.W->LineTraceSingleByChannel(a,A,B,ECC_Visibility,Q),y=R.W->SweepSingleByChannel(b,A,B,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(.2f),Q);
        if(y&&b.bStartPenetrating)continue;Hits+=x;if(x&&!y)Lost++;else if(x&&FMath::Abs(a.Distance-b.Distance)>2.f/FMath::Max(.05,FMath::Abs(D|a.ImpactNormal)))Off++;else if(!x&&y&&b.Distance<FVector::Dist(A,B)-3)Off++;}
    Note=Text("%d of 1500 rays hit something, %d stop elsewhere, %d go through",Hits,Off,Lost);EXPECT(Hits>1200);
    // the sweep gives up after 48 steps along a wall it nearly touches, so a few grazing rays may differ
    EXPECT(Lost<8);EXPECT(Off<8);}

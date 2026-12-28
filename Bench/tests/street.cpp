// The street as it stands: these hold for the game before anything was changed.
#include "stage.h"
using namespace Stage;
TEST(street_opens_and_runs){
    Raid R;auto* P=R.Join(true);R.Run(1);
    EXPECT(R.Find<ADistrict>().size()==1);EXPECT(R.Find<ASentry>().size()==19);EXPECT(R.Find<ABoxCache>().size()==25);
    auto* M=R.Man(0);M->Enter(0,0,0,0,0,false);R.Run(3);
    EXPECT(M->Active);EXPECT(M->GetCharacterMovement()->IsMovingOnGround());EXPECT_NEAR(M->GetActorLocation().Z,M->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.15,1.5);
    Note=Text("%d actors, %d missing assets, courier at %.0f %.0f %.0f",int(R.W->All_.size()),int(Bench::Missing.size()),M->GetActorLocation().X,M->GetActorLocation().Y,M->GetActorLocation().Z);
    for(auto& m:Bench::Missing)std::printf("       missing %s x%d\n",Bench::Narrow(m.first).c_str(),m.second);
}

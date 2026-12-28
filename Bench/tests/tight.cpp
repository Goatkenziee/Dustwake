// Is the building tight? From every place on the walk map near an outer wall a body of ordinary width sets out in eight directions. Nobody may arrive outside.
// On 26 December this found two goods doors that had never got a door: one beside the paternoster, one in the mortuary.
#include "stage.h"
#include "Walk.h"
using namespace Stage;
static void Tight(int Part,std::string& Note){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));R.Join(true);R.Run(.6);auto* Map=UWalkMap::Of(R.Mode);Stage::Paths(Map);std::map<std::string,int> Out;int All=0,Far=0;
    for(int32 i=0;i<Map->Num();i++){
        const FVector S=Map->Spot(i);if(!Map->Look(i).Main||((int(std::floor(S.X/100))*7+int(std::floor(S.Y/100))*3)%4+4)%4!=Part)continue;
        for(int d=0;d<8;d++){
            const FVector Way=FRotator(0,d*45.f,0).Vector(),A=S+FVector(0,0,105);if(Site::Within(A+Way*320))continue;
            FHitResult H;FCollisionQueryParams Q(NAME_None,false);All++;const bool Hit=R.W->SweepSingleByChannel(H,A,A+Way*320,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(32,70),Q);
            const double Went=Hit?H.Distance:320;if(Site::Within(A+Way*Went))continue;
            // The inside of a deep doorway belongs to no room either, and somebody who goes in at an angle stops there. What matters is whether one can go on.
            double Lo=0,Hi=Went;for(int k=0;k<12;k++){const double M=(Lo+Hi)/2;(Site::Within(A+Way*M)?Lo:Hi)=M;}if(Went-Lo<100)continue;
            const FVector Gap=A+Way*Lo;const auto* Room=Site::RoomAt(Gap-Way*4);Far=FMath::Max(Far,int(Went-Lo));Out[Text("%s near %d %d",Room?Bench::Narrow(Room->Name).c_str():"?",int(std::round(Gap.X/400)*4),int(std::round(Gap.Y/400)*4))]++;
        }
    }
    Note=Text("%d ways to the walls",All);for(const auto& o:Out)Note+=Text(", %s: %d get out",o.first.c_str(),o.second);if(Far)Note+=Text(", %d cm far",Far);EXPECT(All>2000);EXPECT(Out.empty());
}
TEST(tight_a){Tight(0,Note);}
TEST(tight_b){Tight(1,Note);}
TEST(tight_c){Tight(2,Note);}
TEST(tight_d){Tight(3,Note);}

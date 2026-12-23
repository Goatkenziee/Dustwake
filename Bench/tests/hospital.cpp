// Saint Cecilia as it is built: the ground people walk on, where a raid starts, what lies in it and who guards it.
#include "stage.h"
#include "Walk.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
using namespace Stage;
static UWalkMap* Ground(Raid& R){auto* M=R.W->GetSubsystem<UWalkMap>();M->Finish();return M;}
TEST(the_map_tells_the_game_where_it_is){{Raid R(NM_ListenServer,true);EXPECT(Site::Hospital);}{Raid R;EXPECT(!Site::Hospital);}}
TEST(everything_in_the_hospital_can_be_reached){
    Raid R(NM_ListenServer,true);auto* M=Ground(R);int Bad=0;std::string Where;
    // Loot and radios are used from up to three metres away with nothing in between. Everything else is a place to stand on.
    auto Touch=[&](const FVector& P){for(int32 n=0;n<M->Num();n++){const FVector S=M->Spot(n);if(!M->Look(n).Main||FVector::Dist2D(S,P)>240||FMath::Abs(S.Z-P.Z)>120)continue;
        FHitResult H;if(!R.W->LineTraceSingleByObjectType(H,S+FVector(0,0,150),P+FVector(0,0,45),FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false))||FVector::Dist(H.ImpactPoint,P+FVector(0,0,45))<75)return true;}return false;};
    auto Try=[&](const char* What,int i,const Site::FMark& P,bool Loot){const int32 n=M->At(P.At());if(Loot?!Touch(P.At()):n<0||FVector::Dist(M->Spot(n),P.At())>60){Bad++;Where+=Text("%s %d (%.0f %.0f %.0f), ",What,i,P.X,P.Y,P.Z);return;}
        TArray<FVector> Way;if(!M->Route(Site::Starts[0].At(),P.At(),34,Way)){Bad++;Where+=Text("no way to %s %d, ",What,i);}};
    int i=0;for(auto& P:Site::Starts)Try("start",i++,P,false);i=0;for(auto& P:Site::Ways)Try("lift",i++,P,false);i=0;for(auto& P:Site::Relays)Try("relay",i++,P,true);i=0;for(auto& P:Site::Caches)Try("loot",i++,P,true);i=0;for(auto& P:Site::Guards)Try("guard",i++,P,false);
    if(FILE* f=std::fopen("Saved/Bench/walk.txt","w")){for(int32 n=0;n<M->Num();n++){const auto& N=M->Look(n);std::fprintf(f,"%.0f %.0f %.0f %d %d %d\n",N.At.X,N.At.Y,N.At.Z,int(N.Main),int(N.Free),int(N.Room));}std::fclose(f);}
    EXPECT(Bad==0);Note=Text("%d places to stand, made in %.2f s  %s",M->Num(),M->Took,Where.c_str());
}

// The machines on their feet: they stand on their own floor, take the doors, climb the stairs and never end up in a wall.
#include "stage.h"
#include "Walk.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
using namespace Stage;
static UWalkMap* Ground(Raid& R){auto* M=R.W->GetSubsystem<UWalkMap>();Stage::Paths(M);return M;}
// Is any part of it above the knee inside something solid?
static bool InWall(Raid& R,ASentry* S){const double T=S->Stand()*2,H=(T-46)*.5,G=S->Girth()*.82;
    return R.W->OverlapAnyTestByObjectType(S->Feet()+FVector(0,0,50+FMath::Max(G+1,H)),FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeCapsule(G,FMath::Max(G+1,H)-3),FCollisionQueryParams(NAME_None,false));}
TEST(guards_stand_where_the_table_says){
    Raid R(NM_ListenServer,true);Ground(R);R.Run(.5);auto L=R.Find<ASentry>();L.erase(std::remove_if(L.begin(),L.end(),[](ASentry* S){return S->Grade==4;}),L.end());std::string W;int Off=0,In=0,Left=0;
    // In the beginning nobody stands where a crew comes in: those posts are filled later. All others are taken, by exactly one each.
    std::vector<int> Taken(UE_ARRAY_COUNT(Site::Guards));
    for(size_t i=0;i<Taken.size();i++){const auto& P=Site::Guards[i];double Start=1e9;for(const auto& S:Site::Starts)Start=std::min(Start,FVector::Dist(S.At(),P.At()));Taken[i]=P.A<2&&Start<2300?1:0;Left+=Taken[i];}
    W=Text("%d stand, %d posts are left out, ",int(L.size()),Left);EXPECT(L.size()+size_t(Left)==UE_ARRAY_COUNT(Site::Guards));EXPECT(Left>5&&Left<14);
    for(size_t i=0;i<L.size();i++){const FVector F=L[i]->Feet();int Mine=-1;for(size_t k=0;k<Taken.size();k++)if(!Taken[k]&&FMath::Abs(F.Z-Site::Guards[k].Z)<=30&&FVector::Dist2D(F,Site::Guards[k].At())<=260){Mine=int(k);break;}if(Mine<0){Off++;W+=Text("%d at %.0f %.0f %.0f has no post, ",int(i),F.X,F.Y,F.Z);}else Taken[size_t(Mine)]=1;In+=InWall(R,L[i]);}
    EXPECT(Off==0);EXPECT(In==0);Note=W;
}
TEST(guards_patrol_without_touching_walls){
    Raid R(NM_ListenServer,true);auto* M=Ground(R);auto L=R.Find<ASentry>();std::vector<FVector> From;for(auto* S:L)From.push_back(S->Feet());std::vector<double> Way(L.size());auto Last=From;int In=0,Air=0,N=0;std::string W;
    for(int t=0;t<30*40;t++){R.W->Tick_(1/30.f);for(size_t i=0;i<L.size();i++){const FVector F=L[i]->Feet();Way[i]+=FVector::Dist2D(F,Last[i]);Last[i]=F;if(t%10==int(i)%10){N++;if(InWall(R,L[i])){if(In++<6){FHitResult H;const double T=L[i]->Stand()*2,G=L[i]->Girth()*.82;R.W->SweepSingleByObjectType(H,F+FVector(0,0,50+(T-46)*.5),F+FVector(0,0,51+(T-46)*.5),FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeCapsule(G,(T-46)*.5-3),FCollisionQueryParams(NAME_None,false));W+=Text("%d grade %d at %.0f %.0f %.0f in %s near %.0f %.0f %.0f; ",int(i),L[i]->Grade,F.X,F.Y,F.Z,H.GetComponent()?Bench::Narrow(*H.GetComponent()->GetName()).c_str():"-",H.ImpactPoint.X,H.ImpactPoint.Y,H.ImpactPoint.Z);}}
        FHitResult H;Air+=!R.W->LineTraceSingleByObjectType(H,F+FVector(0,0,40),F-FVector(0,0,60),FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false));}}}
    int Still=0;double All=0;for(double w:Way){All+=w;Still+=w<150;}(void)M;
    EXPECT(In==0);EXPECT(Air==0);EXPECT(Still<=3);Note=W+Text("%d times in a wall of %d looks, on average %.0f m in 40 s, %d stood still",In,N,All/L.size()/100,Still);
}
TEST(guards_come_through_the_doors){
    // Somebody fires in the Dispensary. Who hears it has to find the door.
    Raid R(NM_ListenServer,true);auto* P=R.Join(true);auto* M=Ground(R);R.Run(.5);auto* C=R.Man(0);C->Enter(0,0,0,0,0,false);R.Run(.3);
    const FVector Shot(-2250,1500,0);const int32 n=M->At(Shot);C->TeleportTo(M->Spot(n)+FVector(0,0,95),FRotator::ZeroRotator);C->Hp=C->Maximum=1000000;(void)P;
    auto L=R.Find<ASentry>();ASentry* Best=nullptr;double Far=0;for(auto* S:L)if(S->Grade<2){const double d=M->Heard(M->Spot(n),S->GetActorLocation());if(d<3500&&d>1500&&FMath::Abs(S->Feet().Z)<50&&Site::RoomAt(S->GetActorLocation())!=Site::RoomAt(M->Spot(n)+FVector(0,0,90))){Best=S;Far=d;break;}}
    EXPECT(Best!=nullptr);if(!Best)return;const FVector From=Best->Feet();C->SendNoise(3600);int In=0;double Near=1e9;
    const bool Came=R.Until(40,[&]{In+=InWall(R,Best);Near=FMath::Min(Near,FVector::Dist(Best->GetActorLocation(),C->GetActorLocation()));return Near<700;});
    EXPECT(Came);EXPECT(In==0);Note=Text("from %.0f %.0f, %.0f by the doors, came within %.0f",From.X,From.Y,Far,Near);
}
TEST(guards_climb_the_stairs){
    // A noise upstairs, a machine at the foot of the tower.
    Raid R(NM_ListenServer,true);auto* M=Ground(R);R.Run(.4);auto L=R.Find<ASentry>();ASentry* S=nullptr;for(auto* s:L)if(!s->Grade){S=s;break;}
    for(auto* s:L)if(s!=S)s->Destroy();
    const FVector Low=M->Spot(M->At(FVector(-1160,2780,0))),High=M->Spot(M->At(FVector(-2400,2400,480)));
    S->SetActorLocation(Low+FVector(0,0,S->Stand()+2));S->Listen(High,1e6f);double Top=-1e9;const bool Up=R.Until(45,[&]{Top=FMath::Max(Top,S->Feet().Z);return FVector::Dist(S->Feet(),High)<260;});
    EXPECT(Up);Note=Text("highest %.0f, ended %.0f from the noise",Top,FVector::Dist(S->Feet(),High));
}
TEST(guards_give_up_and_go_home){
    Raid R(NM_ListenServer,true);auto* M=Ground(R);R.Run(.4);auto L=R.Find<ASentry>();ASentry* S=nullptr;for(auto* s:L)if(!s->Grade&&FMath::Abs(s->Feet().Z)<50){S=s;break;}
    const FVector Post=S->Home;FVector Noise;const int32 n=M->At(Post+FVector(1500,0,20));Noise=M->Spot(n);S->Listen(Noise,1e6f);double Near=1e9;R.Until(40,[&]{Near=FMath::Min(Near,FVector::Dist2D(S->Feet(),Noise));return Near<200;});EXPECT(Near<200);
    const bool Back=R.Until(80,[&]{return S->Seek<=0&&FVector::Dist2D(S->Feet(),Post)<900;});EXPECT(Back);Note=Text("got within %.0f of the noise, ended %.0f from home",Near,FVector::Dist2D(S->Feet(),Post));
}
TEST(guards_on_the_street_still_hunt){
    Raid R;R.Join(true);Ground(R);R.Run(.5);auto* C=R.Man(0);C->Enter(0,0,0,0,0,false);R.Run(.5);C->Hp=C->Maximum=1000000;auto L=R.Find<ASentry>();ASentry* S=nullptr;double D=1e9;for(auto* s:L)if(s->Grade<2){const double d=FVector::Dist2D(s->GetActorLocation(),C->GetActorLocation());if(d<D){D=d;S=s;}}
    S->Listen(C->GetActorLocation(),1e6f);double Near=1e9;int In=0;const bool Came=R.Until(45,[&]{In+=InWall(R,S);Near=FMath::Min(Near,FVector::Dist(S->GetActorLocation(),C->GetActorLocation()));return Near<900;});EXPECT(Came);EXPECT(In==0);Note=Text("%.0f away at first, came within %.0f",D,Near);
}

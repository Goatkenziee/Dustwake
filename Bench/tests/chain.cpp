// The live chain: what it takes hold of, what it does to it, and what it looks like while it does.
#include "stage.h"
#include "Raid.h"
#include "Mind.h"
#include "Walk.h"
#include "Kitbag.h"
#include "Chain.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "StaticMeshAttributes.h"
using namespace Stage;
// A person in the long corridor of the hospital, looking east, nobody else about.
struct FHall{
    Raid R{NM_ListenServer,true};ARelayPilot* P=nullptr;ARunner* M=nullptr;
    explicit FHall(FVector At=FVector(-6300,0,96),float Yaw=0){
        P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);M=R.Man(0);for(TActorIterator<ASentry> I(R.W);I;++I)I->Destroy();
        R.Mode->Raw=true;Stage::Paths(UWalkMap::Of(R.Mode));Put(M,At);P->SetControlRotation(FRotator(0,Yaw,0));R.Run(.3);M->Stamina=100;
    }
    static void Put(ARunner* Who,const FVector& At){Who->SetActorLocation(At);}
    ASentry* Guard(const FVector& Floor,int32 Grade){auto* G=R.Mode->Post(Floor,180,Grade,0,false);G->Stage=true;return G;}
    void Face(const FVector& At){P->SetControlRotation((At-M->ViewOrigin()).Rotation());R.Run(.05);}
    ARunner* Other(int32 Crew,const FVector& At){auto* C=ACourierMind::Send(R.W,Crew,0);auto* W=Cast<ARunner>(C->GetPawn());R.Run(.3);C->SetActorTickEnabled(false);Put(W,At);R.Run(.1);return W;}
};
static bool Clear(Raid& R,const ARunner* M){return !R.W->OverlapAnyTestByObjectType(M->GetActorLocation()+FVector(0,0,8),FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeCapsule(30,46),FCollisionQueryParams(NAME_None,false,M));}

TEST(chain_kitbag_has_every_piece){
    Raid R(NM_Standalone);int Wrong=0,All=0;
    for(const TCHAR* Name:{TEXT("ChainLink"),TEXT("ChainClaw"),TEXT("ChainTalon"),TEXT("ChainSeat"),TEXT("ChainWinch"),TEXT("ChainDrum")}){
        auto* Mesh=Kitbag::Piece(Name);Note=Bench::Narrow(*FString(Name));EXPECT(Mesh!=nullptr);if(!Mesh)continue;
        EXPECT(Mesh==Kitbag::Piece(Name));EXPECT(Mesh->Shapes_.Num()==3);EXPECT(Mesh->GetNumTriangles(0)>Mesh->GetNumTriangles(1)&&Mesh->GetNumTriangles(1)>Mesh->GetNumTriangles(2));
        for(const auto& D:Mesh->Shapes_)for(const auto& T:D->Tris_){
            const FVector3f A=(*D->Pos_)[D->Of_[size_t(T.C[0])]],B=(*D->Pos_)[D->Of_[size_t(T.C[1])]],C=(*D->Pos_)[D->Of_[size_t(T.C[2])]];
            const FVector3f N=(*D->Nor_)[T.C[0]]+(*D->Nor_)[T.C[1]]+(*D->Nor_)[T.C[2]];All++;Wrong+=((C-A)^(B-A)|N)<0;
        }
        for(const auto& D:Mesh->Shapes_)for(const auto& T:*D->Tan_)EXPECT(FMath::Abs(T.second.Size()-1)<.01);
    }
    Note=Text("%d of %d triangles look inwards",Wrong,All);EXPECT(Wrong<All/50);
    EXPECT(Kitbag::Piece(TEXT("ChainLink"),2)!=nullptr&&Kitbag::Piece(TEXT("ChainLink"),2)->Shapes_.Num()==1);EXPECT(Kitbag::Piece(TEXT("NoSuchThing"))==nullptr);
}

TEST(chain_yanks_a_host){
    FHall H;auto* G=H.Guard(FVector(-6300+1300,0,0),0);H.R.Run(.2);H.Face(G->Heart());H.M->Reel(true);
    EXPECT(H.M->ChainKind==Claw::Machine);EXPECT(!H.M->ChainHolds);EXPECT(H.M->ChainPrey==G);
    const float Hull=G->Hull;EXPECT(H.R.Until(.5,[&]{return H.M->ChainHolds;}));
    EXPECT(G->Jam>1);EXPECT(G->Hull<Hull&&G->Hull>0);
    H.R.Run(.75);const double L=FVector::Dist2D(G->GetActorLocation(),H.M->GetActorLocation());
    Note=Text("stands %.0f cm away, jam %.2f, hull %.0f of %.0f",L,G->Jam,G->Hull,Hull);
    EXPECT(L>150&&L<255);EXPECT(G->Jam>.8f);EXPECT(!H.M->ChainKind);
    // That is the whole point: it stands in front of you without its wire, and you can take the person out of it.
    EXPECT(H.M->Disconnectable()==G);const int32 Before=H.M->Kills;H.M->Act(1);H.R.Run(.1);EXPECT(H.M->Kills==Before+1);EXPECT(H.M->Carried!=0);
}
TEST(chain_only_shocks_what_is_heavy){
    FHall H(FVector(3400,0,96));auto* G=H.Guard(FVector(3400+1500,0,0),2);H.R.Run(.3);G->Charge=1;G->Volley=3;H.Face(G->Heart());
    const FVector At=G->GetActorLocation();const float Hull=G->Hull;H.M->Reel(true);EXPECT(H.M->ChainKind==Claw::Machine);
    EXPECT(H.R.Until(.5,[&]{return H.M->ChainHolds;}));H.R.Run(.1);
    EXPECT(G->Jam>.3f);EXPECT(G->Charge<=0);EXPECT(G->Volley==0);EXPECT(G->Hull<Hull);H.R.Run(.4);
    Note=Text("moved %.0f cm",FVector::Dist2D(At,G->GetActorLocation()));EXPECT(FVector::Dist2D(At,G->GetActorLocation())<60);
}
TEST(chain_brings_a_friend){
    FHall H;auto* F=H.Other(1,FVector(-6300+1450,40,96));H.M->CrewId=1;F->CrewId=1;F->TakeHit(5000,nullptr);H.R.Run(.4);EXPECT(F->Fading>0);
    H.Face(F->GetActorLocation()-FVector(0,0,30));H.M->Reel(true);EXPECT(H.M->ChainKind==Claw::Friend);
    int In=0;double Top=-1e9,Low=1e9;H.R.Until(1.9,[&]{In+=!Clear(H.R,F);const double Z=F->GetActorLocation().Z-F->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();Top=FMath::Max(Top,Z);Low=FMath::Min(Low,Z);return false;});
    const double L=FVector::Dist(F->GetActorLocation(),H.M->GetActorLocation());
    Note=Text("lies %.0f cm away, fades in %.1f, feet between %.1f and %.1f, %d times in a wall",L,F->Fading,Low,Top,In);
    EXPECT(L<235&&L>80);EXPECT(F->Fading>0);EXPECT(In==0);EXPECT(Top<30&&Low>-12);EXPECT(H.M->CanReach()==F);EXPECT(!H.M->ChainKind);EXPECT(F->ReelTime<=0);
    // And then they are helped up as always.
    H.M->Assist(true);H.R.Run(3);EXPECT(F->Fading<=0);EXPECT(F->Hp>0);
}
TEST(chain_brings_a_friend_round_nothing_solid){
    // Around the corner of a doorway: the body stops at the wall instead of going through it.
    FHall H(FVector(-6300,0,96));auto* F=H.Other(1,FVector(-6300+900,150,96));H.M->CrewId=1;F->CrewId=1;F->TakeHit(5000,nullptr);H.R.Run(.4);
    H.Face(F->GetActorLocation()-FVector(0,0,30));H.M->Reel(true);int In=0;H.R.Until(1.6,[&]{In+=!Clear(H.R,F);return false;});EXPECT(In==0);EXPECT(F->ReelTime<=0);
}
TEST(chain_jolts_a_stranger){
    FHall H;auto* S=H.Other(4,FVector(-6300+1100,0,96));H.M->CrewId=1;S->FastRun=true;H.Face(S->GetActorLocation()+FVector(0,0,20));
    const int32 Before=S->Hp+S->Buffer;H.M->Reel(true);EXPECT(H.M->ChainKind==Claw::Stranger);EXPECT(H.R.Until(.5,[&]{return H.M->ChainHolds;}));H.R.Run(.05);
    Note=Text("%d points gone, jolt %.2f",Before-S->Hp-S->Buffer,S->Jolt);EXPECT(Before-S->Hp-S->Buffer>=6&&Before-S->Hp-S->Buffer<=17);      // ten, and the share of them that the plate lets throughEXPECT(S->Jolt>.6f);
    S->MovementFlags(true,false);EXPECT(!S->FastRun);H.R.Run(1.1);EXPECT(S->Jolt<=0);S->MovementFlags(true,false);EXPECT(S->FastRun);
}
TEST(chain_leaves_its_own_crew_alone){
    FHall H;auto* S=H.Other(1,FVector(-6300+800,0,96));H.M->CrewId=1;S->CrewId=1;const int32 Before=S->Hp+S->Buffer;H.Face(S->GetActorLocation());H.M->Reel(true);
    EXPECT(H.M->ChainKind!=Claw::Stranger&&H.M->ChainKind!=Claw::Friend);H.R.Run(.6);EXPECT(S->Hp+S->Buffer==Before);
}
TEST(chain_misses_and_comes_back){
    FHall H;H.P->SetControlRotation(FRotator(0,0,0));H.R.Run(.1);const float Had=H.M->Stamina;H.M->Reel(true);EXPECT(H.M->ChainKind==Claw::Nothing);
    EXPECT_NEAR(Had-H.M->Stamina,8,1.2);bool Said=false;H.R.Until(1.6,[&]{return !H.M->ChainKind&&H.M->ReelCooldown<=0;});EXPECT(H.M->ReelCooldown<=0);EXPECT(!H.M->ChainKind);
    for(const auto& L:H.P->Notice)(void)L;Said=H.P->Notice.Contains(TEXT("Nothing up there"));EXPECT(Said);
}
TEST(chain_does_not_bite_through_walls){
    FHall H;auto* G=H.Guard(FVector(-6300+500,-1000,0),0);H.R.Run(.2);H.Face(G->Heart());H.M->Reel(true);EXPECT(H.M->ChainKind!=Claw::Machine);H.R.Run(.6);EXPECT(G->Jam<=0);
}
TEST(chain_lets_go_when_its_owner_falls){
    FHall H;auto* F=H.Other(1,FVector(-6300+1700,0,96));H.M->CrewId=1;F->CrewId=1;F->TakeHit(5000,nullptr);H.R.Run(.4);H.Face(F->GetActorLocation()-FVector(0,0,30));H.M->Reel(true);
    EXPECT(H.R.Until(.6,[&]{return H.M->ChainHolds;}));H.M->TakeHit(5000,nullptr);H.R.Run(.2);EXPECT(!H.M->ChainKind);EXPECT(F->ReelTime<=0);H.R.Run(.5);
    EXPECT(F->GetCharacterMovement()->MovementMode==MOVE_Walking||F->GetCharacterMovement()->MovementMode==MOVE_Falling);
}
// A place in this room from which the chain has something to pull somebody up to.
static bool Below(FHall& H,const TCHAR* Room,FVector& Goal){
    const auto* Map=UWalkMap::Of(H.R.Mode);FRandomStream Dice(3);
    for(int n=0;n<6000;n++){
        const FVector S=Map->Spot(Dice.RandRange(0,Map->Num()-1));const auto* In=Site::RoomAt(S+FVector(0,0,90));if(!In||FString(In->Name)!=Room)continue;
        FHall::Put(H.M,S+FVector(0,0,96));
        for(float Yaw=0;Yaw<360;Yaw+=20)for(float Pitch=5;Pitch<70;Pitch+=7){H.P->SetControlRotation(FRotator(Pitch,Yaw,0));if(H.M->PickPoint(true,Goal)&&Goal.Z>S.Z+320){H.R.Run(.3);if(H.M->PickPoint(true,Goal))return true;}}
    }
    return false;
}
TEST(chain_pulls_up_a_ledge){
    for(const TCHAR* Room:{TEXT("Sorting"),TEXT("Stacks"),TEXT("Admissions"),TEXT("Terrace")}){
        FHall H;FVector Goal;Note=Bench::Narrow(Room);const bool Can=Below(H,Room,Goal);EXPECT(Can);if(!Can)continue;
        H.M->Stamina=100;H.M->Reel(true);EXPECT(H.M->ChainKind==Claw::Ledge);EXPECT(H.M->ReelTime<=0);const FVector From=H.M->GetActorLocation();
        EXPECT(H.R.Until(.6,[&]{return H.M->ReelTime>0;}));EXPECT(H.M->CableOut);EXPECT(H.R.Until(3,[&]{return H.M->ReelTime<=0;}));H.R.Run(.5);
        const double Off=FVector::Dist(H.M->GetActorLocation(),Goal);Note=Text("%s: up %.0f, %.0f cm from the mark",Bench::Narrow(Room).c_str(),H.M->GetActorLocation().Z-From.Z,Off);
        EXPECT(Off<70);EXPECT(H.M->GetActorLocation().Z>From.Z+150);EXPECT(!H.M->ChainKind);EXPECT(!H.M->CableOut);
    }
}
TEST(chain_pulls_to_any_wall){
    // From all over the building: never into anything, never stuck, always back on the ground, and most throws at a wall ten metres off do pull.
    FHall H;const auto* Map=UWalkMap::Of(H.R.Mode);FRandomStream Dice(11);int Tried=0,Pulled=0,Inside=0,Hangs=0,Lost=0;double Way=0,Slow=1e9;
    for(int n=0;n<70;n++){
        const FVector S=Map->Spot(Dice.RandRange(0,Map->Num()-1));FHall::Put(H.M,S+FVector(0,0,96));H.R.Run(.2);H.P->SetControlRotation(FRotator(Dice.FRandRange(-4,38),Dice.FRandRange(0,360),0));H.R.Run(.04);
        FHitResult Hit;const FVector Eye=H.M->ViewOrigin(),Dir=H.P->GetControlRotation().Vector();
        if(!H.R.W->LineTraceSingleByChannel(Hit,Eye,Eye+Dir*2200,ECC_Visibility,FCollisionQueryParams(NAME_None,false,H.M))||Hit.Distance<700)continue;
        H.M->ReelCooldown=0;H.M->Stamina=100;Tried++;const FVector From=H.M->GetActorLocation();H.M->Reel(true);const uint8 Kind=H.M->ChainKind;if(Kind!=Claw::Wall)continue;
        const bool Went=H.R.Until(.5,[&]{return H.M->ReelTime>0;});double Span=H.M->ReelSpan;H.R.Until(1.6,[&]{return Went&&H.M->ReelTime<=0;});
        const double L=FVector::Dist(From,H.M->GetActorLocation());if(L>300){Pulled++;Way+=L;Slow=FMath::Min(Slow,L/Span);}
        H.R.Until(2.5,[&]{return H.M->GetCharacterMovement()->IsMovingOnGround();});H.R.Run(.1);Inside+=!Clear(H.R,H.M);Hangs+=!H.M->GetCharacterMovement()->IsMovingOnGround();
        Lost+=!Site::Within(H.M->GetActorLocation())||H.M->GetActorLocation().Z< -300;EXPECT(!H.M->ChainKind);
    }
    Note=Text("%d of %d throws pulled, %.0f cm on average, at least %.0f cm/s, %d in a wall, %d in the air, %d lost",Pulled,Tried,Way/FMath::Max(1,Pulled),Slow,Inside,Hangs,Lost);
    EXPECT(Pulled>Tried*.6);EXPECT(H.M->Hp==100);EXPECT(Inside==0);EXPECT(Hangs==0);EXPECT(Lost==0);EXPECT(Slow>700);
}
TEST(chain_can_be_cut_short){
    FHall H;FVector Goal;const bool Can=Below(H,TEXT("Sorting"),Goal);EXPECT(Can);if(!Can)return;H.M->Stamina=100;const double Way=FVector::Dist(H.M->GetActorLocation(),Goal);H.M->Reel(true);
    // As long as the claw flies to a ledge that far away, and then a third of the pull.
    EXPECT(H.R.Until(Claw::Way(float(Way))+.3*(.44+Way*.000275)+.12,[&]{return H.M->ReelTime>.2f&&H.M->ReelTime<H.M->ReelSpan*.7f;}));Note=Text("%.0f cm, a pull of %.2f s",Way,H.M->ReelSpan);H.M->Reel(true);EXPECT(H.M->ReelTime<=0);EXPECT(!H.M->CableOut);EXPECT(!H.M->ChainKind);
    const double Speed=H.M->GetVelocity().Size();Note+=Text(", flies on with %.0f cm/s",Speed);EXPECT(Speed>150&&Speed<900);
    H.R.Run(2.5);EXPECT(H.M->GetCharacterMovement()->IsMovingOnGround());
}
TEST(chain_couriers_drag_their_friends){
    // Two of a crew, one down in the open at fourteen metres: the other one throws instead of walking there.
    Raid R(NM_ListenServer,true);auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);for(TActorIterator<ASentry> I(R.W);I;++I)I->Destroy();Stage::Paths(UWalkMap::Of(R.Mode));R.Mode->Raw=true;
    R.Man(0)->SetActorLocation(FVector(-9200,-2460,96));
    auto* A=Cast<ARunner>(ACourierMind::Send(R.W,3,0)->GetPawn());auto* B=Cast<ARunner>(ACourierMind::Send(R.W,3,1)->GetPawn());R.Run(.4);
    A->SetActorLocation(FVector(-6300,0,96));B->SetActorLocation(FVector(-6300+1400,0,96));R.Run(.6);B->TakeHit(5000,nullptr);EXPECT(B->Fading>0);
    bool Threw=false;const bool Up=R.Until(14,[&]{Threw|=A->ChainKind==Claw::Friend;return B->Fading<=0&&B->Active;});Note=Text("thrown %d, up again %d",Threw,Up);EXPECT(Threw);EXPECT(Up);
}

// ---- the picture
// Every link has to hang in the next one, in every phase of every throw, however long the frames are.
static void Hangs(FHall& H,double Step,double Seconds,double& Worst,int& Most,int& Frames){
    for(double t=0;t<Seconds;t+=Step){
        H.R.W->Tick_(float(Step));auto* C=H.M->Chain.Get();if(!C||C->Act==FChainRig::Rest)continue;Frames++;
        const auto& L=C->Poses;Most=FMath::Max(Most,L.Num());
        for(int32 i=0;i<L.Num();i++){EXPECT(!L[i].ContainsNaN());if(i){const double Gap=FVector::Dist(L[i].GetLocation(),L[i-1].GetLocation());Worst=FMath::Max(Worst,FMath::Abs(Gap-FChainRig::Pitch));}}
        if(L.Num()>2){EXPECT(FVector::Dist(L[0].GetLocation(),C->Tip)<FChainRig::Pitch);EXPECT(FVector::Dist(L.Last().GetLocation(),C->Mouth)<FChainRig::Pitch*2.2);}
    }
}
TEST(chain_links_hang_together){
    for(double Step:{1/144.,1/60.,1/30.,1/12.}){
        FHall H;auto* G=H.Guard(FVector(-6300+1900,0,0),0);H.R.Run(.2);H.Face(G->Heart());H.M->Reel(true);double Worst=0;int Most=0,Frames=0;Hangs(H,Step,1.6,Worst,Most,Frames);
        Note=Text("at %.0f pictures a second: %d links, worst gap %.2f cm off, %d pictures",1/Step,Most,Worst,Frames);EXPECT(Most>300);EXPECT(Worst<1.3);EXPECT(Frames>3);EXPECT(H.M->Chain->Act==FChainRig::Rest);
    }
}
TEST(chain_rope_never_blows_up){
    // Thrown again and again, let go halfway, while its owner jumps about.
    FHall H;double Worst=0;int Most=0,Frames=0;
    for(int i=0;i<14;i++){
        H.P->SetControlRotation(FRotator(-10+i*4,i*53,0));H.M->ReelCooldown=0;H.M->Stamina=100;H.M->Reel(true);Hangs(H,i%2?1/60.:1/24.,.05+.07*(i%5),Worst,Most,Frames);
        if(i%3==0)H.M->SetActorLocation(H.M->GetActorLocation()+FVector(i%2?120:-120,0,0));if(i%4==1)H.M->Reel(true);
    }
    Hangs(H,1/60.,2,Worst,Most,Frames);Note=Text("worst gap %.2f cm off, %d links, %d pictures",Worst,Most,Frames);EXPECT(Worst<2.2);EXPECT(H.M->Chain->Act==FChainRig::Rest);
}
TEST(chain_is_seen_by_everybody){
    // Links, claw and current are there while it is out, and nothing of it is left behind afterwards.
    FHall H;auto* G=H.Guard(FVector(-6300+1300,0,0),0);H.R.Run(.2);H.Face(G->Heart());
    auto Shown=[&]{int n=0;TArray<UStaticMeshComponent*> L;H.M->GetComponents(L);for(auto* C:L)if(C->IsVisible()&&C->GetStaticMesh()&&C->GetStaticMesh()->GetName().Contains(TEXT("ChainLink")))n+=C->IsA<UInstancedStaticMeshComponent>()?Cast<UInstancedStaticMeshComponent>(C)->GetInstanceCount():1;return n;};
    EXPECT(Shown()==0);H.M->Reel(true);H.R.Run(.2);const int Out=Shown();EXPECT(Out>60);H.R.Run(2);Note=Text("%d links out, %d afterwards",Out,Shown());EXPECT(Shown()==0);
}
TEST(chain_costs_little){
    FHall H;auto* G=H.Guard(FVector(-6300+2000,0,0),2);H.R.Run(.2);H.Face(G->Heart());H.M->Reel(true);H.R.Run(.25);auto* C=H.M->Chain.Get();EXPECT(C&&C->Act!=FChainRig::Rest);if(!C)return;
    const auto T0=std::chrono::steady_clock::now();for(int i=0;i<400;i++)C->Tick(H.M,1/60.f);const double Each=std::chrono::duration<double>(std::chrono::steady_clock::now()-T0).count()*1e6/400;
    Note=Text("%.0f microseconds a picture, %d links",Each,C->Poses.Num());EXPECT(Each<900);
}

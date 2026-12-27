// The badge one can touch: how it is struck, where it is worn, and that it goes where the coat goes. Enamel.cpp
#include "stage.h"
#include "Raid.h"
#include "Haul.h"
#include "Badge.h"
#include "Mind.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include <chrono>
using namespace Stage;
using Badge::FBadge;using Badge::FLook;
namespace {
struct FCount{int Tris=0,Points=0,Wrong=0,Thin=0;FBox Box{ForceInit};double Metal=0,Colour=0;};
FCount Weigh(const UStaticMesh* M,int l){
    FCount C;if(!M||!M->Shapes_.IsValidIndex(l))return C;const FMeshDescription& D=*M->Shapes_[l];C.Tris=int(D.Tris_.size());C.Points=D.I;
    for(const auto& t:D.Tris_){FVector P[3],N(0,0,0);for(int k=0;k<3;k++){P[k]=FVector((*D.Pos_)[D.Of_[size_t(t.C[k])]]);N+=FVector((*D.Nor_)[t.C[k]]);C.Box+=P[k];}
        const FVector X=FVector::CrossProduct(P[1]-P[0],P[2]-P[0]);if(X.Length()<4e-6){C.Thin++;continue;}      // a splinter of a hundredth of a millimetre
        C.Wrong+=(X|N)>=0;                                      // the engine shows the side from which the corners go round clockwise
    }
    for(const auto& c:*D.Col_){C.Metal+=c.second.W>.5f;C.Colour+=c.second.X+c.second.Y+c.second.Z;}
    return C;
}
FVector Way(const USceneComponent* C){return C->GetComponentTransform().GetUnitAxis(EAxis::X);}
FVector Bone(const ARunner* R,const TCHAR* Name){return R->GetMesh()->GetSocketLocation(FName(Name));}
void Go(Raid& R,ARelayPilot* P){P->WaitInput=0;P->Pick(0);R.Run(.1);}
int Shown(const ARunner* M){int n=0;for(int k=0;k<M->Pins.Num();k++)n|=int(M->Pins[k]->IsVisible())<<k;return n;}
}
TEST(badge_is_struck_in_metal){
    int Most=0,Least=1<<30,Rough=0;long long Sum=0;double Slow=0;std::vector<UStaticMesh*> All;FRandomStream Dice(77);
    for(int i=0;i<60;i++){
        FLook L;if(i<6)L=Badge::OfCrew(i+1).Look;else L=Badge::Roll(Dice);if(i>=6&&i<18)L.Shape=uint8(i-6);
        const auto t=std::chrono::steady_clock::now();auto* M=Badge::Minted(&L,true);Slow=std::max(Slow,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count());
        EXPECT(M&&M->Shapes_.Num()==2);EXPECT(Badge::Minted(&L)==M);All.push_back(M);
        const auto Fine=Weigh(M,0),Far=Weigh(M,1);EXPECT(Fine.Wrong==0&&Far.Wrong==0);EXPECT(Fine.Tris>300&&Fine.Tris<9000);EXPECT(Far.Tris>40&&Far.Tris<1400);EXPECT(Fine.Metal>0&&Fine.Metal<Fine.Points);
        // As large as it is meant to be, and its edge reaches into the cloth.
        for(const auto& c:{Fine,Far}){EXPECT(c.Box.Min.Y>-3.25&&c.Box.Max.Y<3.25&&c.Box.Min.Z>-3.25&&c.Box.Max.Z<3.25);EXPECT(c.Box.GetSize().Z>3.2);EXPECT_NEAR(c.Box.Min.X,-.891,.002);}
        EXPECT(Fine.Box.Max.X<.31);Most=std::max(Most,Fine.Tris);Least=std::min(Least,Fine.Tris);Rough=std::max(Rough,Far.Tris);Sum+=Fine.Points;
    }
    const auto Tin=Weigh(Badge::Minted(nullptr,true),0);EXPECT(Tin.Tris>100&&Tin.Wrong==0);
    Note=Text("%d to %d triangles, %lld corners on average, from afar at most %d; %.0f ms for the slowest here",Least,Most,Sum/60,Rough,Slow);
}
// One is struck in a frame. A whole raid that comes in at once does not stop the picture.
TEST(badge_press_does_one_at_a_time){
    FLook A=FLook::Of(0x01234567u),B=FLook::Of(0x05432101u),C=FLook::Of(0x02222222u);const uint64 Was=GFrameCounter;GFrameCounter+=5;
    auto* First=Badge::Minted(&A);EXPECT(First!=nullptr);EXPECT(Badge::Minted(&B)==nullptr);EXPECT(Badge::Minted(&A)==First);EXPECT(Badge::Minted(&C,true)!=nullptr);
    GFrameCounter++;EXPECT(Badge::Minted(&B)!=nullptr);GFrameCounter=Was;
}
TEST(badge_is_worn_on_hood_shoulder_and_pack){
    Raid R(NM_ListenServer,true,TEXT("?Bots=1?Guns=0"));auto* P_=R.Join(true);R.Run(.1);Stage::Paths(UWalkMap::Of(R.Mode));Go(R,P_);R.Run(9);auto* Me=R.Man(0);EXPECT(Me->Active);
    int Near=0,Far=0;ARunner* Mate=nullptr;
    for(TActorIterator<ARunner> I(R.W);I;++I){
        if(*I==Me||!I->Active)continue;const double D=FVector::Dist(I->GetActorLocation(),Me->ViewOrigin());
        if(D>3200){Far+=I->Pins.Num();continue;}if(D>2400||I->CrewId!=Me->CrewId)continue;
        Near++;Mate=*I;EXPECT(I->Pins.Num()==3);if(I->Pins.Num()!=3)continue;
        FLook L=I->Emblem.Look;for(int k=0;k<3;k++){auto* P=I->Pins[k].Get();EXPECT(P->IsVisible()&&!P->CastShadow&&P->GetStaticMesh()==Badge::Minted(&L));}
    }
    EXPECT(Near==2);EXPECT(Far==0);if(!Mate)return;
    // In every pose it lies on the cloth: as far from its bone as in the workshop, and looking outwards.
    double Off=0;Mate->DetachFromControllerPendingDestroy();
    for(int f=0;f<360;f++){
        const FVector Go=Mate->GetActorForwardVector().RotateAngleAxis(f<120?0:f<240?90:180,FVector::UpVector);if(f>40)Mate->AddMovementInput(Go,1);if(f==200)Mate->Crouch();R.Run(1/60.,1/60.);
        const FVector Neck=Bone(Mate,TEXT("neck_01")),Chest=Bone(Mate,TEXT("spine_05")),Arm=Bone(Mate,TEXT("upperarm_l"));const FVector Speed=Mate->GetVelocity()/60.;
        const double Reach[3]={FVector::Dist(Mate->Pins[0]->GetComponentLocation(),Chest),FVector::Dist(Mate->Pins[1]->GetComponentLocation(),Arm),FVector::Dist(Mate->Pins[2]->GetComponentLocation(),Chest)};
        const double Want[3]={19.73,8.36,42.0};for(int k=0;k<3;k++)Off=std::max(Off,std::abs(Reach[k]-Want[k]));
        const FVector Side=(Arm-Bone(Mate,TEXT("upperarm_r"))).GetSafeNormal(),Up=(Neck-Bone(Mate,TEXT("spine_03"))).GetSafeNormal(),Turn=FVector::CrossProduct(Side,Up).GetSafeNormal(),Ahead=(Turn|Mate->GetActorForwardVector())>0?Turn:-Turn;
        EXPECT((Way(Mate->Pins[0])|Ahead)>.5);EXPECT((Way(Mate->Pins[1])|(Side+Up).GetSafeNormal())>.45);EXPECT((Way(Mate->Pins[2])|Ahead)<-.8);
    }
    EXPECT(Off<4.5);        // the chest goes down by thirteen centimetres in the first frame of crouching: whatever is a frame late shows here
    Note=Text("%d mates wear it, nobody far away has one made; in six seconds of running and crouching it leaves its place by %.1f cm at most",Near,Off);
}
// Whoever lost theirs has a disc of tin on the patch, and nothing else. When it is back, all three are.
TEST(badge_that_is_gone_leaves_a_disc_of_tin){
    Raid R(NM_ListenServer,true,TEXT("?Bots=1?Guns=0"));auto* P=R.Join(true);R.Run(.1);Stage::Paths(UWalkMap::Of(R.Mode));Go(R,P);R.Run(9);auto* Me=R.Man(0);ARunner* Mate=nullptr;for(TActorIterator<ARunner> I(R.W);I;++I)if(*I!=Me&&I->Active&&I->CrewId==Me->CrewId&&I->Pins.Num()==3)Mate=*I;
    EXPECT(Mate!=nullptr);if(!Mate)return;const FString Was=Mate->Crest;
    auto Worn=[&]{return Shown(Mate);};EXPECT(Worn()==7);
    Mate->Tin=true;Mate->PinOn(FString());R.Run(.2);EXPECT(Worn()==2);EXPECT(Mate->Pins[1]->GetStaticMesh()==Badge::Minted(nullptr));
    Mate->Tin=false;Mate->PinOn(Was);R.Run(.2);EXPECT(Worn()==7);EXPECT(Mate->Pins[1]->GetStaticMesh()!=Badge::Minted(nullptr));
    // One's own is not in one's own way: from inside one's head one does not see it.
    if(Me->Pins.Num())for(auto& P:Me->Pins)EXPECT(!P->IsVisible());
}
// In front of the mirror one wears what one would go in with.
TEST(badge_shows_in_the_mirror){
    Raid R(NM_Standalone,true,TEXT("?Bots=0?Guns=0"));auto* P=R.Join(true);R.Run(.5);auto* Me=R.Man(0);auto* L=P->Profile.Get();const FString Before=L->Founded;L->Founded.Reset();L->TakenBy=L->Wears=0;
    P->Screen=7;R.Run(.3);EXPECT(Me->GetMesh()->IsVisible());EXPECT(Shown(Me)==0);
    FRandomStream D(9);FBadge B;B.Look=Badge::Roll(D);B.Name=TEXT("LAST TRAM");EXPECT(L->Founds(B));R.Run(.2);EXPECT(Shown(Me)==7);
    // It is where one would put it: the brooch below the chin on the left, the patch on the left shoulder, the plate behind.
    if(Me->Pins.Num()==3){const FTransform T=Me->GetActorTransform();const FVector A=T.InverseTransformPosition(Me->Pins[0]->GetComponentLocation()),S=T.InverseTransformPosition(Me->Pins[1]->GetComponentLocation()),K=T.InverseTransformPosition(Me->Pins[2]->GetComponentLocation());
        EXPECT(A.X>6&&A.Y<-4&&A.Y>-16);EXPECT(S.Y<-16&&FMath::Abs(S.X)<14);EXPECT(K.X<-24&&FMath::Abs(K.Y)<12);EXPECT(A.Z>30&&S.Z>30&&K.Z<A.Z);Note=Text("hood %.0f %.0f %.0f, shoulder %.0f %.0f %.0f, pack %.0f %.0f %.0f cm from the middle",A.X,A.Y,A.Z,S.X,S.Y,S.Z,K.X,K.Y,K.Z);}
    L->TakenBy=3;R.Run(.2);EXPECT(Shown(Me)==2);L->TakenBy=0;R.Run(.2);EXPECT(Shown(Me)==7);L->Founded=Before;
}
// Something in there wears it on its chest. When that falls, the badge lies on the floor.
TEST(badge_swings_on_whatever_took_it){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0?Guns=1"));auto* P=R.Join(true);R.Run(.2);Go(R,P);R.Run(.5);auto* Me=R.Man(0);ASentry* It=nullptr;
    for(TActorIterator<ASentry> I(R.W);I;++I)if(I->Grade<=1&&I->Hull>0&&!I->Dummy&&I->HostBody){It=*I;break;}
    EXPECT(It!=nullptr);if(!It)return;
    EXPECT(Me->Active);Me->TeleportTo(It->GetActorLocation()+It->GetActorForwardVector()*260+FVector(0,0,10),(-It->GetActorForwardVector()).Rotation(),false,true);
    FRandomStream D(12);FBadge B;B.Look=Badge::Roll(D);B.Name=TEXT("LAST TRAM");B.Seal=4711;B.Number=3;B.Owner=TEXT("TAMSIN");It->Crest=B.Text();It->OnRep_Crest();GFrameCounter+=2;
    double Low=0,High=0,Drop=0;int Seen=0;
    for(int f=0;f<300&&It->Hull>0;f++){
        Me->Hp=100;R.Run(1/60.,1/60.);if(!It->Pin||!It->Pin->IsVisible())continue;Seen++;Low=std::min(Low,double(It->Dangle));High=std::max(High,double(It->Dangle));
        const FVector Pin=It->Pin->GetComponentLocation(),Pipe=(It->HostBody->GetSocketLocation(TEXT("spine_05"))*.7+It->HostBody->GetSocketLocation(TEXT("spine_04"))*.3);Drop=std::max(Drop,std::abs(FVector::Dist(Pin,Pipe)-23.5));
        EXPECT((Way(It->Pin)|It->GetActorForwardVector())>.2);
    }
    EXPECT(Seen>250);EXPECT(Low>=-.0601&&High<=.7001);EXPECT(Drop<9);
    const int Bags=[&]{int n=0;for(TActorIterator<ABoxCache> I(R.W);I;++I)n+=I->Medals.Num();return n;}();EXPECT(Bags==0);
    It->Strike(Me,9999);R.Run(1);EXPECT(!It->Pin->IsVisible());
    ABoxCache* Bag=nullptr;for(TActorIterator<ABoxCache> I(R.W);I;++I)if(I->Medals.Num())Bag=*I;EXPECT(Bag!=nullptr);if(!Bag)return;
    EXPECT(Bag->Coins.Num()==1&&Bag->Coins[0]->IsVisible());EXPECT((Way(Bag->Coins[0])|FVector::UpVector)>.95);EXPECT(Bag->Coins[0]->GetStaticMesh()==Badge::Minted(&B.Look));
    Bag->Medals.Reset();Bag->Changed();EXPECT(!Bag->Coins[0]->IsVisible());
    Note=Text("seen in %d of 300 frames, swings from %.0f to %.0f degrees",Seen,Low*57.3,High*57.3);
}

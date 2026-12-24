// What a hit does: to a guard, to another courier, and to the one who is hit.
#include "stage.h"
#include "Raid.h"
#include "Walk.h"
#include "Flinch.h"
#include "Rounds.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
using namespace Stage;
namespace {
struct Ring{
    Raid R{NM_ListenServer,true,TEXT("?Bots=0")};ARelayPilot* P=nullptr;ARunner* M=nullptr;ASentry* G=nullptr;ARunner* N=nullptr;
    explicit Ring(int Grade=0,bool Other=false){
        P=R.Join(true);if(Other)R.Join(false);R.Run(.6);Stage::Paths(UWalkMap::Of(R.Mode));P->Pick(0);R.Run(.5);M=R.Man(0);if(Other){N=R.Man(1);N->Enter(0,0,0,2,0,false);}
        for(auto* S:R.Find<ASentry>())S->Destroy();M->SetActorLocation(FVector(3300,0,96));P->SetControlRotation(FRotator(0,0,0));M->Invulnerable=0;R.Run(.2);
        if(Other){N->SetActorLocation(FVector(3900,0,96));N->SetActorRotation(FRotator(0,180,0));N->Invulnerable=0;R.Run(.6);}
        else{R.Mode->Post(FVector(3900,0,0),180,Grade,0,true);R.Run(.1);for(auto* S:R.Find<ASentry>())G=S;}
    }
    void Send(const FVector& At,float Power){if(!M->Flight)M->Flight=MakeShared<FFlight>();M->Flight->Air.Reset();const FVector Eye=M->ViewOrigin();M->Flight->Fire(*M,Eye,(At-Eye).GetSafeNormal(),Power,-1,0,0);}
    UTransitMesh* Body(AActor* A) const{return A==G?Cast<UTransitMesh>(G->HostBody):Cast<UTransitMesh>(N->GetMesh());}
};
}
// It bends away from the round, further for a heavier one, and is still again after a second.
TEST(hurt_a_body_answers){
    FFlinch F;F.Hit(FVector(0,-1,0),.75,FVector::ZeroVector,1);double Back=0;for(int i=0;i<60;i++){F.Step(1/60.f);Back=FMath::Max(Back,F.Bend.X);}const double One=FMath::RadiansToDegrees(Back);
    EXPECT(One>5);EXPECT(One<16);EXPECT(FMath::Abs(FMath::RadiansToDegrees(F.Bend.X))<1.2);
    FFlinch L;L.Hit(FVector(0,-1,0),.75,FVector::ZeroVector,3.2f);double Far=0;for(int i=0;i<30;i++){L.Step(1/60.f);Far=FMath::Max(Far,L.Bend.X);}EXPECT(FMath::RadiansToDegrees(Far)>One*2);EXPECT(FMath::RadiansToDegrees(Far)<42);
    FFlinch H;H.Hit(FVector(0,-1,0),.93,FVector::ZeroVector,1);double Neck=0;for(int i=0;i<30;i++){H.Step(1/60.f);Neck=FMath::Max(Neck,H.Nod.X);}EXPECT(FMath::RadiansToDegrees(Neck)>14);
    // The same in one picture a tenth of a second as in ten.
    FFlinch S;S.Hit(FVector(0,-1,0),.75,FVector::ZeroVector,3);for(int i=0;i<12;i++)S.Step(.1f);EXPECT(S.Bend.Size()<.05);
    // From the left it goes to the right, and a shot at one shoulder turns it.
    FFlinch T;T.Hit(FVector(-1,0,0),.75,FVector::ZeroVector,1);T.Step(.05f);EXPECT(T.Bend.Y<0);FFlinch U;U.Hit(FVector(0,-1,0),.8,FVector(18,0,0),1);U.Step(.05f);EXPECT(U.Bend.Z<0);
    Note=Text("a rifle round bends it by %.0f degrees, a shotgun shell by %.0f, one on the head throws that back by %.0f",One,FMath::RadiansToDegrees(Far),FMath::RadiansToDegrees(Neck));
}
TEST(hurt_a_guard){
    Ring T;EXPECT(T.G!=nullptr);if(!T.G)return;auto* B=T.Body(T.G);EXPECT(B!=nullptr);const FVector Was=T.G->GetActorLocation();T.G->Charge=.5f;
    T.Send(T.G->GetActorLocation()+FVector(0,0,25),28);T.R.Run(.12,1/60.);EXPECT(T.G->Hull<60);if(B)EXPECT(B->Flinch.Bend.Size()>.03);
    // The second one takes the other half of it: it loses its feet and its shot.
    T.G->Charge=.6f;T.Send(T.G->GetActorLocation()+FVector(0,0,25),28);T.R.Run(.12,1/60.);EXPECT(T.G->Reels>0);EXPECT(T.G->Charge<=0);EXPECT(T.G->Lame());const double Shoved=T.G->GetActorLocation().X-Was.X;EXPECT(Shoved>4);
    T.R.Run(.8);EXPECT(T.G->Reels<=0);T.Send(T.G->GetActorLocation()+FVector(0,0,25),40);T.R.Run(.15,1/60.);EXPECT(T.G->Hull<=0);T.R.Run(6);EXPECT(!T.G->Dead_);Note=Text("shoved %.0f cm, down after three rounds, still there six seconds later",Shoved);
}
// Half of it in one moment is enough to throw it back.
TEST(hurt_a_heavy_blow){
    Ring T(1);if(!T.G){EXPECT(T.G);return;}const FVector Was=T.G->GetActorLocation();T.Send(T.G->GetActorLocation()+FVector(0,0,20),112);T.R.Run(.7,1/60.);EXPECT(T.G->Hull>0);EXPECT(T.G->GetActorLocation().X>Was.X+20);Note=Text("thrown back by %.0f cm",T.G->GetActorLocation().X-Was.X);
}
TEST(hurt_a_courier){
    Ring T(0,true);if(!T.N){EXPECT(T.N);return;}auto* B=T.Body(T.N);T.N->Hp=100;T.N->Buffer=8;T.M->FlashHit=0;
    T.Send(T.N->GetActorLocation()+FVector(0,0,25),28);T.R.Run(.12,1/60.);EXPECT(T.N->Buffer==0);EXPECT(T.M->HitKind==3);EXPECT(T.M->FlashHit>0);if(B)EXPECT(B->Flinch.Bend.Size()>.03);
    T.R.Run(.5);T.Send(T.N->GetActorLocation()+FVector(0,0,25),28);T.R.Run(.1,1/60.);EXPECT(T.M->HitKind==0);EXPECT(T.N->Hp<100);
}
// The one who is hit: the view is thrown aside, comes back, and for all that time the middle of the screen is where the gun points.
TEST(hurt_oneself){
    Ring T;T.G->Destroy();const FRotator Calm=T.M->HeldAim();T.M->TakeHit(10,T.M->GetWorld()->SpawnActor<AStaticMeshActor>(FVector(3300,800,96),FRotator::ZeroRotator));double Most=0;
    for(int i=0;i<40;i++){T.R.Run(1/60.-1e-5,1/60.);const FRotator D=(T.M->HeldAim()-Calm).GetNormalized();Most=FMath::Max(Most,FMath::Sqrt(D.Yaw*D.Yaw+D.Pitch*D.Pitch));}
    const FRotator D=(T.M->HeldAim()-Calm).GetNormalized();Note=Text("thrown by %.2f degrees, %.2f left after two thirds of a second",Most,FMath::Sqrt(D.Yaw*D.Yaw+D.Pitch*D.Pitch));EXPECT(Most>.25);EXPECT(Most<1.6);EXPECT(FMath::Abs(D.Yaw)<.1);
}

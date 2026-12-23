// Checks of the stand-in itself: if these fail, no other result here means anything.
#include "stage.h"
using namespace Stage;
static UStaticMeshComponent* Block(UWorld* W,FVector At,FVector Size,FRotator Turn=FRotator::ZeroRotator){auto* A=W->SpawnActor<AStaticMeshActor>(At,Turn);auto* C=A->GetStaticMeshComponent();C->SetStaticMesh(DW::Shape(0));C->SetRelativeScale3D(Size/100);return C;}
static ACharacter* Walker(UWorld* W,FVector At){auto* C=W->SpawnActor<ACharacter>(At,FRotator::ZeroRotator);auto* P=W->SpawnActor<AController>();P->Possess(C);C->GetCharacterMovement()->SetMovementMode(MOVE_Falling);return C;}
TEST(rules_walking_stairs_and_walls){
    Raid R;UWorld* W=R.W;const FVector O(0,0,50000);
    Block(W,O+FVector(0,0,-50),FVector(8000,8000,100));
    auto* C=Walker(W,O+FVector(0,0,120));auto* M=C->GetCharacterMovement();M->MaxWalkSpeed=600;
    EXPECT(R.Until(1,[&]{return M->IsMovingOnGround();}));R.Run(.1);EXPECT_NEAR(C->GetActorLocation().Z-O.Z,88+2.15,1);
    // a run along X at the speed asked for
    for(int i=0;i<60;i++){C->AddMovementInput(FVector(1,0,0));W->Tick_(1/60.f);}EXPECT_NEAR(C->GetVelocity().Size2D(),600,2);
    const double x=C->GetActorLocation().X;for(int i=0;i<60;i++){C->AddMovementInput(FVector(1,0,0));W->Tick_(1/60.f);}EXPECT_NEAR(C->GetActorLocation().X-x,600,6);
    // a wall stops, a slanted approach slides
    Block(W,FVector(C->GetActorLocation().X+300,0,O.Z+200),FVector(20,4000,400));for(int i=0;i<90;i++){C->AddMovementInput(FVector(1,.3,0));W->Tick_(1/60.f);}
    EXPECT(C->GetActorLocation().X<x+600+300);EXPECT(C->GetActorLocation().Y>100);for(int i=0;i<60;i++){C->AddMovementInput(FVector(1,.3,0));W->Tick_(1/60.f);}EXPECT_NEAR(C->GetVelocity().Y,103,9);EXPECT_NEAR(C->GetActorLocation().Z-O.Z,88+2.15,1);
    // ten steps of 18 cm up, a 60 cm ledge does not let anybody up
    C->SetActorLocation(O+FVector(-3000,0,90.2));for(int i=0;i<10;i++)Block(W,O+FVector(-2800+i*30+500,0,9+i*9),FVector(1000,300,18+i*18));
    for(int i=0;i<200;i++){C->AddMovementInput(FVector(1,0,0));W->Tick_(1/60.f);if(C->GetActorLocation().X>O.X-2400)break;}EXPECT_NEAR(C->GetActorLocation().Z-O.Z,180+90.15,1.5);
    C->SetActorLocation(O+FVector(0,2500,90.2));Block(W,O+FVector(300,2500,30),FVector(200,600,60));for(int i=0;i<90;i++){C->AddMovementInput(FVector(1,0,0));W->Tick_(1/60.f);}EXPECT(C->GetActorLocation().X<170);
}
TEST(rules_jump_and_fall){
    Raid R;UWorld* W=R.W;const FVector O(0,0,50000);Block(W,O+FVector(0,0,-50),FVector(4000,4000,100));auto* C=Walker(W,O+FVector(0,0,100));auto* M=C->GetCharacterMovement();R.Until(1,[&]{return M->IsMovingOnGround();});
    const double z=C->GetActorLocation().Z;double top=0,t=0;C->Jump();do{W->Tick_(1/120.f);t+=1/120.;top=std::max(top,C->GetActorLocation().Z-z);}while(!M->IsMovingOnGround()&&t<3);
    EXPECT_NEAR(top,420*420/(2*980.),2);EXPECT_NEAR(t,2*420/980.,.04);
}
TEST(rules_traces){
    Raid R;UWorld* W=R.W;const FVector O(0,0,50000);auto* B=Block(W,O,FVector(100,100,100),FRotator(0,45,0));FHitResult H;
    EXPECT(W->LineTraceSingleByChannel(H,O+FVector(-500,0,0),O+FVector(500,0,0),ECC_Visibility));EXPECT_NEAR(H.Distance,500-70.71,.1);EXPECT(H.GetComponent()==B);
    EXPECT(W->SweepSingleByChannel(H,O+FVector(0,0,500),O+FVector(0,0,0),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(20)));EXPECT_NEAR(H.Distance,500-50-20,.2);EXPECT_NEAR(H.ImpactNormal.Z,1,.001);
    EXPECT(!W->LineTraceSingleByChannel(H,O+FVector(-500,80,0),O+FVector(500,80,0),ECC_Visibility));EXPECT(W->OverlapBlockingTestByChannel(O+FVector(60,0,0),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(30,60)));
    B->SetCollisionResponseToChannel(ECC_Visibility,ECR_Ignore);EXPECT(!W->LineTraceSingleByChannel(H,O+FVector(-500,0,0),O+FVector(500,0,0),ECC_Visibility));
}
TEST(rules_the_hospital_is_solid){
    Raid R(NM_ListenServer,true);UWorld* W=R.W;FHitResult H;
    // the corridor on the ground floor: floor under the feet, a wall on both sides, a ceiling above
    const FVector A(-4000,0,150);EXPECT(W->LineTraceSingleByChannel(H,A,A-FVector(0,0,400),ECC_Visibility));EXPECT_NEAR(H.ImpactPoint.Z,0,3);EXPECT(H.ImpactNormal.Z>.95);
    int Walls=0;for(int i=0;i<40;i++){const FVector P(-6000+i*130,0,150);if(W->LineTraceSingleByChannel(H,P,P+FVector(0,400,0),ECC_Visibility)&&H.Distance<260)Walls++;}EXPECT(Walls>20);
    auto* C=Walker(W,FVector(-6300,0,110));auto* M=C->GetCharacterMovement();EXPECT(R.Until(1,[&]{return M->IsMovingOnGround();}));M->MaxWalkSpeed=600;const double t0=double(clock())/CLOCKS_PER_SEC;for(int i=0;i<300;i++){C->AddMovementInput(FVector(1,0,0));W->Tick_(1/60.f);}
    EXPECT(C->GetActorLocation().X>-5900);EXPECT(C->GetActorLocation().Z>60&&C->GetActorLocation().Z<170);Note=Text("walked to %.0f %.0f %.0f, 300 frames in %.2f s",C->GetActorLocation().X,C->GetActorLocation().Y,C->GetActorLocation().Z,double(clock())/CLOCKS_PER_SEC-t0);
}

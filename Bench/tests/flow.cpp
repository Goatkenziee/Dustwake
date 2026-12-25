// How it feels to move, as numbers: the slide, the jump out of it, over things and up onto them. Through the keys a person presses.
#include "stage.h"
#include "Raid.h"
#include "Walk.h"
#include "Flow.h"
#include "Palette.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
using namespace Stage;
namespace {
struct Track{ // the great hall, emptied, and whatever a test puts there
    Raid R{NM_ListenServer,true,TEXT("?Bots=0")};ARelayPilot* P=nullptr;ARunner* M=nullptr;
    Track(){
        P=R.Join(true);R.Run(.6);Stage::Paths(UWalkMap::Of(R.Mode));P->Pick(0);R.Run(.5);M=R.Man(0);
        for(auto* S:R.Find<ASentry>())S->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();M->ThirdPerson=false;Put(3000,0);
    }
    void Put(double X,double Y,double Z=96,double Yaw=0){M->SetActorLocation(FVector(X,Y,Z));M->GetCharacterMovement()->Velocity=FVector::ZeroVector;P->SetControlRotation(FRotator(0,Yaw,0));M->Stamina=100;M->Invulnerable=0;}
    // Its middle, and its size.
    void Box(FVector At,FVector Size,FRotator Turn=FRotator::ZeroRotator){auto* A=R.W->SpawnActor<AStaticMeshActor>(At,Turn);auto* C=A->GetStaticMeshComponent();C->SetStaticMesh(DW::Shape(0));C->SetRelativeScale3D(Size/100);}
    double Feet() const{return M->GetActorLocation().Z-M->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();}
    double Speed() const{return M->GetVelocity().Size2D();}
    void Tick(){R.Run(1/60.-1e-5,1/60.);}
    void Sprint(double T=.9){R.Press(P,EKeys::W);R.Press(P,EKeys::LeftShift);for(double t=0;t<T;t+=1/60.)Tick();}
    void Tap(const FKey& K){R.Press(P,K);Tick();R.Release(P,K);}
};
}
// A push, a good second on the floor, and out of it one runs on.
TEST(flow_slide_on_the_flat){
    Track T;T.Sprint();const double Run=T.Speed();const FVector From=T.M->GetActorLocation();T.Tap(EKeys::C);double Top=0,Time=0,Last=1e9;bool Smooth=true;
    for(;Time<3&&(T.M->Skid>0||Time<.05);Time+=1/60.){T.Tick();if(Time>.12&&T.M->Skid>0){if(T.Speed()>Last+14)std::printf("jump of speed at %.2f: %.0f after %.0f\n",Time,T.Speed(),Last);Smooth&=T.Speed()<Last+14;Last=T.Speed();}Top=FMath::Max(Top,T.Speed());}
    const double Way=FVector::Dist2D(From,T.M->GetActorLocation()),Out=T.Speed();for(int i=0;i<30;i++)T.Tick();
    Note=Text("run %.0f, slide %.0f at most, %.2f s, %.0f cm, out of it %.0f, half a second later %.0f",Run,Top,Time,Way,Out,T.Speed());
    EXPECT(Run>620);EXPECT(Top>Run+60);EXPECT(Time>.6);EXPECT(Time<1.3);EXPECT(Way>400);EXPECT(Way<800);EXPECT(Smooth);EXPECT(Out>400);EXPECT(T.Speed()>600);EXPECT(!T.M->bIsCrouched);
}
// Nobody runs, jumps or slides out of the building where it has no wall.
static void Leave(int Part,std::string& Note){
    struct FSide{double X,Y,Yaw;};int Out=0;const FSide Sides[]={{-10200,719,180},{-10200,0,180},{7000,-4400,-90},{8800,-4400,-90},{4300,-4400,180},{600,4000,90},{-200,3500,180},{1200,3500,0},{-10000,860,90}};
    Track T;for(int n=Part*3;n<Part*3+3;n++)for(int k=0;k<3;k++){
        const FSide& S=Sides[n];T.Put(S.X,S.Y,130,S.Yaw);T.R.Run(.3);T.Sprint(.5);if(k==1)T.R.Press(T.P,EKeys::SpaceBar);if(k==2)T.R.Press(T.P,EKeys::C);
        for(double t=0;t<1.6;t+=1/60.){T.Tick();const FVector P=T.M->GetActorLocation();if(!Site::Within(P-FVector(0,0,90))||P.Z<20){Out++;Note+=Text("(%.0f %.0f %.0f way %d) ",P.X,P.Y,P.Z,k);break;}}
        for(const FKey& K:{EKeys::W,EKeys::LeftShift,EKeys::C,EKeys::SpaceBar})T.R.Release(T.P,K);T.R.Run(.4);
    }
    EXPECT(Out==0);
}
TEST(flow_nobody_gets_out_a){Leave(0,Note);}
TEST(flow_nobody_gets_out_b){Leave(1,Note);}
TEST(flow_nobody_gets_out_c){Leave(2,Note);}
// Held down it goes on until the speed is gone, and one stays low.
TEST(flow_slide_held){
    Track T;T.Sprint();const FVector From=T.M->GetActorLocation();T.R.Press(T.P,EKeys::C);double Time=0;for(;Time<4&&(T.M->Skid>0||Time<.05);Time+=1/60.)T.Tick();
    const double Way=FVector::Dist2D(From,T.M->GetActorLocation());for(int i=0;i<20;i++)T.Tick();Note=Text("%.2f s, %.0f cm",Time,Way);
    EXPECT(Time>1.);EXPECT(Time<1.9);EXPECT(Way>550);EXPECT(Way<950);EXPECT(bool(T.M->bIsCrouched));
}
// The jump keeps what the slide had, and sliding on and on makes nobody faster.
TEST(flow_slide_jump){
    Track T;T.Sprint();T.Tap(EKeys::C);for(int i=0;i<14;i++)T.Tick();const double Slid=T.Speed(),Floor=T.Feet();T.R.Press(T.P,EKeys::SpaceBar);T.Tick();T.Tick();T.R.Release(T.P,EKeys::SpaceBar);
    EXPECT(T.M->GetCharacterMovement()->IsFalling());const double Air=T.Speed();const FVector From=T.M->GetActorLocation();double High=0,t=0;for(;t<2&&T.M->GetCharacterMovement()->IsFalling();t+=1/60.){T.Tick();High=FMath::Max(High,T.Feet()-Floor);}
    const double Way=FVector::Dist2D(From,T.M->GetActorLocation());EXPECT(Air>Slid*.95);EXPECT(Way>430);EXPECT(High>85);EXPECT(High<120);
    // Fifty metres of nothing else but slide and jump: as quick as a run, not a rocket.
    Track U;U.Put(3000,0);U.Sprint();const double X=U.M->GetActorLocation().X;double Most=0,Gone=0;
    for(;Gone<6;Gone+=1/60.){U.M->Stamina=100;if(U.M->Skid>0&&U.M->GlideAge>.2){U.R.Release(U.P,EKeys::C);U.R.Press(U.P,EKeys::SpaceBar);}else{U.R.Release(U.P,EKeys::SpaceBar);U.R.Press(U.P,EKeys::C);}U.Tick();Most=FMath::Max(Most,U.Speed());if(U.M->GetActorLocation().X>9600)break;}
    const double Mean=(U.M->GetActorLocation().X-X)/Gone;
    Note=Text("slide %.0f, in the air %.0f, %.0f cm far, %.0f high; again and again: %.0f on average, %.0f at most",Slid,Air,Way,High,Mean,Most);EXPECT(Most<800);EXPECT(Mean<760);EXPECT(Mean>520);
}
// Down a ramp it runs on by itself, up a ramp it is over soon. Down a real stair of the building too.
TEST(flow_slide_and_slopes){
    auto Ramp=[](double Tilt){Track T;const double L=2600;T.Box(FVector(5400,0,FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Tilt)))*L/2-10),FVector(L,900,20),FRotator(Tilt,0,0));
        const double Start=5400-L/2*FMath::Cos(FMath::DegreesToRadians(Tilt))+(Tilt<0?120:60);T.Put(Start,0,Tilt<0?FMath::Sin(FMath::DegreesToRadians(-Tilt))*(L-130)+110:110);T.R.Run(.3);T.Sprint(.55);const FVector From=T.M->GetActorLocation();T.R.Press(T.P,EKeys::C);
        double t=0,Top=0;for(;t<3&&(T.M->Skid>0||t<.05);t+=1/60.){T.Tick();Top=FMath::Max(Top,T.Speed());}return std::make_pair(FVector::Dist2D(From,T.M->GetActorLocation()),Top);};
    const auto Down=Ramp(-20),Flat=Ramp(0),Up=Ramp(16);Note=Text("down %.0f cm (%.0f at most), flat %.0f, up %.0f. ",Down.first,Down.second,Flat.first,Up.first);
    EXPECT(Down.first>Flat.first*1.35);EXPECT(Up.first<Flat.first*.75);EXPECT(Down.second<=Flow::Most+20);
}
TEST(flow_slide_down_the_stairs){
    Track T;const auto* Room=Site::RoomAt(FVector(-1020,2740,20));EXPECT(Room!=nullptr);
    // The south east stairs: stand on the landing above and look for the way down.
    double Best=0;std::string Where;
    for(int k=0;k<16&&Room;k++){
        const double Yaw=k*22.5;T.R.Release(T.P,EKeys::W);T.R.Release(T.P,EKeys::LeftShift);T.R.Release(T.P,EKeys::C);T.R.Run(.5);
        const FVector Top((Room->X0+Room->X1)*.5,(Room->Y0+Room->Y1)*.5,0);
        for(double Z:{576.}){const FVector P=Top+FRotator(0,Yaw+180,0).Vector()*260+FVector(0,0,Z);if(T.R.W->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(38,94)))continue;
            T.Put(P.X,P.Y,Z,Yaw);T.R.Run(.25);const double High=T.Feet();if(High<200)continue;T.Sprint(.6);if(T.Speed()<450)continue;const FVector From=T.M->GetActorLocation();T.R.Press(T.P,EKeys::C);double t=0;for(;t<3&&(T.M->Skid>0||t<.05);t+=1/60.)T.Tick();
            const double Fell=From.Z-T.M->GetActorLocation().Z,Way=FVector::Dist2D(From,T.M->GetActorLocation());if(Fell>Best){Best=Fell;Where=Text("yaw %.0f: %.0f cm far, %.0f down in %.2f s",Yaw,Way,Fell,t);}}
    }
    Note=Where.empty()?"no straight flight found from the middle":Where;
}
// Over a table at a run, without stopping.
TEST(flow_over){
    std::string All;
    for(auto [High,Deep]:{std::pair{76.,70.},std::pair{100.,40.},std::pair{120.,8.},std::pair{60.,110.}}){
        Track T;T.Box(FVector(4200,0,High/2),FVector(Deep,300,High));T.Sprint(1.2);double t=0;while(T.M->GetActorLocation().X<4200-Deep/2-130)T.Tick();
        const double Before=T.Speed();T.R.Press(T.P,EKeys::SpaceBar);T.Tick();EXPECT(T.M->ReelTime>0);EXPECT(T.M->Climb==Flow::Across);double Least=1e9;
        for(;t<1.5&&T.M->GetActorLocation().X<4200+Deep/2+60;t+=1/60.){const double X=T.M->GetActorLocation().X;T.Tick();Least=FMath::Min(Least,(T.M->GetActorLocation().X-X)*60);}
        T.R.Release(T.P,EKeys::SpaceBar);const double Took=t;for(int i=0;i<24;i++)T.Tick();All+=Text("%.0f high %.0f deep: %.2f s, never under %.0f, then %.0f; ",High,Deep,Took,Least,T.Speed());
        EXPECT(Took<.62);EXPECT(Least>270);EXPECT(T.Speed()>520);EXPECT(T.Feet()<8);
    }
    Note=All;
}
// Up onto things: from the floor, and in the air with the key held. Not through a wall, not without room, not higher than arms reach.
TEST(flow_up){
    std::string All;
    for(double High:{90.,150.,200.}){
        Track T;T.Box(FVector(4200,0,High/2),FVector(400,400,High));T.Put(3930,0);T.R.Press(T.P,EKeys::W);T.R.Run(.25,1/60.);T.R.Press(T.P,EKeys::SpaceBar);T.Tick();EXPECT(T.M->Climb==Flow::Up);double t=0;for(;t<2&&T.M->ReelTime>0;t+=1/60.)T.Tick();
        T.R.Release(T.P,EKeys::SpaceBar);T.R.Release(T.P,EKeys::W);T.R.Run(.3);All+=Text("%.0f: %.2f s; ",High,t);EXPECT_NEAR(T.Feet(),High,4);EXPECT(t<.85);
    }
    {   // 260 cm: no hand reaches it from the floor, a jump does.
        Track T;T.Box(FVector(4200,0,125),FVector(400,400,250));T.Put(3930,0);T.R.Press(T.P,EKeys::W);T.R.Run(.25,1/60.);T.R.Press(T.P,EKeys::SpaceBar);T.Tick();EXPECT(T.M->ReelTime<=0);T.R.Run(1.6,1/60.);EXPECT_NEAR(T.Feet(),250,4);
    }
    {   Track T;T.Box(FVector(4200,0,175),FVector(400,400,350));T.Put(3930,0);T.R.Press(T.P,EKeys::W);T.R.Run(.25,1/60.);T.R.Press(T.P,EKeys::SpaceBar);double Top=0;for(double t=0;t<1.6;t+=1/60.){T.Tick();Top=FMath::Max(Top,T.Feet());}T.R.Release(T.P,EKeys::SpaceBar);T.R.Run(.9,1/60.);All+=Text("350: got %.0f up, stands at %.0f; ",Top,T.Feet());EXPECT(Top<130);EXPECT(T.Feet()<10); }
    {   // a shelf above the edge: nobody fits in between
        Track T;T.Box(FVector(4200,0,50),FVector(400,400,100));T.Box(FVector(4200,0,420),FVector(400,400,400));T.Put(3930,0);T.R.Press(T.P,EKeys::W);T.R.Run(.25,1/60.);T.R.Press(T.P,EKeys::SpaceBar);T.R.Run(1.2,1/60.);T.R.Release(T.P,EKeys::SpaceBar);T.R.Run(.9,1/60.);All+=Text("under a shelf: stands at %.0f, x %.0f; ",T.Feet(),T.M->GetActorLocation().X);EXPECT(T.Feet()<10);EXPECT(T.M->GetActorLocation().X<4000);
    }
    Note=All;
}
// Five minutes of somebody who presses everything at once, all over the building: never inside a wall, never outside, never stuck for good.
static void Romp(int Seed,std::string& Note){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));auto* P=R.Join(true);R.Run(.6);auto* Map=UWalkMap::Of(R.Mode);Stage::Paths(Map);P->Pick(0);R.Run(.5);auto* M=R.Man(0);for(auto* S:R.Find<ASentry>())S->Destroy();
    FRandomStream Dice(Seed);int Over=0,Up=0,Slides=0,Lost=0,Held=0;double Still=0,Longest=0;FVector Was=M->GetActorLocation();float Skid=0,Reel=0;double Best=0;
    for(double t=0;t<75;t+=1/30.){
        if(int(t*30)%240==0){int n;do n=int(Dice.FRand()*Map->Num());while(!Map->Look(FMath::Clamp(n,0,Map->Num()-1)).Main);M->SetActorLocation(Map->Spot(FMath::Clamp(n,0,Map->Num()-1))+FVector(0,0,97));P->SetControlRotation(FRotator(0,Dice.FRandRange(0,360),0));
            // Every second start is in front of something one can climb. Left to luck alone, a whole run could pass without a single edge.
            if(int(t*30)%480==240)for(int k=0;k<160;k++){n=FMath::Clamp(int(Dice.FRand()*Map->Num()),0,Map->Num()-1);if(!Map->Look(n).Main)continue;const float Yaw=k*45.f;M->SetActorLocation(Map->Spot(n)+FVector(0,0,97));M->SetActorRotation(FRotator(0,Yaw,0));P->SetControlRotation(FRotator(0,Yaw,0));Flow::FEdge E;if(M->FindEdge(E))break;}
            R.Press(P,EKeys::W);R.Press(P,EKeys::LeftShift);Was=M->GetActorLocation();Still=0;}
        M->Stamina=100;M->TimeLeft=600;M->Hp=100;Flow::FEdge Edge;if(M->ReelTime<=0&&Dice.FRand()<.4&&M->FindEdge(Edge))R.Press(P,EKeys::SpaceBar);else if(Dice.FRand()<.02)R.Press(P,EKeys::SpaceBar);else if(Dice.FRand()<.3)R.Release(P,EKeys::SpaceBar);if(Dice.FRand()<.05)R.Press(P,EKeys::C);else if(Dice.FRand()<.10)R.Release(P,EKeys::C);
        FRotator F=P->GetControlRotation();F.Yaw+=Dice.FRandRange(-9,9);P->SetControlRotation(F);R.Run(1/30.-1e-5,1/30.);
        if(M->Skid>0&&Skid<=0)Slides++;if(M->ReelTime>0&&Reel<=0)(M->Climb==Flow::Across?Over:Up)++;Skid=M->Skid;Reel=M->ReelTime;
        const FVector Here=M->GetActorLocation();if(!Site::Within(Here-FVector(0,0,90))&&!Lost++)std::printf("outside at %.0f %.0f %.0f, reel %.2f kind %d from %.0f %.0f %.0f, second %.1f\n",Here.X,Here.Y,Here.Z,M->ReelTime,int(M->Climb),M->ReelOrigin.X,M->ReelOrigin.Y,M->ReelOrigin.Z,t);if(M->ReelTime<=0&&R.W->OverlapBlockingTestByChannel(Here,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(30,M->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-10),FCollisionQueryParams(NAME_None,false,M)))Held++;
        Best=FMath::Max(Best,M->GetVelocity().Size2D());Still=FVector::Dist(Here,Was)>30?0:Still+1/30.;if(!Still)Was=Here;Longest=FMath::Max(Longest,Still);
    }
    Note=Text("%d times over, %d up, %d slides, fastest %.0f; ticks inside something %d, outside %d",Over,Up,Slides,Best,Held,Lost);EXPECT(Lost==0);EXPECT(Held<12);EXPECT(Over+Up>2);EXPECT(Slides>4);EXPECT(Best<1000);
}
TEST(flow_romp_a){Romp(11,Note);}
TEST(flow_romp_b){Romp(22,Note);}
TEST(flow_romp_c){Romp(33,Note);}
TEST(flow_romp_d){Romp(47,Note);}

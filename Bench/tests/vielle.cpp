// The hunter of Saint Cecilia. She sleeps, she plays, she listens, she winds herself up and she runs. Every one of those has to be something a person can read and answer.
#include "stage.h"
#include "Raid.h"
#include "Walk.h"
#include "Vielle.h"
#include "VielleRig.h"
#include "Earshot.h"
#include "Haul.h"
#include "Arsenal.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
using namespace Stage;
static UWalkMap* Ground(Raid& R){auto* M=R.W->GetSubsystem<UWalkMap>();Stage::Paths(M);return M;}
// A raid with one person in it, nobody else but her, and a person who can take anything.
static ARunner* Alone(Raid& R,double Hp=1000000){auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);Ground(R);for(TActorIterator<ASentry> I(R.W);I;++I)if(I->Grade<4)I->Hull=0;auto* M=R.Man(0);if(Hp>0)M->Hp=M->Maximum=int32(Hp);return M;}
static void Put(Raid& R,ARunner* M,const FVector& Floor,double Yaw=0){const auto* Map=UWalkMap::Of(R.Mode);const int32 n=Map->At(Floor+FVector(0,0,10));M->SetActorLocation(Map->Spot(n)+FVector(0,0,96));R.Pilots[0]->SetControlRotation(FRotator(0,Yaw,0));M->SetActorRotation(FRotator(0,Yaw,0));}
static bool InWall(Raid& R,AVielle* S){const double T=S->Stand()*2,H=(T-46)*.5,G=S->Girth()*.82;return R.W->OverlapAnyTestByObjectType(S->Feet()+FVector(0,0,50+FMath::Max(G+1,H)),FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeCapsule(G,FMath::Max(G+1,H)-3),FCollisionQueryParams(NAME_None,false));}
static const char* Word(uint8 A){static const char* W[]={"asleep","waking","prowl","listening","creep","wind","hunt","shred","spit","broken"};return W[FMath::Min<int>(A,9)];}
// Turns the eyes to a place and pulls the trigger once.
static void Fire(Raid& R,ARunner* M,const FVector& At){const FRotator Aim=(At-M->ViewOrigin()).Rotation();R.Pilots[0]->SetControlRotation(Aim);M->SetActorRotation(FRotator(0,Aim.Yaw,0));M->Magazine=20;M->Reload=0;M->Zoom=M->Aiming=true;M->AimEase=1;M->Trigger(Aim,false,false);}   // over the sights

TEST(vielle_sleeps_beside_a_quiet_person){
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* V=AVielle::Of(R.W);EXPECT(V!=nullptr);if(!V)return;
    const auto* Room=Site::RoomAt(V->Feet()+FVector(0,0,60));EXPECT(Room&&FString(Room->Name)==TEXT("Nursery"));EXPECT(V->Act==AVielle::Asleep);EXPECT(!InWall(R,V));
    Put(R,M,V->Feet()+FVector(260,60,0));M->Crouch();R.Run(12);EXPECT(V->Act==AVielle::Asleep);const float Calm=V->Unrest;
    // Boots next to her bed are another thing.
    double Peak=0;for(int i=0;i<30*3&&V->Act==AVielle::Asleep;i++){M->FastRun=true;M->UnCrouch();M->GetCharacterMovement()->Velocity=FVector(0,636,0);R.Run(1/30.);Peak=FMath::Max(Peak,double(V->Unrest));}
    Note=Text("restless %.2f beside somebody who crouches, %.2f beside somebody who runs, room %s",Calm,Peak,Room?Bench::Narrow(Room->Name).c_str():"none");
    EXPECT(Calm<.1f);EXPECT(Peak>.2||V->Act!=AVielle::Asleep);
}
TEST(vielle_a_shot_wakes_her_and_the_bells){
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* V=AVielle::Of(R.W);if(!V){EXPECT(V);return;}
    auto* S=ARaidState::Of(R.Mode);EXPECT(!S->Tolling());Put(R,M,V->Feet()+FVector(420,60,0));R.Run(.4);
    int n=0;while(V->Act==AVielle::Asleep&&n<12){M->SendNoise(3600);n++;R.Run(.2);}
    EXPECT(n>=1&&n<=4);R.Run(.5);EXPECT(S->Tolling());const float Came=S->Age();
    // Everybody hears it, and nobody gets out sooner for it. After a minute the house is quiet again and she is still up.
    for(int32 i=1;i<=DW::Louds();i++){EXPECT(!S->Open(i));EXPECT_NEAR(S->OpensIn(i)+S->Age(),S->Soon(i)?ARaidState::Early:ARaidState::Late,.2);}
    for(auto* G:R.Find<ASentry>())G->Destroy();Put(R,M,FVector(-9200,120,0));M->Crouch();
    double Quiet=0;while(Quiet<120&&S->Tolling()){R.Run(1);Quiet+=1;}
    EXPECT_NEAR(Quiet,ARaidState::Toll,3);EXPECT(V->Act!=AVielle::Asleep);EXPECT(S->Phase()==0);
    Note=Text("woke after %d shots at %.0f s, the house tolls for %.0f s, the first ways out still wake at %.0f s",n,Came,Quiet,S->Age()+FMath::Min(S->OpensIn(1),S->OpensIn(2)));
}
TEST(vielle_wakes_with_the_bells){
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* V=AVielle::Of(R.W);if(!V){EXPECT(V);return;}Put(R,M,FVector(-9200,120,0));
    R.Run(3);EXPECT(V->Act==AVielle::Asleep);R.W->Time_+=ARaidState::Bells;R.Run(1);EXPECT(V->Act==AVielle::Waking);
    EXPECT(R.Until(6,[&]{return V->Act==AVielle::Prowl;}));
}
TEST(vielle_walks_the_building){
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* V=AVielle::Of(R.W);if(!V){EXPECT(V);return;}
    // She looks for somebody at the other end of the house: out of the nursery, down the stairs, along the corridors.
    Put(R,M,FVector(-5000,-2400,0));M->Crouch();V->Wake(FVector::ZeroVector,true);FVector Last=V->Feet();double Way=0,Deep=0;int In=0,Air=0,N=0,Rooms=0;const Site::FRoom* Was=nullptr;std::string W;
    for(int t=0;t<30*110;t++){R.W->Tick_(1/30.f);const FVector F=V->Feet();Way+=FVector::Dist2D(F,Last);Last=F;Deep=FMath::Max(Deep,480-F.Z);if(V->Wound()||V->Act==AVielle::Creep||V->Act==AVielle::Listening){V->Turn(AVielle::Prowl);V->Known.Reset();V->Rumour=0;V->Prey.Reset();}
        if(t%6)continue;N++;if(InWall(R,V)){if(In++<4)W+=Text("wall at %.0f %.0f %.0f, ",F.X,F.Y,F.Z);}FHitResult H;Air+=!R.W->LineTraceSingleByObjectType(H,F+FVector(0,0,40),F-FVector(0,0,60),FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false));
        const auto* Here=Site::RoomAt(F+FVector(0,0,60));if(Here&&Here!=Was){Rooms++;Was=Here;}}
    EXPECT(In==0);EXPECT(Air==0);EXPECT(Way>4000);EXPECT(Rooms>=3);Note=W+Text("%.0f m in 110 s, %d rooms, %d of %d looks in a wall, %d in the air, %.0f cm down",Way/100,Rooms,In,N,Air,Deep);
}
TEST(vielle_stops_playing_before_she_comes){
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* V=AVielle::Of(R.W);if(!V){EXPECT(V);return;}
    // In the long corridor, thirty metres from her: she walks, she hears, she winds, she runs, she bites.
    V->SetActorLocation(FVector(-6400,0,V->Stand()+2));V->Home=V->Feet();V->SetActorRotation(FRotator(0,0,0));Put(R,M,FVector(-3400,0,0),180);M->Crouch();V->Act=AVielle::Prowl;V->Clock=0;
    std::string Acts="prowl";uint8 Was=V->Act;double Winds=0,Bite=-1,Seen=-1;const int Start=M->Hp;double t=0;
    for(;t<40&&Bite<0;t+=1/60.){if(t>1&&M->bIsCrouched)M->UnCrouch();R.W->Tick_(1/60.f);if(V->Act!=Was){Was=V->Act;Acts+=Text(" %.1f %s",t,Word(Was));if(Seen<0)Seen=t;}Winds+=V->Act==AVielle::Wind?1/60.:0;if(M->Hp<Start)Bite=t;}
    Note=Acts+Text("; wound for %.1f s, first bite %.1f s after she had noticed something",Winds,Bite-Seen);
    EXPECT(Bite>0);EXPECT(Winds>=1.5);EXPECT(Bite-Seen>3.2);
}
TEST(vielle_can_be_rolled_away_from){
    // She rears up for a third of a second. Whoever rolls aside in that moment is not touched; whoever stands there is.
    int Hurt[2]={};for(int Roll=0;Roll<2;Roll++){
        Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* V=AVielle::Of(R.W);if(!V){EXPECT(V);return;}
        V->SetActorLocation(FVector(-5000,0,V->Stand()+2));V->SetActorRotation(FRotator(0,0,0));Put(R,M,FVector(-4780,0,0),180);R.Run(.3);M->Stamina=100;
        auto& K=V->Known.AddDefaulted_GetRef();K.Who=M;K.At=M->GetActorLocation();K.Sure=1.5f;K.Gone=0;V->Spring=1;V->Turn(AVielle::Shred);const int Start=M->Hp;
        for(double t=0;t<1.7;t+=1/60.){if(Roll&&t>.14&&t<.17)M->Dodge(FVector(0,1,0));R.W->Tick_(1/60.f);}
        Hurt[Roll]=Start-M->Hp;
    }
    Note=Text("standing still %d, rolling %d",Hurt[0],Hurt[1]);EXPECT(Hurt[0]>=39);EXPECT(Hurt[1]<=13);
}
TEST(vielle_runs_down_and_the_crank_breaks){
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* V=AVielle::Of(R.W);if(!V){EXPECT(V);return;}
    V->SetActorLocation(FVector(-6400,0,V->Stand()+2));V->SetActorRotation(FRotator(0,0,0));Put(R,M,FVector(-4900,-60,0),180);R.Run(.2);
    auto& K=V->Known.AddDefaulted_GetRef();K.Who=M;K.At=M->GetActorLocation();K.Sure=1.5f;V->Spring=1;V->PreyAt=K.At;V->Turn(AVielle::Hunt);
    const bool Winds=R.Until(14,[&]{return V->Act==AVielle::Wind;},1/60.);EXPECT(Winds);const double Ran=1-V->Spring;(void)Ran;
    // While she winds, the hub is out at her side and open. Shoot it.
    const bool Open=R.Until(1.6,[&]{return V->Body->Open();},1/60.);EXPECT(Open);
    int n=0;const float Hull=V->Hull;M->SetActorLocation(V->Body->HubAt()+(V->Body->HubAt()-V->GetActorLocation()).GetSafeNormal2D()*300+FVector(0,0,-20));
    for(int i=0;i<30&&V->Act==AVielle::Wind;i++){Fire(R,M,V->Body->HubAt());n++;R.Run(.0667,1/60.);}
    EXPECT(V->Jam>0);EXPECT(V->Act==AVielle::Broken||V->Jam>0);Note=Text("%d rounds of TIMMY into the hub, hull %.0f to %.0f, hangs for %.1f s",n,Hull,V->Hull,V->Jam);EXPECT(n<=24);
    const bool Again=R.Until(6,[&]{return V->Jam<=0&&V->Act!=AVielle::Broken;});EXPECT(Again);
}
TEST(vielle_strings_tear){
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* V=AVielle::Of(R.W);if(!V){EXPECT(V);return;}
    EXPECT(V->Torn_()==0);const float Quick=V->Legs();
    V->SetActorLocation(FVector(-6400,0,V->Stand()+2));V->SetActorRotation(FRotator(0,0,0));V->Act=AVielle::Listening;V->Seconds=99;Put(R,M,FVector(-5900,0,0),180);R.Run(.5);
    // Into the neck, where the strings run.
    int n=0,Hits=0;while(V->Torn_()<1&&n<80){V->Jam=1;const FVector Eye=V->Body->Eyes(),Neck=FMath::Lerp(V->Body->Chest(),Eye,.62);const float Was=V->Fray;Fire(R,M,Neck);n++;Hits+=V->Fray!=Was||V->Torn_()>0;R.Run(.0667,1/60.);}
    EXPECT(V->Torn_()==1);EXPECT(V->Legs()<Quick);Note=Text("first string after %d rounds, %d of them into the neck, hull %.0f, legs %.2f",n,Hits,V->Hull,V->Legs());EXPECT(Hits>=5);
}
TEST(vielle_dies_and_leaves_what_she_kept){
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* V=AVielle::Of(R.W);if(!V){EXPECT(V);return;}
    V->SetActorLocation(FVector(-5000,0,V->Stand()+2));Put(R,M,FVector(-4600,0,0),180);R.Run(.3);const int Kills=M->Kills;
    V->Strike(M,V->Whole+10);R.Run(.2);EXPECT(V->Hull<=0);EXPECT(M->Kills==Kills+1);
    ABoxCache* Box=nullptr;for(auto* C:R.Find<ABoxCache>())if(C->Kind==Haul::Hoard)Box=C;
    EXPECT(Box!=nullptr);if(!Box)return;EXPECT(Box->Open.Num()==3);EXPECT(Box->Hidden.Num()+Box->Left==0);int Worth=0;for(uint8 T:Box->Open)Worth+=Haul::Worth(T);EXPECT(FVector::Dist2D(Box->GetActorLocation(),V->GetActorLocation())<260);
    // It can be searched like any other thing.
    M->SetActorLocation(Box->GetActorLocation()+FVector(0,70,96));R.Run(.2);EXPECT(M->Near()==Box);
    // She lies there for a while, and nothing about her hurts any more.
    R.Run(6);EXPECT(V->Act!=AVielle::Hunt);EXPECT(!V->Chasing);Note=Text("%d SC in the box",Worth);
}
TEST(vielle_comes_to_the_street){
    Raid R(NM_ListenServer,false,TEXT("?Vielle=-1"));auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);Ground(R);auto* M=R.Man(0);M->Hp=M->Maximum=1000000;M->TimeLeft=100000;
    EXPECT(AVielle::Of(R.W)==nullptr);R.Run(10);EXPECT(AVielle::Of(R.W)==nullptr);R.W->Time_+=216;R.Run(2);auto* V=AVielle::Of(R.W);EXPECT(V!=nullptr);if(!V)return;
    EXPECT(V->Act!=AVielle::Asleep);const double Off=FVector::Dist2D(V->GetActorLocation(),M->GetActorLocation());EXPECT(Off>2000);
    double Near=1e9;R.Until(90,[&]{Near=FMath::Min(Near,FVector::Dist2D(V->GetActorLocation(),M->GetActorLocation()));return Near<900;});Note=Text("appeared %.0f m away, came within %.0f m",Off/100,Near/100);EXPECT(Near<Off*.8);
}
TEST(vielle_near_on_request){
    Raid R(NM_ListenServer,true,TEXT("?Vielle=1"));auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);Ground(R);R.Run(3);auto* V=AVielle::Of(R.W);EXPECT(V!=nullptr);if(!V)return;
    EXPECT(V->Act!=AVielle::Asleep);const double Off=UWalkMap::Of(R.Mode)->Far(V->Feet(),R.Man(0)->GetActorLocation()-FVector(0,0,90));Note=Text("%.0f m to walk",Off/100);EXPECT(Off>600&&Off<5200);
    int n=0;for(auto* X:R.Find<AVielle>())n+=X->Hull>0;EXPECT(n==1);
}
// What one hears: the tune while she looks around, its end when she has noticed something, and one voice less for every string.
static std::vector<int> Told;static void Ears(int32 Take,float,float,bool,const FVector*,float){Told.push_back(Take);}
TEST(vielle_is_heard){
    Bench::Audible=true;Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* V=AVielle::Of(R.W);if(!V||!Ear::Of(M)){Bench::Audible=false;EXPECT(V);EXPECT(Ear::Of(M));return;}
    V->SetActorLocation(FVector(-6400,0,V->Stand()+2));Put(R,M,FVector(-4900,0,0),180);M->Crouch();V->Turn(AVielle::Prowl);
    auto In=[](int T,const Foundry::FSet& S){return T>=S.First&&T<S.First+S.Count;};
    auto Held=[&](double Seconds,uint8 As){Told.clear();UHearing::Spy=&Ears;for(double t=0;t<Seconds;t+=1/60.){V->Act=As;V->Known.Reset();V->Prey.Reset();V->Rumour=0;V->Clock=1;V->Drift=FVector::ZeroVector;V->HasMark=false;V->Pause=9;V->Seconds=99;V->Spring=1;V->PreyGone=0;if(As==AVielle::Hunt){V->Prey=M;V->PreyAt=M->GetActorLocation()+FVector(2400,0,0);}M->Hp=M->Maximum;R.W->Tick_(1/60.f);}UHearing::Spy=nullptr;};
    Held(9,AVielle::Prowl);std::string Keys;int n=0;bool Right=true;const auto Air=Ear::Tune();for(int T:Told)if(In(T,Foundry::VielleNote)){const int k=T-Foundry::VielleNote.First;Right&=k==Air[n%Air.Num()].Key;Keys+=Text("%d ",k);n++;}
    EXPECT(n>=12);EXPECT(Right);
    Held(.5,AVielle::Listening);int Stops=0;for(int T:Told)Stops+=In(T,Foundry::VielleStop);EXPECT(Stops==1);
    Held(1,AVielle::Hunt);int All=0;for(int T:Told)All+=In(T,Foundry::VielleString);
    V->Holding=0b101101;Held(.3,AVielle::Listening);Held(1,AVielle::Hunt);int Less=0;for(int T:Told)Less+=In(T,Foundry::VielleString);EXPECT(All==6);EXPECT(Less==4);
    Note=Text("%d notes: ",n)+Keys+Text("| %d stop, %d strings, then %d",Stops,All,Less);Bench::Audible=false;
}
// Every part of her that is drawn has a model and stands where the skeleton puts it.
TEST(vielle_is_whole){
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* V=AVielle::Of(R.W);if(!V){EXPECT(V);return;}
    V->SetActorLocation(FVector(-6400,0,V->Stand()+2));V->SetActorRotation(FRotator(0,0,0));Put(R,M,FVector(-5600,0,0),180);
    for(uint8 As:{AVielle::Asleep,AVielle::Prowl,AVielle::Creep,AVielle::Wind,AVielle::Hunt,AVielle::Shred,AVielle::Broken}){
        V->Act=As;V->Clock=.5f;for(int i=0;i<40;i++){V->Act=As;V->Body->Walk(1/30.f);}
        TArray<UStaticMeshComponent*> L;V->GetComponents(L);int Shown=0,Bare=0,Off=0,Many=0;FBox Box(ForceInit);
        for(auto* C:L){if(!C->IsVisible())continue;if(!C->GetStaticMesh()){Bare++;continue;}if(auto* I=Cast<UInstancedStaticMeshComponent>(C)){Many+=I->GetInstanceCount();continue;}Shown++;const FVector P=C->GetComponentLocation();Box+=P;Off+=FVector::Dist(P,V->GetActorLocation())>260||P.Z<V->Feet().Z-20;}
        Note+=Text("%s %d+%d %.0fx%.0fx%.0f  ",Word(As),Shown,Many,Box.GetSize().X,Box.GetSize().Y,Box.GetSize().Z);
        EXPECT(Bare==0);EXPECT(Shown>=30);EXPECT(Many>=20);EXPECT(Off==0);
    }
}

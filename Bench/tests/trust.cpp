// What somebody with a changed program, a bad line or bad manners can do to the others. The host has to stay right all the same.
// Every test here stands for something a reader of the code found on 26 December and that was really so.
#include "stage.h"
#include "Raid.h"
#include "Walk.h"
#include "Mind.h"
#include "Counter.h"
#include "Haul.h"
#include "Loose.h"
#include "Parley.h"
#include "Lineup.h"
#include "Rounds.h"
#include "Smith.h"
#include "Arsenal.h"
#include "Physic.h"
#include "Vault.h"
#include "Diapason.h"
#include "CollisionQueryParams.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
using namespace Stage;
namespace {
const TCHAR* const Said=TEXT("0123456789ABCDEF0123456789ABCDEF");
// A host who is in there and a guest: of the same crew (0), of the next one (1). Nobody else, and nothing hurts them.
struct FTwo{
    Raid R;ARelayPilot *Host=nullptr,*Guest=nullptr;ARunner *A=nullptr,*B=nullptr;
    explicit FTwo(int Other=0,int One=11,int Two=12,bool Number=true):R(NM_ListenServer,true,TEXT("?Bots=0?Guns=0")){
        Host=R.Join(true);Guest=R.Join(false);R.Run(.3);Host->WaitInput=0;Host->Pick(0);R.Run(.4);A=R.Man(0);B=R.Man(1);
        if(Number)B->Books(7,Said);if(One>=0)B->Sling(One,Two);B->Enter(1,1,0,A->CrewId,0,false);R.Run(.8);if(Other)B->CrewId=(A->CrewId-1+Other)%6+1;
        for(auto* M:{A,B}){M->Invulnerable=1e6f;M->TimeLeft=1e6f;M->Landed=9;}
        Stage::Paths(UWalkMap::Of(R.Mode));for(auto* G:R.Find<ASentry>())G->Destroy();
    }
    void Cut(){Guest->Player_=false;Guest->Destroy();Guest=nullptr;}
    // One more person, who wants to go with that crew.
    ARunner* More(int Crew){auto* P=R.Join(false);R.Run(.1);auto* M=Cast<ARunner>(P->GetPawn());M->Books(20+int(R.Pilots.size()),Said);M->Sling(11,12);M->Enter(0,0,0,Crew,0,false);R.Run(.1);M->Invulnerable=1e6f;return M;}
    void Put(ARunner* M,const FVector& At,double Yaw=0){M->SetActorLocation(At);if(auto* C=M->GetController())C->SetControlRotation(FRotator(0,Yaw,0));M->SetActorRotation(FRotator(0,Yaw,0));M->GetCharacterMovement()->Velocity=FVector::ZeroVector;}
    int Bags()const{int n=0;for(auto* C:R.Find<ABoxCache>())n+=C->Own()||C->Person();return n;}
};
void Wipe(const TCHAR* Slot){for(const TCHAR* End:{TEXT(""),TEXT("-previous"),TEXT("-next")})UGameplayStatics::DeleteGameInSlot(FString(TEXT("DustwakeV2"))+Slot+End,0);}       // a save of one's own: the tests run side by side
float Left(const ARaidState* S){return float(S->Began-S->GetServerWorldTimeSeconds());}       // until the run begins
bool Lives(const ARunner* M){return IsValid(M)&&!M->IsActorBeingDestroyed()&&M->Active;}
// One bottle, drum or box of that kind out of the building.
ALoose* Take(UWorld* W,Loose::EStuff Stuff,const FVector& Floor){
    for(TActorIterator<AActor> I(W);I;++I){if(I->IsA<ALoose>())continue;TArray<UStaticMeshComponent*> L;I->GetComponents(L);for(auto* C:L)if(const int32 K=Loose::Find(C);K>=0&&Loose::Kind(K).Stuff==Stuff&&Loose::Kind(K).Kilos>12){
        FTransform T=C->GetComponentTransform();if(auto* H=Cast<UInstancedStaticMeshComponent>(C)){if(!H->GetInstanceCount())continue;H->GetInstanceTransform(0,T,true);}
        auto* One=ALoose::Tear(C,T,K);if(!One)continue;One->Body.Turn=FQuat::Identity;One->Body.At=Floor+FVector(0,0,One->Body.Half.Z+.6);One->Shove(FVector(0,0,-1),One->Body.At,nullptr);return One;}}
    return nullptr;
}
}
// ---------------------------------------------------------------------------------------------- the guns
TEST(trust_changing_guns_does_not_load_them){
    // A changed program puts the gun away and takes it out again after every round. It must not get faster than somebody who just holds the key.
    for(const int32 G:{1,2,9,10,11,3,12}){
        FTwo T(0,G,4);auto* B=T.B;EXPECT(B->GunId()==G);T.R.Run(.6);const int32 Had=B->Magazine;const float Gap=B->FireGap();int32 Id=0;
        for(double t=0;t<1.;t+=.07){B->Fired(B->GetControlRotation(),B->ViewOrigin(),T.R.W->Time_,++Id,0);B->Act(32);B->Act(32);T.R.W->Tick_(.035f);T.R.W->Tick_(.035f);}
        const int32 Went=Had-B->Magazine,Most=1+FMath::CeilToInt(float((1.+.34)/Gap));Note+=Text("%s %d of %d, ",Bench::Narrow(Arsenal::Name(G)).c_str(),Went,Most);EXPECT(B->GunId()==G);EXPECT(Went>=1);EXPECT(Went<=Most);
    }
}
TEST(trust_another_gun_is_still_faster_than_loading){
    // For everybody else nothing changes: the second gun is up after a quarter of a second, whatever the first one still has to do.
    FTwo T(0,2,11);auto* B=T.B;T.R.Run(.6);B->Fired(B->GetControlRotation(),B->ViewOrigin(),T.R.W->Time_,1,0);const int32 First=B->Magazine;B->Act(32);EXPECT(B->GunId()==11);T.R.Run(.3);
    const int32 Had=B->Magazine;B->Fired(B->GetControlRotation(),B->ViewOrigin(),T.R.W->Time_,2,0);EXPECT(B->Magazine==Had-1);B->Act(32);T.R.Run(1.2);B->Fired(B->GetControlRotation(),B->ViewOrigin(),T.R.W->Time_,3,0);EXPECT(B->GunId()==2&&B->Magazine==First-1);
}
TEST(trust_whoever_names_no_guns_gets_the_lent_ones){
    // The program leaves out the line that says which two guns come along. That used to open the whole rack.
    FTwo T(0,-1);auto* B=T.B;EXPECT(B->Active);EXPECT(B->Slung.Num()==2);EXPECT(B->Bears(3)&&B->Bears(4));
    int Wrong=0;for(int32 s=0;s<Arsenal::Count;s++)if(s!=3&&s!=4){B->Act(40+s);T.R.Run(.05);Wrong+=B->GunId()==s;}EXPECT(Wrong==0);Note=Text("%d guns on the back, %d of the others came into the hand",B->Slung.Num(),Wrong);
}
TEST(trust_a_round_ends_in_the_first_body){
    // A courier stands between the gun and the glass eye of the pipe. The round stays in the courier, and the glass is whole.
    FTwo T(1);auto* K=Cast<ADiapason>(T.R.Mode->Post(FVector(-8000,2400,0),0,6,3,true));if(!K){EXPECT(K);return;}K->Jam=99;T.Put(T.A,FVector(-6000,2400,96),180);T.R.Run(.6);
    const FVector Eye=T.A->ViewOrigin();int Glass=0,Bodies=0;
    for(const double Up:{0.,-6.,6.}){
        const FVector To=K->Body->Eye()+FVector(0,0,Up),Way=(To-Eye).GetSafeNormal();FFlight::FMet M;
        T.Put(T.B,FVector(-6900,2400,96));K->Cracked=K->Frayed=0;FFlight::First(*T.A,Eye,Way,3000,-1,0,M,9);Bodies+=M.Other==T.B;EXPECT(K->Cracked==0);EXPECT(K->Frayed==0);
        T.Put(T.B,FVector(-6900,2250,96));K->Cracked=0;FFlight::First(*T.A,Eye,Way,3000,-1,0,M,9);Glass+=M.Host==K&&K->Cracked>0;
    }
    Note=Text("%d of 3 rounds stay in the body, %d of 3 reach the glass when nobody stands there",Bodies,Glass);EXPECT(Bodies==3);EXPECT(Glass>=1);
}
TEST(trust_the_clock_of_a_long_evening){
    // The clock of a server that has been running for a week. The picture somebody shot at is still known to the thousandth.
    FTwo T;auto* S=ARaidState::Of(T.R.Mode);const double Later=604800.037;T.R.W->Time_+=Later;S->Began+=Later;
    T.B->Fired(T.B->GetControlRotation(),T.B->ViewOrigin(),T.R.W->Time_-.1,1,0);Note=Text("a picture .1000 s old counts as %.4f",T.B->ShotLag);EXPECT_NEAR(T.B->ShotLag,.1,.002);
}
// ---------------------------------------------------------------------------------------------- the line
TEST(trust_home_before_anybody_noticed){
    // The guest's line is dead, only nobody knows yet, when the lift takes them home. What the host has to tell them arrives nowhere. It has to wait for them.
    for(const bool Won:{true,false}){
        FTwo T;auto* B=T.B;B->Things.Add(3);B->Cargo=1;B->Value=Haul::Worth(3);T.Guest->Profile=nullptr;B->Finish(Won);EXPECT(!B->Active);T.Cut();T.R.Run(1);
        auto* P=T.R.Join(false);T.R.Run(.2);auto* L=NewObject<URelayProfile>();L->Unpack();L->Store.SetNumZeroed(Haul::Count);P->Profile=L;L->Numbers=6;L->Leaves(false);const int32 Had=L->Store[3];
        P->Knocks(7,Said);EXPECT(P->Success==Won);EXPECT(L->Raid==0);EXPECT(L->Store[3]==Had+1);EXPECT(L->Has(11)==Won);Note+=Text("%s: %d of it before, %d after; ",Won?"out":"fell",Had,L->Store[3]);
    }
    // Whoever has heard it can knock as often as they like: nothing is paid twice.
    FTwo T;auto* L=T.Guest->Profile.Get();EXPECT(L);if(!L)return;L->Numbers=6;L->Leaves(false);EXPECT(L->Raid==7);T.B->Things.Add(3);T.B->Cargo=1;T.B->Value=Haul::Worth(3);const int32 Had=L->Store[3];
    T.B->Finish(true);EXPECT(L->Store[3]==Had+1);const int32 Bank=L->Bank,Runs=L->Runs;for(int i=0;i<3;i++){T.R.Run(2.2);T.Guest->Knocks(7,Said);}EXPECT(L->Store[3]==Had+1&&L->Bank==Bank&&L->Runs==Runs);
}
TEST(trust_a_lost_line_keeps_its_place){
    // Four places, all of them people. One has lost the line. The next one who comes does not throw them out.
    FTwo T;const int32 Crew=T.A->CrewId;auto* C=T.More(Crew);auto* D=T.More(Crew);EXPECT(C->CrewId==Crew&&D->CrewId==Crew);T.Cut();T.R.Run(.2);EXPECT(Lives(T.B));
    auto* E=T.More(Crew);EXPECT(Lives(T.B));EXPECT(Lives(E)&&E->CrewId!=Crew);Note=Text("the fifth one goes with crew %d instead of %d",E->CrewId,Crew);
}
TEST(trust_the_computer_makes_room_not_the_lost_line){
    // Two places are held by the computer. One of those gives way, even when the one without a line stands farther from everybody.
    FTwo T;const int32 Crew=T.A->CrewId;T.Cut();T.R.Run(.2);for(int i:{1,2})ACourierMind::Send(T.R.W,Crew,i);T.R.Run(.2);int Led=0;for(auto* M:T.R.Find<ARunner>())Led+=M->Active&&M->CrewId==Crew&&M->Alias&&M!=T.B;EXPECT(Led==2);
    T.B->SetActorLocation(FVector(9000,-2400,96));auto* E=T.More(Crew);EXPECT(E->CrewId==Crew);EXPECT(Lives(T.B));int Now=0;for(auto* M:T.R.Find<ARunner>())Now+=Lives(M)&&M->CrewId==Crew&&M->Alias&&M!=T.B;EXPECT(Now==1);
}
TEST(trust_no_way_out_of_a_fight_alone){
    // Nobody else within ninety metres. The guard that is after them is still after them when the line is gone, and what hits them counts in full.
    FTwo T(1);auto* B=T.B;T.Put(T.A,FVector(9000,-2400,96));T.Put(B,FVector(-6300,0,96));auto* G=T.R.Mode->Post(FVector(-5300,0,0),180,0,0,false);T.R.Run(1);EXPECT(G->Stage);
    T.Cut();B->SetActorLocation(FVector(-6300,0,96));T.R.Run(1.2);EXPECT(Lives(B));EXPECT(G->Stage);EXPECT(T.R.Mode->Plans[B->CrewId-1].Stage);
    B->Invulnerable=0;B->Buffer=0;B->Hp=90;B->Owed=0;const auto D=B->TakeHit(30,G,true);Note=Text("a blow of 30 takes %.1f",D.Felt);EXPECT_NEAR(D.Felt,30,.01);B->Invulnerable=1e6f;
    // After three minutes nobody waits for them any more.
    T.R.W->Time_+=185;T.R.Run(1.2);EXPECT(!G->Stage);
}
TEST(trust_no_word_is_no_way_out_either){
    // A program that never said its word cannot come back. It does not get out of a lost fight either: the pack stays with whoever won it.
    FTwo T;auto* B=T.B;B->Pass.Empty();B->Things.Add(3);B->Things.Add(8);B->Cargo=2;B->Value=Haul::Worth(3)+Haul::Worth(8);const int Had=T.Bags();T.Cut();T.R.Run(.1);
    EXPECT(!Lives(B));Note=Text("%d bags before, %d after",Had,T.Bags());EXPECT(T.Bags()==Had+1);
}
TEST(trust_nobody_has_two_bodies){
    // One courier of theirs stands in there without a line, they come in with a second one, and call the first when the second is about to fall. The second falls.
    FTwo T;auto* B=T.B;T.Cut();T.R.Run(1);auto* C=T.More(T.A->CrewId);auto* P=Cast<ARelayPilot>(C->GetController());EXPECT(P);if(!P)return;C->Things.Add(3);C->Things.Add(8);C->Cargo=2;const int Had=T.Bags();
    T.R.Run(.5);P->Knocks(7,Said);EXPECT(P->GetPawn()==B);EXPECT(Lives(B));EXPECT(!Lives(C));EXPECT(T.Bags()==Had+1);
}
// ---------------------------------------------------------------------------------------------- the line-up
TEST(trust_nobody_holds_up_the_start_for_ever){
    // In, out, in, out: every time the common start used to move seven seconds away again, for all six crews.
    Raid R(NM_ListenServer,true,TEXT("?Bots=0?Muster=11"));auto* H=R.Join(true);R.Join(false);R.Run(.3);H->WaitInput=0;H->Pick(0);R.Run(.2);auto* S=ARaidState::Of(R.Mode);EXPECT(Left(S)>0);auto* B=R.Man(1);double T=0;
    for(;T<90&&S->Age()<=0;T+=3){B->Books(7,Said);B->Enter(1,1,0,2,0,false);R.Run(2.9);B->Act(99);R.Run(.1);}
    Note=Text("the run begins after %.0f seconds",T);EXPECT(T>=9&&T<=36);
}
TEST(trust_a_late_friend_still_sees_the_crew){
    // Whoever comes in the last second gets their seven seconds, and so does the one after them.
    Raid R(NM_ListenServer,true,TEXT("?Bots=0?Muster=11"));auto* H=R.Join(true);R.Join(false);R.Join(false);R.Run(.3);H->WaitInput=0;H->Pick(0);R.Run(10);auto* S=ARaidState::Of(R.Mode);
    for(int i:{1,2}){EXPECT(Left(S)>0);auto* B=R.Man(i);B->Books(7,Said);B->Enter(1,1,0,1,0,false);R.Run(.1);Note+=Text("%.1f s to go, ",Left(S));EXPECT(Left(S)>6.5);R.Run(6);}
}
TEST(trust_who_drops_out_of_the_line_up_is_not_missed){
    // Their crew does not go home because somebody "fell" who was never in there.
    Raid R(NM_ListenServer,true,TEXT("?Bots=0?Muster=11"));auto* H=R.Join(true);auto* P=R.Join(false);R.Run(.3);H->WaitInput=0;H->Pick(0);R.Run(.3);auto* S=ARaidState::Of(R.Mode);const int32 c=R.Man(0)->CrewId;
    auto* B=R.Man(1);B->Books(7,Said);B->Enter(1,1,0,c,0,false);R.Run(.3);const int32 With=S->Men[c-1];P->Player_=false;P->Destroy();R.Run(.2);Note=Text("%d with them, %d without",With,S->Men[c-1]);EXPECT(With==2);EXPECT(S->Men[c-1]==1);
}
TEST(trust_a_line_that_breaks_in_the_line_up_costs_nothing){
    // GO IN takes two guns, the key and what was bought at the counter out of the locker. The program ends while they still stand at the gate: at the next start everything is there.
    for(const bool Gone:{false,true}){
        Wipe(TEXT("gate"));Raid R(NM_ListenServer,true,TEXT("?Bots=0?Guns=0?Muster=11"),TEXT("-Courier=gate"));auto* P=R.Join(true);R.Run(.6);auto* L=P->Profile.Get();L->Store.SetNumZeroed(Haul::Count);L->Store[Haul::Key]=1;L->Bank=Haul::Worth(uint8(Haul::Key));L->Extra=Physic::Stim+1;L->TakesKey=true;L->Kept.Reset();P->Commit();
        EXPECT(L->Has(11)&&L->Has(12));P->WaitInput=0;P->Pick(0);R.Run(.5);EXPECT(R.Man(0)->Waits());EXPECT(!L->Has(11));if(Gone){R.Run(13);EXPECT(!R.Man(0)->Waits());}
        auto* Next=R.Join(true);R.Run(.1);auto* Q=Next->Profile.Get();EXPECT(Q&&Q!=L);if(!Q)return;
        Note+=Text("%s: VIGIL %s, %d key, %d guns at the counter; ",Gone?"in there":"at the gate",Q->Has(11)?"here":"gone",Q->Store[Haul::Key],Q->Kept.Num());
        EXPECT(Q->Raid==0);EXPECT(Q->Has(11)==!Gone);EXPECT(Q->Store[Haul::Key]==(Gone?0:1));EXPECT(Q->Extra==(Gone?0:Physic::Stim+1));EXPECT((Q->Kept.Num()>0)==Gone);
    }
}
TEST(trust_a_slow_answer_is_the_same_raid){
    // The line stands still for twenty seconds. The host has long let them in, they ask again. It stays one raid, and it is paid.
    Raid R(NM_ListenServer,true,TEXT("?Bots=0?Guns=0"));auto* P=R.Join(true);R.Run(.4);auto* L=P->Profile.Get();P->WaitInput=0;P->Pick(0);R.Run(.1);auto* B=R.Man(0);const int32 N=L->Raid;const FString Word=L->Pass;EXPECT(B->Active&&N>0&&B->Booked==N);
    B->Active=false;P->WentAt-=20;P->WaitInput=0;P->Pick(0);const int32 Asked=L->Raid;const FString Then=L->Pass;
    B->Booked=N;B->Pass=Word;B->Active=true;R.Run(.2);B->Things.Add(3);B->Cargo=1;B->Value=Haul::Worth(3);const int32 Had=L->Store.IsValidIndex(3)?L->Store[3]:0;B->Finish(true);         // the host still knows them by what they said first
    Note=Text("asked as raid %d, then as %d",N,Asked);EXPECT(Asked==N);EXPECT(Then==Word);EXPECT(L->Raid==0);EXPECT(L->Store[3]==Had+1);EXPECT(L->Has(11)&&L->Has(12));
}
TEST(trust_a_knock_is_waited_for){
    // Somebody comes back after a lost line and clicks GO IN before the host has answered. That does not give up the courier who is still in there.
    Wipe(TEXT("knock"));Raid R(NM_Client,true,TEXT("?Guns=0"),TEXT("-Courier=knock"));auto* L=NewObject<URelayProfile>();L->Unpack();L->Leaves(false);L->House=TEXT("192.168.0.7");L->Underway=true;const int32 N=L->Raid;EXPECT(Vault::Keep(L,TEXT("DustwakeV2knock")));
    R.W->Game_=nullptr;auto* P=R.Join(true);R.Run(.1);                  // no host here: the answer is still on its way
    auto* Q=P->Profile.Get();EXPECT(Q&&Q->Raid==N);if(!Q)return;
    P->WaitInput=0;P->Pick(0);R.Run(.1);EXPECT(Q->Raid==N);EXPECT(Q->Pass==L->Pass);EXPECT(Q->Kept.Num()==0);
}
// ---------------------------------------------------------------------------------------------- things and people
TEST(trust_a_bottle_in_somebodys_hand_stays_there){
    // One holds it on the chain, another one shoots a hole in it. It hisses and it bursts, but it does not fly to the one who shot.
    FTwo T(1);T.Put(T.A,FVector(-6300,0,96));T.Put(T.B,FVector(-5000,0,96),180);auto* L=Take(T.R.W,Loose::Gas,FVector(-5900,0,0));if(!L){EXPECT(L);return;}T.R.Run(1);
    T.A->Stamina=100;T.Host->SetControlRotation((L->Body.At-T.A->ViewOrigin()).Rotation());T.R.Run(.05);T.A->ReelCooldown=0;T.A->Reel(true);const bool Held=T.R.Until(3.,[&]{return L->State==ALoose::Held;});EXPECT(Held);
    L->Leak(T.B);EXPECT(L->By.Get()==T.A);double Nearest=1e9;for(int i=0;i<45&&L->State!=ALoose::Broken;i++){T.R.W->Tick_(1/60.f);Nearest=FMath::Min(Nearest,FVector::Dist(L->Body.At,T.B->ViewOrigin()));}
    Note=Text("never closer than %.1f m to whoever shot at it",Nearest/100);EXPECT(Nearest>800);
}
TEST(trust_a_blast_nobody_lit_breaks_no_peace){
    // Two crews at peace beside a bottle, and a machine hits it. Nobody of them has shot.
    FTwo T(1);const int32 a=T.A->CrewId,b=T.B->CrewId;auto& P=T.R.Mode->Plans;T.Put(T.A,FVector(-6300,-60,96));T.Put(T.B,FVector(-6100,60,96));auto* L=Take(T.R.W,Loose::Gas,FVector(-6200,0,0));if(!L){EXPECT(L);return;}
    P[a-1].Peace[b]=P[b-1].Peace[a]=45;for(auto* M:{T.A,T.B}){M->Invulnerable=0;M->Hp=M->Maximum=1000;M->Buffer=0;}L->By=nullptr;L->Burst();T.R.Run(.2);
    Note=Text("%d and %d points lost, peace for another %.0f s",1000-T.A->Hp,1000-T.B->Hp,P[a-1].Peace[b]);EXPECT(T.A->Hp<1000&&T.B->Hp<1000);EXPECT(P[a-1].Peace[b]>40&&P[b-1].Peace[a]>40);EXPECT(!(P[a-1].Cross>>b&1)&&!(P[b-1].Cross>>a&1));
    // Whoever does light it answers for it, as before.
    auto* K=Take(T.R.W,Loose::Gas,FVector(-6200,0,0));if(!K)return;K->By=T.A;K->Burst();T.R.Run(.2);EXPECT(P[b-1].Cross>>a&1);
}
TEST(trust_broken_pieces_make_room){
    // Seventy-two things may lie about loose. What is broken lies nowhere any more.
    FTwo T;int32 Broke=0;TArray<ALoose*> All;
    for(int i=0;i<90&&Broke<72;i++){auto* L=Take(T.R.W,Loose::Steel,FVector(-6200,0,0));if(!L)L=Take(T.R.W,Loose::Drum,FVector(-6200,0,0));if(!L)break;L->State=ALoose::Lies;L->Shatter();Broke++;}
    // A bottle that still stands where the house put it.
    TArray<FVector> Bottles;for(TActorIterator<AActor> I(T.R.W);I;++I){if(I->IsA<ALoose>())continue;TArray<UStaticMeshComponent*> L;I->GetComponents(L);for(auto* C:L)if(const int32 K=Loose::Find(C);K>=0&&Loose::Kind(K).Stuff==Loose::Gas){
        const FVector Mid=C->GetStaticMesh()->GetBoundingBox().GetCenter();if(auto* H=Cast<UInstancedStaticMeshComponent>(C)){for(int32 i=0;i<H->GetInstanceCount();i++){FTransform At;H->GetInstanceTransform(i,At,true);Bottles.Add(At.TransformPosition(Mid));}}else Bottles.Add(C->GetComponentTransform().TransformPosition(Mid));}}
    bool Off=false;int Tried=0;
    for(const FVector& Mid:Bottles)for(int a=0;a<16&&!Tried;a++){const FVector From=Mid+FRotator(0,a*22.5f,0).Vector()*110+FVector(0,0,12);FHitResult H;if(!T.R.W->LineTraceSingleByChannel(H,From,Mid,ECC_Visibility,FCollisionQueryParams(NAME_None,false,T.A))||!Loose::Can(H))continue;
        if(Loose::Kind(Loose::Find(Cast<UStaticMeshComponent>(H.GetComponent()))).Stuff!=Loose::Gas)continue;Tried++;Loose::Hit(H,(Mid-From).GetSafeNormal(),1,T.A);T.R.Run(.1);for(auto* L:T.R.Find<ALoose>())Off|=L->State!=ALoose::Broken;}
    Note=Text("%d broken, %d rounds into the next bottle, it %s",Broke,Tried,Off?"comes loose":"does not move");EXPECT(Broke==72);EXPECT(Tried>0);EXPECT(Off);
}
TEST(trust_the_hatch_wants_its_key_to_the_end){
    // One has the key and turns it, the other stands beside them. The one with the key walks away: nobody goes down without it.
    FTwo T;const auto H=Site::Hatches[0];auto Stand=[&](ARunner* M,double Off){M->TeleportTo(H.At()+FRotator(0,H.Yaw+180,0).RotateVector(FVector(Off,0,0))+FVector(0,0,100),FRotator::ZeroRotator);};
    auto* S=ARaidState::Of(T.A);T.R.W->Time_+=200-S->Age();for(auto* M:{T.A,T.B})M->TimeLeft=1e6f;for(auto* G:T.R.Find<ASentry>())G->Destroy();T.B->Things.Add(uint8(Haul::Key));T.B->Cargo=1;Stand(T.A,60);Stand(T.B,-60);T.R.Run(.4,1/60.);
    EXPECT(T.A->LiftHere()==5&&T.B->LiftHere()==5);T.B->Act(1);T.R.Run(1.5);EXPECT(T.B->Lift>1.5f&&T.A->Lift>1.5f);Stand(T.B,520);T.R.Run(.4);EXPECT(T.B->Lift<=0);T.R.Run(6);
    Note=Text("the one without a key is %s, the key is %s",T.A->Active&&!T.A->Rides?"still here":"gone",T.B->HasKey()?"in the pocket":"used");EXPECT(T.A->Active&&!T.A->Rides&&T.A->Lift<=0);EXPECT(T.B->HasKey());
    // Together with the key both of them go, and it stays in the lock.
    Stand(T.B,-60);T.R.Run(.3);T.B->Act(1);T.R.Run(8);EXPECT(!T.A->Active&&!T.B->Active);
}
TEST(trust_a_crew_of_people_answers_for_itself){
    // Nobody of the computer is in that crew. So no dice are thrown for its answer, and it is never a liar without knowing it.
    int Answers=0;for(int s=0;s<8;s++){FTwo T(1);T.Put(T.A,FVector(-6300,0,96));T.Put(T.B,FVector(-5300,0,96),180);auto& Them=T.R.Mode->Plans[T.B->CrewId-1];Them.Temper=.95f;T.R.Run(.6);FMath::RandInit(977*s+5);T.A->Act(25);Answers+=Them.Answer>0;T.R.Run(.2);EXPECT(T.B->Calls>>T.A->CrewId&1);
        if(s)continue;T.B->Act(25);T.R.Run(.3);auto& Us=T.R.Mode->Plans[T.A->CrewId-1];EXPECT(Us.Peace[T.B->CrewId]>40&&Them.Peace[T.A->CrewId]>40);Us.Peace[T.B->CrewId]=Them.Peace[T.A->CrewId]=.3f;T.R.Run(.6);EXPECT(T.Host->Notice.Contains(TEXT("run out")));EXPECT(T.Guest->Notice.Contains(TEXT("run out")));}
    Note=Text("the dice were asked %d of 8 times",Answers);EXPECT(Answers==0);
}
TEST(trust_nobody_is_left_in_a_hollow_one){
    // The hollow machines the lifts bring have nobody in them. Whoever unplugs one has silenced it, and that is all.
    FTwo T;for(const bool Hollow:{true,false}){auto* G=T.R.Mode->Post(FVector(-6000,0,0),0,0,Hollow?3:4,Hollow);if(!G){EXPECT(G);return;}G->Jam=3;const int32 V=T.A->Value,C=T.A->Carried,K=T.A->Kills;G->Disconnect(T.A);
        Note+=Text("%s: %d scrip, %s; ",Hollow?"hollow":"somebody",T.A->Value-V,T.A->Carried!=C?"a name":"no name");EXPECT(G->Hull<=0);EXPECT(T.A->Kills==K+1);EXPECT(T.A->Value-V==(Hollow?0:135));EXPECT((T.A->Carried!=C)==!Hollow);}
}
TEST(trust_the_archive_counts_with_a_full_pack){
    // The pack is full and the archive is the last thing in the drawer. It is never swapped for a candle.
    FTwo T;auto* M=T.A;ABoxCache* C=nullptr;for(auto* X:T.R.Find<ABoxCache>())if(!X->Own()&&!X->Person()){C=X;break;}if(!C){EXPECT(C);return;}
    M->ContractId=4;M->Capacity=2;M->Things.Reset();M->Things.Add(3);M->Things.Add(5);M->Cargo=2;M->Value=Haul::Worth(3)+Haul::Worth(5);C->Hidden.Reset();C->Open.Reset();C->Open.Add(uint8(Haul::Archive));C->Touched=true;C->Left=0;C->Rounds=0;
    M->SetActorLocation(C->Hand()+C->GetActorForwardVector()*70+FVector(0,0,10));M->StartDigging(C);for(int i=0;i<60&&!M->Archive;i++)T.R.W->Tick_(1/60.f);
    Note=Text("archive %d, %d things in the pack",int(M->Archive),M->Things.Num());EXPECT(M->Archive);EXPECT(M->Things.Num()==3);EXPECT(M->MetGoal());
}

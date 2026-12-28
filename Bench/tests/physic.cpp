// Dressings, needles, cells, the can, and getting up again. The numbers are written out by hand here, as the owner of the game asked for them.
#include "stage.h"
#include "Raid.h"
#include "Mind.h"
#include "Walk.h"
#include "Haul.h"
#include "Physic.h"
#include "Arsenal.h"
#include "Rounds.h"
#include "Strain.h"
#include "GameFramework/CharacterMovementComponent.h"
using namespace Stage;
using namespace Physic;
namespace {
struct Ward{
    Raid R{NM_ListenServer,false,TEXT("?Bots=0")};std::vector<ARunner*> M;
    explicit Ward(std::vector<int> Crews,int Coat=0){
        for(size_t i=0;i<Crews.size();i++)R.Join(i==0);R.Run(.6);
        for(size_t i=0;i<Crews.size();i++){auto* W=R.Man(int(i));W->Enter(Coat,0,0,Crews[i],0,false);R.Pilots[i]->Page(0);R.Run(.1);M.push_back(W);}
        R.Run(.3);for(auto* S:R.Find<ASentry>())S->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();
        for(size_t i=0;i<M.size();i++){M[i]->Invulnerable=0;Put(int(i),200*double(i),0,180);}R.Run(.2);
    }
    void Put(int i,double X,double Y,double Yaw){M[size_t(i)]->SetActorLocation(FVector(-8000+X,-400+Y,100));M[size_t(i)]->GetCharacterMovement()->Velocity=FVector::ZeroVector;R.Pilots[size_t(i)]->SetControlRotation(FRotator(0,Yaw,0));M[size_t(i)]->SetActorRotation(FRotator(0,Yaw,0));}
    void Tick(){R.Run(1/60.-1e-5,1/60.);}
    double Till(double Most,std::function<bool()> Done){double t=0;for(;t<Most&&!Done();t+=1/60.)Tick();return t;}
    void For(double T){for(double t=0;t<T-1e-6;t+=1/60.)Tick();}
    void Only(int i,int K,int N){for(int k=0;k<Kinds;k++)M[size_t(i)]->Satchel[k]=uint8(k==K?N:0);}
    void Tap(int i,const FKey& K){R.Press(R.Pilots[size_t(i)],K);Tick();R.Release(R.Pilots[size_t(i)],K);Tick();}
    void Down(int i){M[size_t(i)]->Invulnerable=0;M[size_t(i)]->TakeHit(5000,nullptr);}
};
}
TEST(physic_everybody_starts_with_the_same){
    Ward T({1});auto* A=T.M[0];EXPECT(A->Has(Dressing)==2);EXPECT(A->Has(Cell)==1);EXPECT(A->Has(Spike)==1);EXPECT(A->Medicine()==4);
    for(int k=0;k<Kinds;k++)EXPECT(Of(k).First<=Of(k).Most);
}
// What each of them gives, and when: seconds with both hands, points, seconds until all of it has arrived.
TEST(physic_what_each_thing_gives){
    static constexpr double Hands[]={1.6,2.1,2.8,.9,0,1.5},Points[]={20,35,50,40,0,50},Over[]={4,6,8,0,0,5};std::string All;
    for(int k:{0,1,2,3,5}){
        Ward T({1},2);auto* A=T.M[0];A->Hp=30;A->Stamina=10;T.Only(0,k,2);if(k==5){A->Buffer=10;}
        auto Now=[&]{return k==5?A->Buffer:A->Hp;};const int Was=Now();
        A->Act(60+k);EXPECT(A->Tending==k+1);const double H=T.Till(9,[&]{return !A->Tending;});const int AtOnce=Now()-Was;
        const double Flow=T.Till(12,[&]{return !A->HpDue&&!A->PlateDue;});T.For(.2);const int Got=Now()-Was;
        EXPECT_NEAR(H,Hands[k],.05);EXPECT(Got==Points[k]);EXPECT_NEAR(Flow,Over[k],.08);EXPECT(A->Has(k)==1);if(k!=3)EXPECT(AtOnce<=1);else{EXPECT(AtOnce==40);EXPECT(A->Stamina>99);}
        All+=Text("%s%s %.2f s with both hands, %d points in %.1f s",All.empty()?"":", ",std::string(TCHAR_TO_UTF8(Of(k).Name)).c_str(),H,Got,Flow);
    }
    Note=All;
}
// Two dressings one after the other are both worth what they say, and nobody gets more than there is room for.
TEST(physic_dressings_add_up){
    Ward T({1});auto* A=T.M[0];A->Hp=20;T.Only(0,Dressing,3);A->Act(60+Dressing);T.Till(4,[&]{return !A->Tending;});A->Act(60+Dressing);EXPECT(A->Tending==Dressing+1);T.For(16);EXPECT(A->Hp==90);
    A->Act(3);EXPECT(A->Tending==Dressing+1);T.For(12);EXPECT(A->Hp==100);EXPECT(!A->HpDue);A->Act(60+Dressing);EXPECT(!A->Tending);EXPECT(A->Bands==3);
}
// Busy hands: slow, no gun, no sprint. Whatever is urgent gets them at once, and what was not finished is not used up.
TEST(physic_hands_are_busy){
    Ward T({1});auto* A=T.M[0];auto* P=T.R.Pilots[0];T.Put(0,0,0,0);A->Hp=40;T.Only(0,Field,1);T.R.Press(P,EKeys::W);T.For(1);T.Tap(0,EKeys::F);EXPECT(A->Tending==Field+1);
    T.For(.8);const double Slow=A->GetVelocity().Size2D();EXPECT(Slow<=250&&Slow>200);EXPECT(A->Judge(FRotator::ZeroRotator,0)==EVerdict::Healing);
    T.R.Press(P,EKeys::LeftShift);T.Tick();EXPECT(!A->Tending);T.For(.6);const double Fast=A->GetVelocity().Size2D();EXPECT(Fast>560);EXPECT(A->Has(Field)==1);T.R.Release(P,EKeys::LeftShift);T.R.Release(P,EKeys::W);T.For(.8);
    std::string Said;
    auto Stops=[&](const char* Name,std::function<void()> Do){
        T.Put(0,0,0,0);A->Hp=40;A->Stamina=100;A->Winded=false;A->RollCooldown=0;A->ReelCooldown=0;T.For(.5);T.Tap(0,EKeys::F);const bool On=A->Tending==Field+1;T.For(.7);Do();T.Tick();T.Tick();
        EXPECT(On);EXPECT(!A->Tending);EXPECT(A->Has(Field)==1);if(!On||A->Tending)Said+=Text(" %s: begun %d, still %d.",Name,On,A->Tending);T.For(1.2);
    };
    Stops("F again",[&]{T.Tap(0,EKeys::F);});Stops("aiming",[&]{T.Tap(0,EKeys::RightMouseButton);});Stops("rolling",[&]{T.R.Press(P,EKeys::W);T.Tap(0,EKeys::LeftAlt);T.R.Release(P,EKeys::W);});
    Stops("another gun",[&]{A->Act(10);A->Act(13);});Stops("the chain",[&]{T.Tap(0,EKeys::X);});
    // The trigger: the first press takes the gun up, and it fires.
    T.Put(0,0,0,0);A->Hp=40;T.For(1);T.Tap(0,EKeys::F);T.For(.7);const int Mag=A->Magazine;T.R.Press(P,EKeys::LeftMouseButton);double Shot=0;for(;Shot<2&&A->Magazine==Mag;Shot+=1/60.)T.Tick();T.R.Release(P,EKeys::LeftMouseButton);EXPECT(Shot<.30);EXPECT(!A->Tending);EXPECT(A->Has(Field)==1);
    Note=Text("%.0f cm/s with busy hands, %.0f after a press of Shift, first round %.2f s after the trigger.%s",Slow,Fast,Shot,Said.c_str());
}
// A hit ends the plate cell. What has arrived stays, what has not is gone. While it is still in the hand nothing is lost.
TEST(physic_a_hit_ends_the_cell){
    Ward T({1},2);auto* A=T.M[0];T.Only(0,Cell,3);A->Buffer=10;A->Act(60+Cell);T.For(.8);A->TakeHit(10,nullptr);T.For(.3);EXPECT(!A->Tending);EXPECT(A->Has(Cell)==3);EXPECT(!A->Buffer);
    A->Buffer=10;A->Act(60+Cell);T.For(1.55);EXPECT(A->Has(Cell)==2);EXPECT(A->PlateDue>40);T.For(2);const int Before=A->Buffer;EXPECT(Before>=28&&Before<=31);A->TakeHit(4,nullptr);const int After=A->Buffer;EXPECT(!A->PlateDue);T.For(4);EXPECT(A->Buffer==After);
    // The dressing does not care.
    T.Only(0,Dressing,1);A->Hp=30;A->Act(60+Dressing);T.Till(4,[&]{return !A->Tending;});T.For(1);A->Buffer=90;const int Hp=A->Hp;A->TakeHit(10,nullptr);EXPECT(A->HpDue>20);T.For(7);EXPECT(A->Hp>Hp+20);
    Note=Text("plate %d when it was hit, %d for good",Before,After);
}
// What F takes: written out as a table.
TEST(physic_the_best_thing_first){
    struct FCase{int Hp,Plate,Strips,Dressings,Fields,Stims,Sprays,Cells,Want;};
    static const FCase L[]={{100,90,5,4,3,2,2,4,-1},{85,90,1,1,1,1,1,1,Strip},{70,90,1,1,1,1,1,1,Dressing},{50,90,1,1,1,1,1,1,Field},{20,90,1,1,1,1,1,1,Stim},{20,90,1,1,1,0,1,1,Field},{60,90,1,0,0,0,0,0,Strip},{60,90,0,0,0,1,1,0,Spray},{60,90,0,0,0,1,0,0,Stim},
        {90,20,1,1,1,1,1,1,Cell},{40,20,1,1,1,1,1,1,Field},{40,20,0,0,0,0,0,1,Cell},{100,20,0,0,0,0,0,0,-1},{100,85,0,0,0,0,0,1,-1},{100,80,0,0,0,0,0,1,Cell},{97,90,1,1,1,1,1,0,-1}};
    Ward T({1},2);auto* A=T.M[0];int Bad=0,n=0;
    for(const auto& C:L){A->Hp=C.Hp;A->Buffer=C.Plate;A->HpDue=A->PlateDue=A->Canned=0;const uint8 S[]={uint8(C.Strips),uint8(C.Dressings),uint8(C.Fields),uint8(C.Stims),uint8(C.Sprays),uint8(C.Cells),1};for(int k=0;k<Kinds;k++)A->Satchel[k]=S[k];if(A->Remedy()!=C.Want){Bad++;Note+=Text("line %d takes %d, not %d. ",n,A->Remedy(),C.Want);}n++;}
    EXPECT(Bad==0);
}
// The can works on whoever stands in front, from any crew, and on oneself if nobody does. What is left stays in it.
TEST(physic_the_can_heals_whoever_is_in_front){
    Ward T({1,2});auto *A=T.M[0],*B=T.M[1];T.Put(0,0,0,0);T.Put(1,180,0,180);T.Only(0,Spray,1);A->Hp=50;B->Hp=40;T.For(.1);
    A->Act(60+Spray);T.For(3);const int Theirs=B->Hp,Mine=A->Hp;EXPECT(Theirs>=74&&Theirs<=77);EXPECT(Mine==50);A->Act(69);T.Tick();EXPECT(!A->Tending);const int Left=A->Canned;EXPECT(Left>=53&&Left<=55);EXPECT(A->Has(Spray)==1);
    T.Put(0,0,0,180);T.For(.3);A->Act(60+Spray);T.For(2);EXPECT(A->Hp>=73&&A->Hp<=75);EXPECT(B->Hp==Theirs);T.For(3);EXPECT(A->Hp==100);EXPECT(!A->Tending);
    A->Hp=10;A->Act(60+Spray);T.For(4);EXPECT(!A->Tending);EXPECT(A->Has(Spray)==0);EXPECT(A->Canned==0);Note=Text("three seconds gave them %d, %d of 90 were left",Theirs-40,Left);
}
// Down, steadied by hand, up by hand, and the same with a spike. Thirty seconds the first time, twenty the second, twelve after that.
TEST(physic_down_and_up_again){
    Ward T({1,1});auto *A=T.M[0],*B=T.M[1];T.Put(0,0,0,0);T.Put(1,120,0,180);T.Only(0,Spike,0);T.Only(1,Spike,0);T.For(.2);
    T.Down(0);EXPECT_NEAR(A->Fading,30,.1);T.For(2);EXPECT_NEAR(A->Fading,28,.1);
    // Two seconds of help: the bleeding has stopped, there are twenty seconds more, and the clock stood still meanwhile.
    B->Assist(true);const double Stop=T.Till(4,[&]{return A->Steady;});EXPECT_NEAR(Stop,1.6,.05);EXPECT_NEAR(A->Fading,48,.2);B->Assist(false);T.For(.2);EXPECT(A->Recovery==0);EXPECT(A->Steady);
    B->Assist(true);const double Hand=T.Till(9,[&]{return A->Fading<=0;});EXPECT_NEAR(Hand,5,.06);EXPECT(A->Hp==30);EXPECT(A->Active);EXPECT(A->Falls==1);const double Once=A->Fading;(void)Once;
    B->Assist(false);T.Down(0);const double Second=A->Fading;EXPECT_NEAR(Second,20,.1);EXPECT(!A->Steady);T.Only(1,Spike,2);T.For(.1);B->Assist(true);const double Shock=T.Till(9,[&]{return A->Fading<=0;});EXPECT_NEAR(Shock,1.6,.05);EXPECT(A->Hp==50);EXPECT(B->Has(Spike)==1);
    B->Assist(false);T.Down(0);const double Third=A->Fading;EXPECT_NEAR(Third,12,.1);const double Out=T.Till(20,[&]{return !A->Active;});EXPECT_NEAR(Out,12,.1);
    Note=Text("steady after %.2f s, up by hand after %.2f s with 30, with a spike after %.2f s with 50, the third time gone after %.1f s",Stop,Hand,Shock,Out);
}
// A hit on whoever helps breaks it off. The bleeding stays stopped.
TEST(physic_a_hit_breaks_the_help){
    Ward T({1,1});auto *A=T.M[0],*B=T.M[1];T.Put(0,0,0,0);T.Put(1,120,0,180);T.Only(0,0,0);T.Only(1,0,0);T.For(.2);T.Down(0);B->Assist(true);T.For(3);EXPECT(A->Recovery>.55);B->TakeHit(12,nullptr);T.Tick();EXPECT(A->Recovery==0);EXPECT(!B->Helping.IsValid());EXPECT(A->Steady);EXPECT(A->Fading>40);
}
// Alone: the spike works once, with F held. The second time nobody comes.
TEST(physic_alone_only_once){
    Ward T({0});auto* A=T.M[0];auto* P=T.R.Pilots[0];T.Down(0);EXPECT(A->Fading>29);T.For(1);T.R.Press(P,EKeys::F);const double Up=T.Till(8,[&]{return A->Fading<=0;});T.R.Release(P,EKeys::F);EXPECT_NEAR(Up,3.2,.1);EXPECT(A->Active);EXPECT(A->Hp==50);EXPECT(A->Has(Spike)==0);
    A->Satchel[Spike]=2;T.For(2.2);EXPECT(!A->Tending);T.Down(0);T.Tick();EXPECT(!A->Active);Note=Text("up after %.2f s",Up);
}
// Without a spike and without anybody left there is nothing to wait for.
TEST(physic_nobody_waits_for_nothing){
    Ward T({1,1});auto *A=T.M[0],*B=T.M[1];T.Only(0,0,0);T.Only(1,0,0);T.Down(0);EXPECT(A->Hope());T.For(1);EXPECT_NEAR(A->Fading,29,.1);
    T.Down(1);T.Tick();EXPECT(!B->Active);EXPECT(!A->Hope());const double Rest=A->Fading,Out=T.Till(30,[&]{return !A->Active;});EXPECT_NEAR(Out,Rest/3,.15);
    // Letting go: G held.
    Ward Q({1,1});auto* P=Q.R.Pilots[0];Q.Down(0);Q.For(.3);Q.R.Press(P,EKeys::G);const double Gone=Q.Till(4,[&]{return !Q.M[0]->Active;});Q.R.Release(P,EKeys::G);EXPECT(Gone>1.1&&Gone<1.4);Note=Text("%.1f s instead of %.1f",Out,Rest);
}
// A stranger can help, if they look at whoever lies there. The own crew always comes first.
TEST(physic_a_stranger_can_help){
    Ward T({1,2});auto *A=T.M[0],*C=T.M[1];T.Put(0,0,0,0);T.Put(1,150,0,0);T.For(.2);T.Down(0);T.For(.1);EXPECT(!C->CanReach());T.R.Pilots[1]->SetControlRotation(FRotator(-30,180,0));T.For(.1);EXPECT(C->CanReach()==A);
    C->Assist(true);T.Till(6,[&]{return A->Fading<=0;});EXPECT(A->Active&&A->Hp==50);EXPECT(C->Has(Spike)==0);EXPECT(A->Has(Spike)==1);
}
// The wheel: F held, the mouse to a pocket, let go.
TEST(physic_the_wheel){
    Ward T({1});auto* A=T.M[0];auto* P=T.R.Pilots[0];int Right=0;
    for(int i=0;i<6;i++){
        A->Unpacked();for(int k=0;k<Kinds;k++)A->Satchel[k]=2;A->Hp=50;A->Buffer=5;A->Stamina=30;const double Yaw=P->GetControlRotation().Yaw;
        T.R.Press(P,EKeys::F);T.For(.4);EXPECT(P->Wheel);EXPECT(!A->Tending);P->WheelAt=FVector2D(.9*FMath::Sin(i*PI/3),.9*FMath::Cos(i*PI/3));T.Tick();EXPECT(P->WheelPick==i);T.R.Release(P,EKeys::F);T.Tick();T.Tick();
        Right+=A->Tending==Wheel[i]+1;EXPECT(!P->Wheel);EXPECT_NEAR(P->GetControlRotation().Yaw,Yaw,.01);A->Act(69);T.For(.3);
    }
    EXPECT(Right==6);
    // Nothing picked: nothing happens.
    T.R.Press(P,EKeys::F);T.For(.4);T.R.Release(P,EKeys::F);T.Tick();EXPECT(!A->Tending);
}
// What lies in the furniture, what goes into the satchel, and what stays behind.
TEST(physic_is_found_and_left){
    FRandomStream Dice(7);double Ward1[Kinds]={},Works[Kinds]={},Poor[Kinds]={},Rich[Kinds]={};const int N=20000;
    for(int i=0;i<N;i++){Ward1[Physic::Draw(Dice,Haul::Medicine,2)]+=100./N;Works[Physic::Draw(Dice,Haul::Crate,2)]+=100./N;Poor[Physic::Draw(Dice,Haul::Wardrobe,1)]+=100./N;Rich[Physic::Draw(Dice,Haul::Medicine,4)]+=100./N;}
    EXPECT(Works[Cell]>Ward1[Cell]*4);EXPECT(Ward1[Dressing]>15);EXPECT(Rich[Spike]>Poor[Spike]*1.6);EXPECT(Poor[Spike]<9&&Rich[Spike]<20);for(int k=0;k<Kinds;k++)EXPECT(Ward1[k]>1);
    Ward T({1,2});auto* A=T.M[0];T.Put(1,-1500,0,0);auto* C=T.R.W->SpawnActorDeferred<ABoxCache>(ABoxCache::StaticClass(),FTransform(FVector(-7880,-400,5)));C->Tier=2;C->Meds={Dressing,Dressing,Dressing,Cell};C->FinishSpawning(FTransform(FVector(-7880,-400,5)));T.Put(0,0,0,0);T.For(.2);
    EXPECT(A->Uses(C));A->Act(1);T.For(3);EXPECT(A->Has(Dressing)==4);EXPECT(A->Has(Cell)==2);EXPECT(C->Meds.Num()==1);EXPECT(!A->Uses(C));EXPECT(!A->Fits(C));EXPECT(!C->Bare);
    // Whoever falls leaves the best four.
    A->Satchel={5,4,1,1,0,2,1};A->Finish(false);T.For(.2);const ABoxCache* Bag=nullptr;for(auto* B:T.R.Find<ABoxCache>())if(B->Kind==Haul::Bag)Bag=B;EXPECT(Bag);if(Bag){EXPECT(Bag->Meds.Num()==4);EXPECT(Bag->Meds.Contains(uint8(Spike)));EXPECT(Bag->Meds.Contains(uint8(Stim)));EXPECT(Bag->Meds.Contains(uint8(Cell)));}
    Note=Text("a ward: %.0f%% dressings, %.0f%% spikes. A crate: %.0f%% cells",Ward1[Strip]+Ward1[Dressing]+Ward1[Field],Ward1[Spike],Works[Cell]);
}
// The computer's couriers use the same satchel: they dress wounds and fill the plate when it is quiet, and never run out of thin air.
TEST(physic_couriers_mend_themselves){
    Raid R(NM_ListenServer,true);auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);for(TActorIterator<ASentry> I(R.W);I;++I)I->Destroy();Stage::Paths(UWalkMap::Of(R.Mode));R.Mode->Raw=true;R.Man(0)->SetActorLocation(FVector(-9200,-2460,96));
    auto* A=Cast<ARunner>(ACourierMind::Send(R.W,3,0)->GetPawn());R.Run(.4);A->SetActorLocation(FVector(-6300,0,96));A->Hp=30;A->Buffer=0;A->Invulnerable=0;EXPECT(A->Has(Dressing)==2);
    double Whole=99;R.Until(60,[&]{if(A->Hp>=95&&A->Buffer>=38){Whole=0;return true;}return false;});EXPECT(Whole==0);EXPECT(A->Has(Dressing)==0);EXPECT(A->Has(Cell)==0);EXPECT(A->Has(Spike)==1);Note=Text("%d health, %d plate",A->Hp,A->Buffer);
}

// Dressings, needles, cells, and getting somebody up. The server counts, everybody is told.
#include "Physic.h"
#include "Relay.h"
#include "Nurse.h"
#include "Arsenal.h"
#include "Haul.h"
#include "Earshot.h"
#include "Mind.h"
#include "Raid.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "GameFramework/CharacterMovementComponent.h"

uint8 Physic::Draw(FRandomStream& Dice,int32 Furniture,int32 Tier){
    static constexpr float Ward[Kinds]={14,24,20,13,10,5,9},Street[Kinds]={26,24,9,7,4,24,6},Works[Kinds]={18,12,7,8,2,46,7};
    const float* Odds=Furniture==Haul::Medicine||Furniture==Haul::Trolley?Ward:Furniture==Haul::Crate||Furniture==Haul::Tote?Works:Street;
    float Share[Kinds],All=0;for(int32 k=0;k<Kinds;k++)All+=Share[k]=Odds[k]*(1+.4f*Of(k).Rank*(FMath::Clamp(Tier,1,4)-1));
    float Left=Dice.FRand()*All;for(int32 k=0;k<Kinds;k++)if((Left-=Share[k])<0)return uint8(k);
    return Dressing;
}
int32 ARunner::Has(int32 K) const{return Satchel.IsValidIndex(K)?Satchel[K]:0;}
int32 ARunner::Medicine() const{int32 N=0;for(uint8 C:Satchel)N+=C;return N;}
bool ARunner::Stows(int32 K){
    if(K<0||K>=Physic::Kinds)return false;
    if(Satchel.Num()<Physic::Kinds)Satchel.SetNumZeroed(Physic::Kinds);
    if(Satchel[K]>=Physic::Of(K).Most)return false;
    Satchel[K]++;return true;
}
bool ARunner::Uses(const ABoxCache* C) const{return C&&C->Meds.ContainsByPredicate([this](uint8 K){return Has(K)<Physic::Of(K).Most;});}
void ARunner::Unpacked(){
    Satchel.SetNumZeroed(Physic::Kinds);for(int32 k=0;k<Physic::Kinds;k++)Satchel[k]=Physic::Of(k).First;
    Tending=HpDue=PlateDue=Canned=Bands=Falls=TendWas=0;Due=Filling=Grain=Can=Sated=Crumb=TendAge=Heal=0;FadeSpan=30;Spent=Steady=false;
}
// The best thing in there for what is missing now, or -1. One rule for people and for the computer's couriers.
int32 ARunner::Remedy() const{
    using namespace Physic;
    const int32 Gone=Maximum-Hp-HpDue,Bent=Arsenal::Plate(Coat).Charge-Buffer-PlateDue;const bool Can_=Has(Spray)>0||Canned>0;
    if(Hp<=35&&Gone>=30&&Has(Stim))return Stim;                        // no time for bandages
    const bool Cloth=Has(Strip)||Has(Dressing)||Has(Field)||Can_;
    if(Bent>=15&&Has(Cell)&&(Gone<45||!Cloth))return Cell;               // somebody who still stands well needs the plate more
    if(Gone>=5){
        for(int32 k:{int32(Strip),int32(Dressing),int32(Field)})if(Has(k)&&Of(k).Gives>=Gone-6)return k;      // the smallest one that is enough
        for(int32 k:{int32(Field),int32(Dressing),int32(Strip)})if(Has(k))return k;
        if(Can_)return Spray;
        if(Has(Stim)&&Gone>=20)return Stim;
    }
    return Bent>=8&&Has(Cell)?int32(Cell):-1;
}
void Physic::Beats(int32 K,float From,float To,TFunctionRef<void(EGesture)> Do){
    auto At=[&](float T,EGesture G){if(From<T&&To>=T)Do(G);};
    if(K<=Field){
        At(.10f/Of(K).Takes,Open);At(Torn(K),Tear);
        const FWind W=Wind(K);for(int32 k=0;k<W.Turns;k++)At(W.From+(W.To-W.From)*(k+.06f)/W.Turns,Turn);
        At(W.To+.055f,Pull);
    }else if(K==Stim){At(.10f,Open);At(Uncapped,Cap);At(Stuck,Jab);}
    else if(K==Spray)At(.32f,Ball);
    else if(K==Cell){At(.07f,Open);At(.60f,Push);}
}
float ARunner::TendPhase() const{return Tending?FMath::Clamp(TendAge/Physic::Of(Tending-1).Takes,0.f,1.f):0.f;}
void ARunner::Mends(float Points){
    Crumb+=Points;const int32 N=FMath::FloorToInt32(Crumb+1e-3f);Crumb=FMath::Max(0.f,Crumb-N);
    Hp=FMath::Min(Maximum,Hp+N);if(Hp>=Maximum)Crumb=Owed=0;
}
// Whoever stands in front and could use it. The can does not ask which crew somebody belongs to.
ARunner* ARunner::InFront() const{
    const FVector Here=GetActorLocation(),Way=GetBaseAimRotation().Vector().GetSafeNormal2D();ARunner* Who=nullptr;double Best=.78;
    for(TActorIterator<ARunner> I(GetWorld());I;++I){
        if(*I==this||!I->Active||I->Fading>0||I->Hp>=I->Maximum)continue;
        const FVector To=I->GetActorLocation()-Here;if(To.Size2D()>270||FMath::Abs(To.Z)>140)continue;
        const double Along=To.GetSafeNormal2D()|Way;if(Along<Best)continue;
        FCollisionQueryParams Test(NAME_None,false,this);Test.AddIgnoredActor(*I);
        if(GetWorld()->LineTraceTestByChannel(ViewOrigin(),I->GetActorLocation(),ECC_Visibility,Test))continue;
        Best=Along;Who=*I;
    }
    return Who;
}
bool ARunner::Tend(int32 K){
    using namespace Physic;
    if(!HasAuthority()||!Active||Waits()||Fading>0||Tending||Roped()||IsRolling()||Helping.IsValid())return false;
    auto No=[&](const TCHAR* Why){Message(Why,1);return false;};
    if(K<0){
        const bool Whole=Hp+HpDue>=Maximum-4&&Buffer+PlateDue>=Arsenal::Plate(Coat).Charge-7;
        return No(Whole?TEXT("Nothing to mend."):TEXT("Nothing left to mend it with."));
    }
    if(K>=Kinds||K==Spike)return No(TEXT("That one is for somebody who lies on the floor."));
    if(!Has(K)&&!(K==Spray&&Can>0))return No(TEXT("There is none left."));
    // Nothing is opened for nothing.
    if(K==Cell&&Buffer+PlateDue>=Arsenal::Plate(Coat).Charge)return No(TEXT("The plate is whole."));
    if(K<=Field&&Hp+HpDue>=Maximum)return No(TEXT("Nothing to mend."));
    if(K==Stim&&Hp+HpDue>=Maximum&&Stamina>70)return No(TEXT("You do not need it."));
    if(K==Spray&&Hp+HpDue>=Maximum&&!InFront())return No(TEXT("Nothing to mend."));
    if(Skid>0)EndGlide();
    StopDigging();Reload=0;BurstLeft=0;FastRun=Aiming=false;Sated=0;
    if(K==Spray&&Can<=0)Can=Of(Spray).Gives;
    Tending=uint8(K+1);Heal=K==Spray?Can*Of(Spray).Over/Of(Spray).Gives:Of(K).Takes;TendAge=0;SendNoise(Of(K).Heard);ForceNetUpdate();
    return true;
}
// What the others see of the count: whole points, and never more than there is room for.
void ARunner::Tally(){
    HpDue=uint8(FMath::Clamp(FMath::CeilToInt32(Due-.01f),0,FMath::Max(0,Maximum-Hp)));PlateDue=uint8(FMath::Clamp(FMath::CeilToInt32(Filling-.01f),0,FMath::Max(0,Arsenal::Plate(Coat).Charge-Buffer)));Canned=uint8(FMath::CeilToInt32(Can));
}
void ARunner::StopTending(){if(Tending||Heal>0){Tending=0;Heal=0;ForceNetUpdate();}}
// The hands are done.
void ARunner::Tended(int32 K){
    using namespace Physic;
    const auto& It=Of(K);Satchel[K]--;Tending=0;Heal=0;
    if(K<=Field){Due+=It.Gives;DuePace=It.Gives/It.Over;Bands=uint8(FMath::Min(250,Bands+1));}
    else if(K==Stim){Mends(It.Gives);Stamina=100;Winded=false;Breather=0;}
    else if(K==Cell){Filling+=It.Gives;FillPace=It.Gives/It.Over;}
    Tally();ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("PHYSIC %s hp=%d due=%.0f plate=%d filling=%.0f left=%d"),It.Name,Hp,Due,Buffer,Filling,Has(K));
}
void ARunner::PhysicTick(float D){
    using namespace Physic;
    if(Fading>0){Due=Filling=0;HpDue=PlateDue=0;StopTending();return;}
    // What was put on works little by little, whatever the hands do meanwhile.
    if(Due>0){float G=FMath::Min(Due,DuePace*D);if(Due-G<.02f)G=Due;Due-=G;Mends(G);if(Hp>=Maximum)Due=0;}
    if(Filling>0){
        const int32 Most=Arsenal::Plate(Coat).Charge;float G=FMath::Min(Filling,FillPace*D);if(Filling-G<.02f)G=Filling;Filling-=G;Grain+=G;
        const int32 N=FMath::FloorToInt32(Grain+1e-3f);Grain=FMath::Max(0.f,Grain-N);Buffer=FMath::Min(Most,Buffer+N);if(Buffer>=Most||Filling<=0){Filling=Grain=0;if(Buffer>=Most)Worn=0;}
    }
    Tally();
    if(!Tending)return;
    if(Roped()||IsRolling()||Skid>0||Helping.IsValid()){StopTending();return;}
    const int32 K=Tending-1;
    if(K==Spray){
        // As long as there is something in it, for whoever is in front, and for oneself if nobody is.
        auto* To=InFront();if(!To)To=this;
        if(To->Hp+To->HpDue>=To->Maximum){if((Sated+=D)>.3f)StopTending();return;}
        Sated=0;const float Dose=FMath::Min(Can,D*Of(Spray).Gives/Of(Spray).Over);Can-=Dose;To->Mends(Dose);Heal=FMath::Max(.01f,Can*Of(Spray).Over/Of(Spray).Gives);
        if(Can<.01f){Can=0;Canned=0;Satchel[Spray]=uint8(FMath::Max(0,Has(Spray)-1));StopTending();}
        return;
    }
    if((Heal=FMath::Max(0.f,Heal-D))<=0)Tended(K);
}
// A blow. Whatever fills the plate stops there, and what has not arrived by then is gone.
void ARunner::Jolted(){
    if(Filling>0){Filling=Grain=0;PlateDue=0;Message(TEXT(""),18);}
    if(Tending==Physic::Cell+1)StopTending();
}
// On every computer: the clock of the hands, and what is heard of them.
void ARunner::PhysicLook(float D){
    using namespace Physic;
    if(Tending!=TendWas){TendWas=Tending;TendAge=0;}
    const int32 K=int32(Tending)-1;const bool Works_=Tending&&Active;
    if(Works_){const float Span=K==Spray?1.f:Of(K).Takes,Was=TendAge/Span;TendAge+=D;Beats(K,Was,TendAge/Span,[this](EGesture G){Ear::Tend(this,G);});}
    Ear::Keep(this,0,MistId,Works_&&K==Spray&&TendAge>Mist);
    if(Nurse)Nurse->Tick(*this,D);
    // The cell hums under the coat, higher and higher until the plate is whole.
    Ear::Keep(this,1,HumId,Active&&PlateDue>0&&Fading<=0,.84f+.34f*Buffer/FMath::Max(1,Arsenal::Plate(Coat).Charge));
    // The coil of a spike fills over whoever lies there. It is timed so that it is full when the needle goes in.
    Ear::Keep(this,2,WhineId,Fading>0&&Rescue>=2&&(1-Recovery)*(Rescue==3?Alone:Of(Spike).Takes)<1.54f);
}
// ---------------------------------------------------------------------------------------- on the floor
bool ARunner::CanRise() const{return !Spent&&Has(Physic::Spike)>0;}
// Is there anybody left who could come? Nobody has to lie there and wait for nothing.
bool ARunner::Hope() const{
    if(CanRise())return true;
    if(CrewId)for(TActorIterator<ARunner> I(GetWorld());I;++I)if(*I!=this&&I->Active&&I->CrewId==CrewId&&(I->Fading<=0||I->CanRise()))return true;
    return false;
}
ARunner* ARunner::CanReach() const{
    if(!Active||Fading>0||Heal>0||Reload>0)return nullptr;
    const FVector Way=GetBaseAimRotation().Vector().GetSafeNormal2D();ARunner* Nearest=nullptr;double Best=273.;
    for(TActorIterator<ARunner> I(GetWorld());I;++I){
        if(*I==this||!I->Active||I->Fading<=0||I->Towed)continue;
        const bool Own=CrewId&&I->CrewId==CrewId;double D=FVector::Dist(GetActorLocation(),I->GetActorLocation());
        // One's own always. A stranger only if one really looks at them, and never before the own crew: who lies there is still somebody.
        if(!Own){if(Alias||D>210||((I->GetActorLocation()-GetActorLocation()).GetSafeNormal2D()|Way)<.8)continue;D+=62;}
        if(D>Best)continue;
        FCollisionQueryParams Test(NAME_None,false,this);Test.AddIgnoredActor(*I);
        if(GetWorld()->LineTraceTestByChannel(GetActorLocation(),I->GetActorLocation(),ECC_Visibility,Test))continue;
        Nearest=*I;Best=D;
    }
    return Nearest;
}
void ARunner::BreakLink(){
    if(auto* Other=Helping.Get();Other&&Other->Helper.Get()==this){Other->Helper.Reset();Other->Recovery=0;Other->Rescue=0;}
    if(auto* Other=Helper.Get();Other&&Other->Helping.Get()==this){Other->Helping.Reset();Other->Recovery=0;Other->Rescue=0;}
    Helping.Reset();Helper.Reset();Recovery=0;Rescue=0;
}
void ARunner::Assist_Implementation(bool HeldDown){
    if(!HeldDown){if(Helping.IsValid())BreakLink();return;}
    if(!Active||Helping.IsValid())return;
    auto* Patient=Fading>0?(CanRise()?this:nullptr):CanReach();
    if(!Patient||Patient->Helper.IsValid())return;
    Helping=Patient;Patient->Helper=this;Recovery=Patient->Recovery=0;
    FastRun=false;Aiming=false;SendNoise(Physic::Of(Physic::Dressing).Heard);
}
bool ARunner::RescueTick(float Dt){
    using namespace Physic;
    Invulnerable=FMath::Max(0.f,Invulnerable-Dt);
    if(Fading<=0){
        if(Recovery>0&&!Helping.IsValid())BreakLink();
        return false;
    }
    auto* Ally=Helper.Get();
    // Hands on the wound hold the clock. If nobody can come any more it runs out quickly.
    if(!Ally)Fading=FMath::Max(0.f,Fading-Dt*(Hope()?1.f:3.f));
    if(Fading<=0){
        // Out of sight the computer's couriers only die as often as the run allows.
        if(auto* Mode=GetWorld()->GetAuthGameMode<ARelayMode>();Mode&&Alias&&!Mode->Plans[FMath::Clamp(CrewId-1,0,ARaidState::Crews-1)].Stage&&!Mode->Raw&&Mode->Fallen>=Mode->MayLose()){BreakLink();Spent=true;Hp=35;Invulnerable=2.f;UnCrouch();ForceNetUpdate();return false;}
        Finish(false);return true;
    }
    if(!Ally){Recovery=0;return true;}
    const bool Self=Ally==this,Quick=Self?CanRise():Ally->Has(Spike)>0;
    if(!Ally->Active||Ally->Helping.Get()!=this||(!Self&&Ally->CanReach()!=this)||
        (Self&&!Quick)||GetVelocity().Size2D()>24||Ally->GetVelocity().Size2D()>42){
        BreakLink();return true;
    }
    Rescue=Ally->Rescue=Self?3:Quick?2:1;
    const float Needs=Self?Alone:Quick?Of(Spike).Takes:ByHand;
    Recovery+=Dt/Needs;
    Ally->Recovery=Recovery;
    // The first thing anybody can do, with nothing but two hands: it stops running out of them.
    if(!Self&&!Steady&&Recovery*Needs>=Stops){
        Steady=true;Fading=FMath::Min(Fading+Steadied,60.f);FadeSpan=uint8(FMath::Max(float(FadeSpan),Fading));ForceNetUpdate();RelayCue(3,GetActorLocation());
        if(!Quick)Ally->Message(TEXT("The bleeding has stopped. Hold on, and they get up."),-1);
    }
    if(Recovery>=1){
        if(Quick){Ally->Satchel[Spike]--;SendNoise(Of(Spike).Heard);}
        Spent|=Self;Hp=Quick?Awake:Weak;Invulnerable=2.f;Fading=0.f;Steady=false;Stamina=Quick?100.f:40.f;Winded=false;
        BreakLink();UnCrouch();ForceNetUpdate();
        RelayCue(Quick?4:2,GetActorLocation());
        UE_LOG(LogTemp,Display,TEXT("CHOIR recovery self=%d hp=%d spikes=%d"),int(Self),Hp,Ally->Has(Spike));
    }
    return true;
}

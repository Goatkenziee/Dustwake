#include "Relay.h"
#include "Arsenal.h"
#include "Earshot.h"
#include "EngineUtils.h"
// A gun that burns copper is not silent between two rounds. The current of the RUSH-9 whines for as long as the finger stays on it, higher and higher, and
// dies when it leaves. The flywheel of the HARROW needs its time to come up, and runs on for a while when nobody asks it to any more.
void ARunner::HumTick(float D){
    const int32 Id=GunId();const bool Heavy=Id==Arsenal::Hammer,Mine_=Heavy||Id==5;
    if(Mine_&&Heavy!=SpunHeavy){Spun=0;SpunHeavy=Heavy;}
    const bool On=Active&&Mine_&&Reload<=0&&Fading<=0&&RecentShot>FMath::Max(0.f,.21f-2.2f*FireGap());
    Spun=FMath::FInterpConstantTo(Spun,On?1.f:0.f,D,SpunHeavy?(On?.80f:Mine_?.36f:3.f):(On?1.5f:4.2f));
    Ear::Runs(this,CoilId,Spun>.03f,Spun,SpunHeavy);
}
// Every round of the HARROW heats the water. Forty-six without a pause, and it opens its flaps and will not go on until the steam is out. The server and the
// one who shoots count for themselves, from the same shots.
void ARunner::Boiled(){
    Boil+=1/Arsenal::Boils;if(Boil<.999f||Shriek>0)return;
    Boil=1;Shriek=Arsenal::Steams;Puff=0;Ear::Steam(this);if(HasAuthority())SendNoise(4200);
}
void ARunner::BoilTick(float D){
    if(GunId()!=Arsenal::Hammer||!Active){Boil=FMath::Max(0.f,Boil-D*Arsenal::Cools);Shriek=0;return;}
    if(Shriek<=0){if(RecentShot<=.06f)Boil=FMath::Max(0.f,Boil-D*Arsenal::Cools);return;}
    Shriek=FMath::Max(0.f,Shriek-D);Boil=Shriek/Arsenal::Steams;
    if(GetNetMode()==NM_DedicatedServer||Shriek<.55f||(Puff-=D)>0)return;
    // White out of both sides, with the green of the fire in it.
    Puff=.055f;const FVector Ahead=(Mine()&&!ThirdPerson?GetControlRotation():GetBaseAimRotation()).Vector(),Side=FVector::CrossProduct(FVector::UpVector,Ahead).GetSafeNormal(),From=MuzzleAt()-Ahead*37;
    for(TActorIterator<ADistrict> I(GetWorld());I;++I){for(int k=-1;k<2;k+=2)I->Emit(From+Ahead*FMath::FRandRange(-8.,8.)+Side*(3.2*k),From+Side*(60.*k)+FVector(0,0,-9),18,10);break;}
}

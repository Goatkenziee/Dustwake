#include "Hearing.h"
#include "Relay.h"
#include "Walk.h"
#include "Site.h"
#include "Async/Async.h"
#include "Async/ParallelFor.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Camera/PlayerCameraManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Containers/Queue.h"
#include <atomic>

#include "Mixer.inl"
namespace {
// The bank takes 130 megabytes of memory: it is read once and kept, whatever map is opened next.
TSharedPtr<FFoundryBank,ESPMode::ThreadSafe> Shelf;
// A bank that somebody else has brought into memory, for a build without files.
TArray<uint8> Given;
// How loud something still is after this way. Five times as far as it is half as loud, and there is nothing left of it.
float Roll(double Path,float Reach){const double X=Path/FMath::Max(40.f,Reach);return float((1-FMath::SmoothStep(2.8,5.,X))/(1+FMath::Pow(X,1.32)));}
// What a room swallows of every sound that hits its walls. Tiles hardly anything, a padded cell nearly half.
float Swallows(int32 Style){
    switch(Style){
        case 0:case 1:return .085f;case 2:return .115f;case 3:return .19f;case 4:return .135f;case 5:case 6:return .062f;case 7:return .066f;case 8:return .08f;case 9:return .058f;
        case 10:return .095f;case 11:return .15f;case 12:return .18f;case 13:return .48f;case 14:return .11f;case 15:return .10f;case 16:return .15f;case 17:return .19f;case 19:return .17f;case 21:return .08f;case 22:return .085f;
        default:return .12f;
    }
}
}
// ---------------------------------------------------------------------------------------------- the side of the game
struct FEars
{
    struct FLive{
        uint32 Id=0;FVector At=FVector::ZeroVector,Off=FVector::ZeroVector;TWeakObjectPtr<const AActor> Who;bool Tied=false,Loop=false,Hands=false;    // Hands: goes on in one's own hands and has no place
        float Reach=900,Wet=1;double Until=0,Again=0;UHearing::FWay Way;float Loud=0,Cut=20000,Side=9,Front=9,Sent=-1;
    };
    TArray<FLive> Live;uint32 Serial=0;int32 Was[Foundry::Total];
    FVector Ear=FVector::ZeroVector,Ahead=FVector::ForwardVector,Right=FVector::RightVector;
    const AActor* Self=nullptr;const Site::FRoom* Room=nullptr;const Site::FRoom* Stage=nullptr;
    double Now=0;float Mood=0,RoomFor=9,Open=-1;bool Set=false,Shaped=false,Roof=false;
    FEars(){for(int32& W:Was)W=-1;}
};
UHearing::FSpy UHearing::Spy=nullptr;
void UHearing::Offer(TArray<uint8>&& Raw){Given=MoveTemp(Raw);Shelf.Reset();}
bool UHearing::OpenBank(){
    Stream=MakeShared<FHearing,ESPMode::ThreadSafe>();Ears=MakeShared<FEars>();
    if(Shelf.IsValid()){Stream->Bank=Shelf;Stream->Ready=true;return true;}
    if(Given.Num()){
        auto New=MakeShared<FFoundryBank,ESPMode::ThreadSafe>();New->Raw=MoveTemp(Given);Given.Reset();if(!New->Read())return false;
        Shelf=New;Stream->Bank=New;Stream->Ready=true;return true;
    }
    const FString File=FPaths::ProjectContentDir()/TEXT("FieldTakes/Foundry.dwr");
    if(!FPaths::FileExists(File)){Stream.Reset();return false;}
    // 46 megabytes to read and 130 to unpack. The menu does not wait for them.
    AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask,[Line=Stream,File](){
        auto New=MakeShared<FFoundryBank,ESPMode::ThreadSafe>();
        if(!FFileHelper::LoadFileToArray(New->Raw,*File)||!New->Read()){UE_LOG(LogTemp,Warning,TEXT("EAR the sound bank cannot be read"));return;}
        Line->Bank=New;Line->Ready=true;
        AsyncTask(ENamedThreads::GameThread,[New](){Shelf=New;UE_LOG(LogTemp,Display,TEXT("EAR %d sounds ready"),New->Takes.Num());});
    });
    return true;
}
bool UHearing::Works() const{return Stream.IsValid()&&Stream->Ready.load();}
float UHearing::Peak() const{return Stream.IsValid()?Stream->Peak.exchange(0.f):0.f;}
float UHearing::Seconds(int32 Take) const{return Works()&&Stream->Bank->Takes.IsValidIndex(Take)?float(Stream->Bank->Takes[Take].Frames)/Stream->Bank->Rate:0.f;}
const int16* UHearing::Samples(int32 Take,int32& Frames) const{
    if(!Works()||!Stream->Bank->Takes.IsValidIndex(Take)||Stream->Bank->Ways!=2){Frames=0;return nullptr;}
    Frames=Stream->Bank->Takes[Take].Frames;return Stream->Bank->Data(Take);
}
float UHearing::Energy(int32 Take) const{
    if(!Works()||!Stream->Bank->Takes.IsValidIndex(Take)||!Stream->Bank->Ways)return 0;
    const auto& B=*Stream->Bank;const int64 N=int64(B.Takes[Take].Frames)*B.Ways;const int16* S=B.Data(Take);double E=0;for(int64 i=0;i<N;i++)E+=double(S[i])*S[i];
    return float(E/B.Ways/B.Rate/1.07374e9);
}
bool UHearing::Init(int32& SampleRate){NumChannels=2;SampleRate=48000;PreferredBufferLength=1024;return true;}
ISoundGeneratorPtr UHearing::CreateSoundGenerator(const FSoundGeneratorInitParams&){
    return Stream.IsValid()&&!(Stream->Bank.IsValid()&&!Stream->Bank->Ways)?ISoundGeneratorPtr(MakeShared<FHearingMix,ESPMode::ThreadSafe>(Stream.ToSharedRef())):nullptr;
}
UHearing::UHearing(const FObjectInitializer& Init):Super(Init){bAllowSpatialization=false;}
// For a build whose mixer runs somewhere else: the messages since the last call, as they are, and the two loudness controls.
int32 UHearing::Drain(TArray<uint8>& Out,float& All,float& Voices){
    if(!Stream.IsValid())return 0;
    int32 N=0;FAsk A;while(Stream->Asks.Dequeue(A)){Out.Append(reinterpret_cast<const uint8*>(&A),sizeof(A));N++;}
    All=Stream->All.load();Voices=Stream->Talk.load();return N;
}
void UHearing::Heard(float Loudest){if(Stream.IsValid()&&Loudest>Stream->Peak.load())Stream->Peak=Loudest;}
// Straight through the air, round the corner through the doors, or dull through the wall: whatever arrives louder.
UHearing::FWay UHearing::Through(const FVector& To,const FVector& From,const AActor* Skip) const{
    FWay W;W.Seems=From;const FVector Off=From-To;const double Plain=Off.Size();W.Path=Plain;
    W.Cut=float(20000/(1+FMath::Square(Plain/5600)));
    const UWorld* World=GetWorld();if(Plain<140||!World||!Ears.IsValid()||Ears->Stage)return W;
    const FVector Dir=Off/Plain;FCollisionQueryParams Q(NAME_None,false,Skip);if(Ears->Self)Q.AddIgnoredActor(Ears->Self);
    if(!World->LineTraceTestByChannel(To,From-Dir*FMath::Min(34.,Plain*.3),ECC_Visibility,Q))return W;
    const auto *A=Site::RoomAt(To),*B=Site::RoomAt(From);
    if(A&&A==B){W.Cut=FMath::Min(W.Cut,4600.f);W.Loud=.7f;return W;}               // a cupboard or a machine stands in between
    if(!A||!B){W.Cut=FMath::Min(W.Cut,Plain<900?1500.f:1100.f);W.Loud=.46f;return W;}
    // The wall itself lets through the deep notes, less of them the more walls there are.
    const float Wall=.34f*Roll(Plain,900)/(1+float(Plain)/2600);
    const auto* Map=UWalkMap::Of(World);FVector Door=From;
    if(Map&&Map->Ready()){
        const double L=Map->Far(From,To,&Door);
        if(L<Plain*4+2600){
            const double More=FMath::Max(0.,L-Plain);const float Round=.92f/(1+float(More)/2800);
            if(Round*Roll(L,900)>Wall*.8f){
                W.Path=L;W.Loud=Round;W.Cut=FMath::Min(float(20000/(1+FMath::Square(L/5600))),float(7600/(1+More/1100)));
                // It comes out of the doorway. Close behind the door it still points at the thing itself.
                W.Seems=FMath::Lerp(Door,From,FMath::Clamp(FVector::Dist(Door,From)/FMath::Max(60.,FVector::Dist(Door,To)),0.,1.)*.25);
                return W;
            }
        }
    }
    W.Loud=Wall/FMath::Max(.0001f,Roll(Plain,900));W.Cut=FMath::Min(W.Cut,FMath::Abs(Off.Z)>300?430.f:560.f);
    return W;
}
static void Point(FAsk& A,FEars& E,FEars::FLive& L){
    const FVector To=L.Way.Seems-E.Ear;const double Far=To.Size();const FVector Dir=Far>1?To/Far:E.Ahead;
    // Closer than half a metre it is no longer on one side.
    const float Near=float(FMath::Clamp(Far/70,0.,1.));
    A.Side=float(Dir|E.Right)*Near;A.Front=float(Dir|E.Ahead);A.Loud=Roll(L.Way.Path,L.Reach)*L.Loud;A.Cut=L.Cut;
    A.Wide=float(FMath::Clamp(1-L.Way.Path/1100,0.,1.));A.Wet=L.Wet*float(FMath::Clamp(FMath::Sqrt(L.Way.Path/340),.42,3.4));
    L.Side=A.Side;L.Front=A.Front;L.Sent=A.Loud;
}
uint32 UHearing::Play(int32 Take,const FVector* At,const FTone& T){
    if(!Works()||Take<0||Take>=Foundry::Total||T.Gain<=0)return 0;
    auto& E=*Ears;FAsk A;A.Kind=FAsk::Start;A.Id=++E.Serial?E.Serial:++E.Serial;A.Take=Take;A.Bus=T.Bus;A.Loop=T.Loop;A.Gain=T.Gain;A.Pitch=FMath::Clamp(T.Pitch,.05f,6.f);A.Delay=T.Lands?FMath::Max(0.f,T.Delay-Foundry::Lands[Take]*.001f/A.Pitch):T.Delay;A.In=T.In;A.Long=T.Long;A.Key=T.Key;A.Gap=T.Gap;
    if(At){
        FEars::FLive L;L.Id=A.Id;L.At=*At;L.Reach=T.Reach;L.Wet=T.Wet;L.Loop=T.Loop;L.Who=T.Who;L.Tied=T.Who!=nullptr&&T.Stays;if(L.Tied)L.Off=*At-T.Who->GetActorLocation();
        if(!T.Loop&&FVector::DistSquared(E.Ear,*At)>FMath::Square(5.*FMath::Max(40.f,T.Reach)))return 0;       // no need to ask the walls
        L.Way=Through(E.Ear,*At,T.Who);L.Loud=L.Way.Loud;L.Cut=L.Way.Cut;
        A.Placed=true;Point(A,E,L);if(!T.Loop&&A.Loud*A.Gain<.0016f)return 0;
        const float Travel=T.Loop?0.f:float(L.Way.Path/34400);A.Delay+=Travel;
        L.Until=E.Now+(T.Loop?T.Long>0?A.Delay+T.Long+.3:1e12:A.Delay+Seconds(Take)/A.Pitch+.2);L.Again=E.Now+.12+.08*(A.Id%7)/7.;
        if(T.Loop||L.Until-E.Now>.25)E.Live.Add(L);
    }else{
        A.Wet=T.Wet*.5f;
        if(T.Loop){FEars::FLive L;L.Id=A.Id;L.Loop=L.Hands=true;L.Until=E.Now+(T.Long>0?A.Delay+T.Long+.3:1e12);E.Live.Add(L);}      // or nobody would know that it is still going, and start it again every frame
    }
    if(Spy)Spy(Take,A.Gain*A.Loud,A.Pitch,A.Loop,At,A.Delay);
    Stream->Asks.Enqueue(A);return A.Id;
}
uint32 UHearing::Any(const Foundry::FSet& Set,const FVector* At,const FTone& T){
    if(!Ears.IsValid()||Set.Count<1)return 0;
    int32& Last=Ears->Was[Set.First];int32 n=FMath::RandHelper(Set.Count);if(Set.Count>1&&n==Last)n=(n+1+FMath::RandHelper(Set.Count-1))%Set.Count;Last=n;
    return Play(Set.First+n,At,T);
}
void UHearing::Move(uint32 Id,const FVector& At){if(Id&&Ears.IsValid())for(auto& L:Ears->Live)if(L.Id==Id){L.At=At;L.Tied=false;return;}}
void UHearing::Set(uint32 Id,float Gain,float Pitch){if(Id&&Works()){FAsk A;A.Kind=FAsk::Level;A.Id=Id;A.Gain=Gain;A.Pitch=FMath::Clamp(Pitch,.05f,6.f);Stream->Asks.Enqueue(A);}}
void UHearing::End(uint32 Id,float Out){
    if(!Id||!Works())return;
    FAsk A;A.Kind=FAsk::End;A.Id=Id;A.In=Out;Stream->Asks.Enqueue(A);
    for(auto& L:Ears->Live)if(L.Id==Id){L.Loop=false;L.Until=Ears->Now+Out+.05;break;}
}
bool UHearing::Runs(uint32 Id) const{return Id&&Ears.IsValid()&&Ears->Live.ContainsByPredicate([Id](const FEars::FLive& L){return L.Id==Id;});}
void UHearing::Clear(float Out){if(!Works())return;FAsk A;A.Kind=FAsk::Reset;A.In=Out;Stream->Asks.Enqueue(A);Ears->Live.Reset();}
const Site::FRoom* UHearing::Room() const{return Ears.IsValid()?Ears->Room:nullptr;}
bool UHearing::Roofed() const{return Ears.IsValid()&&Ears->Roof;}
FVector UHearing::Ear() const{return Ears.IsValid()?Ears->Ear:FVector::ZeroVector;}
void UHearing::Pretend(const Site::FRoom* There){if(Ears.IsValid()&&Ears->Stage!=There){Ears->Stage=There;Ears->RoomFor=9;Ears->Shaped=false;}}
void UHearing::Volume(float All,float Voices){if(Stream.IsValid()){Stream->All=FMath::Clamp(All,0.f,1.f);Stream->Talk=FMath::Clamp(Voices,0.f,1.f);}}
uint32 UHearing::Asked() const{return Ears.IsValid()?Ears->Serial:0;}
int32 UHearing::Going() const{return Ears.IsValid()?Ears->Live.Num():0;}
void UHearing::Stand(const FVector& Where,const FRotator& Head){if(!Ears.IsValid())return;Ears->Ear=Where;Ears->Ahead=Head.Vector();Ears->Right=Head.RotateVector(FVector::RightVector);}
void UHearing::Listen(ARelayPilot* Me,float D){
    if(!Works()||!Me||!Me->PlayerCameraManager)return;
    auto& E=*Ears;E.Now+=D;E.Self=Me->GetPawn();Stand(Me->PlayerCameraManager->GetCameraLocation(),Me->PlayerCameraManager->GetCameraRotation());
    // ---- the room around the listener
    E.RoomFor+=D;const auto* Here=E.Stage?E.Stage:Site::RoomAt(E.Ear);const bool Known=Here&&(Site::Hospital||E.Stage);
    if(!E.Shaped||(E.RoomFor>.3f&&(Here!=E.Room||(!Site::Hospital&&E.RoomFor>1.f)))){
        FAsk A;A.Kind=FAsk::Space;bool New=!E.Shaped||Here!=E.Room;E.RoomFor=0;
        if(Known){
            const double X=(Here->X1-Here->X0)/100,Y=(Here->Y1-Here->Y0)/100,Z=(Here->Z1-Here->Z0)/100,V=X*Y*Z,S=2*(X*Y+X*Z+Y*Z);
            const bool Air=Here->Kind==0&&Here->Style!=17;E.Roof=!Air;
            const double Eats=S*Swallows(Here->Style);
            A.Decay=Air?.62f:float(FMath::Clamp(.161*V/Eats,.32,4.6));A.Bright=Air?.3f:Here->Style==5||Here->Style==6||Here->Style==9?.52f:Here->Style==13?.2f:.36f;
            A.Size=Air?3.4f:float(FMath::Clamp(4*V/S/4.4,.42,3.6));A.Echo=Air?.12f:float(FMath::Clamp(1.84*FMath::Pow(V,-.0886),.50,1.36));     // a big hall answers more softly, but for much longer
        }else{
            // The street: a roof above means a workshop hall, otherwise it is a yard between walls.
            FHitResult Up;const bool Under=Me->GetWorld()->LineTraceSingleByChannel(Up,E.Ear,E.Ear+FVector(0,0,2600),ECC_Visibility,FCollisionQueryParams(NAME_None,false,E.Self));
            New|=Under!=E.Roof;E.Roof=Under;A.Decay=Under?1.7f:.85f;A.Bright=.36f;A.Size=Under?1.7f:3.1f;A.Echo=Under?.32f:.12f;
        }
        E.Room=Here;if(New){E.Shaped=true;Stream->Asks.Enqueue(A);}
    }
    if(FMath::Abs(Dull-E.Mood)>.015f){E.Mood=Dull;FAsk A;A.Kind=FAsk::Mood;A.Gain=Dull;Stream->Asks.Enqueue(A);}
    // ---- everything that sounds and has a place
    for(int32 i=E.Live.Num();i-->0;){
        auto& L=E.Live[i];
        if(E.Now>L.Until){E.Live.RemoveAtSwap(i);continue;}
        if(L.Hands)continue;
        if(L.Tied){
            if(const auto* Who=L.Who.Get())L.At=Who->GetActorLocation()+L.Off;
            else{L.Tied=false;if(L.Loop){End(L.Id,.25f);continue;}}
        }
        if(E.Now>=L.Again){L.Again=E.Now+.14;L.Way=Through(E.Ear,L.At,L.Who.Get());}
        else if(L.Way.Loud>.99f||FVector::DistSquared(L.Way.Seems,L.At)<4e4){L.Way.Seems=L.At;L.Way.Path=FVector::Dist(E.Ear,L.At);}
        // Round a corner a sound opens up within a tenth of a second or two, not from one frame to the next.
        const float K=1-FMath::Exp(-11.f*D);L.Loud+=(L.Way.Loud-L.Loud)*K;L.Cut=FMath::Exp(FMath::Lerp(FMath::Loge(L.Cut),FMath::Loge(L.Way.Cut),K));
        FAsk A;A.Kind=FAsk::Aim;A.Id=L.Id;const float s=L.Side,f=L.Front,w=L.Sent;Point(A,E,L);
        if(FMath::Abs(s-L.Side)+FMath::Abs(f-L.Front)<.006f&&FMath::Abs(w-L.Sent)<.01f*FMath::Max(.02f,w)&&FMath::Abs(L.Way.Loud-L.Loud)<.02f){L.Side=s;L.Front=f;L.Sent=w;continue;}
        Stream->Asks.Enqueue(A);
    }
}

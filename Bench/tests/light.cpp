// The finished light of the hospital, for whatever moves in there.
#include "stage.h"
#include "RoomLight.h"
#include "Raid.h"
#include "Haul.h"
#include "Components/RectLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
using namespace Stage;
static FString Book(){return FPaths::ProjectContentDir()/TEXT("Light/Cecilia.dwl");}
static const Site::FRoom* Named(const TCHAR* N){for(const auto& Q:Site::Rooms)if(FString(Q.Name)==N)return &Q;return nullptr;}
static FVector Middle(const TCHAR* N,double Up=150){const auto* Q=Named(N);return Q?FVector((Q->X0+Q->X1)*.5,(Q->Y0+Q->Y1)*.5,Q->Z0+Up):FVector::ZeroVector;}
static float Bright(URoomLight* L,const TCHAR* N){return FDay::Lum(L->At(Middle(N)).All);}
// The place has things in it that the bench does not load with the level: a lens, air, one tube that dies.
struct FHouse {
    Raid R;URoomLight* L=nullptr;APostProcessVolume* Lens=nullptr;URectLightComponent* Tube=nullptr;UExponentialHeightFogComponent* Air=nullptr;
    FHouse():R(NM_ListenServer,true){
        Lens=R.W->SpawnActor<APostProcessVolume>();Lens->bUnbound=true;auto* A=R.W->SpawnActor<AActor>();
        Tube=NewObject<URectLightComponent>(A);Tube->SetIntensity(.5f);Tube->ComponentTags.Add(TEXT("Flicker"));Tube->RegisterComponent();
        Air=NewObject<UExponentialHeightFogComponent>(A);Air->RegisterComponent();
        auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);L=URoomLight::Of(R.Mode);
    }
    ARunner* Me(){return R.Man(0);}
};
TEST(light_reads_its_file){
    Raid R(NM_ListenServer,true);auto* L=URoomLight::Of(R.Mode);EXPECT(L!=nullptr);if(!L)return;
    EXPECT(L->Open(Book()));EXPECT(L->Num()==UE_ARRAY_COUNT(Site::Rooms));
    // the same rooms, at the same places
    int Off=0;for(const auto& Q:Site::Rooms){const FDay D=L->At(FVector((Q.X0+Q.X1)*.5,(Q.Y0+Q.Y1)*.5,(Q.Z0+Q.Z1)*.5));if(D.Room==INDEX_NONE||(FDay::Lum(D.All)<=0&&!Q.Dark))Off++;}      // some of the dark rooms have none at all: that is what the torch is for
    EXPECT(Off==0);
    // a file that broke on its way is refused, and nothing is read beyond its end
    TArray<uint8> Raw;FFileHelper::LoadFileToArray(Raw,*Book());const FString Bad=FPaths::ProjectSavedDir()/TEXT("Bench/broken.dwl");
    for(int32 Cut:{0,7,40,2000,Raw.Num()/2,Raw.Num()-1}){TArray<uint8> Part=Raw;Part.SetNum(Cut);FFileHelper::SaveArrayToFile(Part,*Bad);EXPECT(!L->Open(Bad));EXPECT(!L->Ready());}
    EXPECT(!L->Open(TEXT("nowhere.dwl")));
}
TEST(light_dark_rooms_are_dark){
    Raid R(NM_ListenServer,true);auto* L=URoomLight::Of(R.Mode);L->Open(Book());
    double Yard=Bright(L,TEXT("CoalYard")),Dark=0,Lamps=0;int n=0,m=0;
    for(const auto& Q:Site::Rooms){const double B=FDay::Lum(L->At(FVector((Q.X0+Q.X1)*.5,(Q.Y0+Q.Y1)*.5,Q.Z0+150)).All);if(Q.Dark){Dark+=std::log(B+1e-4);n++;}else if(Q.Kind){Lamps+=std::log(B+1e-4);m++;}}
    Dark=std::exp(Dark/n);Lamps=std::exp(Lamps/m);Note=Text("yard %.2f, rooms with lamps %.3f, dark rooms %.4f",Yard,Lamps,Dark);
    EXPECT(Yard>Lamps*4);EXPECT(Lamps>Dark*3);
    // the light in the yard comes from above, not out of the snow alone
    const FDay D=L->At(Middle(TEXT("CoalYard")));EXPECT(FDay::Lum(D.On(FVector3f(0,0,1)))>FDay::Lum(D.On(FVector3f(0,0,-1))));
}
TEST(light_goes_with_people){
    FHouse H;auto* L=H.L;auto* M=H.Me();EXPECT(L&&L->Ready());if(!L||!M)return;
    M->SetActorLocation(Middle(TEXT("Court"),96));H.R.Run(4);
    TArray<UMeshComponent*> All;M->GetComponents(All);int With=0;for(auto* C:All)if(C->Cpd_[23]==1)With++;EXPECT(With==All.Num());EXPECT(All.Num()>5);
    auto* Body=M->GetMesh();const FDay Here=L->At(M->GetActorLocation()+FVector(0,0,25));
    // one's own hands give in a little where they get much more than the picture
    FVector Eye;FRotator Turn;H.R.Pilots[0]->GetPlayerViewPoint(Eye,Turn);const float Calm=URoomLight::Calm(FDay::Lum(Here.All),L->Glare(Eye,Turn,false,nullptr,M),true);EXPECT(Calm>.4f&&Calm<1);
    EXPECT_NEAR(Body->Cpd_[0],Calm*Here.All.X,.05*Here.All.X+.002);EXPECT_NEAR(Body->Cpd_[11],Calm*Here.Way[2].Z,.08*Here.All.Z+.002);
    // out of the yard, along the throat: it changes all the time and never jumps
    M->SetActorLocation(FVector(-6500,35,96));H.R.Run(1);float Was=FDay::Lum(FVector3f(Body->Cpd_[0],Body->Cpd_[1],Body->Cpd_[2])),Jump=0,Lo=99,Hi=0;
    for(int k=0;k<240;k++){M->SetActorLocation(FVector(-6500+k*7,35,96));H.R.Run(1/60.,1/60.);const float B=FDay::Lum(FVector3f(Body->Cpd_[0],Body->Cpd_[1],Body->Cpd_[2]));Jump=FMath::Max(Jump,FMath::Abs(FMath::Loge((B+.01f)/(Was+.01f))));Was=B;Lo=FMath::Min(Lo,B);Hi=FMath::Max(Hi,B);}
    Note=Text("%d parts, along the corridor %.3f to %.3f, most in one frame %.1f%%",All.Num(),Lo,Hi,Jump*100);EXPECT(Jump<.16);EXPECT(Hi>Lo);
}
TEST(light_everybody_and_every_box){
    FHouse H;H.R.Run(1.5);int Men=0,Boxes=0,Bare=0;
    auto See=[&](AActor* A,int& n){TArray<UMeshComponent*> All;A->GetComponents(All);for(auto* C:All){n++;if(C->Cpd_[23]!=1)Bare++;}};
    for(TActorIterator<ASentry> I(H.R.W);I;++I)See(*I,Men);for(TActorIterator<ABoxCache> I(H.R.W);I;++I)See(*I,Boxes);
    Note=Text("%d parts of machines, %d of boxes, %d without light",Men,Boxes,Bare);EXPECT(Men>20);EXPECT(Bare==0);
    // when nobody moves, nothing is sent
    auto* M=H.Me();for(TActorIterator<ASentry> I(H.R.W);I;++I)I->Destroy();H.R.Run(2);int Sent=0;for(int k=0;k<60;k++){H.R.Run(1/60.,1/60.);Sent+=H.L->Told;}
    Note+=Text("; standing still %.1f a frame",Sent/60.);EXPECT(Sent/60.<8);EXPECT(M!=nullptr);
}
TEST(light_the_eye_gets_used_to_it){
    FHouse H;auto* M=H.Me();auto* P=H.R.Pilots[0];
    EXPECT(URoomLight::Eyelid(.01)>URoomLight::Eyelid(.1));EXPECT(URoomLight::Eyelid(.1)>URoomLight::Eyelid(3));EXPECT(URoomLight::Eyelid(1e-6)<=3.61f);EXPECT(URoomLight::Eyelid(1e6)>=.054f);
    EXPECT(URoomLight::Eyelid(.01)*.01<URoomLight::Eyelid(3)*3);                                    // and yet a cellar stays darker than a yard
    auto At=[&](const TCHAR* N){M->SetActorLocation(Middle(N,96));P->SetControlRotation(FRotator(0,0,0));H.R.Run(4);return H.Lens->Settings.AutoExposureBias;};
    const float Dark=At(TEXT("Linen")),Yard=At(TEXT("CoalYard"));Note=Text("linen store %+.2f stops, coal yard %+.2f",Dark,Yard);EXPECT(Dark>Yard+1.5f);
    const FLinearColor Mist=H.Air->VolumetricFogEmissive;EXPECT(Mist.G>0);
    // out into the light: most of the way within a second
    M->SetActorLocation(Middle(TEXT("Linen"),96));H.R.Run(4);M->SetActorLocation(Middle(TEXT("CoalYard"),96));H.R.Run(1);EXPECT(H.Lens->Settings.AutoExposureBias<Yard+.25f*(Dark-Yard));
}
TEST(light_nobody_turns_white){
    // The crew sets off under the open sky and looks at a wall in the shade. The eye sets itself to the wall: whoever stands in ten times as much light may be bright, not white.
    FHouse H;auto* L=H.L;auto* M=H.Me();auto* P=H.R.Pilots[0];auto* Q=H.R.Join(false);H.R.Run(.6);Q->WaitInput=0;Q->Pick(0);H.R.Run(.8);auto* Mate=H.R.Man(1);EXPECT(L&&L->Ready()&&M&&Mate);if(!L||!M||!Mate)return;
    auto Shown=[&]{const float* C=Mate->GetMesh()->Cpd_;return FDay::Lum(FVector3f(C[0],C[1],C[2]));};
    auto See=[&](const FVector& Me,const FVector& At,float Yaw,double& Falls,double& Usual){for(int k=0;k<150;k++){M->SetActorLocation(Me);Mate->SetActorLocation(At);P->SetControlRotation(FRotator(0,Yaw,0));H.R.Run(1/60.,1/60.);}
        FVector Eye;FRotator Turn;P->GetPlayerViewPoint(Eye,Turn);Falls=FDay::Lum(L->At(Mate->GetActorLocation()+FVector(0,0,25)).All);Usual=L->Glare(Eye,Turn,false,nullptr,M)/.24;return double(Shown());};
    double Falls,Usual;const FVector Me(-10350,-60,96),At(-10210,70,96);
    const double In=See(Me,At,0,Falls,Usual);const float Inside=H.Lens->Settings.AutoExposureBias;Note=Text("in the bay %.1f times the light of the picture, shown %.1f times",Falls/Usual,In/Usual);
    EXPECT(Falls>6*Usual);EXPECT(In<3.6*Usual);EXPECT(In>1.6*Usual);
    // turning round to the bright yard: no jump on the way, and out there they are what they are
    double Was=In,Jump=0;for(int k=0;k<120;k++){P->SetControlRotation(FRotator(0,FMath::Min(180.,k*4.5),0));H.R.Run(1/60.,1/60.);const double B=Shown();Jump=FMath::Max(Jump,FMath::Abs(FMath::Loge(B/Was)));Was=B;}
    // the eye looks where one looks: from the same spot it opens for the dark hall and closes for the yard
    const double Out=See(Me,At,180,Falls,Usual);const float Outside=H.Lens->Settings.AutoExposureBias;Note+=Text("; exposure in %+.2f, out %+.2f stops",Inside,Outside);EXPECT(Inside>Outside+1);
Note+=Text("; looking out %.2f of what falls, most in one frame %.0f%%",Out/Falls,Jump*100);EXPECT(Out>.75*Falls);EXPECT(Jump<.12);
    // in the usual light of a corridor nobody notices anything
    const double Hall=See(FVector(-6500,35,96),FVector(-6250,-40,96),0,Falls,Usual);Note+=Text("; in the corridor %.2f",Hall/Falls);EXPECT(Hall>.88*Falls);
}
TEST(light_a_tube_that_dies){
    FHouse H;int On=0,Off=0,Turns=0;bool Was=true;for(int k=0;k<60*60;k++){H.R.Run(1/60.,1/60.);const bool Now=H.Tube->Intensity>.25f;(Now?On:Off)++;Turns+=Now!=Was;Was=Now;}
    Note=Text("a minute: lit %.0f%%, %d changes",On/36.,Turns);EXPECT(On>Off*6);EXPECT(Turns>=8&&Turns<200);
}
TEST(light_not_on_the_street){
    Raid R(NM_ListenServer);auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(1);auto* L=URoomLight::Of(R.Mode);EXPECT(!L->Ready());TArray<UMeshComponent*> All;R.Man(0)->GetComponents(All);for(auto* C:All)EXPECT(C->CpdN_==0);
    EXPECT(Site::Glow()==1);
}

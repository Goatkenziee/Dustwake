// The game in a web page. Runs the real game code on the stand-in and hands every frame to render.js as plain numbers:
// what to draw and where, the bones, the lights, the screen texts and the sound. See Bench/README.md.
#include <fstream>
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Stats/Stats.h"
#define private public   // the finished walk map is stored with the page, so that nobody waits for it to be measured
#include "Walk.h"
#undef private
#include "../tests/stage.h"
#include "Haul.h"
#include "Hearing.h"
#include <unordered_set>
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "GameFramework/PlayerInput.h"
#include "Components/SynthComponent.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#define WEB extern "C" EMSCRIPTEN_KEEPALIVE
#else
#define WEB extern "C"
#endif
namespace {
Stage::Raid* Game=nullptr;ARelayPilot* Me=nullptr;
std::vector<float> Draws,Bones,Lamps,Looks,Hud,Eye(40),Sound,Mix;std::vector<int32> Names;std::string Words,Table;
std::map<std::string,int> Known;std::unordered_set<const UPrimitiveComponent*> Level;std::unordered_set<const UPointLightComponent*> Fixed;
int Id(const std::string& s){auto it=Known.find(s);if(it!=Known.end())return it->second;const int n=int(Known.size());Known[s]=n;Table+=s;Table+='\n';return n;}
void Put(std::vector<float>& O,const FTransform& T){const FVector X=T.TransformVector(FVector(1,0,0)),Y=T.TransformVector(FVector(0,1,0)),Z=T.TransformVector(FVector(0,0,1)),P=T.GetLocation();for(const FVector& v:{X,Y,Z,P}){O.push_back(float(v.X));O.push_back(float(v.Y));O.push_back(float(v.Z));}}
// One look = up to 20 slots of 8 numbers: colour, film strength, glow, own power. A slot the game did not touch has power -1.
struct Slot{std::string M;FLinearColor Tint{-1,-1,-1,1},Core{0,0,0,0},Rim{0,0,0,0};float Power=-1,Heat=0;bool Own=false;};
Slot Read(UMaterialInterface* M){Slot s;while(auto* D=Cast<UMaterialInstanceDynamic>(M)){s.Own=true;auto v=[&](const wchar_t* k,FLinearColor& o){auto it=D->Vectors_.find(k);if(it!=D->Vectors_.end())o=it->second;};v(L"Tint",s.Tint);v(L"Core",s.Core);v(L"Rim",s.Rim);auto p=D->Scalars_.find(L"Power");if(p!=D->Scalars_.end())s.Power=p->second;auto h=D->Scalars_.find(L"Heat");if(h!=D->Scalars_.end())s.Heat=h->second;M=D->Parent;}if(M)s.M=Bench::Narrow(*M->GetName());return s;}
int Paint(const UMeshComponent* C){const int n=std::max(1,C->GetNumMaterials()),at=int(Looks.size()/160);Looks.resize(Looks.size()+160,-1.f);float* L0=&Looks[size_t(at)*160];static const wchar_t* Order[]={L"Canvas",L"Trouser",L"Enamel",L"Brass",L"Web",L"Leather",L"Rubber",L"Visor",L"Lamp",L"Jar",L"Steel",L"Paint",L"Glove",L"Rag",L"Bone",L"Oxide",L"Gunmetal",L"Walnut",L"Ember"};
    const auto* Built=Cast<UStaticMeshComponent>(C);const UStaticMesh* Of=Built&&Built->GetStaticMesh()&&Built->GetStaticMesh()->Shapes_.Num()?Built->GetStaticMesh():nullptr;
    for(int j=0;j<std::min(n,20);j++){int i=j;if(Of){const FString Name=Of->GetStaticMaterials()[j].MaterialSlotName.ToString();for(int k=0;k<19;k++)if(Name==Order[k])i=k;}float* L=L0;const Slot s=Read(C->GetMaterial(j));L[i*8]=s.Tint.R;L[i*8+1]=s.Tint.G;L[i*8+2]=s.Tint.B;L[i*8+3]=s.Own?float(Id(s.M)):-1.f-float(Id(s.M));if(s.Tint.R<0&&s.M.rfind("S_",0)!=0)L[i*8]=L[i*8+1]=L[i*8+2]=1;if(s.M.find("_Forge")!=s.M.npos)L[i*8]=s.Heat;L[i*8+4]=s.Core.R;L[i*8+5]=s.Core.G;L[i*8+6]=s.Core.B;L[i*8+7]=s.Power;}return at;}
bool Shown(const USceneComponent* C){for(;C;C=C->GetAttachParent())if(!C->IsVisible()&&Cast<UPrimitiveComponent>(const_cast<USceneComponent*>(C)))return false;return true;}
}
// ---------------------------------------------------------------- start and time
// The sounds: the page asks for room, fills it with the bank, and says when it is complete. Before dw_start.
namespace {TArray<uint8> Bank;}
WEB uint8* dw_bank(int Bytes){Bank.SetNumZeroed(Bytes);return Bank.GetData();}
WEB void dw_bank_done(){UHearing::Offer(MoveTemp(Bank));}
WEB int dw_start(int Hospital,const char* Options,const char* Line){
    try{
        const std::wstring o=std::wstring(Options,Options+std::strlen(Options)),l=std::wstring(Line,Line+std::strlen(Line));
        Bench::Audible=true;                                    // without this the game thinks there is nobody to listen and mixes nothing
        Game=new Stage::Raid(NM_ListenServer,Hospital!=0,o.c_str(),l.c_str());
        for(auto* A:Game->W->All_){TArray<UPrimitiveComponent*> P;A->GetComponents(P);if(Hospital)for(auto* c:P)if(!c->IsA<UStaticMeshComponent>()&&!c->IsA<USkinnedMeshComponent>())Level.insert(c);TArray<UPointLightComponent*> G;A->GetComponents(G);for(auto* g:G)Fixed.insert(g);}
        Me=Game->Join(true);return 1;
    }catch(const std::exception& e){std::printf("start: %s\n",e.what());return 0;}
}
WEB void dw_seed(int s){FMath::RandInit(s);}
// An empty locker, as on the first day.
WEB void dw_fresh(){if(!Me)return;Me->Profile=NewObject<URelayProfile>(Me);Me->Commit();}
WEB void dw_size(int w,int h){Bench::Wide=w;Bench::High=h;if(Me&&Me->MyHUD&&Me->MyHUD->Canvas){auto* C=Me->MyHUD->Canvas.Get();C->ClipX=C->SizeX=w;C->ClipY=C->SizeY=h;}}
WEB void dw_key(const char* Name,int Down){if(!Me)return;const std::wstring n(Name,Name+std::strlen(Name));Me->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),FKey(n.c_str()),Down?IE_Pressed:IE_Released,1.f,false,0));}
WEB void dw_axis(const char* Name,float v){if(!Me)return;const std::wstring n(Name,Name+std::strlen(Name));Me->Axes_[FKey(n.c_str()).N.Key_()]=v;}
WEB void dw_mouse(float x,float y){if(Me){Me->MX_+=x;Me->MY_+=y;}}
WEB void dw_cursor(float x,float y){if(Me){Me->Cursor_[0]=x;Me->Cursor_[1]=y;}}
WEB int dw_tick(float D){if(!Game)return 0;try{Game->W->Tick_(D);return 1;}catch(const std::exception& e){std::printf("tick: %s\n",e.what());return 0;}}
// The walk map as a file: measured once when the page is built, read by everybody who opens it.
namespace {template<class T> void Pour(std::ofstream& f,const TArray<T>& A){const int32 n=A.Num();f.write((const char*)&n,4);f.write((const char*)A.GetData(),std::streamsize(size_t(n)*sizeof(T)));} template<class T> void Fetch(std::ifstream& f,TArray<T>& A){int32 n=0;f.read((char*)&n,4);A.SetNumUninitialized(n);f.read((char*)A.GetData(),std::streamsize(size_t(n)*sizeof(T)));}
const char* WalkFile="Saved/walk.bin";}
WEB int dw_walk_save(){auto* W=UWalkMap::Of(Game->Mode);W->Finish();std::ofstream f(WalkFile,std::ios::binary);const int32 h[6]={0x4B4C4157,W->W,W->H,int32(sizeof(UWalkMap::FNode)),int32(sizeof(UWalkMap::FDoor)),W->DoorsOf.Num()};f.write((const char*)h,24);Pour(f,W->Head);Pour(f,W->Count);Pour(f,W->Nodes);Pour(f,W->Doors);Pour(f,W->Table);for(auto& d:W->DoorsOf)Pour(f,d);Pour(f,W->Local);Pour(f,W->Via);for(auto& d:W->Field)Pour(f,d);for(auto& d:W->Isles)Pour(f,d);return W->Nodes.Num();}
WEB int dw_walk_load(){auto* W=UWalkMap::Of(Game->Mode);std::ifstream f(WalkFile,std::ios::binary);int32 h[6]={};f.read((char*)h,24);W->Begin();if(!f||h[0]!=0x4B4C4157||h[1]!=W->W||h[2]!=W->H||h[3]!=int32(sizeof(UWalkMap::FNode))||h[4]!=int32(sizeof(UWalkMap::FDoor)))return 0;Fetch(f,W->Head);Fetch(f,W->Count);Fetch(f,W->Nodes);Fetch(f,W->Doors);Fetch(f,W->Table);W->DoorsOf.SetNum(h[5]);for(auto& d:W->DoorsOf)Fetch(f,d);Fetch(f,W->Local);Fetch(f,W->Via);W->Field.SetNum(W->Doors.Num()*2);for(auto& d:W->Field)Fetch(f,d);for(auto& d:W->Isles)Fetch(f,d);if(!f){W->Part=UWalkMap::Waiting;W->Begin();return 0;}W->Part=UWalkMap::Done;return W->Nodes.Num();}
// ---------------------------------------------------------------- what to draw
// A draw is 20 numbers: mesh name, look, flags (1 own hands and gun, 2 casts no shadow, 4 skinned, 8 loose particle), first bone, number of bones, room to spare ×3, then the matrix as four columns of three.
WEB int dw_draw(){
    Draws.clear();Bones.clear();Looks.clear();Lamps.clear();if(!Game)return 0;
    const FVector From=Me&&Me->PlayerCameraManager?Me->PlayerCameraManager->View_.Location:FVector(0,0,0);
    for(size_t a=0;a<Game->W->All_.size();a++){auto* A=Game->W->All_[a];if(A->Dead_||A->IsHidden())continue;
        for(int k=0;k<A->Parts_.Num();k++){auto* C=A->Parts_[k];if(C->Dead_||!C->Live_)continue;
            if(auto* L=Cast<UPointLightComponent>(C)){if(Fixed.count(L)||L->Intensity<=1||!L->IsVisible())continue;const FVector p=L->GetComponentLocation();if(FVector::Dist(p,From)>5200)continue;const FLinearColor c=FLinearColor(L->LightColor);const auto* Cone=Cast<USpotLightComponent>(L);const FVector d=L->GetForwardVector();const double Per=L->IntensityUnits==ELightUnits::Candelas?625:1;
                // 16 numbers: place, reach, colour, strength, direction, edge of the cone (-2: all round), strength that needs a shadow (1: the lamp of whoever looks)
                for(double v:{p.X,p.Y,p.Z,double(L->AttenuationRadius),double(c.R),double(c.G),double(c.B),double(L->Intensity)*Per,d.X,d.Y,d.Z,Cone?std::cos(Cone->OuterConeAngle*PI/180):-2.,Cone&&A==static_cast<AActor*>(Me->GetPawn())?1.:0.,0.,0.,0.})Lamps.push_back(float(v));continue;}
            auto* P=Cast<UMeshComponent>(C);if(!P||Level.count(P)||!Shown(P))continue;
            const bool Hand=P->FirstPersonPrimitiveType==EFirstPersonPrimitiveType::FirstPerson;const float Flag=(Hand?1:0)+(P->CastShadow?0:2);
            auto Add=[&](const std::string& Name,int Look,float F,int B0,int Bn,const FTransform& T){Draws.push_back(float(Id(Name)));Draws.push_back(float(Look));Draws.push_back(F);Draws.push_back(float(B0));Draws.push_back(float(Bn));for(int i=0;i<3;i++)Draws.push_back(0);Put(Draws,T);};
            if(auto* S=Cast<USkinnedMeshComponent>(P)){auto* K=S->GetSkinnedAsset();if(!K||S->GetComponentSpaceTransforms().Num()!=K->R_.B.Num())continue;const FTransform W=S->GetComponentTransform();if(!Hand&&FVector::Dist(W.GetLocation(),From)>9000)continue;const int B0=int(Bones.size()/12);const auto& In=Bench::Unbind(K);for(int i=0;i<S->GetComponentSpaceTransforms().Num();i++)Put(Bones,In[size_t(i)]*S->GetComponentSpaceTransforms()[i]*W);Add(Bench::Narrow(*K->GetName()),Paint(S),Flag+4,B0,S->GetComponentSpaceTransforms().Num(),W);continue;}
            if(auto* I=Cast<UInstancedStaticMeshComponent>(P)){if(!I->GetStaticMesh()||!I->Each_.Num())continue;const FTransform W=I->GetComponentTransform();const int Look=Paint(I);const std::string N=Bench::Narrow(*I->GetStaticMesh()->GetName());for(auto& e:I->Each_)Add(N,Look,Flag+8,0,0,e*W);continue;}
            if(auto* S=Cast<UStaticMeshComponent>(P)){if(!S->GetStaticMesh())continue;const FTransform W=S->GetComponentTransform();if(!Hand&&FVector::Dist(W.GetLocation(),From)>12000)continue;Add(Bench::Narrow(*S->GetStaticMesh()->GetName()),Paint(S),Flag,0,0,W);}
        }}
    if(Me&&Me->PlayerCameraManager){const auto& V=Me->PlayerCameraManager->View_;const FQuat Q=V.Rotation.Quaternion();float* e=Eye.data();auto v=[&](const FVector& p){*e++=float(p.X);*e++=float(p.Y);*e++=float(p.Z);};v(V.Location);v(Q.RotateVector(FVector(1,0,0)));v(Q.RotateVector(FVector(0,1,0)));v(Q.RotateVector(FVector(0,0,1)));*e++=V.FOV;*e++=V.bUseFirstPersonParameters?V.FirstPersonFOV:V.FOV;*e++=V.bUseFirstPersonParameters?V.FirstPersonScale:1.f;*e++=float(Game->W->Time_);
        auto* R=Cast<ARunner>(Me->GetPawn());*e++=float(Me->Screen);*e++=R?float(R->Hp):0;*e++=R?float(R->Maximum):1;*e++=R&&R->Active?1:0;{const auto* r=Site::RoomAt(V.Location);*e++=r?float(r-Site::Rooms):-1.f;}}
    return int(Draws.size()/20);
}
// Texts and shapes of the screen: 24 numbers each, the words behind each other in one string.
static int Cut(const std::wstring& Name){static const wchar_t* All[]={L"Regular",L"Medium",L"SemiBold",L"Bold",L"TypedRegular",L"TypedBold"};for(int i=0;i<6;i++)if(Name==All[i])return i;return 1;}
WEB int dw_hud(){
    Hud.clear();Words.clear();if(!Me||!Me->MyHUD)return 0;auto* H=Me->MyHUD.Get();if(!H->Canvas)H->Canvas=NewObject<UCanvas>();auto* C=H->Canvas.Get();C->ClipX=C->SizeX=Bench::Wide;C->ClipY=C->SizeY=Bench::High;C->Ink_.clear();
    try{H->DrawHUD();}catch(const std::exception& e){std::printf("hud: %s\n",e.what());}
    for(auto& i:C->Ink_){auto p=[&](double v){Hud.push_back(float(v));};p(i.K);for(auto* v:{&i.A,&i.B,&i.C}){p(v->X);p(v->Y);}for(auto* c:{&i.Tint,&i.Tint2,&i.Tint3}){p(c->R);p(c->G);p(c->B);p(c->A);}p(i.Size);p((i.Mid?1:0)+(i.MidY?2:0)+(i.Shadow?4:0)+(i.Add?8:0)+16*(i.Own?Cut(i.Face)+1:0));p(i.Turn);const std::string t=Bench::Narrow(i.Text);p(double(Words.size()));p(double(t.size()));Words+=t;}
    return int(Hud.size()/24);
}
WEB const float* dw_floats(int k){switch(k){case 0:return Draws.data();case 1:return Bones.data();case 2:return Looks.data();case 3:return Lamps.data();case 4:return Eye.data();case 5:return Hud.data();default:return Mix.data();}}
WEB int dw_count(int k){switch(k){case 0:return int(Draws.size());case 1:return int(Bones.size());case 2:return int(Looks.size());case 3:return int(Lamps.size());case 4:return int(Eye.size());case 5:return int(Hud.size());default:return int(Mix.size());}}
WEB const char* dw_words(int k){return k?Table.c_str():Words.c_str();}
WEB int dw_words_size(int k){return int(k?Table.size():Words.size());}
// Stereo sound for the next frames, everything the game's own mixers make.
WEB int dw_sound(int Frames){
    Mix.assign(size_t(Frames)*2,0.f);if(!Game)return 0;int n=0;
    for(auto* A:Game->W->All_)if(!A->Dead_)for(int k=0;k<A->Parts_.Num();k++)if(auto* S=Cast<USynthComponent>(A->Parts_[k]))if(!S->Dead_&&S->Going_&&S->Gen_){const int ch=std::max(1,S->NumChannels);Sound.assign(size_t(Frames*ch),0.f);S->Gen_->OnGenerateAudio(Sound.data(),Frames*ch);for(int i=0;i<Frames;i++)for(int c=0;c<2;c++)Mix[size_t(i*2+c)]+=Sound[size_t(i*ch+(ch>1?c:0))];n++;}
    return n;
}
WEB void dw_enter(int Crew){if(auto* R=Me?Cast<ARunner>(Me->GetPawn()):nullptr)R->Enter(0,0,0,Crew,0,false);}
// For pictures: puts the courier somewhere and turns the head.
WEB void dw_place(float x,float y,float z,float Yaw,float Pitch){auto* R=Me?Cast<ARunner>(Me->GetPawn()):nullptr;if(!R)return;R->SetActorLocation(FVector(x,y,z));R->SetActorRotation(FRotator(0,Yaw,0));Me->SetControlRotation(FRotator(Pitch,Yaw,0));R->GetCharacterMovement()->Velocity=FVector::ZeroVector;}
WEB void dw_thumbs(int On){if(Me)Me->Thumbs=On!=0;}
WEB void dw_pick(int n){if(Me){Me->WaitInput=0;Me->Pick(n);}}
WEB void dw_page(int n){if(Me)Me->Page(n);}
// For pictures: a courier who has been in there before, and a run that went one way or the other.
WEB void dw_past(int Won){if(!Me)return;auto* P=Me->Profile.Get();P->Scrip=1284;P->Coils=4;P->Exits=17;P->Freed=0b000100101;P->Armor=2;P->Pockets=1;P->RushLevel=1;P->OxideLevel=2;P->Store.Init(0,Haul::Count);P->Bank=0;P->Shelf=0;FRandomStream Dice(11);
    for(int i=0;i<34;i++){const int T=FMath::Min(Dice.RandHelper(Haul::Count),Dice.RandHelper(Haul::Count+6))%Haul::Count;P->Store[T]++;P->Bank+=Haul::Worth(uint8(T));P->Shelf|=int64(1)<<T;}
    Me->Brought={3,7,7,19,28,41,12};Me->Earned=0;for(uint8 T:Me->Brought)Me->Earned+=Haul::Worth(T);Me->New=(int64(1)<<28)|(int64(1)<<41);Me->Success=Won!=0;Me->Completed=Won!=0;Me->Fragged=6;Me->Recovered=7;}

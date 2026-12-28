// The game in a web page. Runs the real game code on the stand-in and hands every frame to render.js as plain numbers:
// what to draw and where, the bones, the lights, the screen texts and the sound. See Bench/README.md.
#include <fstream>
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Stats/Stats.h"
#define private public   // the finished walk map is stored with the page, so that nobody waits for it to be measured
#include "Walk.h"
#undef private
#include "../walkfile.inl"
#include "../tests/stage.h"
#include "Haul.h"
#include "Loose.h"
#include "Lifts.h"
#include "Hearing.h"
#include "Badge.h"
#include "Mind.h"
#include "HAL/PlatformApplicationMisc.h"
#include <unordered_map>
#include <unordered_set>
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "GameFramework/PlayerInput.h"
#include "Components/SynthComponent.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
namespace {TArray<uint8> Wanted;float Loudness[2]={1,1};int Want=0;}   // the messages for the mixer, and the two loudness controls
#define WEB extern "C" EMSCRIPTEN_KEEPALIVE
#else
#define WEB extern "C"
#endif
namespace {
Stage::Raid* Game=nullptr;ARelayPilot* Me=nullptr;
std::vector<float> Draws,Bones,Lamps,Looks,Hud,Eye(40),Sound,Mix,Holes;std::vector<int32> Names;std::string Words,Table;
std::map<std::string,int> Known;std::unordered_set<const UPrimitiveComponent*> Level;std::unordered_set<const UPointLightComponent*> Fixed;
int Id(const std::string& s){auto it=Known.find(s);if(it!=Known.end())return it->second;const int n=int(Known.size());Known[s]=n;Table+=s;Table+='\n';return n;}
// An asset keeps its name, so it is asked for it once.
std::unordered_map<const UObject*,int> Called;
int Asset(const UObject* O){auto it=Called.find(O);if(it!=Called.end())return it->second;return Called[O]=Id(Bench::Narrow(*O->GetName()));}
// Badges are struck while the game runs: their shape cannot lie in a file. The page asks for each new one, near and far, ten numbers a point: place, direction, colour, how much of it is metal.
std::unordered_map<int,const UStaticMesh*> Struck;std::vector<float> Coin;
int Thing(const UStaticMesh* M){const int n=Asset(M);if(M->Shapes_.Num()&&!Struck.count(n)&&Bench::Narrow(*M->GetName()).rfind("SM_Badge",0)==0)Struck[n]=M;return n;}
struct Paper{int Id=0;bool Sheet=false,Forged=false;};std::unordered_map<const UObject*,Paper> Papers;
const Paper& Stock(const UObject* O){auto it=Papers.find(O);if(it!=Papers.end())return it->second;Paper p;const std::string n=O?Bench::Narrow(*O->GetName()):std::string();p.Id=Id(n);p.Sheet=n.rfind("S_",0)==0;p.Forged=n.find("_Forge")!=n.npos;return Papers[O]=p;}
std::unordered_map<const UObject*,std::vector<int>> Orders;   // which of the 19 skins a slot of a mesh built at run time is
// Which rooms can be seen from which, as the page's own table says. What stands in the others is left out.
std::vector<uint8> Sees;int Wide=0;std::vector<uint8> Lit;
bool Dark(const FVector& p){if(!Wide||Lit.empty())return false;const auto* r=Site::RoomAt(p);if(!r)return false;const size_t i=size_t(r-Site::Rooms);return i<Lit.size()&&!Lit[i];}
void Look(const FVector& p){Lit.clear();if(!Wide)return;std::vector<int> In;for(int i=0;i<Wide;i++){const auto& r=Site::Rooms[i];if(p.X>r.X0-160&&p.Y>r.Y0-160&&p.Z>r.Z0-160&&p.X<r.X1+160&&p.Y<r.Y1+160&&p.Z<r.Z1+160)In.push_back(i);}
    if(!Site::RoomAt(p))return;Lit.assign(size_t(Wide),0);for(int i:In)for(int k=0;k<Wide;k++)if(k==i||Sees[size_t(i*Wide+k)])Lit[size_t(k)]=1;}
void Put(std::vector<float>& O,const FTransform& T){const FVector X=T.TransformVector(FVector(1,0,0)),Y=T.TransformVector(FVector(0,1,0)),Z=T.TransformVector(FVector(0,0,1)),P=T.GetLocation();for(const FVector& v:{X,Y,Z,P}){O.push_back(float(v.X));O.push_back(float(v.Y));O.push_back(float(v.Z));}}
// One look = up to 20 slots of 8 numbers: colour, film strength, glow, own power. A slot the game did not touch has power -1.
struct Slot{Paper M;FLinearColor Tint{-1,-1,-1,1},Core{0,0,0,0},Rim{0,0,0,0},Dye{0,0,0,0},Band{0,0,0,0};float Power=-1,Heat=0;bool Own=false;};
Slot Read(UMaterialInterface* M){Slot s;while(auto* D=Cast<UMaterialInstanceDynamic>(M)){s.Own=true;auto v=[&](const wchar_t* k,FLinearColor& o){auto it=D->Vectors_.find(k);if(it!=D->Vectors_.end())o=it->second;};v(L"Tint",s.Tint);v(L"Core",s.Core);v(L"Rim",s.Rim);v(L"Dye",s.Dye);v(L"Band",s.Band);auto p=D->Scalars_.find(L"Power");if(p!=D->Scalars_.end())s.Power=p->second;auto h=D->Scalars_.find(L"Heat");if(h!=D->Scalars_.end())s.Heat=h->second;M=D->Parent;}s.M=Stock(M);return s;}
int Paint(const UMeshComponent* C){const int n=std::max(1,C->GetNumMaterials()),at=int(Looks.size()/160);Looks.resize(Looks.size()+160,-1.f);float* L0=&Looks[size_t(at)*160];static const wchar_t* Order[]={L"Canvas",L"Trouser",L"Enamel",L"Brass",L"Web",L"Leather",L"Rubber",L"Visor",L"Lamp",L"Jar",L"Steel",L"Paint",L"Glove",L"Rag",L"Bone",L"Oxide",L"Gunmetal",L"Walnut",L"Ember"};
    const auto* Built=Cast<UStaticMeshComponent>(C);const UStaticMesh* Of=Built&&Built->GetStaticMesh()&&Built->GetStaticMesh()->Shapes_.Num()?Built->GetStaticMesh():nullptr;
    const std::vector<int>* Way=nullptr;if(Of){auto it=Orders.find(Of);if(it==Orders.end()){std::vector<int> w;for(int j=0;j<n;j++){int i=j;const FString Name=Of->GetStaticMaterials()[j].MaterialSlotName.ToString();for(int k=0;k<19;k++)if(Name==Order[k])i=k;w.push_back(i);}it=Orders.emplace(Of,w).first;}Way=&it->second;}
    for(int j=0;j<std::min(n,20);j++){const int i=Way?(*Way)[size_t(j)]:j;float* L=L0;const Slot s=Read(C->GetMaterial(j));L[i*8]=s.Tint.R;L[i*8+1]=s.Tint.G;L[i*8+2]=s.Tint.B;L[i*8+3]=s.Own?float(s.M.Id):-1.f-float(s.M.Id);if(s.Tint.R<0&&!s.M.Sheet)L[i*8]=L[i*8+1]=L[i*8+2]=1;if(s.M.Forged){L[i*8]=s.Heat;if(!j&&s.Dye.R>0){L[16]=s.Dye.R;L[17]=s.Dye.G;L[18]=s.Dye.B;L[19]=1;}if(!j&&s.Band.R>0){L[24]=s.Band.R;L[25]=s.Band.G;L[26]=s.Band.B;L[27]=1;}}      // the dye of a cloth travels in a slot no forged thing has
        L[i*8+4]=s.Core.R;L[i*8+5]=s.Core.G;L[i*8+6]=s.Core.B;L[i*8+7]=s.Power;}return at;}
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
        Bench::Watched=true;                                    // and this says that what was not drawn lately need not be posed, as in the engine
        Game=new Stage::Raid(NM_ListenServer,Hospital!=0,o.c_str(),l.c_str());
        for(auto* A:Game->W->All_){TArray<UPrimitiveComponent*> P;A->GetComponents(P);if(Hospital)for(auto* c:P)if(c->ComponentHasTag(TEXT("House"))||(!c->IsA<UStaticMeshComponent>()&&!c->IsA<USkinnedMeshComponent>()))Level.insert(c);TArray<UPointLightComponent*> G;A->GetComponents(G);for(auto* g:G)Fixed.insert(g);}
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
// While a name is being written the page sends letters instead of keys. What the game copies goes to the clipboard of the browser, and the other way round.
WEB int dw_typing(){return Me&&Me->Screen?Me->Typing:0;}
WEB void dw_text(const char* T,int Whole){if(!Me||!Me->Typing)return;if(Whole)Me->Writing.Reset();Me->Types(FString(UTF8_TO_TCHAR(T)));}
WEB const char* dw_writing(){static std::string Now;Now=Me?Bench::Narrow(*Me->Writing):std::string();return Now.c_str();}
WEB const char* dw_copied(){static std::string Now;Now=Bench::Narrow(*FPlatformApplicationMisc::Board_);FPlatformApplicationMisc::Board_.Reset();return Now.c_str();}
extern "C" int dw_hud();
WEB int dw_over(float x,float y){if(!Me)return -1;Me->Cursor_[0]=x;Me->Cursor_[1]=y;Me->FocusMenu=-1;dw_hud();return Me->FocusMenu;}      // what lies under this spot of the page, for tests
WEB const char* dw_own(){static std::string Now;Now=Me&&Me->Profile?Bench::Narrow(*Me->Profile->Own().Text()):std::string();return Now.c_str();}      // the badge one wears, for tests
// A Post with people, badges and a past in it, to look at the pages.
WEB void dw_posted(int Kind){
    auto* L=Me?Me->Profile.Get():nullptr;if(!L)return;L->Founded.Reset();L->Given.Reset();L->Roster.Reset();L->Board.Reset();L->Trophies.Reset();L->Ties.Reset();L->TakenBy=L->Wears=0;L->Scrip=1840;if(!Kind)return;
    auto Of=[&](int Crew,int No,int Who){auto B=Badge::OfCrew(Crew);B.Number=No;B.Owner=ACourierMind::Name(Who);return B.Text();};
    Badge::FBadge B;B.Look=Badge::FLook::Of(27051338);B.Name=TEXT("LAST TRAM");B.Motto=TEXT("Hold on to something.");L->Founds(B);L->Signs(TEXT("IVES"));if(Kind==1)return;
    for(int i:{4,1,9,14,6,20})L->Gives(i,ACourierMind::Name(i));L->Gives(0,TEXT("ALEX"));for(int i:{0,1,3}){auto M=Badge::FMember::Of(L->Roster[i]);M.Raids=2+3*i;if(i==3)M.State=Badge::FMember::Taken;L->Roster[i]=M.Text();}
    L->Board={Of(4,17,11),Of(2,41,18),Of(6,8,23)};for(int i=0;i<9;i++)L->Trophies.Add(Of(1+(i*5)%6,30+i,3+i));L->Ties={0,2,-1,0,3,-3,1};L->Accepts(Of(4,212,7));if(Kind==3)L->TakenBy=5;
    Me->Told={TEXT("TAMSIN has come home with you for the first time."),TEXT("One badge of somebody else lies on your table: bring it back, or keep it.")};Me->Mates={TEXT("C|11|CORDA|0"),TEXT("C|4|TAMSIN|2")};
}
// The preview is there to try things out: a gun that falls in a raid hangs on its rack again afterwards, with everything that was screwed onto it, and the same two are ready.
namespace {
struct FKept{TArray<int32> Rack,Fitted;int32 One=-1,Two=-1;bool Out=false;}Kept;
void Refill(){
    auto* L=Me?Me->Profile.Get():nullptr;if(!L)return;
    if(L->Raid){Kept.Out=Kept.One>=0;return;}                   // a run is open in the book: both guns are in the building
    if(Kept.Out&&!(L->Has(Kept.One)&&L->Has(Kept.Two))){
        // Nobody gets them twice: what hangs on the rack again is not handed in at the counter as well.
        for(const int32 G:{Kept.One,Kept.Two})for(int32 i=L->Kept.Num()-1;i>=0;i--)if((L->Kept[i]&15)==G&&!L->Has(G)){L->Kept.RemoveAt(i);if(L->KeptFor.IsValidIndex(i))L->KeptFor.RemoveAt(i);break;}
        L->Rack=Kept.Rack;L->Smithed=Kept.Fitted;L->GunOne=Kept.One;L->GunTwo=Kept.Two;Me->Commit();
    }
    Kept.Out=false;Kept.Rack=L->Rack;Kept.Fitted=L->Smithed;Kept.One=L->GunOne;Kept.Two=L->GunTwo;
}
}
WEB int dw_tick(float D){if(!Game)return 0;try{Game->W->Tick_(D);Refill();return 1;}catch(const std::exception& e){std::printf("tick: %s\n",e.what());return 0;}}
// The walk map is measured once when the page is built and read by everybody who opens it.
WEB int dw_walk_save(){auto* W=UWalkMap::Of(Game->Mode);W->Finish();return WalkFile::Save(W,"Saved/walk.bin");}
WEB int dw_walk_load(){return WalkFile::Load(UWalkMap::Of(Game->Mode),"Saved/walk.bin");}
// ---------------------------------------------------------------- what to draw
// A draw is 20 numbers: mesh name, look, flags (1 own hands and gun, 2 casts no shadow, 4 skinned, 8 loose particle), first bone, number of bones, room to spare ×3, then the matrix as four columns of three.
// The page's table of rooms: n x n, 1 where one sees from the first into the second, in the order of dw_room.
WEB int dw_room(const char* Name){int n=0;for(const auto& r:Site::Rooms){if(Bench::Narrow(r.Name)==Name)return n;n++;}return -1;}
WEB uint8* dw_sees(int n){Wide=n;Sees.assign(size_t(n)*size_t(n),0);return Sees.data();}
WEB int dw_draw(){
    Draws.clear();Bones.clear();Looks.clear();Lamps.clear();Holes.clear();if(!Game)return 0;std::map<const USkinnedMeshComponent*,int> Posed;
    for(TActorIterator<ALoose> I(Game->W);I;++I)for(double v:{I->HomeAt.X,I->HomeAt.Y,I->HomeAt.Z})Holes.push_back(float(v));   // where furniture is missing, because the chain took it
    const auto* Lifts=ULifts::Of(Game->Mode);const int Yard=int(Holes.size()/3);if(Lifts)for(const FVector& P:Lifts->Holes())for(double v:{P.X,P.Y,P.Z})Holes.push_back(float(v));      // and where a cage or a cabin stood that moves now
    if(Me)Me->Picture();Bench::Lines_=4000;                      // this is the picture whoever plays sees when they pull the trigger
    const FVector From=Me&&Me->PlayerCameraManager?Me->PlayerCameraManager->View_.Location:FVector(0,0,0);Look(From);const double Now=Game->W->Time_;
    for(size_t a=0;a<Game->W->All_.size();a++){auto* A=Game->W->All_[a];if(A->Dead_||A->IsHidden())continue;const bool Rides=Lifts&&Lifts->Owns(A);const bool Mine=Me&&A==static_cast<AActor*>(Me->GetPawn());const auto* Man=Cast<ARunner>(A);const bool Off=!Mine&&!(Man&&Man->ChainKind)&&(Man||Cast<ASentry>(A)||Cast<ABoxCache>(A))&&Dark(A->GetActorLocation());
        for(int k=0;k<A->Parts_.Num();k++){auto* C=A->Parts_[k];if(C->Dead_||!C->Live_)continue;
            if(auto* L=Cast<UPointLightComponent>(C)){if(Fixed.count(L)||L->Intensity<=.05f||!L->IsVisible())continue;const FVector p=L->GetComponentLocation();if(FVector::Dist(p,From)>5200)continue;const FLinearColor c=FLinearColor(L->LightColor);const auto* Cone=Cast<USpotLightComponent>(L);const FVector d=L->GetForwardVector();const double Per=L->IntensityUnits==ELightUnits::Candelas?625:1;
                // 16 numbers: place, reach, colour, strength, direction, edge of the cone (-2: all round), strength that needs a shadow (1: the lamp of whoever looks)
                for(double v:{p.X,p.Y,p.Z,double(L->AttenuationRadius),double(c.R),double(c.G),double(c.B),double(L->Intensity)*Per,d.X,d.Y,d.Z,Cone?std::cos(Cone->OuterConeAngle*PI/180):-2.,Cone&&Cone->CastShadows&&A==static_cast<AActor*>(Me->GetPawn())?1.:0.,std::min(1.,double(L->VolumetricScatteringIntensity)/.35),0.,0.})Lamps.push_back(float(v));continue;}
            if(Off)continue;auto* P=Cast<UMeshComponent>(C);if(!P||Level.count(P)||!Shown(P))continue;
            const bool Hand=P->FirstPersonPrimitiveType==EFirstPersonPrimitiveType::FirstPerson;const float Flag=(Hand?1:0)+(P->CastShadow?0:2);
            auto Add=[&](int Name,int Look,float F,int B0,int Bn,const FTransform& T){Draws.push_back(float(Name));Draws.push_back(float(Look));Draws.push_back(F);Draws.push_back(float(B0));Draws.push_back(float(Bn));Draws.push_back(Rides?float(Yard+k):0.f);Draws.push_back(0);Draws.push_back(0);Put(Draws,T);};      // a machine of a way out belongs to the room it was built into, wherever it is now: the number of its hole, from 1

            if(auto* S=Cast<USkinnedMeshComponent>(P)){auto* K=S->GetSkinnedAsset();if(!K)continue;const FTransform W=S->GetComponentTransform();if(!Hand&&FVector::Dist(W.GetLocation(),From)>9000)continue;S->Drawn_=Now;const auto* Lead=S->Bones_();const auto& Pose=Lead->GetComponentSpaceTransforms();if(Pose.Num()!=K->R_.B.Num())continue;
                // The parts of one body share one set of bones: it goes over to the graphics card once.
                auto Have=Posed.find(Lead);if(Have==Posed.end()){Have=Posed.emplace(Lead,int(Bones.size()/12)).first;const auto& In=Bench::Unbind(K);for(int i=0;i<Pose.Num();i++)Put(Bones,In[size_t(i)]*Pose[i]*W);}
                Add(Asset(K),Paint(S),Flag+4,Have->second,Pose.Num(),W);continue;}
            if(auto* I=Cast<UInstancedStaticMeshComponent>(P)){if(!I->GetStaticMesh()||!I->Each_.Num())continue;const FTransform W=I->GetComponentTransform();const int Look=Paint(I);const int N=Asset(I->GetStaticMesh());for(auto& e:I->Each_)Add(N,Look,Flag+8,0,0,e*W);continue;}
            if(auto* S=Cast<UStaticMeshComponent>(P)){if(!S->GetStaticMesh())continue;const FTransform W=S->GetComponentTransform();if(!Hand&&FVector::Dist(W.GetLocation(),From)>12000)continue;Add(Thing(S->GetStaticMesh()),Paint(S),Flag,0,0,W);}
        }}
    if(Me&&Me->PlayerCameraManager){const auto& V=Me->PlayerCameraManager->View_;const FQuat Q=V.Rotation.Quaternion();float* e=Eye.data();auto v=[&](const FVector& p){*e++=float(p.X);*e++=float(p.Y);*e++=float(p.Z);};v(V.Location);v(Q.RotateVector(FVector(1,0,0)));v(Q.RotateVector(FVector(0,1,0)));v(Q.RotateVector(FVector(0,0,1)));*e++=V.FOV;*e++=V.bUseFirstPersonParameters?V.FirstPersonFOV:V.FOV;*e++=V.bUseFirstPersonParameters?V.FirstPersonScale:1.f;*e++=float(Game->W->Time_);
        auto* R=Cast<ARunner>(Me->GetPawn());*e++=float(Me->Screen);*e++=R?float(R->Hp):0;*e++=R?float(R->Maximum):1;*e++=R&&R->Active?1:0;{const auto* r=Site::RoomAt(V.Location);*e++=r?float(r-Site::Rooms):-1.f;}*e++=R&&R->Active&&R->Waits()?1:0;}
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
WEB int dw_coin(int Name,int Level){
    Coin.clear();auto i=Struck.find(Name);if(i==Struck.end()||!i->second->Shapes_.IsValidIndex(Level))return 0;const FMeshDescription& D=*i->second->Shapes_[Level];
    for(const auto& t:D.Tris_)for(const auto& c:t.C){const FVector3f P=(*D.Pos_)[D.Of_[size_t(c)]],N=(*D.Nor_)[c];const auto K=(*D.Col_)[c];for(float v:{P.X,P.Y,P.Z,N.X,N.Y,N.Z,K.X,K.Y,K.Z,K.W})Coin.push_back(v);}
    return int(Coin.size()/10);
}
WEB const float* dw_floats(int k){switch(k){case 6:return Coin.data();case 0:return Draws.data();case 1:return Bones.data();case 2:return Looks.data();case 3:return Lamps.data();case 4:return Eye.data();case 5:return Hud.data();case 7:return Loudness;case 8:return Holes.data();default:return Mix.data();}}
WEB int dw_count(int k){switch(k){case 6:return int(Coin.size());case 0:return int(Draws.size());case 1:return int(Bones.size());case 2:return int(Looks.size());case 3:return int(Lamps.size());case 4:return int(Eye.size());case 5:return int(Hud.size());case 8:return int(Holes.size());default:return int(Mix.size());}}
WEB const char* dw_words(int k){return k?Table.c_str():Words.c_str();}
WEB int dw_words_size(int k){return int(k?Table.size():Words.size());}
// What the game wants to be heard since the last question: plain messages for the mixer in the other thread (thread/mixer.cpp), and the two loudness controls.
WEB int dw_asks(){Wanted.Reset();Want=Me&&Me->Hearing?Me->Hearing->Drain(Wanted,Loudness[0],Loudness[1]):0;return Want;}
WEB const uint8* dw_asked(){return Wanted.GetData();}
WEB int dw_ask_size(){return Want?Wanted.Num()/Want:0;}
WEB void dw_peak(float v){if(Me&&Me->Hearing)Me->Hearing->Heard(v);}
// Stereo sound for the next frames, everything the game's own mixers make.
WEB int dw_sound(int Frames){
    Mix.assign(size_t(Frames)*2,0.f);if(!Game)return 0;int n=0;
    for(auto* A:Game->W->All_)if(!A->Dead_)for(int k=0;k<A->Parts_.Num();k++)if(auto* S=Cast<USynthComponent>(A->Parts_[k]))if(!S->Dead_&&S->Going_&&S->Gen_){const int ch=std::max(1,S->NumChannels);Sound.assign(size_t(Frames*ch),0.f);S->Gen_->OnGenerateAudio(Sound.data(),Frames*ch);for(int i=0;i<Frames;i++)for(int c=0;c<2;c++)Mix[size_t(i*2+c)]+=Sound[size_t(i*ch+(ch>1?c:0))];n++;}
    return n;
}
WEB void dw_enter(int Crew){if(auto* R=Me?Cast<ARunner>(Me->GetPawn()):nullptr)R->Enter(0,0,0,Crew,0,false);}
// For pictures: puts the courier somewhere and turns the head.
// Where the player stands: x, y, z of the middle of the body, and the way it looks. For pictures from outside.
WEB float dw_me(int k){auto* R=Me?Cast<ARunner>(Me->GetPawn()):nullptr;if(!R)return 0;return k==3?float(R->GetActorRotation().Yaw):float(R->GetActorLocation()[k]);}
WEB void dw_place(float x,float y,float z,float Yaw,float Pitch){auto* R=Me?Cast<ARunner>(Me->GetPawn()):nullptr;if(!R)return;if(auto* S=ARaidState::Of(R);S&&R->Waits())S->Start(S->GetServerWorldTimeSeconds());R->Landed=9;R->SetActorLocation(FVector(x,y,z));R->SetActorRotation(FRotator(0,Yaw,0));Me->SetControlRotation(FRotator(Pitch,Yaw,0));R->GetCharacterMovement()->Velocity=FVector::ZeroVector;}
WEB void dw_thumbs(int On){if(Me)Me->Thumbs=On!=0;}
// For pictures: a blow from that side (degrees to the right of where I look), and what a hit of my own is answered with.
WEB void dw_hurt(float Turn,float Points){auto* R=Me?Cast<ARunner>(Me->GetPawn()):nullptr;if(!R)return;R->Invulnerable=0;R->TakeHit(Points,nullptr);R->Struck(R->GetActorLocation()+FRotator(0,Me->GetControlRotation().Yaw+Turn,0).Vector()*1500,uint8(FMath::Clamp(Points,6.f,255.f)));}
WEB void dw_cue(int n){if(auto* R=Me?Cast<ARunner>(Me->GetPawn()):nullptr)R->Message(TEXT(""),n);}
WEB void dw_act(int n){auto* R=Me?Cast<ARunner>(Me->GetPawn()):nullptr;if(R)R->Act(n);}
WEB void dw_give(int k,int n){auto* R=Me?Cast<ARunner>(Me->GetPawn()):nullptr;if(R&&k<0){R->Things.Add(uint8(n));R->Cargo++;R->Value+=Haul::Worth(uint8(n));}else if(R&&R->Satchel.IsValidIndex(k))R->Satchel[k]=uint8(n);}      // medicine of a kind, or (below zero) one thing
WEB void dw_pick(int n){if(Me){Me->WaitInput=0;Me->Pick(n);}}
WEB void dw_page(int n){if(Me)Me->Page(n);}
// For pictures: a courier who has been in there before, and a run that went one way or the other.
WEB void dw_safe(float Long){if(auto* R=Me?Cast<ARunner>(Me->GetPawn()):nullptr)R->Invulnerable=Long;}      // nobody hurts whoever is in the picture
WEB void dw_clock(float By){if(!Game)return;Game->W->Time_+=By;for(TActorIterator<ARunner> I(Game->W);I;++I)I->TimeLeft-=By;}      // later in the raid, for pictures
WEB void dw_tale(int Chapter,int Minds){if(!Me)return;auto* P=Me->Profile.Get();P->Chapter=Chapter;P->Opened=Chapter;P->Freed=Minds;}   // the story as if one had come this far, for pictures
WEB void dw_past(int Won){if(!Me)return;auto* P=Me->Profile.Get();P->Scrip=1284;P->Coils=4;P->Exits=17;P->Freed=0b000100101;P->Armor=2;P->Pockets=1;P->RushLevel=1;P->OxideLevel=2;P->Store.Init(0,Haul::Count);P->Bank=0;P->Shelf=0;FRandomStream Dice(11);
    for(int i=0;i<34;i++){const int T=FMath::Min(Dice.RandHelper(Haul::Count),Dice.RandHelper(Haul::Count+6))%Haul::Count;P->Store[T]++;P->Bank+=Haul::Worth(uint8(T));P->Shelf|=int64(1)<<T;}
    Me->Brought={3,7,7,19,28,41,12};Me->Earned=0;for(uint8 T:Me->Brought)Me->Earned+=Haul::Worth(T);Me->New=(int64(1)<<28)|(int64(1)<<41);Me->Success=Won!=0;Me->Completed=Won!=0;Me->Fragged=6;Me->Recovered=7;}
// ---------------------------------------------------------------- for films (film.js): a hand on the mouse, a way through the building, and guards where the scene wants them
namespace {FTrail Path;std::vector<float> Near(12);ARunner* Hero(){return Me?Cast<ARunner>(Me->GetPawn()):nullptr;}}
WEB void dw_look(float Yaw,float Pitch){if(!Me)return;FRotator V=Me->GetControlRotation();V.Yaw+=Yaw;V.Pitch=FMath::Clamp(FRotator::NormalizeAxis(V.Pitch)+Pitch,-80.,80.);Me->SetControlRotation(V);}
// Goes the share k of the way towards a point, and says how many degrees are left.
WEB float dw_aim(float x,float y,float z,float k){auto* R=Hero();if(!R)return 0;const FRotator W=(FVector(x,y,z)-R->ViewOrigin()).Rotation(),V=Me->GetControlRotation();const double a=FRotator::NormalizeAxis(W.Yaw-V.Yaw),b=FRotator::NormalizeAxis(W.Pitch-V.Pitch);dw_look(float(a*k),float(b*k));return float(FMath::Sqrt(a*a+b*b));}
// Which way to walk to get there: a yaw, or -1000 when one has arrived.
WEB float dw_steer(float x,float y,float z){auto* R=Hero();auto* Map=Game?UWalkMap::Of(Game->Mode):nullptr;if(!R||!Map)return -1000;const FVector D=Path.Steer(*Map,R->GetActorLocation()-FVector(0,0,96),FVector(x,y,z),38,1/30.f);return D.IsNearlyZero()?-1000.f:float(D.Rotation().Yaw);}
// The nearest guard that still stands: its heart, how far away, what it has left, its grade, its feet. Distance -1: there is none.
WEB const float* dw_near(){auto* R=Hero();std::fill(Near.begin(),Near.end(),0.f);Near[3]=-1;double Best=1e18;if(R)for(TActorIterator<ASentry> I(Game->W);I;++I)if(I->Hull>0)if(const double d=FVector::DistSquared(I->GetActorLocation(),R->GetActorLocation());d<Best){Best=d;const FVector H=I->Heart(),L=I->GetActorLocation();Near={float(H.X),float(H.Y),float(H.Z),float(std::sqrt(d)),float(I->Hull),float(I->Grade),float(L.X),float(L.Y),float(L.Z),0,0,0};}return Near.data();}
WEB void dw_post(float x,float y,float z,float Yaw,int Grade){if(Game)Game->Mode->Post(FVector(x,y,z),Yaw,Grade,0,false);}
// A courier who only stands there and shows what they wear, for pictures.
WEB void dw_model(float x,float y,float z,float Yaw,int Plate,int Pack,int Colour,int Crew){
    if(!Game)return;FActorSpawnParameters Free;Free.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;auto* R=Game->W->SpawnActor<ARunner>(FVector(x,y,z),FRotator(0,Yaw,0),Free);if(!R)return;
    R->Enter(uint8(Plate),uint8(Pack),Colour,uint8(Crew),0,false);R->Landed=9;R->SetActorLocation(FVector(x,y,z));R->SetActorRotation(FRotator(0,Yaw,0));R->GetCharacterMovement()->Velocity=FVector::ZeroVector;
}
// Badges for pictures. 1: every guard has one hanging from its pipe. 2: everybody else has lost theirs. 3: what the guards took falls down. 4 to 7: a courier who had picked up two falls, with the smallest to the largest pack.
WEB void dw_badges(int How){
    if(!Game)return;auto Of=[](int Seed,const TCHAR* Name,const TCHAR* Whose){FRandomStream D(Seed);Badge::FBadge B;B.Look=Seed<7?Badge::OfCrew(Seed).Look:Badge::Roll(D);B.Seal=4000+Seed;B.Number=3;B.Name=Name;B.Owner=Whose;return B.Text();};
    if(How==1||How==3)for(TActorIterator<ASentry> I(Game->W);I;++I){if(How==1){I->Crest=Of(27,TEXT("LAST TRAM"),TEXT("TAMSIN"));I->OnRep_Crest();}else I->Sheds();}
    if(How==2||How>3)for(TActorIterator<ARunner> I(Game->W);I;++I)if(*I!=Hero()&&I->Active){if(How==2){I->Tin=true;I->PinOn(FString());}else{I->Medals={Of(3,TEXT("NINTH BELL"),TEXT("CORDA"))};I->Things.Add(3);I->Cargo=1;I->Capacity=10+2*(How-4);I->PinOn(Of(31,TEXT("LAST TRAM"),TEXT("TAMSIN")));I->Finish(false);break;}}
}
WEB void dw_alone(){if(Game)for(TActorIterator<ARunner> I(Game->W);I;++I)if(!I->GetController())I->Destroy();}      // and away with them again
WEB void dw_clear(){if(Game)for(TActorIterator<ASentry> I(Game->W);I;++I)I->Destroy();}
WEB void dw_emit(double ax,double ay,double az,double bx,double by,double bz,int Effect,int Surface){if(Game)for(TActorIterator<ADistrict> I(Game->W);I;++I){I->Emit(FVector(ax,ay,az),FVector(bx,by,bz),Effect,Surface);break;}}
WEB float dw_hp(){auto* R=Hero();return R?float(R->Hp):0;}

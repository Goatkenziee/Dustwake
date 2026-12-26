// The greybox playtest. Whole raids and team fights on the bare shape of the map, recorded twice a second, so that Bench/flow.py can draw where
// people go, meet, fall and leave. Eighteen couriers of the computer play for eighteen people, with no protection for anybody (Raw).
//   GREY=raid|team SEED=1 LENGTH=1200 Saved/Bench/dustwake -only greybox_record        writes Saved/Flow/<kind>_<seed>.txt
//   Saved/Bench/dustwake -only greybox_shape                                           writes Saved/Flow/shape.txt: sightlines, ways, gates
#include "stage.h"
#include "Raid.h"
#include "Walk.h"
#include "Haul.h"
#include "Kismet/GameplayStatics.h"
#define private public
#include "Mind.h"
#undef private
#include <filesystem>
#include <cstdlib>
using namespace Stage;
static FILE* Open(const std::string& Name){std::filesystem::create_directories("Saved/Flow");return std::fopen(("Saved/Flow/"+Name+".txt").c_str(),"w");}
struct FTape
{
    struct FMan{int Id=0,Crew=0,Life=-1,Mag=-1,Gun=-1,Worth=0,Things=0,Way=0,Ride=0;float Lift=0;bool Down=false,Gone=false,Reel=false,Open=false;uint8 Truce=0;FVector At=FVector::ZeroVector;double In=0;};
    struct FBeast{int Id=0,Hull=0;bool Dead=false;};
    Raid& R;ARunner* Ghost;FILE* F;double T=0;std::map<ARunner*,FMan> Men;std::map<ASentry*,FBeast> Beasts;int Nm=0,Ng=0,Shots=0,Hits=0,Falls=0,Deaths=0,Outs=0;
    FTape(Raid& Of,ARunner* G,FILE* Into):R(Of),Ghost(G),F(Into){}
    int Who(const AActor* A,char& Kind){
        if(auto* M=Cast<ARunner>(const_cast<AActor*>(A))){auto i=Men.find(M);Kind='m';return i==Men.end()?-1:i->second.Id;}
        if(auto* G=Cast<ASentry>(const_cast<AActor*>(A))){auto i=Beasts.find(G);Kind='g';return i==Beasts.end()?-1:i->second.Id;}
        Kind='-';return -1;
    }
    // Ten looks a second: whatever has changed since the last one is an event.
    void Watch(){
        for(auto* G:R.Find<ASentry>())if(!Beasts.count(G)){auto& B=Beasts[G];B.Id=Ng++;B.Hull=G->Hull;const FVector A=G->Feet();std::fprintf(F,"G %d %d %.1f %.0f %.0f %.0f\n",B.Id,int(G->Grade),T,A.X,A.Y,A.Z);}
        for(auto& [G,B]:Beasts)if(!B.Dead&&(G->Dead_||G->Hull<=0)){B.Dead=true;std::fprintf(F,"E %.1f broke g%d\n",T,B.Id);}
        for(auto* M:R.Find<ARunner>())if(M!=Ghost&&M->Active&&!Men.count(M)){
            auto& X=Men[M];X.Id=Nm++;X.Crew=M->CrewId;X.In=T;X.At=M->GetActorLocation();auto* Mind=Cast<ACourierMind>(M->GetController());
            std::fprintf(F,"M %d %d %.1f %.0f %.0f %.0f %d %d %.2f %.2f\n",X.Id,X.Crew,T,X.At.X,X.At.Y,X.At.Z,M->Slung.Num()?M->Slung[0]&15:-1,M->Slung.Num()>1?M->Slung[1]&15:-1,Mind?Mind->Skill:0.f,X.Crew>=1&&X.Crew<=6?R.Mode->Plans[X.Crew-1].Temper:0.f);
        }
        for(auto& [M,X]:Men){
            if(X.Gone)continue;
            if(M->Dead_||!M->Active){
                // Home or dead? Whoever sat in a way out is home, nothing can touch them there. On the street nobody rides: there it is whoever stood in one while it ran.
                X.Gone=true;const bool Won=X.Ride||(X.Lift>0&&X.Lift<1.2f&&X.Way);if(X.Ride)X.Way=X.Ride;if(Won){Outs++;std::fprintf(F,"E %.1f out m%d %d %d %d\n",T,X.Id,X.Way,X.Worth,X.Things);}
                else{Deaths++;char K='-';const int By=M->Dead_?-1:Who(M->HurtBy.Get(),K);std::fprintf(F,"E %.1f dead m%d %c%d %.0f %.0f %.0f %d\n",T,X.Id,K,By,X.At.X,X.At.Y,X.At.Z,X.Worth);}
                continue;
            }
            const FVector A=M->GetActorLocation();X.At=A;X.Worth=M->Value;X.Things=M->Cargo;
            const int Gun=M->GunId();if(X.Gun==Gun&&X.Mag>M->Magazine&&M->Reload<=0){
                Shots++;const FVector From=M->ViewOrigin(),Way=M->GetBaseAimRotation().Vector();FHitResult H;const FVector End=From+Way*7000;const bool Met=R.W->LineTraceSingleByChannel(H,From,End,ECC_Visibility,FCollisionQueryParams(NAME_None,false,M));const FVector To=Met?FVector(H.ImpactPoint):End;
                std::fprintf(F,"E %.1f shot m%d %.0f %.0f %.0f %.0f %.0f %.0f %d %d\n",T,X.Id,From.X,From.Y,From.Z,To.X,To.Y,To.Z,Gun,X.Mag-M->Magazine);}
            X.Gun=Gun;X.Mag=M->Magazine;
            const int Life=M->Hp+M->Buffer;if(X.Life>Life&&M->Fading<=0){char K;const AActor* By=M->HurtBy.Get();const int B=Who(By,K);Hits++;std::fprintf(F,"E %.1f hit m%d %c%d %d %.0f %.0f %.0f %.0f\n",T,X.Id,K,B,X.Life-Life,By?FVector::Dist(By->GetActorLocation(),A):0.,A.X,A.Y,A.Z);}X.Life=Life;
            const bool Down=M->Fading>0;if(Down!=X.Down){char K;const AActor* By=M->HurtBy.Get();const int B=Who(By,K);X.Down=Down;Falls+=Down;if(Down)std::fprintf(F,"E %.1f down m%d %c%d %.0f %.0f %.0f %.0f\n",T,X.Id,K,B,By?FVector::Dist(By->GetActorLocation(),A):0.,A.X,A.Y,A.Z);else std::fprintf(F,"E %.1f up m%d\n",T,X.Id);}
            const bool Open=M->Digging!=nullptr;if(Open&&!X.Open)std::fprintf(F,"E %.1f search m%d %.0f %.0f %.0f %d\n",T,X.Id,A.X,A.Y,A.Z,int(M->Digging->Tier));X.Open=Open;
            const bool Reel=M->ReelTime>0;if(Reel&&!X.Reel)std::fprintf(F,"E %.1f hook m%d %.0f %.0f %.0f %.0f %.0f %.0f\n",T,X.Id,M->ReelOrigin.X,M->ReelOrigin.Y,M->ReelOrigin.Z,M->ReelGoal.X,M->ReelGoal.Y,M->ReelGoal.Z);X.Reel=Reel;
            if(M->Truce&~X.Truce)std::fprintf(F,"E %.1f peace m%d %d\n",T,X.Id,int(M->Truce));X.Truce=M->Truce;
            if(M->Lift>0){if(X.Lift<=0){X.Way=M->LiftHere();std::fprintf(F,"E %.1f lift m%d %d\n",T,X.Id,X.Way);}}X.Lift=M->Lift;if(M->Rides)X.Ride=M->Rides&7;
        }
    }
    int Ran[8]={},Goes[8]={};
    void Sample(){
        for(int c=0;c<ARaidState::Crews;c++){const auto& P=R.Mode->Plans[c];if(P.Broke>Ran[c])std::fprintf(F,"E %.1f flee c%d %.0f %.0f %.0f\n",T,c+1,P.Fall.X,P.Fall.Y,P.Fall.Z);Ran[c]=P.Broke;if(P.Way&&P.Way!=Goes[c]){int Has[3]={},Fits=0,q=0;for(auto& [M,X]:Men)if(!X.Gone&&X.Crew==c+1&&q<3){Has[q++]=M->Cargo;Fits=M->Capacity;}std::fprintf(F,"E %.1f leave c%d %d %d %d %d %d %d\n",T,c+1,P.Way,int(P.Why),Has[0],Has[1],Has[2],Fits);}Goes[c]=P.Way;}
        std::fprintf(F,"P %.1f",T);
        for(auto& [M,X]:Men)if(!X.Gone){auto* Mind=Cast<ACourierMind>(M->GetController());const FVector A=M->GetActorLocation();std::fprintf(F," %d,%.0f,%.0f,%.0f,%.0f,%d",X.Id,A.X,A.Y,A.Z,M->GetActorRotation().Yaw,X.Down?8:Mind?int(Mind->Job):0);}
        std::fprintf(F,"\nQ %.1f",T);
        for(auto& [G,B]:Beasts)if(!B.Dead){const FVector A=G->Feet();std::fprintf(F," %d,%.0f,%.0f,%.0f,%d",B.Id,A.X,A.Y,A.Z,int(G->Chasing));}
        std::fprintf(F,"\n");
    }
    int In()const{int N=0;for(auto& [M,X]:Men)N+=!X.Gone;return N;}
};
// Somebody has to be in there, or the building is swept. They stand where nobody can come, see or hear them.
ARunner* Stage::Observer(Raid& R){
    auto* P=R.Join(true);R.Run(.2);auto* M=R.Man(0);M->Enter(0,0,0,0,0,false);M->Maximum=M->Hp=2000000000;M->Invulnerable=1e9;const auto* Map=UWalkMap::Of(R.Mode);
    int32 Best=-1;double Far=0;for(int32 i=0;i<Map->Num();i++)if(!Map->Look(i).Main&&Map->Look(i).Free>40){double Near=1e9;for(int32 k=0;k<Map->Num();k+=7)if(Map->Look(k).Main)Near=FMath::Min(Near,FVector::Dist(Map->Spot(i),Map->Spot(k)));if(Near>Far){Far=Near;Best=i;}}
    if(Best>=0)M->TeleportTo(Map->Spot(Best)+FVector(0,0,96),FRotator::ZeroRotator);M->SetActorHiddenInGame(true);M->TimeLeft=1e9;if(auto* S=ARaidState::Of(M))S->Men[M->CrewId-1]--;M->CrewId=7;(void)P;return M;      // in no crew, or two couriers would wait for them at the gate
}
TEST(greybox_record){
    const char *Kind=std::getenv("GREY"),*Seed=std::getenv("SEED"),*Long=std::getenv("LENGTH"),*Rules=std::getenv("RULES");
    if(!Kind){Note="only on request: GREY=raid SEED=1";return;}
    const bool Team=std::string(Kind)=="team";const int S0=Seed?atoi(Seed):1;const double Length=Long?atof(Long):Team?420:double(ARaidState::Span);
    Raid R(NM_ListenServer,true,TEXT("?Bots=1"));FMath::RandInit(S0*7919+13);R.Run(.1);Stage::Paths(UWalkMap::Of(R.Mode));R.Mode->Raw=!Rules||atoi(Rules)==0;
    auto* Ghost=Observer(R);auto* S=ARaidState::Of(R.Mode);
    FILE* F=Open(Text("%s_%d",Kind,S0));if(!F){EXPECT(F);return;}
    std::fprintf(F,"H %s %d %.0f\n",Kind,S0,Length);if(const auto* Clock_=ARaidState::Of(R.Mode))for(int32 w=1;w<=DW::Exits();w++){const FVector A=DW::Exit(w);std::fprintf(F,"X %d %.0f %.0f %.0f %.0f %d\n",w,A.X,A.Y,A.Z,Clock_->OpensIn(w),int(DW::Hatch(w)));}FTape Tape(R,Ghost,F);
    const auto Begin=std::chrono::steady_clock::now();
    int Side[2]={0,0};std::vector<std::pair<double,int>> Back;double Tell=0;
    // Six crews fall in, one after the other.
    for(double t=0;t<9;t+=.1)R.Run(.1,.05);
    for(int c=1;c<=6;c++){int In=0;for(auto* M:R.Find<ARunner>())In+=M->Active&&M!=Ghost&&M->CrewId==c;for(;In<3;In++)ACourierMind::Send(R.W,c,In);}
    if(Team){for(auto* G:R.Find<ASentry>())G->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();}
    const double Start=S->Age();std::map<int,double> Fell;
    for(int k=0;Tape.T<Length;k++){
        if(Team){
            // Three crews against three, no guards, nothing to find. The radio tells roughly where the others are. Whoever falls comes back at one of the gates of their side.
            for(auto* G:R.Find<ASentry>())G->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();if(S->Age()>600)R.W->Time_-=0;
            for(int c=0;c<6;c++){auto& P=R.Mode->Plans[c];P.Temper=.95f;P.Patience=1e9f;P.Bell=999;for(int o=1;o<=6;o++)if((o-1)/3==c/3)P.Peace[o]=60;}
            if((Tell-=.1)<=0){Tell=6;for(int c=0;c<6;c++){auto& P=R.Mode->Plans[c];FVector Me=FVector::ZeroVector;bool Any=false;for(auto& [M,X]:Tape.Men)if(!X.Gone&&!X.Down&&X.Crew==c+1&&!Any){Me=X.At;Any=true;}if(!Any)continue;double Best=1e9;for(auto& [M,X]:Tape.Men)if(!X.Gone&&!X.Down&&(X.Crew-1)/3!=c/3){const double L=UWalkMap::Of(R.Mode)->Far(Me,X.At);if(L<Best){Best=L;P.Hunt=X.At;P.Trail=20;}}}}
            for(auto& [M,X]:Tape.Men)if(!X.Gone&&X.Down&&!Fell.count(X.Id)){Fell[X.Id]=Tape.T;Side[1-(X.Crew-1)/3]++;M->Spent=true;}
            for(auto& [M,X]:Tape.Men)if(X.Gone&&Fell.count(X.Id)&&Fell[X.Id]>=0){Back.push_back({Tape.T+5,X.Crew});Fell[X.Id]=-1;}
            for(size_t i=0;i<Back.size();)if(Back[i].first<=Tape.T){int In=0;for(auto& [M,X]:Tape.Men)In+=!X.Gone&&X.Crew==Back[i].second;ACourierMind::Send(R.W,Back[i].second,In);Back.erase(Back.begin()+int(i));}else i++;
        }
        R.Run(.1,.05);Tape.T+=.1;Ghost->TimeLeft=1e9;Ghost->Hp=Ghost->Maximum;Ghost->Invulnerable=1e9;
        Tape.Watch();if(k%5==0)Tape.Sample();
        if(!Team&&!Tape.In()&&Tape.T>60)break;
    }
    const double Took=std::chrono::duration<double>(std::chrono::steady_clock::now()-Begin).count();
    std::fprintf(F,"Z %.1f %.1f %.1f\n",Tape.T,Start,Took);std::fclose(F);
    Note=Text("%s %d: %d couriers, %d got out, %d stayed, %d falls, %d rounds, %d hits, sides %d:%d, %.0f s of play in %.0f s",Kind,S0,Tape.Nm,Tape.Outs,Tape.Deaths,Tape.Falls,Tape.Shots,Tape.Hits,Side[0],Side[1],Tape.T,Took);
}
// The shape itself, without anybody in it: how far one sees from everywhere, how the gates lie to each other, and which floor carries the ways between the places.
TEST(greybox_shape){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));R.Run(.1);auto* Map=UWalkMap::Of(R.Mode);Stage::Paths(Map);for(auto* G:R.Find<ASentry>())G->Destroy();
    FILE* F=Open("shape");if(!F)return;FRandomStream Dice(5);std::vector<int32> Main;for(int32 i=0;i<Map->Num();i++)if(Map->Look(i).Main)Main.push_back(i);
    std::fprintf(F,"H %zu\n",Main.size());for(int32 i:Main){const FVector A=Map->Spot(i);std::fprintf(F,"N %.0f %.0f %.0f %d %d\n",A.X,A.Y,A.Z,int(Map->Look(i).Room),int(Map->Look(i).Free));}
    // Sightlines at the height of the eyes, 72 ways round.
    double Mean=0,Longest=0;int Many=0;std::vector<double> All;
    for(size_t k=0;k<Main.size();k+=5){
        const FVector E=Map->Spot(Main[k])+FVector(0,0,159);double Max=0,Sum=0,Area=0;int Way=0;
        for(int a=0;a<72;a++){const double A=a*PI/36;FHitResult H;const FVector To=E+FVector(FMath::Cos(A),FMath::Sin(A),0)*14000;double L=R.W->LineTraceSingleByObjectType(H,E,To,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams())?FVector::Dist(E,H.ImpactPoint):14000;
            for(;L>0;L-=100){const int32 n=Map->At(E+FVector(FMath::Cos(A),FMath::Sin(A),0)*L-FVector(0,0,159),60);if(n>=0&&Map->Look(n).Main)break;}L=FMath::Max(L,0.);      // where the last person could stand
            if(L>Max){Max=L;Way=a;}Sum+=L;Area+=L*L*PI/72;}
        std::fprintf(F,"S %.0f %.0f %.0f %.0f %.0f %.0f %d\n",E.X,E.Y,E.Z-159,Max,Sum/72,Area/1e4,Way*5);Mean+=Max;Many++;All.push_back(Max);Longest=std::max(Longest,Max);}
    std::sort(All.begin(),All.end());
    // The gates: how far is it from one to the next, and can one see the other?
    double Nearest=1e9;int Seen=0;
    for(const auto& A:Site::Starts)for(const auto& B:Site::Starts)if(A.A<B.A){
        if(A.B==0&&B.B==0){TArray<FVector> W;Map->Route(A.At(),B.At(),40,W);double L=0;FVector From=A.At();for(const FVector& P:W){L+=FVector::Dist(From,P);From=P;}L+=FVector::Dist(From,B.At());Nearest=std::min(Nearest,L);std::fprintf(F,"D %d %d %.0f %.0f\n",A.A,B.A,L,FVector::Dist(A.At(),B.At()));}
        FHitResult H;if(!R.W->LineTraceSingleByObjectType(H,A.At(159),B.At(159),FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams())){Seen++;std::fprintf(F,"V %d %d\n",A.A,B.A);}}
    // The lanes: everybody walks from every gate through a few places to every way out. What carries most of that is a lane.
    std::vector<int> Load(size_t(Map->Num()),0);int Ways=0;
    for(const auto& G:Site::Starts)if(G.B==0)for(int n=0;n<60;n++){
        FVector A=G.At();for(int leg=0;leg<4;leg++){const FVector B=leg==3?DW::Exit(1+n%DW::Exits()):Site::Caches[Dice.RandRange(0,int32(UE_ARRAY_COUNT(Site::Caches))-1)].At();TArray<FVector> W;
            if(Map->Route(A,B,40,W)){Ways++;for(int i=1;i<W.Num();i++){const int Steps=int(FVector::Dist(W[i-1],W[i])/50)+1;int32 Last=-1;for(int s=0;s<Steps;s++){const int32 m=Map->At(FMath::Lerp(W[i-1],W[i],double(s)/Steps),30);if(m>=0&&m!=Last){Load[size_t(m)]++;Last=m;}}}}A=B;}}
    for(int32 i:Main)if(Load[size_t(i)]){const FVector A=Map->Spot(i);std::fprintf(F,"L %.0f %.0f %.0f %d\n",A.X,A.Y,A.Z,Load[size_t(i)]);}
    for(const auto& C:Site::Caches)std::fprintf(F,"C %.0f %.0f %.0f %d %d\n",C.X,C.Y,C.Z,C.A,C.B);
    for(const auto& G:Site::Starts)std::fprintf(F,"T %d %d %.0f %.0f %.0f\n",G.A,G.B,G.X,G.Y,G.Z);
    for(int w=1;w<=DW::Exits();w++){const FVector A=DW::Exit(w);std::fprintf(F,"X %d %.0f %.0f %.0f\n",w,A.X,A.Y,A.Z);}
    for(const auto& G:Site::Guards)std::fprintf(F,"B %.0f %.0f %.0f %d\n",G.X,G.Y,G.Z,G.A);
    std::fclose(F);
    EXPECT(Seen==0);EXPECT(Nearest>3000);Note=Text("%zu squares, one sees %.0f m on average, half of the places %.0f m, one in ten more than %.0f m, longest %.0f m; gates at least %.0f m apart on foot, %d pairs see each other; %d ways walked",Main.size(),Mean/Many/100,All[All.size()/2]/100,All[All.size()*9/10]/100,Longest/100,Nearest/100,Seen,Ways);
}

#include "Walk.h"
#include "Relay.h"
#include "Site.h"
#include "Components/PrimitiveComponent.h"
#include "Components/CapsuleComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "HAL/PlatformTime.h"
#include "Stats/Stats.h"

namespace {
// The four sides first, then the corners between them.
constexpr int DX[]={1,0,-1,0,1,-1,-1,1},DY[]={0,1,0,-1,1,1,-1,-1};
constexpr double Tall=196,Knee=38,Wide=41,Rung=72;   // a person and a little air, what they step over, and the most the floor may rise between two places when there is a tread half way
// Racks have a shelf at the height of a step. Nobody walks on those (WorldKit marks them).
bool Shelf(const FHitResult& H){const auto* C=H.GetComponent();return C&&C->CanCharacterStepUpOn==ECB_No;}
}
UWalkMap* UWalkMap::Of(const UObject* Asker){const UWorld* World=Asker?Asker->GetWorld():nullptr;return World?World->GetSubsystem<UWalkMap>():nullptr;}
void UWalkMap::Initialize(FSubsystemCollectionBase& Others){
    Super::Initialize(Others);
    Site::Hospital=GetWorld()->GetMapName().Contains(TEXT("Cecilia"));
}
bool UWalkMap::DoesSupportWorldType(const EWorldType::Type Type)const{return Type==EWorldType::Game||Type==EWorldType::PIE;}
TStatId UWalkMap::GetStatId()const{RETURN_QUICK_DECLARE_CYCLE_STAT(UWalkMap,STATGROUP_Tickables);}
void UWalkMap::Tick(float D){Super::Tick(D);if(Part!=Waiting&&Part!=Done)Build(.003);}
void UWalkMap::Begin(){
    if(Part!=Waiting)return;
    if(Site::Hospital){
        double X1=-1e9,Y1=-1e9;X0=Y0=1e9;
        for(const auto& R:Site::Rooms){X0=FMath::Min(X0,R.X0);Y0=FMath::Min(Y0,R.Y0);X1=FMath::Max(X1,R.X1);Y1=FMath::Max(Y1,R.Y1);}
        Cell=50;W=int32((X1-X0)/Cell)+1;H=int32((Y1-Y0)/Cell)+1;
    }else{X0=Y0=-11400;Cell=80;W=H=285;}
    Head.Init(0,W*H);Count.Init(0,W*H);Nodes.Reset();Nodes.Reserve(W*H);Turn=0;Part=Columns;
}
void UWalkMap::Finish(){Begin();while(!Build(1.)){}}
bool UWalkMap::Build(double Seconds){
    const double From=FPlatformTime::Seconds();int32 n=0;
    while(Part!=Done&&Part!=Waiting){
        if((n++&15)==15&&FPlatformTime::Seconds()-From>Seconds)break;
        switch(Part){
            case Columns:Column(Turn++);if(Turn>=W*H){Turn=0;Part=Links;}break;
            case Links:Link(Turn++);if(Turn>=W*H){Turn=0;Part=Islands;}break;
            case Islands:Join();Part=Room;n|=15;break;
            case Room:Widen();Part=Openings;n|=15;break;
            case Openings:FindDoors();Turn=0;Part=Doors.Num()?Between:Done;n|=15;break;
            case Between:
                if(Turn<Doors.Num())Measure(Turn);
                else{
                    // every pair by way of one more door
                    const int32 k=Turn-Doors.Num(),N=Doors.Num();
                    for(int32 a=0;a<N;a++){const float d=Table[a*N+k];if(d<1e8f&&a!=k)for(int32 b=0;b<N;b++)if(d+Table[k*N+b]<Table[a*N+b]-.01f){Table[a*N+b]=d+Table[k*N+b];Via[a*N+b]=Via[a*N+k];}}
                }
                if(++Turn>=Doors.Num()*2)Part=Done;
                break;
            default:break;
        }
    }
    Took+=FPlatformTime::Seconds()-From;
    if(Part==Done&&n)UE_LOG(LogTemp,Display,TEXT("WALK places=%d doors=%d seconds=%.2f"),Nodes.Num(),Doors.Num(),Took);
    return Part==Done||Part==Waiting;
}
// Looks down through one square of the map and keeps every floor a person fits on.
void UWalkMap::Column(int32 c){
    const double X=X0+(c%W+.5)*Cell,Y=Y0+(c/W+.5)*Cell;
    const FCollisionObjectQueryParams Still(ECC_WorldStatic);
    const FCollisionQueryParams Query(NAME_None,false);
    const UWorld* World=GetWorld();
    Head[c]=Nodes.Num();
    auto Sound=[&](double Top,double Bottom,bool Sky){
        double Z=Top,Roof=Sky?1e6:Top;
        for(int i=0;i<24&&Z>Bottom;i++){
            FHitResult Hit;
            if(!World->LineTraceSingleByObjectType(Hit,FVector(X,Y,Z),FVector(X,Y,Bottom),Still,Query))break;
            if(Hit.bStartPenetrating){if(!Site::Hospital)break;Z-=40;continue;}
            const double F=Hit.ImpactPoint.Z;
            bool Known=false;
            for(int32 k=Head[c];k<Nodes.Num();k++)Known|=FMath::Abs(Nodes[k].At.Z-F)<12;
            FVector Stand(X,Y,F);
            // Two boxes across each other. The round end of a capsule would overlook a low table at its side.
            auto Fits=[&]{
                static const FQuat Half(FVector::UpVector,PI/4);
                const FVector Mid=Stand+FVector(0,0,(Tall+Knee+8)*.5);const auto Body=FCollisionShape::MakeBox(FVector(Wide*.7071,Wide*.7071,(Tall-Knee-8)*.5));
                return !World->OverlapAnyTestByObjectType(Mid,FQuat::Identity,Still,Body,Query)&&!World->OverlapAnyTestByObjectType(Mid,Half,Still,Body,Query);
            };
            const bool Worth=!Known&&Hit.ImpactNormal.Z>.25&&Roof-F>Tall-6&&!Shelf(Hit);
            bool Good=Worth&&Hit.ImpactNormal.Z>.7&&Fits();
            if(Worth&&!Good){
                // The middle is taken, or it is the round nose of a step. Half of a double door is only 97 wide, so look a little to every side.
                for(int k=0;k<32&&!Good;k++){
                    static constexpr double Off[]={6,12,18,23};
                    const double R=Off[k>>3],L=(k&7)<4?1:.7071;
                    Stand=FVector(X+DX[k&7]*R*L,Y+DY[k&7]*R*L,F);FHitResult Low;
                    if(!World->LineTraceSingleByObjectType(Low,Stand+FVector(0,0,Knee),Stand-FVector(0,0,Knee),Still,Query)||Low.bStartPenetrating||Low.ImpactNormal.Z<.7||Shelf(Low))continue;
                    Stand.Z=Low.ImpactPoint.Z;Good=Fits();
                }
            }
            if(Good){
                FNode& N=Nodes.AddDefaulted_GetRef();
                N.At=FVector3f(Stand);N.Free=0;N.Main=false;N.Room=255;for(int32& L:N.Next)L=-1;
                if(const auto* In=Site::RoomAt(FVector(X,Y,F+5)))N.Room=uint8(In-Site::Rooms);
            }
            Roof=F;Z=F-3;
        }
    };
    if(Site::Hospital){
        for(const auto& R:Site::Rooms)if(X>R.X0-30&&X<R.X1+30&&Y>R.Y0-30&&Y<R.Y1+30)Sound(R.Z1-2,R.Z0-30,R.Kind==0);
    }else Sound(235,-60,true);
    Count[c]=uint8(Nodes.Num()-Head[c]);
}
int32 UWalkMap::Grid(const FVector& P)const{
    const int32 x=FMath::FloorToInt32((P.X-X0)/Cell),y=FMath::FloorToInt32((P.Y-Y0)/Cell);
    return x<0||y<0||x>=W||y>=H?-1:y*W+x;
}
void UWalkMap::Link(int32 c){
    const int32 x=c%W,y=c/W;
    for(int32 n=Head[c];n<Head[c]+Count[c];n++){
        for(int k=0;k<4;k++){
            const int32 u=x+DX[k],v=y+DY[k];if(u<0||v<0||u>=W||v>=H)continue;
            float Best=Rung;const int32 d=v*W+u;
            int32 To=-1;
            for(int32 m=Head[d];m<Head[d]+Count[d];m++){const float dz=FMath::Abs(Nodes[m].At.Z-Nodes[n].At.Z);if(dz<Best){Best=dz;To=m;}}
            if(To<0)continue;
            // Two bodies side by side leave no room for a wall between them. Only places that moved aside have to be checked.
            const FVector A(Nodes[n].At),B(Nodes[To].At);
            // Steep stairs: too much for one step, but there is a tread half way.
            if(Best>Knee){
                FHitResult Tread;const FVector Mid=(A+B)*.5;
                if(!GetWorld()->LineTraceSingleByObjectType(Tread,FVector(Mid.X,Mid.Y,FMath::Max(A.Z,B.Z)+Knee),FVector(Mid.X,Mid.Y,FMath::Min(A.Z,B.Z)-Knee),FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false))
                    ||Tread.bStartPenetrating||Tread.ImpactNormal.Z<.7||FMath::Abs(Tread.ImpactPoint.Z-A.Z)>Knee||FMath::Abs(Tread.ImpactPoint.Z-B.Z)>Knee)continue;
            }
            if(FVector::Dist2D(A,B)>Cell+2){
                auto Free=[&](const FVector& P,const FVector& Q){const FVector Up(0,0,(Tall+Knee)*.5);return !GetWorld()->SweepTestByObjectType(P+Up,Q+Up,FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeCapsule(36,(Tall-Knee)*.5-3),FCollisionQueryParams(NAME_None,false));};
                // Not across the corner of a narrow door frame, but first straight through and then to the side: that is how anybody walks into a cell.
                const FVector E(A.X,B.Y,(A.Z+B.Z)*.5),F(B.X,A.Y,(A.Z+B.Z)*.5);
                if(!Free(A,B)&&!(Free(A,E)&&Free(E,B))&&!(Free(A,F)&&Free(F,B)))continue;
            }
            Nodes[n].Next[k]=To;
        }
    }
}
// Corners need both sides free, then the largest connected piece of ground is the one that counts.
void UWalkMap::Join(){
    for(FNode& N:Nodes)for(int k=4;k<8;k++){
        const int a=k-4,b=(k-3)&3;
        if(N.Next[a]<0||N.Next[b]<0)continue;
        const int32 m=Nodes[N.Next[a]].Next[b];
        if(m>=0&&m==Nodes[N.Next[b]].Next[a])N.Next[k]=m;
    }
    TArray<int32> Isle,Pile;Isle.Init(-1,Nodes.Num());int32 Best=0,Big=-1,Id=0;
    for(int32 s=0;s<Nodes.Num();s++){
        if(Isle[s]>=0)continue;
        int32 Size=0;Pile.Reset();Pile.Add(s);Isle[s]=Id;
        while(Pile.Num()){const int32 n=Pile.Pop(EAllowShrinking::No);Size++;for(int32 m:Nodes[n].Next)if(m>=0&&Isle[m]<0){Isle[m]=Id;Pile.Add(m);}}
        if(Size>Best){Best=Size;Big=Id;}Id++;
    }
    for(int32 i=0;i<Nodes.Num();i++)Nodes[i].Main=Isle[i]==Big;
}
// How much space there is around every place. Big machines ask for more of it than people.
void UWalkMap::Widen(){
    TArray<TArray<int32>> Rings;Rings.SetNum(110);
    TArray<uint8> D;D.Init(255,Nodes.Num());
    const int Plain=int(FMath::RoundToInt(Cell/4)),Corner=int(FMath::RoundToInt(Cell*1.4142/4));
    for(int32 i=0;i<Nodes.Num();i++)if(Nodes[i].Main){bool Edge=false;for(int k=0;k<4;k++)Edge|=Nodes[i].Next[k]<0;if(Edge){D[i]=Plain;Rings[Plain].Add(i);}}
    for(int r=0;r<Rings.Num();r++)for(int32 q=0;q<Rings[r].Num();q++){
        const int32 n=Rings[r][q];if(D[n]!=r)continue;
        for(int k=0;k<8;k++){const int32 m=Nodes[n].Next[k];const int d=r+(k<4?Plain:Corner);if(m>=0&&d<D[m]&&d<Rings.Num()){D[m]=d;Rings[d].Add(m);}}
    }
    for(int32 i=0;i<Nodes.Num();i++)Nodes[i].Free=D[i];
    for(int s=0;s<2;s++){
        const double Need=s?104:80;TArray<int32> Pile;int16 Id=0;Isles[s].Init(-1,Nodes.Num());
        for(int32 i=0;i<Nodes.Num();i++){
            if(!Nodes[i].Main||Isles[s][i]>=0||Gap(i)<Need)continue;
            Pile.Reset();Pile.Add(i);Isles[s][i]=Id;
            while(Pile.Num()){const int32 n=Pile.Pop(EAllowShrinking::No);for(int32 m:Nodes[n].Next)if(m>=0&&Isles[s][m]<0&&Gap(m)>=Need){Isles[s][m]=Id;Pile.Add(m);}}
            if(Id<32000)Id++;
        }
    }
}
void UWalkMap::FindDoors(){
    Doors.Reset();DoorsOf.Reset();
    if(!Site::Hospital)return;
    struct FEdge{FVector At;int32 Key,In,Out;bool Used;};
    TArray<FEdge> Edges;
    for(int32 n=0;n<Nodes.Num();n++)if(const FNode& N=Nodes[n];N.Main&&N.Room!=255)for(int k=0;k<4;k++){
        const int32 m=N.Next[k];if(m<0||Nodes[m].Room==255||Nodes[m].Room<=N.Room)continue;
        Edges.Add({(FVector(N.At)+FVector(Nodes[m].At))*.5,N.Room*256+Nodes[m].Room,n,m,false});
    }
    Edges.Sort([](const FEdge& A,const FEdge& B){return A.Key<B.Key;});
    for(int32 s=0;s<Edges.Num();s++){
        if(Edges[s].Used)continue;
        TArray<int32> Same;Same.Add(s);Edges[s].Used=true;FVector Mid=Edges[s].At;
        for(int32 q=0;q<Same.Num();q++)for(int32 e=s+1;e<Edges.Num()&&Edges[e].Key==Edges[s].Key;e++)
            if(!Edges[e].Used&&FVector::DistSquared(Edges[e].At,Edges[Same[q]].At)<9100){Edges[e].Used=true;Same.Add(e);Mid+=Edges[e].At;}
        Mid/=Same.Num();
        int32 Best=s;for(int32 e:Same)if(FVector::DistSquared(Edges[e].At,Mid)<FVector::DistSquared(Edges[Best].At,Mid))Best=e;
        if(Doors.Num()<255)Doors.Add({Edges[Best].At,Edges[Best].In,Edges[Best].Out,uint8(Edges[s].Key>>8),uint8(Edges[s].Key&255)});
    }
    DoorsOf.SetNum(UE_ARRAY_COUNT(Site::Rooms));
    for(int32 i=0;i<Doors.Num();i++){DoorsOf[Doors[i].A].Add(i);DoorsOf[Doors[i].B].Add(i);}
    const int32 N=Doors.Num();
    Table.Init(1e9f,N*N);Via.Init(255,N*N);Field.SetNum(N*2);
    for(int32 i=0;i<N;i++){Table[i*N+i]=0;Via[i*N+i]=uint8(i);}
    TArray<int32> Many;Many.Init(0,256);Local.SetNum(Nodes.Num());
    for(int32 n=0;n<Nodes.Num();n++)Local[n]=Many[Nodes[n].Room]++;
    for(int32 i=0;i<N;i++){Field[i*2].Init(Never,Many[Doors[i].A]);Field[i*2+1].Init(Never,Many[Doors[i].B]);}
}
// What one step costs. Walls and corners cost a little extra, so people walk down the middle of a corridor. A gap as narrow as a body costs a detour of a few steps.
double UWalkMap::Price(int32 n,int32 m,int k)const{
    const double Free=Gap(m);
    return (k<4?Cell:Cell*1.4142)*(Free<40?3.6:Free<90?1.12:1.)+FMath::Abs(Nodes[m].At.Z-Nodes[n].At.Z)*.6;
}
// Steps from one door to everywhere in the two rooms it joins.
void UWalkMap::Measure(int32 i){
    const FDoor& Door=Doors[i];const int32 N=Doors.Num();
    if(Cost.Num()!=Nodes.Num()){Cost.SetNum(Nodes.Num());Came.SetNum(Nodes.Num());Seen.Init(0,Nodes.Num());Round=0;}
    TArray<float> Long;Long.SetNum(Nodes.Num());
    for(int s=0;s<2;s++){
        const uint8 Hall=s?Door.B:Door.A;const int32 From=s?Door.Out:Door.In;auto& Out=Field[i*2+s];
        Round++;Open.Reset();Cost[From]=0;Long[From]=0;Seen[From]=Round;Open.HeapPush({0,From});
        while(Open.Num()){
            FOpen Top;Open.HeapPop(Top,EAllowShrinking::No);
            if(Top.F>Cost[Top.N])continue;
            Out[Local[Top.N]]=uint16(FMath::Min(Top.F*.25f,65000.f));
            for(int k=0;k<8;k++){
                const int32 m=Nodes[Top.N].Next[k];if(m<0||Nodes[m].Room!=Hall)continue;
                // Counted the way somebody walks it who comes to the door.
                const float c=Top.F+float(Price(m,Top.N,k));
                if(Seen[m]==Round&&Cost[m]<=c)continue;
                Seen[m]=Round;Cost[m]=c;Long[m]=Long[Top.N]+float(k<4?Cell:Cell*1.4142);Open.HeapPush({c,m});
            }
        }
        for(int32 j:DoorsOf[Hall]){
            const int32 To=Side(j,Hall);if(j==i||Seen[To]!=Round)continue;
            const float L=Long[To]+float(Cell);
            if(L<Table[i*N+j]){Table[i*N+j]=L;Via[i*N+j]=uint8(j);}
            if(L<Table[j*N+i]){Table[j*N+i]=L;Via[j*N+i]=uint8(i);}
        }
    }
}
int32 UWalkMap::At(const FVector& Feet,double Girth,int32 With)const{
    const auto* Land=Girth>40&&With>=0&&Isles[0].Num()?&Isles[Girth>80?1:0]:nullptr;if(Land&&(*Land)[With]<0)Land=nullptr;
    const int32 x=FMath::FloorToInt32((Feet.X-X0)/Cell),y=FMath::FloorToInt32((Feet.Y-Y0)/Cell);
    int32 Best=-1;double Score=1e18;
    for(int r=0;r<=5;r++){
        // a wider ring cannot beat what is already closer than it
        if(Best>=0&&Score<(r-1)*Cell)break;
        for(int v=y-r;v<=y+r;v++)for(int u=x-r;u<=x+r;u+=(v==y-r||v==y+r)?1:FMath::Max(1,2*r)){
            if(u<0||v<0||u>=W||v>=H)continue;
            const int32 c=v*W+u;
            for(int32 n=Head[c];n<Head[c]+Count[c];n++){
                const FNode& N=Nodes[n];const double dz=N.At.Z-Feet.Z;
                if(!N.Main||dz>70||dz<-420||(Girth>40&&Gap(n)<Girth)||(Land&&(*Land)[n]!=(*Land)[With]))continue;
                const double s=FMath::Sqrt(FMath::Square(N.At.X-Feet.X)+FMath::Square(N.At.Y-Feet.Y))+FMath::Abs(dz)*1.2;
                if(s<Score){Score=s;Best=n;}
            }
        }
    }
    return Best;
}
// The neighbour in a direction. A corner may be cut over either of its sides.
int32 UWalkMap::Step(int32 n,int32 dx,int32 dy)const{
    auto Which=[](int a,int b){return a==1?0:a==-1?2:b==1?1:3;};
    if(!dx||!dy)return Nodes[n].Next[Which(dx,dy)];
    const int a=Which(dx,0),b=Which(0,dy);int32 m=Nodes[n].Next[a];
    if(m>=0&&(m=Nodes[m].Next[b])>=0)return m;
    m=Nodes[n].Next[b];return m>=0?Nodes[m].Next[a]:-1;
}
int32 UWalkMap::Stand(const FVector& Feet,double Girth)const{
    const int32 n=At(Feet,Girth);
    if(n<0||(FVector::Dist2D(Feet,Spot(n))<Cell*.8&&FMath::Abs(Feet.Z-Nodes[n].At.Z)<60))return n;
    // On a ledge, on a crate or in a corner: the nearest place with nothing in between, straight across and then down.
    const FCollisionObjectQueryParams Still(ECC_WorldStatic);const FCollisionQueryParams Query(NAME_None,false);
    const int32 x=FMath::FloorToInt32((Feet.X-X0)/Cell),y=FMath::FloorToInt32((Feet.Y-Y0)/Cell);
    int32 Best=-1;double Score=1e18;
    for(int r=0;r<=5&&(Best<0||Score>=(r-1)*Cell);r++)for(int v=y-r;v<=y+r;v++)for(int u=x-r;u<=x+r;u+=(v==y-r||v==y+r)?1:FMath::Max(1,2*r)){
        if(u<0||v<0||u>=W||v>=H)continue;
        const int32 c=v*W+u;
        for(int32 m=Head[c];m<Head[c]+Count[c];m++){
            const FVector P(Nodes[m].At);const double dz=P.Z-Feet.Z;
            if(!Nodes[m].Main||dz>70||dz<-560||(Girth>40&&Gap(m)<Girth))continue;
            const double s=FVector::Dist2D(P,Feet)+FMath::Abs(dz)*.3;if(s>=Score)continue;
            // A ball, because a railing lets a thin ray through. Going down it is as wide as the body, or that would hang on to the edge.
            const FVector A=Feet+FVector(0,0,76),B(P.X,P.Y,Feet.Z+FMath::Max(76.,dz+50));
            if(GetWorld()->SweepTestByObjectType(A,B,FQuat::Identity,Still,FCollisionShape::MakeSphere(25),Query)||GetWorld()->SweepTestByObjectType(B,P+FVector(0,0,46),FQuat::Identity,Still,FCollisionShape::MakeSphere(dz<-60?40:25),Query))continue;
            Score=s;Best=m;
        }
    }
    return Best>=0?Best:n;
}
// Every place promises a free disc around it. Where the core of a body lies inside the discs around it there is no wall, no table and no open door.
// Its outer hand's breadth may brush past something thin: there it slides along.
bool UWalkMap::Holds(int32 n,const FVector& P)const{
    constexpr double Sure=36.5,Core=26;const FVector3f& M=Nodes[n].At;
    if(FMath::Square(P.X-M.X)+FMath::Square(P.Y-M.Y)<=FMath::Square(Sure-Core))return true;
    float X[9],Y[9];int N=1;X[0]=M.X;Y[0]=M.Y;
    for(int32 m:Nodes[n].Next)if(m>=0){X[N]=Nodes[m].At.X;Y[N++]=Nodes[m].At.Y;}
    for(int a=0;a<16;a++){                              // on its rim and half way out
        const double L=((a&7)<4?1:.7071)*(a<8?Core:Core*.6),Qx=P.X+DX[a&7]*L,Qy=P.Y+DY[a&7]*L;bool In=false;
        for(int i=0;i<N&&!In;i++)In=FMath::Square(Qx-X[i])+FMath::Square(Qy-Y[i])<Sure*Sure;
        if(!In)return false;
    }
    return true;
}
bool UWalkMap::Straight(const FVector& From,const FVector& To,double Girth,bool Roomy)const{
    int32 n=At(From);if(n<0)return false;
    const FVector A=Spot(n);int32 x=FMath::FloorToInt32((A.X-X0)/Cell),y=FMath::FloorToInt32((A.Y-Y0)/Cell);
    const double L=FVector::Dist2D(From,To);const bool Slim=Girth<=40;const int Steps=FMath::CeilToInt32(L/(Cell*(Slim?.34:.45)));
    const FVector S=FVector::Dist2D(From,A)<Cell?From:A;
    const bool Tight=Slim&&!Holds(n,S);           // it leans on something: the first step is its own business
    bool Out=!Roomy||Gap(n)<40;                   // whoever stands in a narrow place already may walk out of it
    for(int i=1;i<=Steps;i++){
        const FVector P=FMath::Lerp(S,To,double(i)/Steps);
        const int32 u=FMath::FloorToInt32((P.X-X0)/Cell),v=FMath::FloorToInt32((P.Y-Y0)/Cell);
        if(u!=x||v!=y){
            const int32 m=Step(n,FMath::Clamp(u-x,-1,1),FMath::Clamp(v-y,-1,1));
            if(m<0||(!Slim&&Gap(m)<Girth&&Gap(m)<=Gap(n)))return false;
            if(Roomy){if(Gap(m)>=40)Out=false;else if(!Out&&FVector::Dist2D(Spot(m),To)>Cell)return false;}
            n=m;x+=FMath::Clamp(u-x,-1,1);y+=FMath::Clamp(v-y,-1,1);
        }
        if(Slim&&i<Steps&&!Holds(n,P)&&!(Tight&&L*i/Steps<75))return false;
    }
    return FMath::Abs(Nodes[n].At.Z-To.Z)<130&&FVector::Dist2D(Spot(n),To)<Cell*2;
}
// The shortest way over the squares, in one room or, without one, anywhere.
bool UWalkMap::Search(int32 A,int32 B,double Girth,int32 Hall,TArray<int32>& Line)const{
    if(Cost.Num()!=Nodes.Num()){Cost.SetNum(Nodes.Num());Came.SetNum(Nodes.Num());Seen.Init(0,Nodes.Num());Round=0;}
    const FVector3f End=Nodes[B].At;
    Round++;Open.Reset();Cost[A]=0;Came[A]=-1;Seen[A]=Round;Open.HeapPush({float((End-Nodes[A].At).Size()),A});
    while(Open.Num()){
        FOpen Top;Open.HeapPop(Top,EAllowShrinking::No);
        const int32 n=Top.N;
        if(n==B){
            const int32 First=Line.Num();for(int32 i=B;i>=0;i=Came[i])Line.Add(i);
            for(int32 i=First,j=Line.Num()-1;i<j;i++,j--)Line.Swap(i,j);
            return true;
        }
        if(Top.F>Cost[n]+(End-Nodes[n].At).Size()+.5f)continue;
        for(int k=0;k<8;k++){
            const int32 m=Nodes[n].Next[k];if(m<0||(Hall>=0&&Nodes[m].Room!=Hall))continue;
            if(Girth>40){const double Free=Gap(m);if(Free<Girth&&Free<=Gap(n))continue;}
            const float c=Cost[n]+float(Price(n,m,k));
            if(Seen[m]==Round&&Cost[m]<=c)continue;
            Seen[m]=Round;Cost[m]=c;Came[m]=n;Open.HeapPush({c+(End-Nodes[m].At).Size(),m});
        }
    }
    return false;
}
// From any place of a room to one of its doors: always to the neighbour that is closer to it.
void UWalkMap::Down(int32 n,int32 Door,uint8 Hall,TArray<int32>& Line)const{
    const auto& F=Steps(Door,Hall);const int32 End=Side(Door,Hall);
    for(int Guard=0;n!=End&&Guard<4000;Guard++){
        int32 To=-1;double Best=1e18;
        for(int k=0;k<8;k++){
            const int32 m=Nodes[n].Next[k];if(m<0||Nodes[m].Room!=Hall||F[Local[m]]>=F[Local[n]])continue;
            const double c=F[Local[m]]*4.+Price(n,m,k);if(c<Best){Best=c;To=m;}
        }
        if(To<0)return;
        Line.Add(n=To);
    }
}
// Through several rooms: the best pair of doors, and the ready-made ways between them.
bool UWalkMap::Relay(int32 A,int32 B,TArray<int32>& Line)const{
    const uint8 a=Nodes[A].Room,b=Nodes[B].Room;const int32 N=Doors.Num();int32 p=-1,q=-1;double Best=1e8;
    for(int32 i:DoorsOf[a]){
        const uint16 u=Steps(i,a)[Local[A]];if(u==Never)continue;
        for(int32 j:DoorsOf[b]){const uint16 v=Steps(j,b)[Local[B]];if(v==Never)continue;const double L=(u+v)*4.+Table[i*N+j];if(L<Best){Best=L;p=i;q=j;}}
    }
    if(p<0)return false;
    auto Put=[&](int32 n){if(!Line.Num()||Line.Last()!=n)Line.Add(n);};
    Line.Add(A);Down(A,p,a,Line);
    for(int32 d=p,Guard=0;d!=q&&Guard<N;Guard++){
        const int32 e=Via[d*N+q];if(e==255)return false;
        // Two doors can share both rooms. The nearer side is the one that was measured.
        const FDoor &P=Doors[d],&Q=Doors[e];
        const bool In=P.A==Q.A||P.A==Q.B,Out=P.B==Q.A||P.B==Q.B;
        const uint8 Hall=In&&Out?(Steps(e,P.A)[Local[P.In]]<=Steps(e,P.B)[Local[P.Out]]?P.A:P.B):In?P.A:P.B;
        Put(Side(d,Hall));Down(Side(d,Hall),e,Hall,Line);d=e;
    }
    Put(Side(q,b));
    TArray<int32> Tail;Down(B,q,b,Tail);
    for(int32 i=Tail.Num()-1;i>=0;i--)Put(Tail[i]);
    Put(B);return true;
}
bool UWalkMap::Route(const FVector& From,const FVector& To,double Girth,TArray<FVector>& Way)const{
    Way.Reset();
    const int32 A=Stand(From,Girth),B=At(To,Girth,A);if(A<0||B<0||To.Z-Nodes[B].At.Z>210)return false;       // the floor under it does not help
    if(Straight(From,Spot(B),Girth,true)){Way.Add(Spot(B));return true;}
    TArray<int32> Line;Line.Reserve(256);bool Found=false;
    if(Girth<=40&&Part==Done&&Doors.Num()&&Nodes[A].Room!=255&&Nodes[B].Room!=255){
        Found=Nodes[A].Room==Nodes[B].Room?Search(A,B,Girth,Nodes[A].Room,Line):Relay(A,B,Line);
        if(!Found)Line.Reset();
    }
    if(!Found&&!Search(A,B,Girth,-1,Line))return false;
    // Keep only the turns.
    const int32 Last=Line.Num()-1;int32 i=0;
    if(FVector::Dist2D(From,Spot(A))>Cell*.6||FMath::Abs(From.Z-Spot(A).Z)>60)Way.Add(Spot(A));
    while(i<Last){
        int32 Good=i+1,Bad=-1;
        for(int32 Leap=2;;Leap*=2){const int32 j=FMath::Min(Last,i+Leap);if(j<=Good)break;if(Straight(Spot(Line[i]),Spot(Line[j]),Girth,true)){Good=j;if(j==Last)break;}else{Bad=j;break;}}
        while(Bad>=0&&Bad-Good>1){const int32 j=(Good+Bad)/2;if(Straight(Spot(Line[i]),Spot(Line[j]),Girth,true))Good=j;else Bad=j;}
        i=Good;Way.Add(Spot(Line[i]));
    }
    return true;
}
bool UWalkMap::Stroll(const FVector& Home,double Reach,double Girth,FRandomStream& Dice,FVector& Out)const{
    for(int i=0;i<14;i++){
        const double A=Dice.FRandRange(0.f,2*PI),R=Reach*FMath::Sqrt(Dice.FRandRange(.06f,1.f));
        const int32 n=At(Home+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,20),Girth);
        if(n<0||FMath::Abs(Nodes[n].At.Z-Home.Z)>260)continue;
        if(Far(Home,Spot(n))>Reach*1.8)continue;
        Out=Spot(n);return true;
    }
    return false;
}
double UWalkMap::Far(const FVector& A,const FVector& B,FVector* Door)const{
    const double Plain=FVector::Dist(A,B);
    if(Door)*Door=A;
    if(Part!=Done||!Doors.Num())return Plain;
    const auto *a=Site::RoomAt(A),*b=Site::RoomAt(B);if(!a||!b||a==b)return Plain;
    const int32 N=Doors.Num();double Best=1e9;
    for(int32 p:DoorsOf[int32(a-Site::Rooms)]){
        const double Out=FVector::Dist(A,Doors[p].At+FVector(0,0,100));
        for(int32 q:DoorsOf[int32(b-Site::Rooms)]){
            const double L=Out+Table[p*N+q]+FVector::Dist(Doors[q].At+FVector(0,0,100),B);
            if(L<Best){Best=L;if(Door)*Door=Doors[q].At+FVector(0,0,120);}
        }
    }
    return FMath::Max(Best,Plain);
}
bool UWalkMap::Spare()const{
    if(Beat!=GFrameCounter){Beat=GFrameCounter;Asked=0;}
    return Asked++<4;
}
static double Length(const FVector& Feet,const TArray<FVector>& Way,int32 From){
    double L=0;FVector P=Feet;for(int32 i=From;i<Way.Num();i++){L+=FVector::Dist2D(P,Way[i]);P=Way[i];}return L;
}
// Do the two ways leave each other within the next few steps?
bool FTrail::Parts(const FVector& Feet,const TArray<FVector>& Other) const{
    auto Along=[&Feet](const TArray<FVector>& W,int32 From,double Reach){
        FVector P=Feet;for(int32 i=From;i<W.Num();i++){const double L=FVector::Dist(P,W[i]);if(L>=Reach)return FMath::Lerp(P,W[i],Reach/L);Reach-=L;P=W[i];}return P;
    };
    for(double Reach:{260.,620.})if(FVector::Dist(Along(Way,Next,Reach),Along(Other,0,Reach))>Reach*.8)return true;
    return false;
}
FVector FTrail::Steer(const UWalkMap& Map,const FVector& Feet,const FVector& To,double Girth,float D){
    Clock-=D;
    const double Left=FVector::Dist2D(Feet,To);
    if(Left<24&&FMath::Abs(Feet.Z-To.Z)<130){Way.Reset();Next=0;Goal=To;Held=0;Beyond=0;return FVector::ZeroVector;}
    // Pushed against something for a while: think again.
    Held=FVector::Dist2D(Feet,Last)<22*D?Held+D:0;Last=Feet;
    const bool Moved=FVector::Dist(Goal,To)>FMath::Clamp(Left*.16,30.,320.),Over=Next>=Way.Num();
    if(Moved){Best=1e9;Slow=0;}
    if((Moved||Over||Held>.7f)&&Clock<=0&&Map.Spare()){
        const bool Free=Held<=.7f;TArray<FVector> Fresh;
        const bool None=!Map.Route(Feet,To,Girth,Fresh);
        // Two ways of nearly the same length: it stays on the one it has taken. Otherwise it would turn round with every step of whoever it is after.
        const double After=Over?0:Map.Far(Way.Last(),To);
        if(!None&&Free&&!Over&&!Lost&&Parts(Feet,Fresh)&&Length(Feet,Fresh,0)>.88*(Length(Feet,Way,Next)+After)-60){Goal=To;Beyond=After;Clock=.75f;}
        else{Lost=None;Beyond=0;Way=MoveTemp(Fresh);Next=0;Goal=To;Held=0;Clock=Lost?1.6f:Left>1800?.75f:.34f;}
    }
    // A corner is cut only where the next leg is open from here already.
    while(Next<Way.Num()&&FMath::Abs(Feet.Z-Way[Next].Z)<110){
        const double Off=FVector::Dist2D(Feet,Way[Next]);const bool End=Next+1>=Way.Num();
        if(Off<(End?20:12)||(!End&&Off<60&&Map.Straight(Feet,Way[Next+1],Girth,true)))Next++;else break;
    }
    // Moving is not the same as getting there. Seven seconds without coming any closer means there is no way for this body.
    // An old way that is still good for a new goal ends somewhere before it. What comes after counts as well, or the new way looks like a step back and everything beyond is given up.
    double Rest=Next<Way.Num()?FVector::Dist2D(Feet,Way[Next])+Beyond:FMath::Max(Left,Beyond);
    for(int32 i=Next+1;i<Way.Num();i++)Rest+=FVector::Dist2D(Way[i-1],Way[i]);
    if(Rest<Best-24){Best=Rest;Slow=0;}else if((Slow+=D)>7){Slow=0;Best=1e9;Lost=true;}
    // The last corner is behind it. Where the goal itself stands behind a desk, this is as near as it gets.
    if(Next>=Way.Num())return Left<60||Map.Straight(Feet,To,Girth)?(To-Feet).GetSafeNormal2D():FVector::ZeroVector;
    return (Way[Next]-Feet).GetSafeNormal2D();
}
FVector TakeStep(const UWorld* World,const AActor* Self,const FVector& Feet,FVector Step,double Girth,double High){
    const FCollisionObjectQueryParams Still(ECC_WorldStatic);
    const FCollisionQueryParams Query(NAME_None,false,Self);
    // The knees are where a body meets a wall. Everything lower is a step.
    const FCollisionShape Body=FCollisionShape::MakeCapsule(Girth,FMath::Max(Girth+1,(High-Knee)*.5));
    const FVector Up(0,0,Knee+4+FMath::Max(Girth+1,(High-Knee)*.5));
    FVector P=Feet;Step.Z=0;
    for(int i=0;i<3&&Step.SizeSquared()>.01;i++){
        FHitResult Wall;
        if(!World->SweepSingleByObjectType(Wall,P+Up,P+Step+Up,FQuat::Identity,Still,Body,Query)){P+=Step;break;}
        FVector N=Wall.Normal;N.Z=0;N=N.GetSafeNormal();
        if(Wall.bStartPenetrating){P+=N*FMath::Min(6.,Wall.PenetrationDepth+.5)+FVector::VectorPlaneProject(Step,N);break;}
        const double T=FMath::Max(0.,Wall.Time-.02);P+=Step*T;Step=FVector::VectorPlaneProject(Step*(1-T),N);
    }
    FHitResult Floor;
    if(!World->LineTraceSingleByObjectType(Floor,P+FVector(0,0,Knee+4),P-FVector(0,0,Knee*1.6),Still,Query)||Floor.bStartPenetrating||Floor.ImpactNormal.Z<.25)return Feet;   // the nose of a step is round
    if(Shelf(Floor)&&Floor.ImpactPoint.Z>Feet.Z+6)return Feet;
    P.Z=Floor.ImpactPoint.Z;
    // Up a step only when the head fits as well: the lowest shelf of a rack is a step too.
    if(P.Z>Feet.Z+6&&World->OverlapAnyTestByObjectType(P+Up,FQuat::Identity,Still,FCollisionShape::MakeCapsule(Girth*.9,FMath::Max(Girth*.9+1,(High-Knee)*.5)),Query))return Feet;
    return P;
}
FVector ShoveStep(UWorld* World,const AActor* Self,const FVector& Feet,FVector Step,double Girth,double High,ARunner** Bumped){
    const FVector Next=TakeStep(World,Self,Feet,Step,Girth,High),Way=(Next-Feet).GetSafeNormal2D();
    for(TActorIterator<ARunner> I(World);I;++I){
        if(!I->Active||I->Towed||I->ReelTime>0)continue;
        const auto* Body=I->GetCapsuleComponent();const double r=Body->GetScaledCapsuleRadius(),Half=Body->GetScaledCapsuleHalfHeight(),Need=Girth+r+1.5;
        const FVector From=I->GetActorLocation()-FVector(0,0,Half);
        if(From.Z>Next.Z+High||From.Z+Half*2<Next.Z||FVector::Dist2D(From,Next)>=Need)continue;
        if(Bumped)*Bumped=*I;
        // Away from it and a little to the side, so that they come past it instead of being ploughed along.
        FVector Off=From-Next;Off.Z=0;const double L=Off.Size();Off=L>1?Off/L:FVector(-Way.Y,Way.X,0);
        const FVector Side=FVector(-Way.Y,Way.X,0)*((Off.X*-Way.Y+Off.Y*Way.X)<0?-1.:1.);
        FVector Best=From;double Room=FVector::Dist2D(From,Next);
        for(const FVector& Dir:{(Off+Side*.7).GetSafeNormal2D(),Off,Side,-Side}){
            if(Dir.IsNearlyZero())continue;
            FVector P=From;for(int32 k=0;k<14&&FVector::Dist2D(P,Next)<Need;k++){const FVector To=TakeStep(World,*I,P,Dir*8,r-4,Half*2);if(FVector::Dist2D(To,P)<.5)break;P=To;}
            const double Far=FVector::Dist2D(P,Next);if(Far>Room+.5){Room=Far;Best=P;}
            if(Room>=Need-1)break;
        }
        if(Room>L+.5)I->SetActorLocation(FVector(Best.X,Best.Y,FMath::Max(Best.Z+2.2,From.Z)+Half),false,nullptr,ETeleportType::TeleportPhysics);
        // No room left behind them: it stays where it is, unless they already stood closer than this before.
        if(Room<Need-4&&Room<FVector::Dist2D(From,Feet)-.5)return Feet;
    }
    return Next;
}

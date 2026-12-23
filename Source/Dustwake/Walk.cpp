#include "Walk.h"
#include "Site.h"
#include "Components/PrimitiveComponent.h"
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
constexpr double Tall=196,Knee=38,Wide=39,Rung=72;   // a person, what they step over, and the most the floor may rise between two places when there is a tread half way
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
                    for(int32 a=0;a<N;a++){const float d=Table[a*N+k];if(d<1e8f)for(int32 b=0;b<N;b++)Table[a*N+b]=FMath::Min(Table[a*N+b],d+Table[k*N+b]);}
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
            auto Fits=[&]{return !World->OverlapAnyTestByObjectType(Stand+FVector(0,0,(Tall+Knee)*.5),FQuat::Identity,Still,FCollisionShape::MakeCapsule(Wide,(Tall-Knee)*.5),Query);};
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
                for(int32 r=0;r<UE_ARRAY_COUNT(Site::Rooms)&&Site::Hospital;r++)
                    if(Site::Rooms[r].Holds(FVector(X,Y,F+5))&&(N.Room==255||Site::Rooms[r].Volume()<Site::Rooms[N.Room].Volume()))N.Room=r;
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
            if(FVector::Dist2D(A,B)>Cell+2&&GetWorld()->SweepTestByObjectType(A+FVector(0,0,(Tall+Knee)*.5),B+FVector(0,0,(Tall+Knee)*.5),FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),
                FCollisionShape::MakeCapsule(Wide-3,(Tall-Knee)*.5-3),FCollisionQueryParams(NAME_None,false)))continue;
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
    const int Side=FMath::RoundToInt(Cell/4),Corner=FMath::RoundToInt(Cell*1.4142/4);
    for(int32 i=0;i<Nodes.Num();i++)if(Nodes[i].Main){bool Edge=false;for(int k=0;k<4;k++)Edge|=Nodes[i].Next[k]<0;if(Edge){D[i]=Side;Rings[Side].Add(i);}}
    for(int r=0;r<Rings.Num();r++)for(int32 q=0;q<Rings[r].Num();q++){
        const int32 n=Rings[r][q];if(D[n]!=r)continue;
        for(int k=0;k<8;k++){const int32 m=Nodes[n].Next[k];const int d=r+(k<4?Side:Corner);if(m>=0&&d<D[m]&&d<Rings.Num()){D[m]=d;Rings[d].Add(m);}}
    }
    for(int32 i=0;i<Nodes.Num();i++)Nodes[i].Free=D[i];
}
void UWalkMap::FindDoors(){
    Doors.Reset();DoorsOf.Reset();
    if(!Site::Hospital)return;
    struct FEdge{FVector At;int32 Key;bool Used;};
    TArray<FEdge> Edges;
    for(const FNode& N:Nodes)if(N.Main&&N.Room!=255)for(int k=0;k<4;k++){
        const int32 m=N.Next[k];if(m<0||Nodes[m].Room==255||Nodes[m].Room<=N.Room)continue;
        Edges.Add({(FVector(N.At)+FVector(Nodes[m].At))*.5,N.Room*256+Nodes[m].Room,false});
    }
    Edges.Sort([](const FEdge& A,const FEdge& B){return A.Key<B.Key;});
    for(int32 s=0;s<Edges.Num();s++){
        if(Edges[s].Used)continue;
        TArray<int32> Same;Same.Add(s);Edges[s].Used=true;FVector Mid=Edges[s].At;
        for(int32 q=0;q<Same.Num();q++)for(int32 e=s+1;e<Edges.Num()&&Edges[e].Key==Edges[s].Key;e++)
            if(!Edges[e].Used&&FVector::DistSquared(Edges[e].At,Edges[Same[q]].At)<9100){Edges[e].Used=true;Same.Add(e);Mid+=Edges[e].At;}
        Mid/=Same.Num();
        int32 Best=s;for(int32 e:Same)if(FVector::DistSquared(Edges[e].At,Mid)<FVector::DistSquared(Edges[Best].At,Mid))Best=e;
        Doors.Add({Edges[Best].At,uint8(Edges[s].Key>>8),uint8(Edges[s].Key&255)});
    }
    DoorsOf.SetNum(UE_ARRAY_COUNT(Site::Rooms));
    for(int32 i=0;i<Doors.Num();i++){DoorsOf[Doors[i].A].Add(i);DoorsOf[Doors[i].B].Add(i);}
    Table.Init(1e9f,Doors.Num()*Doors.Num());
    for(int32 i=0;i<Doors.Num();i++)Table[i*Doors.Num()+i]=0;
}
// Steps from one door to every other door of the two rooms it joins.
void UWalkMap::Measure(int32 i){
    const FDoor& Door=Doors[i];const int32 N=Doors.Num();
    for(const uint8 Hall:{Door.A,Door.B}){
        const int32 From=At(Door.At);if(From<0)continue;
        if(Cost.Num()!=Nodes.Num()){Cost.SetNum(Nodes.Num());Came.SetNum(Nodes.Num());Seen.Init(0,Nodes.Num());Round=0;}
        Round++;Open.Reset();Cost[From]=0;Seen[From]=Round;Open.HeapPush({0,From});
        while(Open.Num()){
            FOpen Top;Open.HeapPop(Top,EAllowShrinking::No);
            if(Top.F>Cost[Top.N])continue;
            for(int k=0;k<8;k++){
                const int32 m=Nodes[Top.N].Next[k];if(m<0||Nodes[m].Room!=Hall)continue;
                const float c=Top.F+float(k<4?Cell:Cell*1.4142);
                if(Seen[m]==Round&&Cost[m]<=c)continue;
                Seen[m]=Round;Cost[m]=c;Open.HeapPush({c,m});
            }
        }
        for(int32 j:DoorsOf[Hall]){
            if(j==i)continue;
            float Best=1e9f;const int32 g=Grid(Doors[j].At);
            for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
                const int32 c=g+dy*W+dx;if(c<0||c>=W*H)continue;
                for(int32 m=Head[c];m<Head[c]+Count[c];m++)if(Seen[m]==Round&&FMath::Abs(Nodes[m].At.Z-Doors[j].At.Z)<120)Best=FMath::Min(Best,Cost[m]);
            }
            Table[i*N+j]=FMath::Min(Table[i*N+j],Best);Table[j*N+i]=FMath::Min(Table[j*N+i],Best);
        }
    }
}
int32 UWalkMap::At(const FVector& Feet,double Girth)const{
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
                if(!N.Main||dz>70||dz<-420||(Girth>40&&Gap(n)<Girth))continue;
                const double s=FMath::Sqrt(FMath::Square(N.At.X-Feet.X)+FMath::Square(N.At.Y-Feet.Y))+FMath::Abs(dz)*1.2;
                if(s<Score){Score=s;Best=n;}
            }
        }
    }
    return Best;
}
// The neighbour in a direction. A corner may be cut over either of its sides.
int32 UWalkMap::Step(int32 n,int32 dx,int32 dy)const{
    auto Side=[](int a,int b){return a==1?0:a==-1?2:b==1?1:3;};
    if(!dx||!dy)return Nodes[n].Next[Side(dx,dy)];
    const int a=Side(dx,0),b=Side(0,dy);int32 m=Nodes[n].Next[a];
    if(m>=0&&(m=Nodes[m].Next[b])>=0)return m;
    m=Nodes[n].Next[b];return m>=0?Nodes[m].Next[a]:-1;
}
bool UWalkMap::Straight(const FVector& From,const FVector& To,double Girth)const{
    int32 n=At(From);if(n<0)return false;
    const FVector A=Spot(n);int32 x=FMath::FloorToInt32((A.X-X0)/Cell),y=FMath::FloorToInt32((A.Y-Y0)/Cell);
    const double L=FVector::Dist2D(From,To);const int Steps=FMath::CeilToInt32(L/(Cell*.45));
    const FVector S=FVector::Dist2D(From,A)<Cell?From:A;
    for(int i=1;i<=Steps;i++){
        const FVector P=FMath::Lerp(S,To,double(i)/Steps);
        const int32 u=FMath::FloorToInt32((P.X-X0)/Cell),v=FMath::FloorToInt32((P.Y-Y0)/Cell);
        if(u==x&&v==y)continue;
        const int32 m=Step(n,FMath::Clamp(u-x,-1,1),FMath::Clamp(v-y,-1,1));
        if(m<0||(Gap(m)<Girth&&Gap(m)<=Gap(n)))return false;
        n=m;x+=FMath::Clamp(u-x,-1,1);y+=FMath::Clamp(v-y,-1,1);
    }
    return FMath::Abs(Nodes[n].At.Z-To.Z)<130&&FVector::Dist2D(Spot(n),To)<Cell*2;
}
bool UWalkMap::Route(const FVector& From,const FVector& To,double Girth,TArray<FVector>& Way)const{
    Way.Reset();
    const int32 A=At(From,Girth),B=At(To,Girth);if(A<0||B<0)return false;
    if(Straight(From,Spot(B),Girth)){Way.Add(Spot(B));return true;}
    if(Cost.Num()!=Nodes.Num()){Cost.SetNum(Nodes.Num());Came.SetNum(Nodes.Num());Seen.Init(0,Nodes.Num());Round=0;}
    const FVector3f End=Nodes[B].At;
    Round++;Open.Reset();Cost[A]=0;Came[A]=-1;Seen[A]=Round;Open.HeapPush({float((End-Nodes[A].At).Size()),A});
    bool Found=false;
    while(Open.Num()){
        FOpen Top;Open.HeapPop(Top,EAllowShrinking::No);
        const int32 n=Top.N;if(n==B){Found=true;break;}
        const float Guess=(End-Nodes[n].At).Size();
        if(Top.F>Cost[n]+Guess+.5f)continue;
        for(int k=0;k<8;k++){
            const int32 m=Nodes[n].Next[k];if(m<0)continue;
            const double Free=Gap(m);if(Free<Girth&&Free<=Gap(n))continue;
            // Walls and corners cost a little, so people walk down the middle of a corridor.
            const float c=Cost[n]+float((k<4?Cell:Cell*1.4142)*(Free<40?1.45:Free<90?1.12:1.)+FMath::Abs(Nodes[m].At.Z-Nodes[n].At.Z)*.6);
            if(Seen[m]==Round&&Cost[m]<=c)continue;
            Seen[m]=Round;Cost[m]=c;Came[m]=n;Open.HeapPush({c+(End-Nodes[m].At).Size(),m});
        }
    }
    if(!Found)return false;
    TArray<int32> Back;for(int32 n=B;n>=0;n=Came[n])Back.Add(n);
    // Keep only the turns.
    int32 i=Back.Num()-1;
    while(i>0){
        int32 Good=i-1,Bad=-1;
        for(int32 Leap=2;;Leap*=2){const int32 j=FMath::Max(0,i-Leap);if(j>=Good)break;if(Straight(Spot(Back[i]),Spot(Back[j]),Girth)){Good=j;if(!j)break;}else{Bad=j;break;}}
        while(Bad>=0&&Good-Bad>1){const int32 j=(Good+Bad)/2;if(Straight(Spot(Back[i]),Spot(Back[j]),Girth))Good=j;else Bad=j;}
        i=Good;Way.Add(Spot(Back[i]));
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
FVector FTrail::Steer(const UWalkMap& Map,const FVector& Feet,const FVector& To,double Girth,float D){
    Clock-=D;
    const double Left=FVector::Dist2D(Feet,To);
    if(Left<24&&FMath::Abs(Feet.Z-To.Z)<130){Way.Reset();Next=0;Goal=To;Held=0;return FVector::ZeroVector;}
    // Pushed against something for a while: think again.
    Held=FVector::Dist2D(Feet,Last)<22*D?Held+D:0;Last=Feet;
    const bool Moved=FVector::Dist(Goal,To)>FMath::Clamp(Left*.16,30.,320.),Over=Next>=Way.Num();
    if(Moved){Best=1e9;Slow=0;}
    if((Moved||Over||Held>.7f)&&Clock<=0&&Map.Spare()){
        Lost=!Map.Route(Feet,To,Girth,Way);Next=0;Goal=To;Held=0;
        Clock=Lost?1.6f:Left>1800?.75f:.34f;
    }
    while(Next<Way.Num()&&FVector::Dist2D(Feet,Way[Next])<(Next+1<Way.Num()?38:20)&&FMath::Abs(Feet.Z-Way[Next].Z)<110)Next++;
    // Moving is not the same as getting there. Seven seconds without coming any closer means there is no way for this body.
    double Rest=Next<Way.Num()?FVector::Dist2D(Feet,Way[Next]):Left;
    for(int32 i=Next+1;i<Way.Num();i++)Rest+=FVector::Dist2D(Way[i-1],Way[i]);
    if(Rest<Best-24){Best=Rest;Slow=0;}else if((Slow+=D)>7){Slow=0;Best=1e9;Lost=true;}
    // The last corner is behind it: nothing is in the way any more.
    if(Next>=Way.Num())return Left<140||Map.Straight(Feet,To,Girth)?(To-Feet).GetSafeNormal2D():FVector::ZeroVector;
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

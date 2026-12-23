// Computer couriers that got caught in the building: the ledge above the sorting hall, the open door leaf in the lift lobby, and routes in general.
#include "stage.h"
#include "Raid.h"
#include "Mind.h"
using namespace Stage;
static const FCollisionObjectQueryParams Still(ECC_WorldStatic);
static double Floor(Raid& R,double X,double Y,double Z){       // a ray can fall through the seam between two floors, a foot cannot
    for(int i=0;i<5;i++){FHitResult H;const double x=X+(i==1?4:i==2?-4:0),y=Y+(i==3?4:i==4?-4:0);if(R.W->LineTraceSingleByObjectType(H,FVector(x,y,Z+45),FVector(x,y,Z-90),Still,FCollisionQueryParams())&&!H.bStartPenetrating)return H.ImpactPoint.Z;}
    return -1e9;
}
// Every straight piece of a route has to be open for a body, not only for the squares it runs over.
TEST(stuck_routes_are_open_for_a_body){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));R.Run(.1);auto* Map=UWalkMap::Of(R.Mode);Map->Finish();
    FRandomStream Dice(5);int Legs=0,Bad=0,Brush=0,Asked=0,Lost=0;double Sum=0;std::string Where;
    const auto From=std::chrono::steady_clock::now();std::vector<TArray<FVector>> All;
    for(int i=0;i<400;i++){
        int a,b;do a=Dice.RandRange(0,Map->Num()-1);while(!Map->Look(a).Main);do b=Dice.RandRange(0,Map->Num()-1);while(!Map->Look(b).Main);
        TArray<FVector> Way;Asked++;if(!Map->Route(Map->Spot(a),Map->Spot(b),34,Way)){Lost++;continue;}
        TArray<FVector> Full;Full.Add(Map->Spot(a));for(const auto& P:Way)Full.Add(P);All.push_back(Full);
    }
    Sum=std::chrono::duration<double>(std::chrono::steady_clock::now()-From).count();
    for(const auto& Way:All)for(int k=1;k<Way.Num();k++){
        const FVector A=Way[k-1],B=Way[k];const double L=FVector::Dist2D(A,B);if(L<75)continue;
        Legs++;double Z=A.Z;FVector Was=A;bool Good=true;std::string Why;
        for(double d=25;d<L+24&&Good;d+=25){
            const FVector P=FMath::Lerp(A,B,std::min(1.,d/L));const double F=Floor(R,P.X,P.Y,Z);if(F<-1e8){Good=false;Why=Text("no floor at %.0f %.0f",P.X,P.Y);break;}
            const FVector Now(P.X,P.Y,F);FHitResult H;
            Good=!R.W->SweepSingleByObjectType(H,Was+FVector(0,0,120),Now+FVector(0,0,120),FQuat::Identity,Still,FCollisionShape::MakeCapsule(24,74),FCollisionQueryParams());
            // Something thin at the edge of the shoulder is slid along. In front of the chest it is in the way.
            if(!Good&&!R.W->SweepSingleByObjectType(H,Was+FVector(0,0,120),Now+FVector(0,0,120),FQuat::Identity,Still,FCollisionShape::MakeCapsule(16,74),FCollisionQueryParams())){Brush++;Good=true;}
            if(!Good)Why=Text("%s at %.0f %.0f %.0f, step %.0f, inside %d",H.GetComponent()?TCHAR_TO_UTF8(*H.GetComponent()->GetName()):"?",H.ImpactPoint.X,H.ImpactPoint.Y,H.ImpactPoint.Z,F-Z,H.bStartPenetrating);
            Was=Now;Z=F;
        }
        if(!Good){Bad++;if(Bad<26)Where+=Text("      leg %.0f %.0f %.0f to %.0f %.0f %.0f %s\n",A.X,A.Y,A.Z,B.X,B.Y,B.Z,Why.c_str());}
    }
    std::printf("%s",Where.c_str());
    Note=Text("%d routes, %d without a way, %d legs, %d not open, %d brush past something, %.2f ms a route",Asked,Lost,Legs,Bad,Brush,1000*Sum/Asked);
    EXPECT(Lost==0);EXPECT(Bad*1000<=Legs*2);EXPECT(Brush<Legs/50);     // two in a thousand catch on something thin, and a courier steps around that by itself
}
// Puts one computer courier somewhere and sends it somewhere else. Seconds until it is there, or a very large number.
static double Walks(const FVector& Feet,const FVector& To,double Limit,std::string* Tale=nullptr){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));R.Run(.1);UWalkMap::Of(R.Mode)->Finish();FMath::RandInit(3);
    for(auto* G:R.Find<ASentry>())G->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();
    R.Join(true);R.Man(0)->Enter(0,0,0,1,0,false);R.Man(0)->Maximum=R.Man(0)->Hp=2000000000;
    auto* M=ACourierMind::Send(R.W,3,0);if(!M)return 1e9;auto* B=Cast<ARunner>(M->GetPawn());
    R.Mode->Plans[2].Patience=99999;R.Mode->Plans[2].Temper=.95f;
    B->SetActorLocation(Feet+FVector(0,0,95));R.Man(0)->SetActorLocation(FVector(-8090,-2870,580));      // the person sits in a locked cell
    R.W->Time_+=400;                                        // the quiet first minutes are over
    for(double t=0;t<Limit;t+=.1){
        // Shots over there: a crew that likes trouble goes and looks. This is the plainest way to give it one goal.
        R.Mode->Plans[2].Hunt=To;R.Mode->Plans[2].Trail=20;R.Run(.1,.05);
        const FVector F=B->GetActorLocation()-FVector(0,0,94);
        if(Tale&&int(t*10)%10==0)*Tale+=Text(" %.0f,%.0f,%.0f(%d>%.0f,%.0f,%.0f w%d %.0f,%.0f)",F.X,F.Y,F.Z,int(M->Job),M->Goal.X,M->Goal.Y,M->Goal.Z,M->Trail.Way.Num()-M->Trail.Next,M->Trail.Next<M->Trail.Way.Num()?M->Trail.Way[M->Trail.Next].X:0,M->Trail.Next<M->Trail.Way.Num()?M->Trail.Way[M->Trail.Next].Y:0);
        if(FVector::Dist2D(F,To)<720&&std::fabs(F.Z-To.Z)<140)return t;
    }
    return 1e9;
}
TEST(stuck_on_the_ledge_above_the_sorting_hall){
    double Worst=0;std::string Tale;
    for(double Y:{2200.,2300.,2440.}){std::string T;const double t=Walks(FVector(-131,Y,470),FVector(1500,0,4),40,&T);if(t>100)Tale+=T+"\n";Worst=std::max(Worst,t);}
    std::printf("%s",Tale.c_str());Note=Text("down and away after %.0f s at most",Worst);EXPECT(Worst<30);
}
TEST(stuck_behind_the_open_door){
    std::string A,B;const double In=Walks(FVector(-1400,1690,4),FVector(-900,2700,4),40,&A),Out=Walks(FVector(-980,1720,4),FVector(-2300,1500,4),40,&B);
    if(In>100)std::printf("in %s\n",A.c_str());if(Out>100)std::printf("out %s\n",B.c_str());
    Note=Text("%.0f s in, %.0f s out",In,Out);EXPECT(In<30);EXPECT(Out<30);
}
// Two school chairs in the waiting room stand just as far apart as a body is wide.
TEST(stuck_between_two_chairs){
    std::string A;const double Out=Walks(FVector(-7349,-1919,4),FVector(-6000,-2760,4),40,&A);if(Out>100)std::printf("%s\n",A.c_str());
    Note=Text("%.0f s until it is in the next ward",Out);EXPECT(Out<12);
}

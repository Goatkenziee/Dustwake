// Computer couriers that got caught in the building: the ledge above the sorting hall, the open door leaf in the lift lobby, and routes in general.
#include "stage.h"
#include "Raid.h"
#define private public
#include "Mind.h"
#include "Walk.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#undef private
using namespace Stage;
static const FCollisionObjectQueryParams Still(ECC_WorldStatic);
static double Floor(Raid& R,double X,double Y,double Z){       // a ray can fall through the seam between two floors, a foot cannot
    for(int i=0;i<5;i++){FHitResult H;const double x=X+(i==1?4:i==2?-4:0),y=Y+(i==3?4:i==4?-4:0);if(R.W->LineTraceSingleByObjectType(H,FVector(x,y,Z+45),FVector(x,y,Z-90),Still,FCollisionQueryParams())&&!H.bStartPenetrating)return H.ImpactPoint.Z;}
    return -1e9;
}
// Every straight piece of a route has to be open for a body, not only for the squares it runs over.
TEST(stuck_routes_are_open_for_a_body){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));R.Run(.1);auto* Map=UWalkMap::Of(R.Mode);Stage::Paths(Map);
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
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));R.Run(.1);Stage::Paths(UWalkMap::Of(R.Mode));FMath::RandInit(3);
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
// Whoever squeezes out of a gap does not do it into somebody who already stands there. In a raid one courier stood on the head of another one for thirteen seconds.
TEST(stuck_and_a_friend_stands_in_the_way){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));R.Run(.1);Stage::Paths(UWalkMap::Of(R.Mode));FMath::RandInit(3);for(auto* G:R.Find<ASentry>())G->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();
    Observer(R);auto *M=ACourierMind::Send(R.W,3,0),*N=ACourierMind::Send(R.W,3,1);EXPECT(M&&N);if(!M||!N)return;auto *B=Cast<ARunner>(M->GetPawn()),*C=Cast<ARunner>(N->GetPawn());R.Run(1);N->SetActorTickEnabled(false);
    int High=0;double Top=0,Near=1e9,Frozen=0;
    for(int k=0;k<16;k++){
        const FVector At(-6300,0,96),Side=FRotator(0,k*45.f,0).Vector()*(k<8?90.:130.);
        B->GetCharacterMovement()->SetMovementMode(MOVE_Walking);B->SetActorLocation(At);C->SetActorLocation(At+Side);B->GetCharacterMovement()->Velocity=C->GetCharacterMovement()->Velocity=FVector::ZeroVector;M->Stuck=M->Pinned=0;M->Trail.Forget();R.Run(.2);
        for(int i=0;i<60&&(i<3||!B->GetCharacterMovement()->IsMovingOnGround());i++){B->StopJumping();R.Run(.05-1e-4,.05);}      // the game itself only begins with both feet on the floor
        M->Gap=C->GetActorLocation();M->Thin=2.2f;B->GetCharacterMovement()->SetMovementMode(MOVE_None);double Up=0,Still=0;
        for(double t=0;t<4;t+=.05){const FVector Was=B->GetActorLocation();const bool Thin=M->Thin>0;R.Run(.05-1e-4,.05);Still=Thin&&FVector::Dist(Was,B->GetActorLocation())<.5?Still+.05:0;Frozen=std::max(Frozen,Still);
            const double Feet=B->GetActorLocation().Z-B->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();if(Feet>150||(B->GetCharacterMovement()->MovementMode==MOVE_Walking&&FVector::Dist2D(B->GetActorLocation(),C->GetActorLocation())<80))Up=std::max(Up,Feet);      // a hop is not standing and no higher than 113, and on a table one may stand
            if(M->Thin>0)Near=std::min(Near,FVector::Dist2D(B->GetActorLocation(),C->GetActorLocation()));}
        if(Up>60){FHitResult H;const FVector A=B->GetActorLocation();R.W->LineTraceSingleByChannel(H,A,A-FVector(0,0,300),ECC_Pawn,FCollisionQueryParams(NAME_None,false,B));const auto* On=Cast<UStaticMeshComponent>(H.GetComponent());std::printf("try %d: at %.0f %.0f %.0f, mate at %.0f %.0f %.0f, on %s %s\n",k,A.X,A.Y,A.Z-94,C->GetActorLocation().X,C->GetActorLocation().Y,C->GetActorLocation().Z-94,H.GetActor()?Bench::Narrow(*H.GetActor()->GetClass()->GetName()).c_str():"-",On&&On->GetStaticMesh()?Bench::Narrow(*On->GetStaticMesh()->GetName()).c_str():"-");}
        High+=Up>60;Top=std::max(Top,Up);
    }
    Note=Text("%d of 16 end up on the other one, %.0f cm above the floor at most, hops left out, never closer than %.0f cm while they squeeze, %.1f s without legs and without getting anywhere",High,Top,Near,Frozen);EXPECT(High==0);EXPECT(Near>60);EXPECT(Frozen<.3);
}
// A step, a sill or a table top is no part of the map: no route begins there. One courier stood on the steps of the operating theatre for nineteen minutes, because the clock for being stuck only ran for somebody with a route.
TEST(stuck_on_a_step_no_route_begins_at){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));R.Run(.1);auto* Map=UWalkMap::Of(R.Mode);Stage::Paths(Map);FMath::RandInit(5);for(auto* G:R.Find<ASentry>())G->Destroy();
    Observer(R);auto* M=ACourierMind::Send(R.W,3,0);EXPECT(M);if(!M)return;auto* B=Cast<ARunner>(M->GetPawn());R.Run(1);double Worst=0;int Left=0,Off=0;
    const FVector Spots[]={FVector(-4626,1178,402),FVector(-4626,1178,402)+FVector(0,-30,0),FVector(-4612,1178,402),FVector(-4640,1170,402),FVector(-4686,1178,302),FVector(-4746,1178,302)};const float Fit=B->Hp;
    for(const auto& P:Spots){
        B->GetCharacterMovement()->SetMovementMode(MOVE_Walking);B->SetActorLocation(P+FVector(0,0,B->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2));B->GetCharacterMovement()->Velocity=FVector::ZeroVector;M->Trail.Forget();M->Adrift=M->Sounding=M->Pinned=M->Stuck=0;R.Run(.1);
        const auto Feet=[&]{return B->GetActorLocation()-FVector(0,0,B->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());};
        if(Map->At(Feet(),34)>=0)continue;
        Off++;double t=0;for(;t<30&&Map->At(Feet(),34)<0;t+=.25)R.Run(.25-1e-4,.05);
        Worst=std::max(Worst,t);Left+=t<30;R.Run(1.5);      // a climb has to be over before the next try
    }
    Note=Text("%d of %d get away from there, after %.1f s at most, and it costs %.0f health",Left,Off,Worst,Fit-B->Hp);EXPECT(Off==6);EXPECT(Left==Off);EXPECT(Worst<7);EXPECT(Fit-B->Hp<1);
}
// Everywhere in the building: whatever a body can stand on and the map does not know, somebody will stand on some day. They have to get away from there by themselves.
TEST(stuck_nowhere_one_can_stand){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));R.Run(.1);auto* Map=UWalkMap::Of(R.Mode);Stage::Paths(Map);const char* Seed=std::getenv("SEED");FRandomStream Dice(Seed?std::atoi(Seed):41);for(auto* G:R.Find<ASentry>())G->Destroy();
    Observer(R);auto* M=ACourierMind::Send(R.W,3,0);EXPECT(M);if(!M)return;auto* B=Cast<ARunner>(M->GetPawn());R.Run(1);const FCollisionQueryParams Q(NAME_None,false,B);
    const auto Feet=[&]{return B->GetActorLocation()-FVector(0,0,B->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());};
    const auto Known=[&](const FVector& P){const int32 n=Map->At(P,34);return n>=0&&P.Z-Map->Spot(n).Z<105;};
    int All=0,Off=0,Away=0,Set=0;double Worst=0,Sum=0,Hurt=0;std::string Bad;
    for(int k=0;k<40000&&Off<60;k++){
        const auto& Room=Site::Rooms[Dice.RandRange(0,UE_ARRAY_COUNT(Site::Rooms)-1)];
        const FVector P(Dice.FRandRange(float(Room.X0),float(Room.X1)),Dice.FRandRange(float(Room.Y0),float(Room.Y1)),Dice.FRandRange(float(Room.Z0)+40,float(Room.Z1)-5));FHitResult H;
        if(!R.W->LineTraceSingleByObjectType(H,P,P-FVector(0,0,700),Still,Q)||H.bStartPenetrating||H.ImpactNormal.Z<.75||!Site::Within(H.ImpactPoint+FVector(0,0,60)))continue;
        const FVector Stand=H.ImpactPoint+FVector(0,0,96);if(R.W->OverlapBlockingTestByChannel(Stand,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(38,94),Q))continue;
        All++;if(Known(H.ImpactPoint))continue;
        B->GetCharacterMovement()->SetMovementMode(MOVE_Walking);B->SetActorLocation(Stand);B->GetCharacterMovement()->Velocity=FVector::ZeroVector;M->Trail.Forget();M->Adrift=M->Sounding=M->Pinned=M->Stuck=M->Thin=M->Loose=0;R.Run(.15);
        if(Known(Feet()))continue;                                         // it slid off by itself
        Off++;const FVector From=Feet();double t=0;for(;t<14&&!Known(Feet());t+=.25)R.Run(.25-1e-4,.05);
        Worst=std::max(Worst,t);Sum+=t;Away+=t<14;if(t>=14){const auto* In=Site::RoomAt(From+FVector(0,0,60));Bad+=Text(" %.0f,%.0f,%.0f in %s",From.X,From.Y,From.Z,In?Bench::Narrow(In->Name).c_str():"-");}
        Set+=t>7;R.Run(1.2);Hurt=std::max(Hurt,double(B->Maximum-B->Hp));B->Hp=B->Maximum;
    }
    if(Bad.size())std::printf("not away from:%s\n",Bad.c_str());
    Note=Text("%d places tried, %d the map does not know, away from %d of them, %.1f s on average, %.1f s at most, %d had to be set down, a jump costs %.0f health at most",All,Off,Away,Off?Sum/Off:0,Worst,Set,Hurt);EXPECT(Off>=30);EXPECT(Away==Off);EXPECT(Hurt<40);
}
// Two school chairs in the waiting room stand just as far apart as a body is wide.
TEST(stuck_between_two_chairs){
    std::string A;const double Out=Walks(FVector(-7349,-1919,4),FVector(-6000,-2760,4),40,&A);if(Out>100)std::printf("%s\n",A.c_str());
    Note=Text("%.0f s until it is in the next ward",Out);EXPECT(Out<12);
}
// The same two chairs, on the way to the warehouse: whoever gets pressed in there has to come out by itself, also when its crew stops every few seconds.
static double Frees(const FVector& Feet,const FVector& To,bool Halting,double Limit,std::string* Tale){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));R.Run(.1);Stage::Paths(UWalkMap::Of(R.Mode));FMath::RandInit(3);
    for(auto* G:R.Find<ASentry>())G->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();
    R.Join(true);R.Man(0)->Enter(0,0,0,1,0,false);R.Man(0)->Maximum=R.Man(0)->Hp=2000000000;
    auto* M=ACourierMind::Send(R.W,3,0);if(!M)return 1e9;auto* B=Cast<ARunner>(M->GetPawn());
    R.Mode->Plans[2].Patience=99999;R.Mode->Plans[2].Temper=.95f;
    B->SetActorLocation(Feet+FVector(0,0,95));R.Man(0)->SetActorLocation(FVector(-8090,-2870,580));
    R.W->Time_+=400;
    for(double t=0;t<Limit;t+=.1){
        R.Mode->Plans[2].Hunt=To;R.Mode->Plans[2].Trail=20;
        if(Halting&&std::fmod(t,2.5)>2.3){M->Pace=0;M->Next=.2f;}         // it waits for somebody for a moment
        R.Run(.1,.05);const FVector F=B->GetActorLocation()-FVector(0,0,94);
        if(Tale&&int(t*10)%10==0)*Tale+=Text(" %.0f,%.0f(p%.1f s%.1f)",F.X,F.Y,M->Pace,M->Stuck);
        if(FVector::Dist2D(F,Feet)>200)return t;
    }
    return 1e9;
}
TEST(stuck_between_two_chairs_with_a_crew_that_halts){
    double Worst=0;std::string Tale;
    for(int Halting=0;Halting<2;Halting++)for(const FVector& A:{FVector(-7349,-1919,3),FVector(-7352,-1912,3)}){std::string T;const double t=Frees(A,FVector(10275,-525,4),Halting!=0,40,&T);Tale+=Text("halting %d, %.1f s:",Halting,t)+T.substr(0,700)+"\n";Worst=std::max(Worst,t);}
    std::printf("%s",Tale.c_str());Note=Text("%.1f s at most",Worst);EXPECT(Worst<9);
}

// Whoever is after somebody has a goal that moves all the time. Two ways of the same length must not make it turn round with every step.
TEST(stuck_between_two_ways_of_the_same_length){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));R.Run(.1);auto* Map=UWalkMap::Of(R.Mode);Stage::Paths(Map);
    FRandomStream Dice(9);int Runs=0,Slow=0,Turns=0;double Most=0,Sum=0;std::string Tale;
    auto Length=[&](const FVector& A,const FVector& B){TArray<FVector> Way;if(!Map->Route(A,B,34,Way))return -1.;double L=0;FVector P=A;for(const auto& Q:Way){L+=FVector::Dist2D(P,Q);P=Q;}return L;};
    for(int i=0;i<60;i++){
        FVector Feet,To;double L=0;
        if(i<3){Feet=i==0?FVector(-249,-2099,480):i==1?FVector(-202,2076,480):FVector(-5043,125,480);To=i==2?FVector(8625,-3625,0):FVector(8300,-2400,0);L=Length(Feet,To);}
        else do{int a,b;do a=Dice.RandRange(0,Map->Num()-1);while(!Map->Look(a).Main);do b=Dice.RandRange(0,Map->Num()-1);while(!Map->Look(b).Main);Feet=Map->Spot(a);To=Map->Spot(b);L=Length(Feet,To);}while(L<2500);
        FTrail Trail;const FVector Start=Feet;FVector Goal=To,Was=FVector::ZeroVector;double Walked=0,T=0;const double Limit=L/400*1.45+5;int Back=0;
        for(int k=0;T<Limit+30;k++,T+=.05){
            GFrameCounter++;                                 // the map gives out only so many routes in one frame
            if(k%20==0)for(int q=0;q<8;q++){const int n=Map->At(To+FVector(Dice.FRandRange(-330.f,330.f),Dice.FRandRange(-330.f,330.f),20),40);if(n>=0&&std::fabs(Map->Spot(n).Z-To.Z)<60){const double On=Length(Goal,Map->Spot(n));if(On>=0&&On<900){Goal=Map->Spot(n);break;}}}
            const FVector Dir=Trail.Steer(*Map,Feet,Goal,34,.05f);if((Dir|Was)<-.6)Back++;if(!Dir.IsNearlyZero())Was=Dir;
            FVector P=Feet+Dir*20;const int n=Map->At(P+FVector(0,0,20),30);if(n>=0)P.Z=Map->Spot(n).Z;Feet=P;Walked+=20*(Dir.Size2D()>.1);
            if(FVector::Dist2D(Feet,Goal)<250&&std::fabs(Feet.Z-Goal.Z)<120)break;
        }
        Runs++;Sum+=Walked/L;Most=std::max(Most,Walked/L);Turns+=Back;if(T>Limit){Slow++;Tale+=Text("      from %.0f %.0f %.0f to %.0f %.0f %.0f: %.0f m on foot, walked %.0f m in %.0f s, turned round %d times, ended at %.0f %.0f %.0f\n",Start.X,Start.Y,Start.Z,To.X,To.Y,To.Z,L/100,Walked/100,T,Back,Feet.X,Feet.Y,Feet.Z);}
    }
    std::printf("%s",Tale.c_str());Note=Text("%d walks, %d far too slow, %.2f times the direct way, %.1f at most, turned round %.1f times a walk",Runs,Slow,Sum/Runs,Most,double(Turns)/Runs);
    EXPECT(Slow==0);EXPECT(Turns<Runs);
}

// Two fights at once, one on each side. A crew that goes after shots makes up its mind and stays with one of them.
TEST(stuck_between_two_fights){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));R.Run(.1);auto* Map=UWalkMap::Of(R.Mode);Stage::Paths(Map);FMath::RandInit(3);
    for(auto* G:R.Find<ASentry>())G->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();
    R.Join(true);R.Man(0)->Enter(0,0,0,1,0,false);R.Man(0)->Maximum=R.Man(0)->Hp=2000000000;
    auto* M=ACourierMind::Send(R.W,3,0);auto* B=Cast<ARunner>(M->GetPawn());R.Mode->Plans[2].Patience=99999;R.Mode->Plans[2].Temper=.95f;
    B->SetActorLocation(FVector(-3600,0,99));R.Man(0)->SetActorLocation(FVector(-8090,-2870,580));R.W->Time_+=400;
    const FVector Fights[2]={FVector(-6300,-60,60),FVector(-900,60,60)},From=B->GetActorLocation();double Least=1e9,Most=0;std::string Tale;
    for(int k=0;k<30;k++){
        M->Hear(Fights[k%2],9000,R.Man(0));R.Run(.4,.05);const FVector A=B->GetActorLocation();if(k%3==0)Tale+=Text(" %.0f,%.0f",A.X,A.Y);
        Most=std::max(Most,FVector::Dist2D(A,From));for(const auto& F:Fights)Least=std::min(Least,FVector::Dist2D(A,F));
    }
    Note=Text("12 s: %.0f m from where it stood, %.0f m short of the nearer fight:%s",Most/100,Least/100,Tale.c_str());EXPECT(Least<900);
    // The one it chose falls silent. After a while the other one is interesting.
    const int Chosen=FVector::Dist2D(B->GetActorLocation(),Fights[0])<FVector::Dist2D(B->GetActorLocation(),Fights[1])?0:1;double Late=99;
    for(int k=0;k<90&&Late>90;k++){M->Hear(Fights[1-Chosen],9000,R.Man(0));R.Run(.4,.05);if(FVector::Dist2D(B->GetActorLocation(),Fights[1-Chosen])<900)Late=k*.4;}
    Note+=Text(", at the other one %.0f s later",Late);EXPECT(Late<34);
}
// Nothing left to do but wait for the first lift: it picks one place near it and walks there.
static void Early(const FVector& From,std::string& Note){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));R.Run(.1);auto* Map=UWalkMap::Of(R.Mode);Stage::Paths(Map);FMath::RandInit(3);
    for(auto* G:R.Find<ASentry>())G->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();
    R.Join(true);R.Man(0)->Enter(0,0,0,1,0,false);R.Man(0)->Maximum=R.Man(0)->Hp=2000000000;
    auto* M=ACourierMind::Send(R.W,3,0);auto* B=Cast<ARunner>(M->GetPawn());R.Mode->Plans[2].Patience=99999;R.Mode->Plans[2].Temper=.3f;
    B->SetActorLocation(From+FVector(0,0,97));R.Man(0)->SetActorLocation(FVector(-8090,-2870,580));R.W->Time_+=200;
    if(auto* C=ARaidState::Of(R.W))C->First=2;
    double Walked=0;FVector Was=B->GetActorLocation();int Goals=0;R.Run(.5,.05);FVector G=M->Goal;const double Whole=Map->Far(From,G);
    for(int k=0;k<30;k++){R.Run(.5,.05);const FVector A=B->GetActorLocation();Walked+=FVector::Dist2D(A,Was);Was=A;if(FVector::Dist2D(G,M->Goal)>60){Goals++;G=M->Goal;}}
    const double Rest=Map->Far(Was-FVector(0,0,97),G);
    Note=Text("the lift place is %.0f m on foot, %.0f m are left after 15 s and %.0f m of walking, %d other goals",Whole/100,Rest/100,Walked/100,Goals);EXPECT(Goals<2);EXPECT(Rest<400||Whole-Rest>2600);
}
TEST(stuck_on_the_way_to_the_first_lift_a){Early(FVector(-225,-2075,480),Note);}
TEST(stuck_on_the_way_to_the_first_lift_b){Early(FVector(-5025,125,480),Note);}
TEST(stuck_on_the_way_to_the_first_lift_c){Early(FVector(-1225,2825,0),Note);}
TEST(stuck_on_the_way_to_the_first_lift_d){Early(FVector(-7875,-1750,0),Note);}
// Behind the wall of the nursery there is nothing: no floor of its own, no way out. A person and a computer courier have to come back from there.
TEST(stuck_behind_a_wall_comes_back){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));R.Run(.1);Stage::Paths(UWalkMap::Of(R.Mode));auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);auto* M=R.Man(0);
    for(TActorIterator<ASentry> I(R.W);I;++I)I->Destroy();
    M->SetActorLocation(FVector(-5080,-3300,578));R.Run(1);const FVector Good=M->GetActorLocation();
    M->SetActorLocation(FVector(-5198,-3300,516));double T=0;while(T<6&&FVector::Dist(M->GetActorLocation(),Good)>60){R.Run(.1);T+=.1;}
    EXPECT(T<2.5);EXPECT(M->GetActorLocation().Z>560);
    // On a table, in the air after a jump and in a doorway nobody is moved.
    const FVector Before=M->GetActorLocation();M->Jump();R.Run(.9);M->StopJumping();EXPECT(FVector::Dist2D(M->GetActorLocation(),Before)<12);
    M->SetActorLocation(FVector(-6300,0,300));R.Run(2);EXPECT(FVector::Dist2D(M->GetActorLocation(),FVector(-6300,0,0))<12);
    // Below the whole building.
    M->SetActorLocation(FVector(-6300,0,-900));T=0;while(T<6&&M->GetActorLocation().Z<0){R.Run(.1);T+=.1;}
    EXPECT(T<3);Note=Text("back on firm ground after %.1f s",T);
}

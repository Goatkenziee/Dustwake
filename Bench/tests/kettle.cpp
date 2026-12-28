// The roller. It was the copper of the laundry; now it is a kettledrum in a cage. It has to be readable: it stops, it drums, it comes, it strikes, it lies open.
#include "stage.h"
#include "Raid.h"
#include "Walk.h"
#include "Kettle.h"
#include "Haul.h"
#include "Mind.h"
#include "Arsenal.h"
#include "Physic.h"
#include "Site.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "CollisionQueryParams.h"
using namespace Stage;
static UWalkMap* Ground(Raid& R){auto* M=R.W->GetSubsystem<UWalkMap>();Stage::Paths(M);return M;}
// A raid with one person who can take anything, and no other machine.
static ARunner* Alone(Raid& R,double Hp=1000000){
    auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);Ground(R);for(TActorIterator<ASentry> I(R.W);I;++I)I->Destroy();
    auto* M=R.Man(0);if(Hp>0)M->Hp=M->Maximum=int32(Hp);return M;
}
static void Put(Raid& R,ARunner* M,const FVector& Floor,double Yaw=0){
    const auto* Map=UWalkMap::Of(R.Mode);const int32 n=Map->At(Floor+FVector(0,0,10));M->SetActorLocation((n<0?Floor:Map->Spot(n))+FVector(0,0,96));
    R.Pilots[0]->SetControlRotation(FRotator(0,Yaw,0));M->SetActorRotation(FRotator(0,Yaw,0));M->GetCharacterMovement()->Velocity=FVector::ZeroVector;
}
static AKettle* Pot(Raid& R,const FVector& Floor,double Yaw=0){auto* K=Cast<AKettle>(R.Mode->Post(Floor,float(Yaw),5,3,true));if(K){K->Stage=true;K->Lane[0]=K->Lane[1]=Floor;}return K;}
static const char* Word(uint8 A){static const char* W[]={"rolls","warns","comes","lifts","swung","rights"};return W[FMath::Min<int>(A,5)];}
static bool InWall(Raid& R,const ASentry* S){return R.W->OverlapAnyTestByObjectType(S->GetActorLocation()+FVector(0,0,6),FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(S->Girth()*.80f),FCollisionQueryParams(NAME_None,false,S));}
// The long corridor south of the wards: 87 metres, four wide.
static const FVector Hall(-7600,2400,0);

TEST(kettle_rolls_its_round){
    Raid R(NM_ListenServer,true);auto* M=Alone(R);Put(R,M,FVector(-9200,120,0));M->Crouch();auto* K=Pot(R,Hall);EXPECT(K!=nullptr);if(!K)return;
    K->Lane[0]=Hall;K->Lane[1]=Hall+FVector(1900,0,0);K->Leg=0;
    double Way=0,Fast=0;int Ends=0,In=0,Leg=K->Leg;FVector Was=K->GetActorLocation();const double Turned=K->Body?K->Body->Rolled:0;double Sum=0,Last=Turned;
    for(int t=0;t<30*60;t++){
        R.W->Tick_(1/30.f);const FVector P=K->GetActorLocation();const double Step=FVector::Dist2D(P,Was);Way+=Step;Fast=FMath::Max(Fast,Step*30);Was=P;In+=t%6==0&&InWall(R,K);
        if(K->Body){double D=K->Body->Rolled-Last;if(D<-180)D+=360;if(D>180)D-=360;Sum+=D;Last=K->Body->Rolled;}
        if(K->Leg!=Leg){Leg=K->Leg;Ends++;}
    }
    Note=Text("%.0f m in a minute, %d times turned round, fastest %.0f cm/s, cage turned %.0f degrees for %.0f cm = tyre of %.1f cm, %d looks in a wall, acts: %s",Way/100,Ends,Fast,Sum,Way,Way/FMath::Max(1.,FMath::DegreesToRadians(Sum)),In,Word(K->Act));
    EXPECT(Way>3500);EXPECT(Ends>=2);EXPECT(In==0);EXPECT(K->Act==AKettle::Rolls);EXPECT(Fast<190);
}
TEST(kettle_warns_before_it_comes){
    // Somebody stands in front of it and does nothing. How long do they have, and what does it cost them?
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* K=Pot(R,Hall);if(!K){EXPECT(K);return;}Put(R,M,Hall+FVector(1000,0,0),180);M->LampOn=true;M->Buffer=0;
    std::string Acts;uint8 Was=255;double Warned=-1,Met=-1,Struck=-1;const int Start=M->Hp;int Had=Start;
    for(double t=0;t<16&&Struck<0;t+=1/60.){
        R.W->Tick_(1/60.f);if(K->Act!=Was){Was=K->Act;Acts+=Text("%.2f %s, ",t,Word(Was));if(Was==AKettle::Warns&&Warned<0)Warned=t;}
        if(M->Hp<Had){(Met<0?Met:Struck)=t;Acts+=Text("%.2f -%d, ",t,Had-M->Hp);Had=M->Hp;}
        if(Was==AKettle::Swung&&K->Wave<0&&Met>=0&&K->Clock>.6f)break;
    }
    Note=Acts+Text("first blow %.2f s after the drumming began, %d points in all",Met-Warned,Start-M->Hp);
    EXPECT(Warned>=0);EXPECT(Met>0);EXPECT(Met-Warned>1.6);EXPECT(Start-M->Hp==AKettle::Ram);
}
TEST(kettle_sidestep_and_jump){
    // Four ways to answer it: stand there, step aside, step aside and then jump the ring, stand behind a wall.
    int Lost[3]={};for(int How=0;How<3;How++){
        Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* K=Pot(R,Hall+FVector(0,20,0));if(!K){EXPECT(K);return;}Put(R,M,Hall+FVector(1000,-60,0),180);M->LampOn=true;M->Buffer=0;const int Start=M->Hp;bool Went=false,Up=false;
        for(double t=0;t<12;t+=1/60.){
            R.W->Tick_(1/60.f);const double Gap=FVector::Dist2D(M->GetActorLocation(),K->GetActorLocation());
            if(How>=1&&!Went&&K->Act==AKettle::Comes&&Gap<AKettle::Sworn-20){Went=true;M->Dodge(FVector(0,-1,0));}
            if(How==2&&K->Act==AKettle::Lifts&&K->Clock>AKettle::Lifting-.12f&&!Up){Up=true;R.Press(R.Pilots[0],EKeys::SpaceBar);}
            if(K->Act==AKettle::Rights)break;
        }
        Lost[How]=Start-M->Hp;
    }
    Note=Text("points lost: stands there %d, rolls aside %d, rolls aside and jumps %d",Lost[0],Lost[1],Lost[2]);
    EXPECT(Lost[0]==AKettle::Ram);EXPECT(Lost[1]<Lost[0]);EXPECT(Lost[2]==0);
}
TEST(kettle_ring_on_the_floor){
    // The blow alone, at every distance; and who is off the ground, on the chain, or behind something.
    std::string W;int Hurt[5]={};const double At[]={120,200,350,470,600};
    for(int i=0;i<5;i++){
        Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* K=Pot(R,Hall);if(!K){EXPECT(K);return;}Put(R,M,Hall+FVector(At[i],0,0),180);M->Buffer=0;R.Run(.05);K->Turn(AKettle::Lifts);const int Start=M->Hp;
        for(int t=0;t<70;t++)R.W->Tick_(1/60.f);Hurt[i]=Start-M->Hp;W+=Text("%.0f cm %d, ",At[i],Hurt[i]);
    }
    int Up=0,Behind=0,Torn=0;
    {Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* K=Pot(R,Hall);Put(R,M,Hall+FVector(250,0,0),180);M->Buffer=0;R.Run(.05);K->Turn(AKettle::Lifts);const int Start=M->Hp;for(int t=0;t<70;t++){if(t==22)R.Press(R.Pilots[0],EKeys::SpaceBar);R.W->Tick_(1/60.f);}Up=Start-M->Hp;}
    {Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* K=Pot(R,FVector(-6300,2400,0));Put(R,M,FVector(-6300,2790,0),180);R.Run(.05);K->Turn(AKettle::Lifts);const int Start=M->Hp;for(int t=0;t<70;t++)R.W->Tick_(1/60.f);Behind=Start-M->Hp;}
    {Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* K=Pot(R,Hall);Put(R,M,Hall+FVector(250,0,0),180);M->Buffer=0;R.Run(.05);K->Torn=true;K->Turn(AKettle::Lifts);const int Start=M->Hp;for(int t=0;t<70;t++)R.W->Tick_(1/60.f);Torn=Start-M->Hp;}
    Note=W+Text("in the air %d, behind the laundry wall %d, with a torn hide %d",Up,Behind,Torn);
    EXPECT(Hurt[0]==AKettle::Loud&&Hurt[1]>=33);EXPECT(Hurt[2]>=20&&Hurt[2]<Hurt[1]);EXPECT(Hurt[3]>=14&&Hurt[3]<=20);EXPECT(Hurt[4]==0);EXPECT(Up==0);EXPECT(Behind==0);EXPECT(Torn==0);
}
TEST(kettle_runs_into_the_wall){
    // Stand in front of a wall, wait, step aside: it lies there with the fire on top, longer than after any blow of its own.
    Raid R(NM_ListenServer,true);auto* M=Alone(R);const auto* Map=UWalkMap::Of(R.Mode);
    // Any wall will do: one step in front of it there is room to stand, and seven metres of free floor lead to it.
    FVector From=FVector::ZeroVector,At=From;double Turned=0;
    for(int32 n=0;n<Map->Num()&&From.IsZero();n+=7){
        const FVector P=Map->Spot(n);const auto* In=Site::RoomAt(P+FVector(0,0,60));if(!In||FString(In->Name)!=TEXT("Stacks"))continue;
        for(int q=0;q<4;q++){
            const FVector W(q==0?1:q==1?-1:0,q==2?1:q==3?-1:0,0),S(-W.Y,W.X,0);int Walls=0;
            for(int k=-2;k<=2;k++){FHitResult H;Walls+=R.W->LineTraceSingleByObjectType(H,P+S*k*32+FVector(0,0,55),P+S*k*32+FVector(0,0,55)+W*150,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false,M))&&H.Distance>70&&(-H.ImpactNormal|W)>.95;}
            if(Walls==5&&Map->Straight(P-W*760,P,50)&&Map->Straight(P,P+S*220,40)&&Map->At(P-W*760+FVector(0,0,10),50)>=0){From=P-W*760;At=P;Turned=W.Rotation().Yaw;break;}
        }
    }
    EXPECT(!From.IsZero());if(From.IsZero())return;const FVector Ahead=(At-From).GetSafeNormal2D(),Side(-Ahead.Y,Ahead.X,0);
    auto* K=Pot(R,From,Turned);if(!K){EXPECT(K);return;}Put(R,M,At,Turned+180);M->LampOn=true;M->Buffer=0;
    std::string Acts;uint8 Was=255;bool Went=false;double Open=0,Since=-1;int Start=M->Hp;
    for(double t=0;t<16;t+=1/60.){
        R.W->Tick_(1/60.f);if(K->Act!=Was){Was=K->Act;Acts+=Text("%.2f %s, ",t,Word(Was));if(Was==AKettle::Swung){Since=t;Open=K->Seconds;}}
        if(!Went&&K->Act==AKettle::Comes&&FVector::Dist2D(M->GetActorLocation(),K->GetActorLocation())<AKettle::Sworn-20){Went=true;M->Dodge(Side);}
        if(Since>=0&&t>Since+1)break;
    }
    const FVector E=K->Body->Ember()-K->GetActorLocation();
    Note=Text("wall at %.0f %.0f: ",At.X,At.Y)+Acts+Text("open for %.1f s, the fire lies %.0f cm ahead of the middle and %.0f above it, %d points lost",Open,E|K->GetActorForwardVector(),E.Z,Start-M->Hp);
    EXPECT(Since>=0);EXPECT_NEAR(Open,AKettle::Stunned,.01);EXPECT((E|K->GetActorForwardVector())>12);EXPECT(E.Z>4);EXPECT(M->Hp==Start);
}
TEST(kettle_a_corner_is_no_shelter){
    // The west end of the dock: somebody presses into the corner, where the cage does not fit. It must not roll up to them and stand there for ever, it beats the floor from where it is.
    // The second one is thrown right into the corner of two walls. Nobody hangs there in the air: after a second they stand beside it.
    for(const bool Wedged:{false,true}){
        Raid R(NM_ListenServer,true,TEXT("?Bots=0"));auto* M=Alone(R);M->SetActorLocation(Wedged?FVector(4036,-4622,96):FVector(4050,-4578,96));M->LampOn=true;auto* K=Pot(R,FVector(4386,-4126,0),-127);EXPECT(K);if(!K)return;
        int Blows=0,Was=M->Hp;double Near=1e9,Hang=0,Worst=0;for(int k=0;k<30*20;k++){R.Run(.05);if(M->Hp<Was-6)Blows++;Was=M->Hp;Near=FMath::Min(Near,FVector::Dist2D(M->GetActorLocation(),K->GetActorLocation()));Hang=M->GetCharacterMovement()->IsFalling()?Hang+.05:0;Worst=FMath::Max(Worst,Hang);}
        Note+=Text("%s: %d blows in 30 s, never nearer than %.0f cm, longest time in the air %.1f s; ",Wedged?"thrown into the wall":"in the corner",Blows,Near,Worst);EXPECT(Blows>=3);EXPECT(Near>60);EXPECT(Worst<1.4);
    }
}
TEST(kettle_weak_points){
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* K=Pot(R,Hall);if(!K){EXPECT(K);return;}Put(R,M,Hall+FVector(700,0,0),180);K->Dummy=true;
    // Straight at each part, from the side one sees it from.
    auto Look=[&](const FVector& From,const FVector& At,const char* What){
        FHitResult H;const FVector Way=(At-From).GetSafeNormal();const bool Met=R.W->LineTraceSingleByChannel(H,From,At+Way*60,ECC_Visibility,FCollisionQueryParams(NAME_None,false,M));
        const float W=Met&&H.GetActor()==K?K->Weak(H,Way):-1;Note+=Text("%s x%.2f, ",What,W);return W;
    };
    R.Run(.1);const FVector P=K->GetActorLocation();
    // A little to the side, so that the tyre is not in the line.
    const float Copper=Look(P+FVector(300,-60,10),P+FVector(0,-12,-4),"copper"),Hoop=Look(P+FVector(400,0,-4),P+FVector(0,0,-4),"through the tyre"),Skin=Look(P+FVector(160,-50,260),P+FVector(0,-12,14),"hide");
    const float Fire=Look(P+FVector(300,-110,-20),K->Body->Ember(),"fire"),Works=Look(P+FVector(-320,-60,-6),P+FVector(-37,-8,-7.5),"clockwork");
    EXPECT_NEAR(Copper,.75,.01);EXPECT_NEAR(Hoop,.3,.01);EXPECT_NEAR(Skin,1.15,.01);EXPECT_NEAR(Fire,2,.01);EXPECT_NEAR(Works,1.5,.01);
    // The hide tears after 55 points, and from then on it only runs.
    FHitResult H;const FVector From=P+FVector(160,-50,260),To=P+FVector(0,-12,14);R.W->LineTraceSingleByChannel(H,From,To+(To-From).GetSafeNormal()*60,ECC_Visibility,FCollisionQueryParams(NAME_None,false,M));
    int n=0;while(!K->Torn&&n<40){K->Touch(H,8);K->Strike(M,8*1.15f);n++;}
    Note+=Text("hide torn after %d rounds of 8, hull %.0f of %.0f",n,K->Hull,AKettle::Full);EXPECT(n==7);EXPECT(K->Hull>AKettle::Full*.6);
}
TEST(kettle_chain_turns_it_over){
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* K=Pot(R,Hall);if(!K){EXPECT(K);return;}Put(R,M,Hall+FVector(900,0,0),180);
    EXPECT(R.Until(9,[&]{return K->Act==AKettle::Comes;},1/60.));K->Jam=.7f;R.Run(.1,1/60.);const uint8 Now=K->Act;double Lies=0;while(K->Act==AKettle::Swung&&Lies<9){R.Run(.1);Lies+=.1;}
    Note=Text("%s, lies for %.1f s",Word(Now),Lies);EXPECT(Now==AKettle::Swung);EXPECT_NEAR(Lies,AKettle::Stunned,.4);
}
TEST(kettle_leaves_copper){
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* K=Pot(R,Hall);if(!K){EXPECT(K);return;}Put(R,M,Hall+FVector(400,0,0),180);R.Run(.1);const int Kills=M->Kills;
    K->Strike(M,1000);R.Run(.2);EXPECT(K->Hull<=0);EXPECT(M->Kills==Kills+1);
    ABoxCache* Box=nullptr;for(auto* C:R.Find<ABoxCache>())if(C->Kind==Haul::Wreck)Box=C;EXPECT(Box!=nullptr);if(!Box)return;
    std::string In;for(uint8 T:Box->Open)In+=Bench::Narrow(Haul::Things[T].Name)+", ";const double Off=FVector::Dist2D(Box->GetActorLocation(),K->GetActorLocation());
    Put(R,M,Hall+FVector(150,0,0),180);R.Run(.1);const int Had=M->Things.Num();const auto* Near=M->Near();
    M->Act(1);double t=0;while(M->Things.Num()<Had+3&&t<20){R.Run(.1);t+=.1;}
    // Out of fire it leans over, and nobody walks into it.
    const double Sides=K->GetActorEnableCollision();
    Note=In+Text("%.0f cm from where it broke, called %s, all three taken after %.1f s, collision %g",Off,Near?Bench::Narrow(*Near->Label()).c_str():"nothing",t,Sides);
    EXPECT(Off<10);EXPECT(Near==Box);EXPECT(M->Things.Num()==Had+3);EXPECT(Sides==0);
}
// How often a courier of the computer is run over: Of throws for each of the two skills, beginning with the throw Begin.
static void Dodge(int Begin,int Of,int (&All)[2],std::string& W){
    // Computer couriers of three grades of skill, one at a time, in front of it. How many are run over?
    for(int Good=0;Good<2;Good++){
        int Hit=0;for(int k=Begin;k<Begin+Of;k++){
            Raid R(NM_ListenServer,true,TEXT("?Bots=0"));auto* M=Alone(R);Put(R,M,FVector(-9200,120,0));FMath::RandInit(900+k*17+Good);
            ACourierMind::Send(R.W,3,k%3);R.Run(.4);ARunner* C=nullptr;ACourierMind* Mind=nullptr;for(auto* I:R.Find<ACourierMind>()){Mind=I;C=Cast<ARunner>(I->GetPawn());}
            if(!C||!Mind){EXPECT(C);return;}
            Mind->Skill=Good?.9f:.2f;C->Hp=C->Maximum=100000;auto* K=Pot(R,Hall);C->SetActorLocation(Hall+FVector(1000,20,96));C->SetActorRotation(FRotator(0,180,0));K->Prey=C;
            bool Ram=false,Came=false;double Near=1e9;C->Buffer=0;const FVector From=C->GetActorLocation();
            for(double t=0;t<9;t+=1/60.){
                K->Hull=AKettle::Full;K->Torn=false;K->Frayed=0;C->Buffer=0;if(t<.1&&K->Act==AKettle::Rolls){K->Prey=C;K->TargetPoint=C->GetActorLocation();K->Turn(AKettle::Warns);}
                const int Had=C->Hp;R.W->Tick_(1/60.f);if(K->Act==AKettle::Comes){Came=true;Near=FMath::Min(Near,FVector::Dist2D(C->GetActorLocation(),K->GetActorLocation()));}Ram|=Had-C->Hp==AKettle::Ram;if(K->Act==AKettle::Rights)break;
            }
            W+=Text("%s%.0f ",Ram?"hit ":Came?"":"(never came) ",Near);(void)From;
            Hit+=Ram;
        }
        All[Good]=Hit;W+=Text("cm = %s: %d of %d run over; ",Good?"skilled":"clumsy",Hit,Of);
    }
}
// Most of them get out of the way in time, the skilled ones no worse than the clumsy ones. Twelve throws say nothing about small differences: DODGE=40 throws more.
TEST(kettle_minds_get_out_of_the_way){int All[2]={};std::string W;const char* More=getenv("DODGE");const int Of=More?atoi(More):6;Dodge(getenv("FROM")?atoi(getenv("FROM")):0,Of,All,W);Note=W;EXPECT(All[0]+All[1]<=Of*2/3);}
TEST(kettle_guest_sees_it){
    // On a second machine: the same act, the clock of the act, the torn hide, and the body stands where it stands.
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* K=Pot(R,Hall);if(!K){EXPECT(K);return;}Put(R,M,Hall+FVector(900,0,0),180);
    const uint8 Before=K->Tale;EXPECT(R.Until(9,[&]{return K->Act==AKettle::Warns;},1/60.));const uint8 After=K->Tale;
    EXPECT(After!=Before);EXPECT(K->GetIsReplicated());EXPECT(K->Charge>0);EXPECT(FVector::Dist(K->TargetPoint,M->GetActorLocation())<60);
    Note=Text("tale %d to %d, %.2f s left on the warning, collision parts %d",Before,After,K->Charge,int(K->Body!=nullptr));
}

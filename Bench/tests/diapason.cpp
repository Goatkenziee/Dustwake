// The one that shoots from afar: the longest pipe of the chapel organ on three legs. It has to be fair: one sees its light, one hears it breathe, and the last moment stands still.
#include "stage.h"
#include "Raid.h"
#include "Walk.h"
#include "Diapason.h"
#include "Haul.h"
#include "Mind.h"
#include "Site.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "CollisionQueryParams.h"
using namespace Stage;
static UWalkMap* Ground(Raid& R){auto* M=R.W->GetSubsystem<UWalkMap>();Stage::Paths(M);return M;}
static ARunner* Alone(Raid& R,double Hp=1000000){
    auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);Ground(R);for(TActorIterator<ASentry> I(R.W);I;++I)I->Destroy();
    auto* M=R.Man(0);if(Hp>0)M->Hp=M->Maximum=int32(Hp);return M;
}
static void Put(Raid& R,ARunner* M,const FVector& Floor,double Yaw=0){
    const auto* Map=UWalkMap::Of(R.Mode);const int32 n=Map->At(Floor+FVector(0,0,10));M->SetActorLocation((n<0?Floor:Map->Spot(n))+FVector(0,0,96));
    R.Pilots[0]->SetControlRotation(FRotator(0,Yaw,0));M->SetActorRotation(FRotator(0,Yaw,0));M->GetCharacterMovement()->Velocity=FVector::ZeroVector;M->Buffer=0;
}
static ADiapason* Pipe(Raid& R,const FVector& Floor,double Yaw=0){auto* K=Cast<ADiapason>(R.Mode->Post(Floor,float(Yaw),6,3,true));if(K){K->Stage=true;K->Swept=0;}return K;}
static const char* Word(uint8 A){static const char* W[]={"sweeps","draws","holds","spent"};return W[FMath::Min<int>(A,3)];}
// The corridor south of the wards: 87 metres long, four wide. Nowhere in the house does one see farther indoors.
static const FVector End(-9000,2400,0);
// A place from which it sees somebody run across, 9 metres from left to right, about so many metres away.
static bool Field(Raid& R,double Far,FVector& From,FVector& A,FVector& B,int Cover=0){ // Cover: so many squares near A that the pipe does not see
    const auto* Map=UWalkMap::Of(R.Mode);auto Seen=[&](const FVector& P,const FVector& Q){FHitResult H;return !R.W->SweepSingleByObjectType(H,P+FVector(0,0,148),Q+FVector(0,0,96),FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(24),FCollisionQueryParams(NAME_None,false,R.Man(0)));};
    for(int32 n=0;n<Map->Num();n+=11){
        const FVector P=Map->Spot(n);const auto* In=Site::RoomAt(P+FVector(0,0,60));if(!In||P.Z>60||(FString(In->Name)!=TEXT("Stacks")&&FString(In->Name)!=TEXT("Court")))continue;
        if(Map->At(P+FVector(0,0,10),46)<0)continue;
        for(int q=0;q<4;q++){
            const FVector W(q==0?1:q==1?-1:0,q==2?1:q==3?-1:0,0),S(-W.Y,W.X,0),C=P+W*Far,L=C-S*450,Rr=C+S*450;
            if(Map->At(L+FVector(0,0,10),40)<0||Map->At(Rr+FVector(0,0,10),40)<0||!Map->Straight(L,Rr,40))continue;
            bool All=true;for(int k=-4;k<=4&&All;k++)All=Seen(P,C+S*k*112);
            if(All&&Cover){int Dark=0;for(int32 m=0;m<Map->Num()&&Dark<Cover;m++){const FVector Q=Map->Spot(m);if(FMath::Abs(Q.Z-L.Z)<40&&FVector::Dist2D(Q,L)<520&&Map->Gap(m)>=34&&!Seen(P,Q+FVector(0,0,24))&&Map->Far(L,Q)<760)Dark++;}All=Dark>=Cover;}
            if(All){From=P;A=L;B=Rr;return true;}
        }
    }
    return false;
}
struct FShot{bool Hit=false;double Warned=0;int Points=0;double Off=0;std::string Acts;};
// One note at somebody who does something while it aims: How(t since it began to draw, act, seconds in the act).
template<class F> static FShot Aimed(Raid& R,ADiapason* K,ARunner* M,F How,double Longest=12){
    FShot S;const int Start=M->Hp;uint8 Was=255;double Draw=-1;
    for(double t=0;t<Longest;t+=1/60.){
        How(K->Act,double(K->Clock));M->Buffer=0;R.W->Tick_(1/60.f);
        if(K->Act!=Was){
            if(Was==ADiapason::Holds&&K->Act==ADiapason::Spent){const FVector Way=K->Bore().Vector(),Off=M->GetActorLocation()-K->Sight();S.Off=(Off-Way*(Off|Way)).Size();}
            Was=K->Act;S.Acts+=Text("%.2f %s, ",t,Word(Was));if(Was==ADiapason::Draws&&Draw<0)Draw=t;if(Was==ADiapason::Spent&&Draw>=0){S.Warned=t-Draw;break;}
        }
    }
    for(int k=0;k<4;k++)R.W->Tick_(1/60.f);
    S.Points=Start-M->Hp;S.Hit=S.Points>0;return S;
}

TEST(diapason_sweeps_its_hall){
    // Nobody is there. The light goes from one side to the other, the feet stand still, and no note is played.
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* K=Pipe(R,FVector(-4800,-1200,0),0);EXPECT(K!=nullptr);if(!K)return;Put(R,M,FVector(-9200,2990,480));
    double Low=1e9,High=-1e9;FVector Feet[3];R.Run(.2);for(int i=0;i<3;i++)Feet[i]=K->Body->Foot(i);double Slid=0;int Turns=0,Dir=0;double Was=0;
    for(int t=0;t<30*24;t++){
        R.W->Tick_(1/30.f);const double Y=FMath::FindDeltaAngleDegrees(0.,double(K->GetActorRotation().Yaw));Low=FMath::Min(Low,Y);High=FMath::Max(High,Y);
        const int Now=Y>Was+.02?1:Y<Was-.02?-1:Dir;if(Dir&&Now!=Dir)Turns++;Dir=Now;Was=Y;for(int i=0;i<3;i++)Slid=FMath::Max(Slid,FVector::Dist(Feet[i],K->Body->Foot(i)));
    }
    Note=Text("from %.0f to %.0f degrees, turned round %d times in 24 s, feet moved %.1f cm, notes %.0f, pipe %.0f cm above the floor",Low,High,Turns,Slid,K->Shots,K->Body->Tall());
    EXPECT(Low<-44&&Low>-58);EXPECT(High>44&&High<58);EXPECT(Turns>=3&&Turns<=6);EXPECT(Slid<1);EXPECT(K->Shots==0);EXPECT_NEAR(K->Body->Tall(),148,3);
}
TEST(diapason_one_note_at_every_distance){
    // Somebody stands in the corridor and does nothing. 58 points, as far as one sees, and at least two seconds of warning.
    std::string W;for(const double At:{900.,2500.,5000.,7200.}){
        Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* K=Pipe(R,End,0);if(!K){EXPECT(K);return;}Put(R,M,End+FVector(At,0,0),180);double Found=-1,T=0;
        const auto S=Aimed(R,K,M,[&](uint8 Act,double){T+=1/60.;if(Found<0&&K->Chasing)Found=T;},16);
        W+=Text("%.0f m: found after %.1f s, note %.2f s after the breath began, %d points; ",At/100,Found,S.Warned,S.Points);
        EXPECT(S.Points==ADiapason::Blow);EXPECT(S.Warned>2.05&&S.Warned<2.25);EXPECT(M->GetVelocity().Size2D()>150||M->GetActorLocation().X>End.X+At+4);
    }
    Note=W;
}
TEST(diapason_what_saves_you){
    // It aims ahead of whoever runs. Running on in a straight line is wrong, stopping or turning when the line is white is right.
    std::string W;int Hit[6]={};static const char* Says[]={"stands","runs on","stops when it is white","turns when it is white","rolls aside when it is white","ducks behind cover while it breathes"};
    double Off[6]={};
    for(int How=0;How<6;How++){
        Raid R(NM_ListenServer,true);auto* M=Alone(R);FVector P,A,B;if(!Field(R,2600,P,A,B)){EXPECT(!"no field");return;}
        const FVector Side=(B-A).GetSafeNormal2D(),Ahead=(((A+B)*.5)-P).GetSafeNormal2D();auto* K=Pipe(R,P,Ahead.Rotation().Yaw);if(!K){EXPECT(K);return;}
        Put(R,M,How==1||How==2||How==3?A:(A+B)*.5,Side.Rotation().Yaw);auto* C=R.Pilots[0];bool Done=false;int Way=1;
        const auto S=Aimed(R,K,M,[&](uint8 Act,double Clock){
            // Up and down in front of it, at the pace of somebody who is in a hurry.
            const bool White=Act==ADiapason::Holds&&Clock>.14;
            if(How>=1&&How<=3){
                const double Along=(M->GetActorLocation()-A)|Side;if(Along>860)Way=-1;if(Along<40)Way=1;if(Act==ADiapason::Holds&&How==1){}
                const bool Halts=How==2&&White;if(How==3&&White&&!Done){Done=true;Way=-Way;}
                if(!Halts)M->AddMovementInput(Side*Way,1);
            }
            if(How==4&&White&&!Done){Done=true;M->Dodge(Side);}
            if(How==5&&Act==ADiapason::Draws&&Clock>.7&&!Done){Done=true;M->SetActorLocation(FVector(-9200,2990,576));}
            (void)C;
        },How==5?7:14);
        Hit[How]=S.Points;Off[How]=S.Off;W+=Text("%s: %d points (%.0f cm off the line); ",Says[How],S.Points,S.Off);
        if(How==5){EXPECT(K->Shots==0);}
    }
    Note=W;EXPECT(Hit[0]==ADiapason::Blow);EXPECT(Hit[1]==ADiapason::Blow);EXPECT(Hit[2]==0);EXPECT(Hit[3]==0);EXPECT(Hit[4]==0);EXPECT(Hit[5]==0);
}
TEST(diapason_weak_points){
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* K=Pipe(R,End+FVector(1000,0,0),0);if(!K){EXPECT(K);return;}Put(R,M,End+FVector(3000,0,0),180);K->Jam=99;R.Run(.6);
    auto Look=[&](const FVector& From,const FVector& At,const char* What,FHitResult* Out=nullptr){
        FHitResult H;const FVector Way=(At-From).GetSafeNormal();const bool Met=R.W->LineTraceSingleByChannel(H,From,At+Way*40,ECC_Visibility,FCollisionQueryParams(NAME_None,false,M));
        const float W=Met&&H.GetActor()==K?K->Weak(H,Way):-1;Note+=Text("%s x%.2f, ",What,W);if(Out)*Out=H;return W;
    };
    const FVector P=K->GetActorLocation(),F=K->Bore().Vector(),S(-F.Y,F.X,0);FHitResult Glass,Bag;
    const float Lens=Look(P+F*600+FVector(0,0,70),K->Body->Eye(),"glass",&Glass),Tube=Look(P+S*140+F*40+FVector(0,0,70),K->Pivot()+F*40,"pipe"),Bellows=Look(P-F*50+S*140+FVector(0,0,48),K->Body->Bellows()+FVector(0,0,-2),"bellows",&Bag);
    const float Hub=Look(P+S*140+F*2+FVector(0,0,26),K->Pivot()-FVector(0,0,44),"hub"),Leg=Look(P+F*400-FVector(0,0,30),FMath::Lerp(K->Body->Foot(0),FVector(P.X,P.Y,K->Body->Foot(0).Z),.05)+FVector(0,0,17),"leg");
    EXPECT_NEAR(Lens,2.6,.01);EXPECT_NEAR(Tube,.5,.01);EXPECT_NEAR(Bellows,2,.01);EXPECT_NEAR(Hub,.7,.01);EXPECT_NEAR(Leg,.4,.01);
    // One good round puts out the glass, five open the bellows.
    int n=0;while(!K->Dark&&n<30){K->Touch(Glass,9*2.6f);K->Strike(M,9*2.6f);n++;}const int Lenses=n;n=0;while(!K->Torn&&n<30&&K->Hull>0){K->Touch(Bag,12*2.f);K->Strike(M,12*2.f);n++;}
    Note+=Text("glass out after %d rounds of 9, bellows torn after %d of 12, hull %.0f of %.0f",Lenses,n,K->Hull,ADiapason::Full);EXPECT(Lenses==2);EXPECT(n==3);EXPECT(K->Hull>40);EXPECT_NEAR(K->Inhale(),ADiapason::Wheeze,.001);
}
TEST(diapason_blind_it_shoots_at_noise){
    // Without its glass it finds nobody who is quiet. One loud step, and it aims there, badly.
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* K=Pipe(R,End,0);if(!K){EXPECT(K);return;}Put(R,M,End+FVector(2600,60,0),180);K->Dark=true;
    R.Run(12);const float Quiet=K->Shots;double Miss=0;int Notes=0,Hits=0;
    for(int k=0;k<6;k++){
        K->Seek=K->Heard=0;K->Answered_=false;Put(R,M,End+FVector(2600,60,0),180);R.Run(.5);const int Had=M->Hp;const float Before=K->Shots;K->Listen(M->GetActorLocation(),9000);double t=0;
        while(K->Shots==Before&&t<9){R.W->Tick_(1/60.f);M->Buffer=0;t+=1/60.;}
        const FVector Way=K->Bore().Vector(),Off=M->GetActorLocation()-K->Sight();Miss+=(Off-Way*(Off|Way)).Size();Notes+=K->Shots>Before;Hits+=M->Hp<Had;R.Run(5);
    }
    Note=Text("%.0f notes at somebody quiet, %d of 6 noises answered, %.0f cm beside them on average, %d of 6 hit",Quiet,Notes,Miss/6,Hits);
    EXPECT(Quiet==0);EXPECT(Notes==6);EXPECT(Miss/6>25);EXPECT(Hits<=4);
}
TEST(diapason_backs_away){
    // Somebody walks up to it. It goes backwards on three legs, never farther than its leash, no foot slides, and no leg is longer than it is.
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* K=Pipe(R,FVector(-4800,-1200,0),0);if(!K){EXPECT(K);return;}R.Run(.3);const FVector Home=K->GetActorLocation();Put(R,M,Home+FVector(380,0,-80),180);
    double Away=0,Slid=0,Long=0,Fast=0;int Steps=0,Air=0,Both=0;FVector Was[3];bool Up[3]={};FVector Old=Home;for(int i=0;i<3;i++)Was[i]=K->Body->Foot(i);const double Floor=Was[0].Z;double Least=1e9;
    for(int t=0;t<60*7;t++){
        const FVector To=(K->GetActorLocation()-M->GetActorLocation()).GetSafeNormal2D();if(FVector::Dist2D(K->GetActorLocation(),M->GetActorLocation())>260)M->AddMovementInput(To,.55f);
        R.W->Tick_(1/60.f);const FVector P=K->GetActorLocation();Away=FMath::Max(Away,FVector::Dist2D(P,Home));Fast=FMath::Max(Fast,FVector::Dist2D(P,Old)*60);Old=P;Least=FMath::Min(Least,K->Body->Tall());int Now=0;
        for(int i=0;i<3;i++){
            const FVector F=K->Body->Foot(i);const bool Lifted=F.Z>Floor+.6;Now+=Lifted;if(Lifted&&!Up[i])Steps++;if(!Lifted&&!Up[i])Slid=FMath::Max(Slid,FVector::Dist2D(F,Was[i]));Up[i]=Lifted;Was[i]=F;
            const double A=FMath::DegreesToRadians(60+120*i);const FVector H=P+FVector(FMath::Cos(A)*UDiapasonRig::Hips,FMath::Sin(A)*UDiapasonRig::Hips,K->Body->Tall()-78-UDiapasonRig::Hang);Long=FMath::Max(Long,FVector::Dist(H,F));
        }
        Air+=Now>0;Both+=Now>1;
    }
    Note=Text("went %.0f cm, at most %.0f cm/s, %d steps, two feet in the air in %d of 420 looks, a standing foot slid %.1f cm, longest leg %.0f of %.0f cm, pipe never lower than %.0f cm",Away,Fast,Steps,Both,Slid,Long,UDiapasonRig::Thigh+UDiapasonRig::Shin,Least);
    EXPECT(Away>250);EXPECT(Away<ADiapason::Leash+20);EXPECT(Steps>=9);EXPECT(Slid<1);EXPECT(Long<UDiapasonRig::Thigh+UDiapasonRig::Shin+6);EXPECT(Fast<190);EXPECT(Least>120);
}
TEST(diapason_chain_takes_its_breath){
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* K=Pipe(R,End,0);if(!K){EXPECT(K);return;}Put(R,M,End+FVector(1800,0,0),180);
    EXPECT(R.Until(12,[&]{return K->Act==ADiapason::Draws&&K->Clock>.9f;},1/60.));K->Jam=.7f;R.Run(.1,1/60.);const uint8 Now=K->Act;const float Before=K->Shots;double t=0;while(K->Act==ADiapason::Spent&&t<9){R.Run(.1);t+=.1;}
    Note=Text("%s, begins to look again after %.1f s, notes %.0f",Word(Now),t,K->Shots-Before);EXPECT(Now==ADiapason::Spent);EXPECT(K->Shots==Before);EXPECT(t>2.4&&t<4);
}
TEST(diapason_leaves_its_reed){
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* K=Pipe(R,FVector(-4800,-1200,0),0);if(!K){EXPECT(K);return;}Put(R,M,FVector(-4500,-1000,0),180);R.Run(.1);
    K->Strike(M,1000);R.Run(1.6,1/60.);EXPECT(K->Hull<=0);ABoxCache* Box=nullptr;for(auto* C:R.Find<ABoxCache>())if(C->Kind==Haul::Wreck)Box=C;EXPECT(Box!=nullptr);if(!Box)return;
    std::string In;for(uint8 T:Box->Open)In+=Bench::Narrow(Haul::Things[T].Name)+", ";
    // It lies on its hub, the nose on the floor, not under it.
    const FVector Nose=K->Body->Pipe().TransformPosition(FVector(107,0,0));const double Floor=K->GetActorLocation().Z-78;
    Note=In+Text("pipe %.0f cm above the floor, nose %.0f cm",K->Body->Tall(),Nose.Z-Floor);
    EXPECT(Box->Open.Contains(uint8(Haul::Reed)));EXPECT(K->Body->Tall()>40&&K->Body->Tall()<62);EXPECT(Nose.Z-Floor>2&&Nose.Z-Floor<30);
}
TEST(diapason_minds_step_aside){
    // Computer couriers of two grades of skill, thirty metres away in the open. How many of them does the first note find?
    std::string W;int All[2]={},Sung=0;
    for(int Good=0;Good<2;Good++){
        int Hit=0,Notes=0;for(int k=0;k<6;k++){
            Raid R(NM_ListenServer,true,TEXT("?Bots=0"));auto* M=Alone(R);FVector P,A,B;if(!Field(R,2600,P,A,B)){EXPECT(!"no field");return;}Put(R,M,FVector(-9200,2990,480));R.Mode->Raw=true;FMath::RandInit(500+k*13+Good);
            ACourierMind::Send(R.W,3,k%3);R.Run(.4);ARunner* C=nullptr;ACourierMind* Mind=nullptr;for(auto* I:R.Find<ACourierMind>()){Mind=I;C=Cast<ARunner>(I->GetPawn());}
            if(!C||!Mind){EXPECT(C);return;}
            const FVector Ahead=(((A+B)*.5)-P).GetSafeNormal2D();Mind->Skill=Good?.9f:.2f;C->Hp=C->Maximum=100000;auto* K=Pipe(R,P,Ahead.Rotation().Yaw);C->SetActorLocation((A+B)*.5+FVector(0,0,96));C->SetActorRotation((-Ahead).Rotation());
            const int Had=C->Hp;for(double t=0;t<9&&K->Shots<1;t+=1/60.){K->Hull=ADiapason::Full;K->Dark=K->Torn=false;K->Cracked=K->Frayed=0;C->Buffer=0;R.W->Tick_(1/60.f);}
            for(int j=0;j<4;j++)R.W->Tick_(1/60.f);
            Notes+=K->Shots>0;Hit+=C->Hp<Had;
        }
        All[Good]=Hit;Sung+=Notes;W+=Text("%s: %d notes, %d hit; ",Good?"skilled":"clumsy",Notes,Hit);
    }
    Note=W;EXPECT(Sung>=10);EXPECT(All[1]<=3);EXPECT(All[1]<=All[0]);
}
TEST(diapason_minds_leave_its_light){
    // Its light lies on a computer courier who has cover near by. They go there before the note, and afterwards they do not search where it looks.
    int Hid=0,Notes=0,Hit=0;double After=0;
    for(int k=0;k<8;k++){
        Raid R(NM_ListenServer,true,TEXT("?Bots=0"));auto* M=Alone(R);FVector P,A,B;if(!Field(R,2600,P,A,B,24)){EXPECT(!"no field");return;}Put(R,M,FVector(-9200,2990,480));R.Mode->Raw=true;FMath::RandInit(700+k*11);
        ACourierMind::Send(R.W,3,k%3);R.Run(.4);ARunner* C=nullptr;ACourierMind* Mind=nullptr;for(auto* I:R.Find<ACourierMind>()){Mind=I;C=Cast<ARunner>(I->GetPawn());}if(!C||!Mind){EXPECT(C);return;}
        const FVector Ahead=(((A+B)*.5)-P).GetSafeNormal2D();Mind->Skill=.6f;C->Hp=C->Maximum=100000;auto* K=Pipe(R,P,Ahead.Rotation().Yaw);C->SetActorLocation(A+FVector(0,0,96));C->SetActorRotation((-Ahead).Rotation());
        bool Went=false,Lit=false;double Since=0;const int Had=C->Hp;
        for(double t=0;t<8;t+=1/60.){K->Hull=ADiapason::Full;K->Dark=K->Torn=false;K->Cracked=K->Frayed=0;C->Buffer=0;R.W->Tick_(1/60.f);if(K->Lights(C)){Lit=true;Since+=1/60.;}if(Lit&&Mind->Shuns())Went=true;}
        Hid+=Went;Notes+=K->Shots>0;Hit+=C->Hp<Had;After+=Since;EXPECT(R.Mode->Plans[2].Pipe.Get()==K||!Lit);
    }
    Note=Text("%d of 8 ran behind something, %d heard a note in eight seconds, %d were hit, the light was on them for %.1f s on average",Hid,Notes,Hit,After/8);EXPECT(Hid>=4);EXPECT(Hit<=4);
}
TEST(diapason_guest_sees_it){
    Raid R(NM_ListenServer,true);auto* M=Alone(R);auto* K=Pipe(R,End,0);if(!K){EXPECT(K);return;}Put(R,M,End+FVector(1800,30,0),180);const uint8 Before=K->Tale;
    EXPECT(R.Until(9,[&]{return K->Act==ADiapason::Draws&&K->Clock>1;},1/60.));const FVector Way=K->Bore().Vector(),To=(M->GetActorLocation()-K->Sight()).GetSafeNormal();const double Off=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Way|To,-1.,1.)));
    EXPECT(K->Tale!=Before);EXPECT(K->GetIsReplicated());EXPECT(K->Charge>.3f);EXPECT(Off<2);Note=Text("tale %d to %d, %.2f s until the note, the pipe points %.1f degrees beside them, sure %d",Before,K->Tale,K->Charge,Off,K->Sure);
}

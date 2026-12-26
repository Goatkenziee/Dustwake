// A whole raid with nobody at the keyboard: one person stands at the gate and cannot die, five crews of computer couriers play for themselves.
// The numbers say whether the place is alive: how many get out, how many fall and to whom, how much is carried away, who stands around stuck.
#include "stage.h"
#include "Raid.h"
#define private public
#include "Mind.h"
#undef private
using namespace Stage;
static void Soak(bool Hospital,int Seed,double Length,bool Raw=true){
    Raid R(NM_ListenServer,Hospital,TEXT("?Bots=1"));FMath::RandInit(Seed);
    R.Run(.1);Stage::Paths(UWalkMap::Of(R.Mode));R.Mode->Raw=Raw;
    // Whoever keeps the raid going stands where nobody meets them. Once they stood in the building, and a courier shot at somebody who cannot die for three minutes.
    ARunner* P;if(Hospital)P=Observer(R);else{R.Join(true);P=R.Man(0);P->Enter(0,0,0,0,0,false);P->Maximum=P->Hp=2000000000;}R.Run(6);
    auto* S=ARaidState::Of(R.Mode);const auto* Map=UWalkMap::Of(R.Mode);
    struct Track{FVector At,Was;double Still=0,Longest=0,Walked=0,Off=0;int Crew=0,Cargo=0,Kills=0,Downs=0,Life=-1;bool Down=false,Rode=false;double Out=-1;int Hp=0;ACourierMind::EJob Job;double Jobs[9]={};FVector Way[12];std::string How[12];int Steps=0,Low=0;FVector StuckAt;ACourierMind::EJob StuckIn=ACourierMind::Idle;};
    std::map<ARunner*,Track> All;for(auto* M:R.Find<ARunner>())if(M->Active&&M!=P){auto& T=All[M];T.At=T.Was=M->GetActorLocation();T.Crew=M->CrewId;}
    const size_t Guards=R.Find<ASentry>().size();
    int Out=0,Lost=0,Cargo=0,ByMen=0,ByGuards=0;double Clock=0,Wall=Bench::Edge?0:0;
    const auto Begin=std::chrono::steady_clock::now();
    std::string Trace;
    int Buried=0;
    if(const char* s=getenv("SOAK"))Length=atof(s);
    for(double t=0;t<Length;t+=1){
        // Ten looks a second at whether somebody has sunk into a wall or under a floor, with the way there.
        for(int k=0;k<10;k++){
            R.Run(.1,.05);
            for(auto& [M,T]:All)if(T.Out<0&&M->Active){
                if(M->Rides){T.Rode=true;continue;}                       // on the way out: the shaft is no floor, and nothing can happen to them any more
                const FVector F=M->GetActorLocation()-FVector(0,0,M->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());const int32 n=Map->At(F);auto* C=M->GetCharacterMovement();auto* Mind=Cast<ACourierMind>(M->GetController());
                const int s=T.Steps++%12;T.Way[s]=F;T.How[s]=Text("m%d v%.0f/%.0f thin%.1f loose%.1f job%d%s%s reel%.2f chain%d tumble%.2f skid%.2f half%.0f near%.0f",int(C->MovementMode),M->GetVelocity().Size2D(),M->GetVelocity().Z,Mind?Mind->Thin:0.f,Mind?Mind->Loose:0.f,Mind?int(Mind->Job):-1,M->bIsCrouched?" low":"",M->Towed?" TOWED":"",M->ReelTime,int(M->ChainKind),M->Tumble,M->Skid,M->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),[&]{double Q=999;for(auto& [O,U]:All)if(O!=M&&O->Active)Q=std::min(Q,FVector::Dist(O->GetActorLocation(),M->GetActorLocation()));return Q;}());
                {FHitResult H;if(R.W->SweepSingleByChannel(H,M->GetActorLocation(),M->GetActorLocation()+FVector(0,0,.5),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(M->GetCapsuleComponent()->GetScaledCapsuleRadius(),M->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),FCollisionQueryParams(NAME_None,false,M))&&H.bStartPenetrating){
                    const auto* Mesh=Cast<UStaticMeshComponent>(H.GetComponent());T.How[s]+=Text(" IN %s/%s by %.1f to %.2f %.2f %.2f",H.GetActor()?Bench::Narrow(*H.GetActor()->GetClass()->GetName()).c_str():"-",Mesh&&Mesh->GetStaticMesh()?Bench::Narrow(*Mesh->GetStaticMesh()->GetName()).c_str():"-",H.PenetrationDepth,H.Normal.X,H.Normal.Y,H.Normal.Z);}}
                const bool Under=n>=0&&Map->Spot(n).Z-F.Z>45&&FVector::Dist2D(Map->Spot(n),F)<140&&!C->IsFalling();
                T.Low=Under?T.Low+1:0;if(T.Low==5){Buried++;Trace+=Text("%6.1f crew %d UNDER THE FLOOR at %.0f %.0f %.0f, the floor is at %.0f. The way there:\n",Clock+k*.1,T.Crew,F.X,F.Y,F.Z,Map->Spot(n).Z);for(int j=std::max(0,T.Steps-12);j<T.Steps;j++)Trace+=Text("        %.0f %.0f %.0f %s\n",T.Way[j%12].X,T.Way[j%12].Y,T.Way[j%12].Z,T.How[j%12].c_str());}
            }
        }
        Clock+=1;P->TimeLeft=1e6;P->Hp=P->Maximum;
        int In=0;
        for(auto& [M,T]:All){
            if(T.Out>=0)continue;
            if(M->Dead_||!M->Active){T.Out=Clock;const bool Won=T.Rode||(M->Lift<=0&&!M->Dead_&&T.Hp>0&&M->LiftHere());(Won?Out:Lost)++;if(Won){Cargo+=T.Cargo;}
                Trace+=Text("%4.0f crew %d %s with %d things, stood still %.0f s at most\n",Clock,T.Crew,Won?"got out":"LOST",T.Cargo,T.Longest);continue;}
            In++;
            const int Life=M->Hp+M->Buffer;if(T.Life>Life)(Cast<ARunner>(M->HurtBy.Get())?ByMen:ByGuards)+=T.Life-Life;T.Life=Life;
            const FVector A=M->GetActorLocation();const double L=FVector::Dist2D(A,T.At);T.Walked+=L;T.At=A;
            auto* Mind=Cast<ACourierMind>(M->GetController());if(Mind){T.Jobs[Mind->Job]+=1;}
            const bool Wants=Mind&&Mind->Pace>0&&M->Fading<=0;
            if(Wants&&FVector::Dist2D(A,T.Was)<60){T.Still+=1;if(T.Still==9){
                const FVector F=A-FVector(0,0,M->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-2);const int32 n=Map->At(F);
                Trace+=Text("     STUCK %s feet %.0f %.0f %.0f map %.0f %.0f %.0f gap %.0f goal %.0f %.0f %.0f way %d/%d",M->GetName().Len()?"":"",F.X,F.Y,F.Z,n<0?0:Map->Spot(n).X,n<0?0:Map->Spot(n).Y,n<0?0:Map->Spot(n).Z,n<0?0:Map->Gap(n),Mind->Trail.Goal.X,Mind->Trail.Goal.Y,Mind->Trail.Goal.Z,Mind->Trail.Next,Mind->Trail.Way.Num());
                if(Mind->Trail.Next<Mind->Trail.Way.Num()){const FVector W=Mind->Trail.Way[Mind->Trail.Next];Trace+=Text(" next %.0f %.0f %.0f",W.X,W.Y,W.Z);}
                Trace+=" free";for(int q=0;q<8;q++){FHitResult H;const FVector Dir(FMath::Cos(q*PI/4),FMath::Sin(q*PI/4),0);const bool B=R.W->SweepSingleByObjectType(H,A+FVector(0,0,24),A+FVector(0,0,24)+Dir*150,FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeCapsule(34,70),FCollisionQueryParams(NAME_None,false,M));Trace+=Text(" %.0f",B?H.Distance:150);}
                Trace+=Text(" speed %.0f job %d pace %.1f lost %d\n",M->GetVelocity().Size2D(),Mind->Job,Mind->Pace,Mind->Trail.Lost);}if(T.Still>=6&&T.Still<30){auto* C=M->GetCharacterMovement();int Near=0;double Closest=999;for(auto* O:R.Find<ARunner>())if(O!=M&&O->Active){const double Q=FVector::Dist(O->GetActorLocation(),A);if(Q<Closest)Closest=Q;Near+=Q<200;}
                Trace+=Text("       .. %.0f at %.1f %.1f %.1f mode %d half %.0f v %.0f %.0f %.0f pace %.1f stuck %.1f pinned %.1f thin %.1f loose %.1f made %.0f roam %.1f way %d/%d job %d near %d %.0f skid %.1f reel %.1f lift %.1f crouch %d\n",Clock,A.X,A.Y,A.Z,int(C->MovementMode),M->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),M->GetVelocity().X,M->GetVelocity().Y,M->GetVelocity().Z,Mind->Pace,Mind->Stuck,Mind->Pinned,Mind->Thin,Mind->Loose,Mind->Made,Mind->Roam,Mind->Trail.Next,Mind->Trail.Way.Num(),int(Mind->Job),Near,Closest,M->Skid,M->ReelTime,M->Lift,int(M->bIsCrouched));
                {const auto* F=Mind->Foe.Get();const auto* E=Mind->Eye(F);const auto* G=Cast<ASentry>(F);double Mate=1e9;if(E)for(auto* O:R.Find<ARunner>())if(O!=M&&O->Active&&O->CrewId==M->CrewId){const FVector Eyes=M->ViewOrigin(),Dir=(E->At-Eyes).GetSafeNormal(),Off2=O->GetActorLocation()-Eyes;const double Along=Off2|Dir;if(Along>0&&Along<FVector::Dist(E->At,Eyes))Mate=std::min(Mate,(Off2-Dir*Along).Size());}
                Trace+=Text("          foe %s grade %d hull %d at %.0f %.0f %.0f far %.0f clear %d gone %.1f known %.1f react %.1f rest %.1f side %.1f gun %d rounds %d/%d slung %d reload %.1f heal %.1f sights %d quiet %.0f crew mate %.0f from the line, it hunts %d\n",F?Bench::Narrow(*F->GetClass()->GetName()).c_str():"-",G?G->Grade:-1,G?int(G->Hull):0,E?E->At.X:0,E?E->At.Y:0,E?E->At.Z:0,E?FVector::Dist2D(E->At,A):0,E?int(E->Clear):-1,E?E->Gone:0.f,E?E->Known:0.f,Mind->React,Mind->Rest,Mind->SideClock,M->GunId(),M->Magazine,M->Reserve,M->Slung.Num(),M->Reload,M->Heal,int(M->Aiming),Mind->Quiet,Mate>1e8?-1.:Mate,G?int(G->Chasing):-1);}}if(T.Still>T.Longest){T.Longest=T.Still;T.StuckAt=A;T.StuckIn=Mind->Job;}}else{T.Still=0;T.Was=A;}
            if(Map->At(A-FVector(0,0,M->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-6))<0){T.Off+=1;if(int(T.Off)%60==10){const auto C=M->GetCharacterMovement();FHitResult H;const FVector F=A-FVector(0,0,M->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());const bool Floor=R.W->LineTraceSingleByChannel(H,A,A-FVector(0,0,400),ECC_Pawn,FCollisionQueryParams(NAME_None,false,M));const auto* On=Floor?Cast<UStaticMeshComponent>(H.GetComponent()):nullptr;const auto* In=Site::RoomAt(A);
                Trace+=Text("%4.0f crew %d OFF THE MAP for %.0f s: feet %.0f %.0f %.0f mode %d speed %.0f, on %s %s %.0f below, room %s, job %d way %d/%d goal %.0f %.0f %.0f\n",Clock,T.Crew,T.Off,F.X,F.Y,F.Z,int(C->MovementMode),M->GetVelocity().Size2D(),Floor&&H.GetActor()?Bench::Narrow(*H.GetActor()->GetClass()->GetName()).c_str():"-",On&&On->GetStaticMesh()?Bench::Narrow(*On->GetStaticMesh()->GetName()).c_str():"-",Floor?H.Distance-M->GetCapsuleComponent()->GetScaledCapsuleHalfHeight():-1.,In?Bench::Narrow(In->Name).c_str():"none",Mind?int(Mind->Job):-1,Mind?Mind->Trail.Next:0,Mind?Mind->Trail.Way.Num():0,Mind?Mind->Trail.Goal.X:0.,Mind?Mind->Trail.Goal.Y:0.,Mind?Mind->Trail.Goal.Z:0.);}}
            if(M->Fading>0&&!T.Down){T.Downs++;T.Down=true;Trace+=Text("%4.0f crew %d down, %s\n",Clock,T.Crew,Cast<ARunner>(M->HurtBy.Get())?"courier":M->HurtBy.IsValid()?"guard":"?");}else if(M->Fading<=0&&T.Down){T.Down=false;Trace+=Text("%4.0f crew %d on their feet again\n",Clock,T.Crew);}
            T.Cargo=M->Cargo;T.Hp=M->Hp;
        }
        if(int(t)%60==59){int G=0;for(auto* E:R.Find<ASentry>())G+=E->Hull>0;Trace+=Text("---- %2.0f min: %d inside, %d out, %d lost, %d guards of %zu, %zu boxes, damage by couriers %d by guards %d\n",Clock/60,In,Out,Lost,G,Guards,R.Find<ABoxCache>().size(),ByMen,ByGuards);}
        if(!In)break;
    }
    const double Took=std::chrono::duration<double>(std::chrono::steady_clock::now()-Begin).count();
    double Walk=0,Worst=0,Off=0,Jobs[9]={},Sum=0;
    for(auto& [M,T]:All){Walk+=T.Walked/100;Off+=T.Off;if(T.Longest>8)Trace+=Text("stuck %.0f s at %.0f %.0f %.0f doing %d\n",T.Longest,T.StuckAt.X,T.StuckAt.Y,T.StuckAt.Z,T.StuckIn);Worst=std::max(Worst,T.Longest);for(int i=0;i<9;i++){Jobs[i]+=T.Jobs[i];Sum+=T.Jobs[i];}}
    int Dead=0;for(auto* E:R.Find<ASentry>())Dead+=E->Hull<=0;
    std::string J;const char* Names[]={"idle","follow","search","fight","cover","mend","rescue","leave","down"};for(int i=0;i<9;i++)J+=Text(" %s %.0f%%",Names[i],100*Jobs[i]/std::max(1.,Sum));
    std::printf("%s",Trace.c_str());
    Note=Text("%d out with %d things, %d lost, longest stuck %.0f s, off the map %.0f s, %.0f m each,%s, %.0f s played in %.0f",Out,Cargo,Lost,Worst,Off,Walk/std::max<size_t>(1,All.size()),J.c_str(),Clock,Took);
    if(Buried)Note+=Text(", %d under the floor",Buried);EXPECT(Buried==0);
    EXPECT(Worst<12);
}
TEST(soak_hospital_a){Soak(true,1,420);}
TEST(soak_hospital_b){Soak(true,2,420);}
TEST(soak_street_a){Soak(false,1,300);}
TEST(soak_street_b){Soak(false,2,300);}
TEST(soak_hospital_c){Soak(true,3,420);}
TEST(soak_hospital_d){Soak(true,4,420);}
// The whole twenty minutes with the rules a real run has.
TEST(soak_full_a){Soak(true,5,ARaidState::Span,false);}
TEST(soak_full_b){Soak(true,6,ARaidState::Span,false);}
// Any other dice: SEED=11 dustwake -only zz_soak_full
TEST(zz_soak_full){const char* S=std::getenv("SEED");Soak(true,S?std::atoi(S):7,ARaidState::Span,false);}

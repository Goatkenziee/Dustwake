// What moves on the guns from the new workshop. The clock runs at 240 pictures a second, so that nothing slips through between two of them.
#include "stage.h"
#include "Works.h"
#include "Arsenal.h"
#include "Crew.h"
#include "Raid.h"
#include "Components/StaticMeshComponent.h"
using namespace Stage;
static ARunner* Armed(Raid& R,int Slot){auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);auto* M=R.Man(0);for(TActorIterator<ASentry> I(R.W);I;++I)I->Hull=0;M->Tool=Slot<5?Slot%5:0;M->Kit=Slot>=5?Slot-4:0;M->Magazine=M->MagSize();M->Reserve=200;R.Run(1.2);return M;}
static double Back(const ARunner* M,int v){const auto* P=M->Works->View[v].Set->Find(TEXT("Bolt"));return (M->KnobPart[v]->GetRelativeLocation()-P->At)|P->Axis;}
static void Pull(Raid& R,ARunner* M){const FRotator Aim=R.Pilots[0]->GetControlRotation();M->Trigger(Aim,false,false);}

TEST(works_new_guns_are_in_the_hand){
    int Fine=0;for(int k=0;k<Arsenal::Count;k++){
        Raid R(NM_ListenServer,true);auto* M=Armed(R,k);if(!M->Works->Has(k))continue;Fine++;const std::string Who=Bench::Narrow(Arsenal::Set(k));
        for(int v=0;v<2;v++){
            const auto& V=M->Works->View[v];EXPECT(V.Set!=nullptr);if(!V.Set)continue;EXPECT(Who==Bench::Narrow(V.Set->Name));
            int Hung=0,Bare=0;for(const auto& H:V.Rest)if(H.Of){Hung++;Bare+=!H.Part->GetStaticMesh();}EXPECT(Hung==V.Set->Num-3);EXPECT(Bare==0);
            EXPECT(M->Shell[v]->GetStaticMesh()==Forged::Piece(V.Set->Name,TEXT("Body")));EXPECT(M->KnobPart[v]->GetStaticMesh()==Forged::Piece(V.Set->Name,TEXT("Bolt")));
            EXPECT(V.Column!=nullptr);
        }
        Note+=Who+" ";
        // And back to an old gun: nothing of the new one stays in the air.
        int Old=-1;for(int i=0;i<Arsenal::Count;i++)if(!M->Works->Has(i))Old=i;
        if(Old>=0){M->Tool=Old<5?Old:0;M->Kit=Old>=5?Old-4:0;R.Run(1.2);for(int v=0;v<2;v++)for(const auto& H:M->Works->View[v].Rest)EXPECT(H.Part->bHiddenInGame);EXPECT(M->KnobPart[1]->GetStaticMesh()==Crew::Piece(TEXT("GunBolt")));}
    }
    EXPECT(Fine>=1);
}
// The server lets a round come up to 35 ms early, so two of the first strokes may run into each other.
TEST(works_bolt_goes_back_with_every_shot){
    Raid R(NM_ListenServer,true);auto* M=Armed(R,3);if(!M->Works->Has(3))return;int Shots=0,Strokes=0;bool Out=false;double Far=0,Rest=0;
    for(int i=0;i<240*3/2;i++){if(i%4==0){const int Was=M->Magazine;Pull(R,M);Shots+=M->Magazine<Was;}R.W->Tick_(1/240.f);const double B=Back(M,1);Far=FMath::Max(Far,B);if(!Out&&B>2.6){Out=true;Strokes++;}else if(Out&&B<1.6)Out=false;}
    for(int i=0;i<240;i++)R.W->Tick_(1/240.f);Rest=Back(M,1);
    Note=Text("%d shots, %d strokes, %.1f cm back, %.2f at rest",Shots,Strokes,Far,Rest);EXPECT(Shots>15);EXPECT(FMath::Abs(Shots-Strokes)<=2);EXPECT(Far>3.5&&Far<6);EXPECT(Rest<.05);
}
TEST(works_last_round_leaves_it_open){
    Raid R(NM_ListenServer,true);auto* M=Armed(R,3);if(!M->Works->Has(3))return;M->Magazine=3;for(int i=0;i<240;i++){if(i%8==0)Pull(R,M);R.W->Tick_(1/240.f);}
    const double Open=Back(M,1);EXPECT(M->Magazine==0);EXPECT(Open>4);M->Reserve=100;M->Reload=0;M->Act(4);EXPECT(M->Reload>0);double Mid=0,Low=0;const auto* P=M->Works->View[1].Set->Find(TEXT("Mag"));
    for(int i=0;i<240*4&&(M->Reload>0||i<10);i++){R.W->Tick_(1/240.f);Low=FMath::Max(Low,FVector::Dist(M->MagPart[1]->GetRelativeLocation(),P->At));Mid=FMath::Max(Mid,Back(M,1));}
    R.Run(.6,1/120.);Note=Text("open %.1f, the magazine went %.0f cm away, afterwards the bolt is at %.2f and the magazine at %.2f, %d rounds",Open,Low,Back(M,1),FVector::Dist(M->MagPart[1]->GetRelativeLocation(),P->At),M->Magazine);
    EXPECT(Low>8);EXPECT(Back(M,1)<.05);EXPECT(FVector::Dist(M->MagPart[1]->GetRelativeLocation(),P->At)<.05);EXPECT(M->Magazine>20);
}
TEST(works_glass_counts_the_rounds){
    Raid R(NM_ListenServer,true);auto* M=Armed(R,3);if(!M->Works->Has(3))return;auto Level=[&]{for(const auto& H:M->Works->View[1].Rest)if(H.Move==FGunWorks::Level&&H.Of)return double(H.Part->GetRelativeScale3D().X);return -1.;};
    for(float Part:{1.f,.75f,.5f,.25f,.0f}){M->Magazine=int(M->MagSize()*Part);R.Run(1.5,1/60.);Note+=Text("%d: %.2f  ",M->Magazine,Level());EXPECT_NEAR(Level(),float(M->Magazine)/M->MagSize(),.03);}
}
TEST(works_finger_and_safety){
    Raid R(NM_ListenServer,true);auto* M=Armed(R,3);if(!M->Works->Has(3))return;R.Run(.5,1/60.);const float Calm=M->Works->Pull,Off=M->Works->Safe;Pull(R,M);R.Run(.05,1/120.);const float Tight=M->Works->Pull;
    M->RunBlend=1;for(int i=0;i<60;i++){M->RunBlend=1;M->Works->Tick(*M,1/60.f);}const float On=M->Works->Safe;Note=Text("trigger %.2f then %.2f, safety %.2f then %.2f",Calm,Tight,Off,On);
    EXPECT(Calm<.2f);EXPECT(Tight>.6f);EXPECT(Off<.1f);EXPECT(On>.9f);
}

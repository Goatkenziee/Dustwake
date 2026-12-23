// The six gates of the hospital: far enough apart, and nobody can shoot from one into another.
#include "stage.h"
#include "Walk.h"
using namespace Stage;
TEST(gates_do_not_see_each_other){
    Raid R(NM_ListenServer,true);auto* M=R.W->GetSubsystem<UWalkMap>();M->Finish();
    double Least=1e9;int Seen=0;std::string Where;
    const FCollisionObjectQueryParams Still(ECC_WorldStatic);
    for(int a=0;a<6;a++)for(int b=0;b<a;b++){
        double Way=1e9;bool See=false;
        for(int i=0;i<4;i++)for(int j=0;j<4;j++){const auto &A=Site::Starts[a*4+i],&B=Site::Starts[b*4+j];Way=std::min(Way,M->Far(A.At(60),B.At(60)));FHitResult H;See|=!R.W->LineTraceSingleByObjectType(H,A.At(150),B.At(150),Still,FCollisionQueryParams());}
        Least=std::min(Least,Way);Seen+=See;if(See||Way<5000)Where+=Text(" %d-%d %.0fm%s",a,b,Way/100,See?" SEEN":"");
    }
    EXPECT(Seen==0);EXPECT(Least>3500);
    for(int a=0;a<6;a++){const auto& A=Site::Starts[a*4];const auto* Q=Site::RoomAt(A.At(60));Where+=Text("  [%d %.0f %.0f %.0f yaw %.0f %s]",a,A.X,A.Y,A.Z,A.Yaw,Q?Bench::Narrow(Q->Name).c_str():"?");}
    Note=Text("closest two %.0f m by foot%s",Least/100,Where.c_str());
}

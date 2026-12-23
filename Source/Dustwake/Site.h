#pragma once
#include "CoreMinimal.h"
// The place a raid happens in. The old street keeps its numbers in the code. Saint Cecilia brings a table that its generator writes,
// so nothing here has to be measured by hand when a wall moves.
namespace Site {
struct FMark {
    double X,Y,Z,Yaw;int A,B;
    FVector At(double Up=0)const{return FVector(X,Y,Z+Up);}
    FRotator Turn()const{return FRotator(0,Yaw,0);}
};
struct FRoom {
    const TCHAR* Name;double X0,Y0,Z0,X1,Y1,Z1;int Kind,Style;   // Kind: 0 open air, 1 room, 2 hall, 3 the Stacks, 4 corridor
    bool Holds(const FVector& P,double Slack=25)const{return P.X>X0-Slack&&P.X<X1+Slack&&P.Y>Y0-Slack&&P.Y<Y1+Slack&&P.Z>Z0-40&&P.Z<Z1+Slack;}
    double Volume()const{return (X1-X0)*(Y1-Y0)*(Z1-Z0);}
};
#include "CeciliaMarks.inl"
// Set before a map loads, so that everything spawned in it already knows.
inline bool Hospital=false;
inline const FRoom* RoomAt(const FVector& P){
    const FRoom* Best=nullptr;
    // The outer walls are sixty thick. Whoever stands in a doorway there is in neither room by the numbers, so look a second time with longer arms.
    if(Hospital)for(double Arm=25;Arm<80&&!Best;Arm+=40)for(const FRoom& R:Rooms)if(R.Holds(P,Arm)&&(!Best||R.Volume()<Best->Volume()))Best=&R;
    return Best;
}
// Inside the walls people play in. The street ends at a wall nobody is meant to stand on.
inline bool Within(const FVector& P){return Hospital?RoomAt(P)!=nullptr:FMath::Abs(P.X)<11380&&FMath::Abs(P.Y)<11380;}
inline constexpr int Gates=UE_ARRAY_COUNT(Starts)/4;
}

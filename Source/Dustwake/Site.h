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
    const TCHAR* Name;double X0,Y0,Z0,X1,Y1,Z1;int Kind,Style;bool Dark;   // Kind: 0 open air, 1 room, 2 hall, 3 the Stacks, 4 corridor. Dark: hardly a lamp left alive in there
    bool Holds(const FVector& P,double Slack=25)const{return P.X>X0-Slack&&P.X<X1+Slack&&P.Y>Y0-Slack&&P.Y<Y1+Slack&&P.Z>Z0-40&&P.Z<Z1+Slack;}
    double Volume()const{return (X1-X0)*(Y1-Y0)*(Z1-Z0);}
};
// What lies on the floor: 1 glass, 2 plaster and broken tiles, 3 snow, 4 boards. R is how far it reaches.
struct FLitter{short X,Y,Z,R;unsigned char Kind;};
// Things that make a noise by themselves: 0 a tube lamp that flickers, 1 dripping water, 2 the piano, 3 a radio, 4 an organ, 5 a wheelchair, 6 a fan, 7 a glass roof, 8 a clock.
struct FHum{short X,Y,Z;unsigned char Kind;FVector At()const{return FVector(X,Y,Z);}};
#include "CeciliaMarks.inl"
// Set before a map loads, so that everything spawned in it already knows.
inline bool Hospital=false;
// The light of the hospital is calculated, and one of its units is ten candela. Every lamp the game itself makes in there is dimmed to match (RoomLight.cpp, Art/World/light.py).
inline float Glow(){return Hospital?.1f:1.f;}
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

#pragma once
#include "Components/InstancedStaticMeshComponent.h"

// Only moving stems use a separate movable batch. Roots never translate.
struct FDistrictWind {
    struct Patch { UInstancedStaticMeshComponent* Mesh=nullptr; TArray<FTransform> Roots; float Bend=1; };
    TMap<FString,Patch> Patches;
    float Accum=0;
    static float Force(float T){
        return .50f+.245f*FMath::Sin(T*1.127f-.6f)+.148f*FMath::Sin(T*2.73f)+.091f*FMath::Sin(T*.453f);
    }
    void Update(float D,float Now,const FVector& Eye){
        Accum+=D;
        if(Accum<.040f)return;
        Accum=0;
        for(auto& Pair:Patches){
            auto& P=Pair.Value;
            if(!P.Mesh||!P.Mesh->IsRegistered())continue;
            bool Changed=false;
            for(int i=0;i<P.Roots.Num();i++){
                const auto& Root=P.Roots[i];const auto Pos=Root.GetLocation();
                if(FVector::DistSquared(Pos,Eye)>FMath::Square(2050.))continue;
                const float Delay=Now-float((Pos.Y-.25*Pos.X)*.0014);
                const float Gust=Force(Delay);
                const double Angle=P.Bend*(2.3f+14.f*Gust+3.1f*Gust*FMath::Sin(Delay*7.1f+Pos.X*.011));
                auto Pose=Root;
                Pose.SetRotation(FQuat(FVector(.962,.273,0).GetSafeNormal(),FMath::DegreesToRadians(-Angle))*Root.GetRotation());
                P.Mesh->UpdateInstanceTransform(i,Pose,false,false,true);Changed=true;
            }
            if(Changed)P.Mesh->MarkRenderStateDirty();
        }
    }
};

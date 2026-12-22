#pragma once
#include "Palette.h"
namespace ChoirMix {
    // Negative uses a live scene. Positive values reproduce the same mix from the Listening Room.
    enum Place : int32 { Scene=-1, Street=0, Kiln, Horizon, Wall, Archive };
    void Play(ARelayPilot* Listener,ARunner* Source,int32 Tool,int32 Take,bool Covered,int32 Demo=Scene,int32 Serial=0);
    void Signal(AActor* Origin,FVector Where,bool Sky,bool Distress,bool Boss=false);
    void Landing(ARunner* Source,float Speed);
    void Dress(TArray<FSoftObjectPath>& Assets);
    bool FieldCue(AActor* Source,FVector At,int Slot,float Range,float Gain);
    void Step(ARunner* R,int32 Beat,bool Quiet);
}


#pragma once
#include "CoreMinimal.h"
#include "Forged.h"
class ARunner;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
// What moves on a gun from the workshop: bolt, trigger, magazine, the level in the witness glass, vents, pump, the lamp of the sight.
// The body, magazine and bolt sit in the courier's Shell, MagPart and KnobPart, like those of the older guns; all other parts are kept here.
struct FGunWorks {
    enum EMove:uint8 {Still,Trigger,Selector,Level,Vents,Pump,Spine,Wheel,Train,Lift,Hammer,Leaf,Dial,Lens,Lever,Arm,Pipe,Needle};
    struct FHung {UStaticMeshComponent* Part=nullptr;const Forged::FPart* Of=nullptr;EMove Move=Still;};
    struct FView {TArray<FHung> Rest;UMaterialInstanceDynamic* Column=nullptr;UMaterialInstanceDynamic* Iron=nullptr;const Forged::FSet* Set=nullptr;};
    FView View[2];                                             // 0 what everybody sees, 1 what is in front of its owner's eyes
    int32 Fine=0;                                              // which of them came out of the new workshop
    float Pull=0,Fill=1,FillRate=0,Since=9,Heat=0,Flash=0,Was=0,Safe=0;
    float Spin=0,SpinRate=0;int32 Shots=0;                     // the hand wheel of the RIPSAW-9 runs on after a burst, the train of the TOCSIN counts
    float Clear=0,ClearRate=0;                                 // the VIGIL: 0 the signal says no, 1 line clear
    bool Dry=false;                                            // the last round is gone and the bolt stays back
    bool Has(int32 Gun) const {return Fine>>Gun&1;}
    void Dress(ARunner& R,int32 v,int32 Gun);
    void Tick(ARunner& R,float D);
    void Place(ARunner& R,int32 v);
    double Slide(const ARunner& R) const;                      // centimetres the bolt or the pump is back right now, 0 when closed
    double Drum(const ARunner& R) const;                       // degrees the drum of the LITANY has turned on
    double Turned(const ARunner& R) const;                     // 0..1, how far the handle of the long rifle is up
    double Pumped(const ARunner& R) const;                     // centimetres the fore-end is back
    double Levered(const ARunner& R) const;                    // 0..1, how far the left hand has pulled the lever down
    FTransform Pulled(const ARunner& R,const FTransform& Hand) const;      // and where that takes the hand
    double Bolting(const ARunner& R) const;                    // 0..1: the right hand has left the grip and works the bolt
    FTransform Palm(const ARunner& R) const;                   // hand_r in gun space: round the grip, or away from it to work the bolt
};

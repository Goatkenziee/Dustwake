#pragma once
#include "CoreMinimal.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"

// Art direction values with their shipping defaults in code. Development builds can override any of them from a text file:
//   Dustwake.exe -Look=C:\path\look.txt      lines such as   Sun.Pitch=-17.5   Fog.Density=.03   B_Form.Tile=352,.28,1,0
namespace Look {
inline const TMap<FString,FString>& Table(){
    // The shipping look. Values missing here fall back to the defaults written beside each use.
    static TMap<FString,FString> Map={
        {TEXT("Fog.Density"),TEXT(".013")},{TEXT("Fog.Falloff"),TEXT(".13")},{TEXT("Fog.Start"),TEXT("300")},{TEXT("Fog.Limit"),TEXT(".9")},
        {TEXT("Fog.Colour"),TEXT(".20,.225,.25")},{TEXT("Fog.Sun"),TEXT(".95,.50,.21")},{TEXT("Fog.SunFocus"),TEXT("7")},{TEXT("Fog.Thick"),TEXT("1.5")},
        {TEXT("Sun.Power"),TEXT("27")},{TEXT("Sky.Power"),TEXT("3.4")},{TEXT("Post.Exposure"),TEXT(".02")},{TEXT("Post.Contrast"),TEXT("1.10")},
        {TEXT("M_Earth.Wet"),TEXT(".19")},{TEXT("M_Heaven.Cover"),TEXT(".45")},{TEXT("M_Heaven.Gain"),TEXT(".80")}};
#if !UE_BUILD_SHIPPING
    static bool Read=false;
    if(!Read){
        Read=true;FString File;TArray<FString> Lines;
        if(FParse::Value(FCommandLine::Get(),TEXT("Look="),File)&&FFileHelper::LoadFileToStringArray(Lines,*File)){
            for(const FString& L:Lines){
                FString K,V;
                if(!L.StartsWith(TEXT("#"))&&L.Split(TEXT("="),&K,&V))Map.Add(K.TrimStartAndEnd(),V.TrimStartAndEnd());
            }
            UE_LOG(LogTemp,Display,TEXT("LOOK %d overrides"),Map.Num());
        }
    }
#endif
    return Map;
}
inline float F(const TCHAR* Key,float Value){
    const FString* S=Table().Find(Key);
    return S?FCString::Atof(**S):Value;
}
inline bool Vec(const FString& Text,FLinearColor& Out){
    TArray<FString> P;Text.ParseIntoArray(P,TEXT(","));
    if(P.Num()<3)return false;
    Out=FLinearColor(FCString::Atof(*P[0]),FCString::Atof(*P[1]),FCString::Atof(*P[2]),P.Num()>3?FCString::Atof(*P[3]):1.f);
    return true;
}
inline FLinearColor V(const TCHAR* Key,FLinearColor Value){
    if(const FString* S=Table().Find(Key))Vec(*S,Value);
    return Value;
}
// Applies every "Name.Parameter=" line to a material made from the surface called Name.
inline void Skin(UMaterialInstanceDynamic* Mat,const TCHAR* Name){
    if(!Mat||Table().IsEmpty())return;
    const FString Head=FString(Name)+TEXT(".");
    for(const auto& P:Table())if(P.Key.StartsWith(Head)){
        FLinearColor C;
        if(Vec(P.Value,C))Mat->SetVectorParameterValue(FName(*P.Key.RightChop(Head.Len())),C);
        else Mat->SetScalarParameterValue(FName(*P.Key.RightChop(Head.Len())),FCString::Atof(*P.Value));
    }
}
}

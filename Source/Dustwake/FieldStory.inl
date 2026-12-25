// The story on the glass: the paper one has just read with C.'s answer under it, and the one line she has for a room. Part of Field.cpp.
void FSheet::Paper(){
    if(!Tale::Is(R->ContractId))return;
    if(R->Learned!=Face.Knew){Face.Knew=R->Learned;if(Face.Knew){Face.Sheet=0;Face.Says=-1;}}
    if(Face.Sheet>90)return;
    const auto& L=Tale::Of(R->ContractId);const FString Sheet(L.Found),Wire(L.Wire);
    Face.Sheet+=D;const float T=Face.Sheet,Turn=Sheet.Len()/36.f+2.4f,End=Turn+Wire.Len()/30.f+4.8f;if(T>End){Face.Sheet=99;Face.Hush=20;return;}
    // Whoever has to shoot sees through it.
    const bool Hot=R->Zoom||R->RecentShot>0||R->DamageGlow>.12f||Me->ShowBag;Face.Shy=FMath::FInterpTo(Face.Shy,Hot?1.f:0.f,D,8.f);
    const float A=Ease(T*4)*(1-FMath::SmoothStep(End-.9f,End,T))*FMath::Lerp(1.f,.16f,Face.Shy),Long=FMath::Min(660.f,W-(Thumbs?560.f:120.f)),X=W*.5f-Long*.5f,Y=Thumbs?96:H*.155f;
    const int32 Upper=RowsOf(Sheet,19,Long),Lower=RowsOf(Wire,19,Long-36);const float Tall=Upper*26+(T>Turn?Lower*26+22:0)+26;
    Pen.Smudge(X-10,Y-20,Long+20,Tall,46,Tone(Dark,.66f*A));Pen.Bar(X-16,Y-12,2.4f,Upper*26-2,Tone(Bone,.55f*A));
    Pen.Wrap(Sheet,X,Y,19,26,Long,Tone(Bone,A),Typed,-1,FMath::FloorToInt32(T*36));
    if(T>Turn){const float V=Y+Upper*26+18;Pen.Say(TEXT("C."),X,V,20,Tone(Amber,A),TypedStrong);Pen.Wrap(Wire,X+36,V,19,26,Long-36,Tone(Amber,A),Typed,-1,FMath::FloorToInt32((T-Turn-.5f)*30));Ear::Types(Me,Wire,FMath::FloorToInt32((T-D-Turn-.5f)*30),FMath::FloorToInt32((T-Turn-.5f)*30),.45f*(1-Face.Shy));}
}
void FSheet::Whisper(){
    // One line for a room, the first time in a lifetime that somebody stands in it. Never into a fight.
    Face.Hush-=D;
    if(Face.Says<0){
        if(!Site::Hospital||!Face.Room||Face.Hush>0||Face.Sheet<90||Face.Banner<7||Face.Place<1.3f||R->RecentShot>0||R->DamageGlow>.05f||R->Fading>0||R->Digging||R->Reading>0||R->Lift>0)return;
        const int32 i=Tale::Saying(Face.Room->Name);if(i<0||(Me->Profile->Heard>>i&1))return;
        Me->Profile->Heard|=int64(1)<<i;Face.Says=i;Face.Word=0;
    }
    Face.Word+=D;const FString Text=Tale::Line(Face.Says);const float T=Face.Word,End=Text.Len()/30.f+4.2f;if(T>End||R->Fading>0){Face.Says=-1;Face.Hush=26;return;}
    const bool Hot=R->Zoom||R->RecentShot>0||R->DamageGlow>.12f||Me->ShowBag;Face.Shy=FMath::FInterpTo(Face.Shy,Hot?1.f:0.f,D,8.f);
    const float A=(1-FMath::SmoothStep(End-.8f,End,T))*FMath::Lerp(1.f,.12f,Face.Shy),Room=FMath::Min(760.f,W-(Thumbs?560.f:200.f)),Long=FMath::Min(Room,Wide(Text,19,Typed)),X=W*.5f-(Long+36)*.5f,Y=Thumbs?118:H*.175f;
    Pen.Smudge(X-6,Y-14,Long+48,RowsOf(Text,19,Room)*26+2,34,Tone(Dark,.5f*A*Ease(T*4)));
    Pen.Say(TEXT("C."),X,Y,20,Tone(Amber,A),TypedStrong);Pen.Wrap(Text,X+36,Y,19,26,Room,Tone(Bone,A),Typed,-1,FMath::FloorToInt32((T-.35f)*30));Ear::Types(Me,Text,FMath::FloorToInt32((T-D-.35f)*30),FMath::FloorToInt32((T-.35f)*30),.30f*(1-Face.Shy));
}

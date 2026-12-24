// Everything the screen shows about wounds: the signs, the satchel, the wheel, and lying on the floor. Part of Field.cpp.
// The sign of all of it is our own: four red arms that do not touch, a dot between them, and a ring round it on black. Whoever is out of the raid has a broken ring.
void FSheet::Sign(float U,float V,float Size,const FLinearColor& C,bool Ring,float Beat){
    if(Ring){Pen.Disc(U,V,Size*1.08f,Tone(0x050706,.86f*C.A));Pen.Ring(U,V,Size*.85f,Size,0,2*PI,C);}
    const float In=Size*.21f,Out=Size*(Ring?.64f:.98f)*Beat,T=Size*.27f*Beat;
    for(int32 s:{-1,1}){Pen.Bar(s>0?U+In:U-Out,V-T*.5f,Out-In,T,C);Pen.Bar(U-T*.5f,s>0?V+In:V-Out,T,Out-In,C);}
    Pen.Disc(U,V,FMath::Max(1.f,Size*.12f),C);
}
void FSheet::Broken(float U,float V,float Size,const FLinearColor& C){
    // Two halves of a ring that slid apart along a crack.
    for(int32 s:{-1,1})Pen.Ring(U+s*Size*.13f,V-s*Size*.13f,Size*.78f,Size,s>0?.30f:PI+.30f,s>0?PI-.12f:2*PI-.12f,C);
    const FVector2D P[4]={{U+Size*.16f,V-Size*.98f},{U-Size*.13f,V-Size*.24f},{U+Size*.17f,V+Size*.20f},{U-Size*.15f,V+Size*.98f}};for(int32 i=0;i<3;i++)Pen.Line(P[i].X,P[i].Y,P[i+1].X,P[i+1].Y,Size*.13f,C);
}
void FSheet::Cure(int32 K,float U,float V,float Size,float A,bool Have){
    using namespace Physic;
    const FLinearColor Edge=Tone(Have?Bone:Muted,A*(Have?.95f:.5f)),Black=Tone(0x060807,A*.95f),Blood=Tone(Have?Red:Muted,A*(Have?1.f:.45f)),Blue=Tone(Have?Plated:Muted,A*(Have?1.f:.45f));const float s=Size;
    auto Box=[&](float X,float Y,float Dx,float Dy,const FLinearColor& In){Pen.Bar(U+(X-Dx*.5f)*s,V+(Y-Dy*.5f)*s,Dx*s,Dy*s,In);Pen.Frame(U+(X-Dx*.5f)*s,V+(Y-Dy*.5f)*s,Dx*s,Dy*s,1.3f,Edge);};
    if(K==Strip){                                           // a roll and its tail
        Box(.42f,.62f,1.05f,.36f,Black);Pen.Disc(U-.16f*s,V-.02f*s,.80f*s,Edge);Pen.Disc(U-.16f*s,V-.02f*s,.80f*s-1.3f,Black);Pen.Ring(U-.16f*s,V-.02f*s,.40f*s,.40f*s+1.2f,0,2*PI,Edge);Pen.Disc(U-.16f*s,V-.02f*s,.15f*s,Blood);
    }else if(K==Dressing||K==Field){                        // a black pad with the sign on it, and what it is tied with
        const float Wide1=K==Field?1.62f:1.32f;Box(0,0,2.1f,K==Field?.30f:.26f,Black);if(K==Field)Box(0,-.36f,2.1f,.22f,Black),Box(0,.36f,2.1f,.22f,Black);
        Box(0,0,Wide1,Wide1,Black);Sign(U,V,s*(K==Field?.62f:.50f),Blood,K==Field,1);
    }else if(K==Stim){                                      // a needle, half full
        auto At2=[&](float T){return FVector2D(U+(T*.72f-.02f)*s,V-(T*.72f-.02f)*s);};const auto P0=At2(-1.18f),P1=At2(-.62f),P2=At2(.52f),P3=At2(1.36f),P4=At2(.02f);
        Pen.Line(P2.X,P2.Y,P3.X,P3.Y,1.6f,Edge);Pen.Line(P0.X,P0.Y,P1.X,P1.Y,2.2f,Edge);Pen.Line(P0.X-.26f*s,P0.Y-.26f*s,P0.X+.26f*s,P0.Y+.26f*s,2.2f,Edge);
        Pen.Line(P1.X,P1.Y,P2.X,P2.Y,.66f*s,Edge);Pen.Line(P1.X+1,P1.Y-1,P2.X-1,P2.Y+1,.66f*s-2.6f,Black);Pen.Line(P4.X,P4.Y,P2.X-1,P2.Y+1,.66f*s-4.4f,Blood);
    }else if(K==Spray){                                     // a can, and what comes out of it
        Box(-.22f,.22f,.96f,1.36f,Black);Box(-.22f,-.62f,.50f,.30f,Black);Pen.Bar(U-.70f*s+1.3f,V+.10f*s,.96f*s-2.6f,.34f*s,Blood);
        for(int32 i=0;i<5;i++)Pen.Disc(U+(.38f+.21f*(i%3))*s,V-(.66f+.16f*((i*7)%4)-.16f)*s,(.06f+.02f*(i%2))*s+.4f,Edge);
    }else if(K==Cell){                                      // three bars of light behind glass
        Box(0,.10f,1.02f,1.56f,Black);for(int32 q:{-1,1})Pen.Bar(U+(q*.26f-.12f)*s,V-.92f*s,.24f*s,.24f*s,Edge);
        for(int32 i=0;i<3;i++)Pen.Bar(U-.33f*s,V+(.52f-i*.44f)*s,.66f*s,.28f*s,Blue);
    }else{                                                  // a spike with a grip, and a heart that starts again
        Pen.Line(U-.62f*s,V-.86f*s,U+.62f*s,V-.86f*s,.24f*s,Edge);Pen.Line(U,V-.86f*s,U,V+.18f*s,.30f*s,Edge);const FVector2D P[3]={{U-.13f*s,V+.10f*s},{U+.13f*s,V+.10f*s},{U,V+1.06f*s}};Pen.Shape(P,3,Edge);
        const float X[7]={-1.05f,-.52f,-.32f,-.08f,.20f,.40f,1.05f},Y[7]={.16f,.16f,-.20f,.62f,-.36f,.16f,.16f};for(int32 i=0;i<6;i++){Pen.Line(U+X[i]*s,V+Y[i]*s,U+X[i+1]*s,V+Y[i+1]*s,3.4f,Black);}for(int32 i=0;i<6;i++)Pen.Line(U+X[i]*s,V+Y[i]*s,U+X[i+1]*s,V+Y[i+1]*s,1.7f,Blood);
    }
}
// F held: the satchel is open, and the hand picks. Nothing else stops meanwhile.
void FSheet::Wheel(){
    Face.Wheel=FMath::Clamp(Face.Wheel+(Me->Wheel?D*9:-D*12),0.f,1.f);if(Face.Wheel<=0)return;
    const float X=W*.5f,Y=H*.5f,A=Face.Wheel,Far=(118+22*Ease(A)),Half=PI/6-.035f;
    // Black enough to be read in front of a bright window, and blackest in the middle, where the words are.
    Pen.Disc(X,Y,Far+46,Tone(0x050706,.46f*A));Pen.Disc(X,Y,Far-47,Tone(0x050706,.66f*A));Pen.Ring(X,Y,Far-46,Far+44,0,2*PI,Tone(Dark,.60f*A));
    for(int32 i=0;i<6;i++){
        const int32 K=Physic::Wheel[i],N=R->Has(K);const bool Can=K==Physic::Spray&&R->Canned>0,Have=N>0||Can,On=Me->WheelPick==i;const float T=i*PI/3,Out=On?6.f:0.f;
        Pen.Ring(X,Y,Far-42+Out,Far+40+Out,T-Half,T+Half,Tone(On?(Have?Amber:Red):Bone,(On?.34f:.08f)*A));if(On)Pen.Ring(X,Y,Far+40+Out,Far+43+Out,T-Half,T+Half,Tone(Have?Amber:Red,A));
        const float U=X+FMath::Sin(T)*(Far+Out),V=Y-FMath::Cos(T)*(Far+Out);Cure(K,U,V-6,15,A,Have);
        Pen.Say(Can?FString::Printf(TEXT("%d%%"),FMath::RoundToInt32(R->Canned*100/Physic::Of(K).Gives)):FString::FromInt(N),U,V+23,17,Tone(Have?Bone:Muted,A*(Have?1.f:.6f)),Strong,0);
    }
    if(Me->WheelPick>=0){
        const int32 K=Physic::Wheel[Me->WheelPick];const auto& It=Physic::Of(K);const bool Have=R->Has(K)>0||(K==Physic::Spray&&R->Canned>0);
        Pen.Say(FString(It.Name).ToUpper(),X,Y-14,21,Tone(Have?Bone:Muted,A),Strong,0,.03f);Pen.Wrap(Have?It.Does:TEXT("none left"),X,Y+8,14,17,126,Tone(Have?Bone:Red,.85f*A),Typed,0);
    }else Sign(X,Y,20,Tone(Red,.9f*A),true,1);
    if(!Thumbs){Pen.Smudge(X-104,Y+Far+54,208,26,16,Tone(0x050706,.66f*A));Pen.Say(TEXT("let go to use it"),X,Y+Far+67,17,Tone(Bone,A),Typed,0);}
}
// The hands are busy: what with, and how long still.
void FSheet::Busy(){
    if(!R->Tending||R->Fading>0)return;
    const float X=W*.5f,Y=H*.5f;const int32 K=R->Tending-1;const auto& It=Physic::Of(K);const bool Can=K==Physic::Spray;
    const float Part=Can?FMath::Clamp(R->Canned/It.Gives,0.f,1.f):R->TendPhase(),In=FMath::Min(1.f,R->TendAge*7);const int32 C=K==Physic::Cell?Plated:Red;
    Pen.Disc(X,Y,31,Tone(0x050706,.50f*In));Pen.Ring(X,Y,30,35,0,2*PI,Tone(Dark,.66f*In));Pen.Ring(X,Y,30.8f,34.2f,0,2*PI*Part,Tone(C,.96f*In));Cure(K,X,Y,14,In,true);
    Pen.Say(FString(It.Name).ToUpper(),X,Y+52,18,Tone(Bone,.95f*In),Strong,0,.05f);
    if(!Thumbs){const FString Name=Key(TEXT("F"),TEXT("UP"));const float A=Wide(TEXT("stop"),15,Plain),B=28;Cap(Name,X-(A+B)*.5f,Y+76,.7f*In,13);Pen.Say(TEXT("stop"),X-(A+B)*.5f+B,Y+76,15,Tone(Bone,.7f*In),Plain);}
}
// All of the satchel in one row, for the page of the pack.
void FSheet::Satchel(float X,float Y,float Long){
    const float Cell1=Long/int32(Physic::Kinds);
    for(int32 k=0;k<Physic::Kinds;k++){
        const int32 N=R->Has(k);const auto& It=Physic::Of(k);const float U=X+Cell1*(k+.5f);
        Pen.Frame(X+Cell1*k+2,Y-22,Cell1-4,60,1,Tone(Bone,N?.30f:.10f));Cure(k,U-12,Y,11,1,N>0);
        Pen.Say(FString::Printf(TEXT("%d"),N),U+13,Y,20,Tone(N?Bone:Muted,N?1.f:.5f),Strong);Pen.Say(FString::Printf(TEXT("of %d"),It.Most),U+25,Y+2,12,Tone(Muted,.7f),Plain);
        Pen.Say(It.Name,U,Y+27,12.5f,Tone(N?Bone:Muted,N?.9f:.5f),Plain,0);
    }
}
// On the floor. The sign beats like the heart does, and the ring is what is left.
void FSheet::Fallen(){
    if(R->Fading<=0){Face.Beat=0;return;}
    const float X=W*.5f,Y=H*.5f+30,Part=FMath::Clamp(R->Fading/FMath::Max(1.f,float(R->FadeSpan)),0.f,1.f);const bool Held=R->Recovery>0,Rise=R->CanRise(),Hope=R->Hope();const int32 C=Held?Verdigris:R->Steady?Amber:Red;
    // Two strokes and a pause, slower and slower.
    Face.Beat+=D*(.75f+.85f*Part);const float P=FMath::Fmod(Face.Beat,1.f),Pulse=1+.16f*FMath::Exp(-22*P)+(P>.24f?.11f*FMath::Exp(-20*(P-.24f)):0.f);
    Pen.Smudge(X-150,Y-60,300,176,70,Tone(Dark,.58f));
    Pen.Ring(X,Y,47,52,0,2*PI,Tone(Dark,.7f));Pen.Ring(X,Y,47.5f,51.5f,0,2*PI*Part,Tone(C,.95f));Sign(X,Y,34,Tone(C),true,Pulse);
    Pen.Count(FString::FromInt(FMath::CeilToInt32(R->Fading)),X,Y-74,38,Tone(C),Strong,0);
    const float V=Y+82;auto Hold=[&](const TCHAR* Name,const TCHAR* Word,float At1,float A){const float L=Wide(Word,19,Strong,.03f),K=Thumbs?0:FMath::Max(24.f,Wide(Name,16,Strong)+12)+10;if(!Thumbs)Cap(Name,X-(L+K)*.5f,At1,A);Pen.Say(Word,X-(L+K)*.5f+K,At1,19,Tone(Bone,A),Strong,-1,.03f);};
    if(Held){
        const bool Me1=R->Helper.Get()==R||!R->Helper.IsValid();Pen.Ring(X,Y,56,62,0,2*PI,Tone(Dark,.6f));Pen.Ring(X,Y,56.5f,61.5f,0,2*PI*R->Recovery,Tone(Verdigris));
        Pen.Say(Me1&&Rise?TEXT("HOLD ON"):TEXT("SOMEBODY HAS YOU"),X,V,20,Tone(Verdigris),Strong,0,.04f);
    }else{
        if(Rise)Hold(*Key(TEXT("F"),TEXT("UP")),TEXT("HOLD: HEART SPIKE"),V,1);
        const ARunner* Near=nullptr;double Best=1e9;for(TActorIterator<ARunner> I(R->GetWorld());I;++I)if(*I!=R&&I->Active&&I->Fading<=0&&R->CrewId&&I->CrewId==R->CrewId){const double L=FVector::Dist(I->GetActorLocation(),At);if(L<Best){Best=L;Near=*I;}}
        const FString Who=Near?Near->Alias?FString(ACourierMind::Name(Near->Alias)):FString(TEXT("Your mate")):FString();
        const FString Line=Near?FString::Printf(TEXT("%s is %d m away."),*Who,FMath::RoundToInt32(float(Best)/100)):Hope?Rise?FString(TEXT("Only once, and only you.")):FString(TEXT("Somebody can still get up.")):FString(TEXT("Nobody is coming."));
        const float V2=V+(Rise?28:0);Pen.Say(R->Steady?TEXT("The bleeding has stopped. ")+Line:Line,X,V2,17,Tone(Bone,.9f),Typed,0);
        if(!Thumbs)Hold(*Key(TEXT("G"),TEXT("DOWN")),TEXT("HOLD: LET GO"),V2+30,.55f);
        if(Me->LetGo>0){Pen.Bar(X-70,V2+47,140,3,Tone(Dark,.6f));Pen.Bar(X-70,V2+47,140*FMath::Clamp(Me->LetGo/1.2f,0.f,1.f),3,Tone(Red));}
    }
}

// The book of letters, page 12: on the left what has come so far, on the right the sheet that lies open. Part of Front.cpp.
// Typed with a machine whose letters do not all stand on the line. The answer is how far down it went.
float FFront::Leaf(const FString& Text,float X,float Y,float Wide,float Size,float Step,float Age,int32 Ink,float Alpha){
    return Y+Step*Pen.Wrap(Text,X,Y,Size,Step,Wide,Tone(Ink,Alpha),Typed,-1,FMath::FloorToInt32(FMath::Max(0.f,Age)*62));
}
void FFront::Letters(){
    const int32 Have=Mail(),Open=Me->Letter<0||Me->Letter>=Have?Have-1:Me->Letter;const bool Late=State&&State->Shut(),Asked=P->Chapter>=Tale::Count&&P->Freed==511;
    Title(TEXT("LETTERS"),Tone(Bone),P->Chapter>=Tale::Count?P->Nines?FString::Printf(TEXT("All answered. %d let go."),P->Nines*9):FString(TEXT("All answered but one.")):FString::Printf(TEXT("%d of %d answered."),P->Chapter,Tale::Count));
    if(Face.Sheet!=Open){Face.Sheet=Open;Face.SheetAge=P->Opened>Open?99.f:0.f;Ear::Unfold(Me);}
    const float Was=Face.SheetAge;Face.SheetAge+=D;if(P->Opened<Have&&Open==Have-1&&Face.SheetAge>1.2f){P->Opened=Have;Me->PendingViewSave=.5f;}
    // The list, the newest on top.
    const float Top=Tall?236:194,Lw=FMath::Min(330.f,W*.27f),Row=FMath::Min(Tall?38.f:33.f,(H-164-Top)/float(Tale::Count+1));float Y=Top;
    for(int32 i=Have-1;i>=0;i--){
        const float A=In(2+Have-1-i),G=Glow(301+i,Over(301+i,M-12,Y-Row*.5f,Lw+12,Row,i>=P->Opened?TEXT("Not read yet."):FString()));const bool This=i==Open,Now=i==P->Chapter&&i<Tale::Count;
        if(G>.01f||This)Pen.Fade(M-12,Y-Row*.5f,Lw+12,Row,Tone(Amber,(This?.24f:.16f*G)*A),Tone(Amber,0));if(This)Pen.Bar(M-12,Y-Row*.5f,4,Row,Tone(Amber,A));
        Pen.Say(i<Tale::Count?FString::FromInt(i+1):FString(TEXT("?")),M+20,Y,17,Tone(Muted,A),Plain,1);
        Pen.Say(i<Tale::Count?FString(Tale::Of(Tale::First+i).Name):FString(TEXT("A QUESTION")),M+34,Y,Tall?21:19,Tone(Bone,(This||Now?1.f:.72f)*A),Strong,-1,.03f);
        if(Now||(i==Tale::Count&&Asked))Pen.Diamond(M+Lw-10,Y,5,0,Tone(Amber,A));else if(i<Tale::Count){Pen.Line(M+Lw-16,Y,M+Lw-11,Y+5,1.8f,Tone(Verdigris,.9f*A));Pen.Line(M+Lw-11,Y+5,M+Lw-3,Y-6,1.8f,Tone(Verdigris,.9f*A));}
        Y+=Row;
    }
    // The sheet.
    const float X=M+Lw+(Tall?76.f:52.f),Wide=FMath::Min(680.f,W-M-X),Up=Tall?96:74,B=Ease(Face.SheetAge*3.2f),Pad=Tall?42:30;const bool Last=Open>=Tale::Count;
    const auto& L=Tale::Of(Tale::First+Open);const bool Done=!Last&&Open<P->Chapter;const float Size=Tall?20:18,Step=Tall?27:23.5f,Inner=Wide-Pad*2;
    const FString First=Last?FString(Asked?Tale::Asks:Tale::Opened):FString(L.Letter),Found=Done?FString(L.Found):FString(),After=Done?FString(L.After):FString();
    const int32 a=RowsOf(First,Size,Inner),b=Found.IsEmpty()?0:RowsOf(Found,Size-1,Inner-34),c=After.IsEmpty()?0:RowsOf(After,Size,Inner);
    const float Need=Pad+66+a*Step+(b?b*(Step-1)+56:0)+(c?c*Step+26:0)+Pad*.6f,High=FMath::Clamp(FMath::Max(Need,H*.46f),0.f,H-Up-84);const float Lift_=(1-B)*26;
    Pen.Smudge(X+6,Up+12+Lift_,Wide-12,High-8,26,Tone(0x000000,.55f*B));Pen.Fade(X,Up+Lift_,Wide,High,Tone(0xE8DFC9,.985f*B),Tone(0xCCBF9F,.985f*B),true);
    Pen.Fade(X,Up+Lift_,26,High,Tone(0x8D7A52,.26f*B),Tone(0x8D7A52,0));Pen.Fade(X+Wide-26,Up+Lift_,26,High,Tone(0x8D7A52,0),Tone(0x8D7A52,.26f*B));
    float V=Up+Pad+Lift_;const float Lx=X+Pad;
    Pen.Say(TEXT("DEAD LETTER OFFICE"),Lx,V,Tall?19:17,Tone(0x3A2D1C,.92f*B),Strong,-1,.14f);Pen.Say(TEXT("Relay 07"),Lx,V+20,15,Tone(0x5B4B33,.9f*B),Typed);
    Pen.Bar(Lx,V+36,Inner,1.6f,Tone(0x3A2D1C,.75f*B));Pen.Bar(Lx,V+40,Inner,1,Tone(0x3A2D1C,.45f*B));
    // The postmark, not quite straight and not quite inked.
    {const float Px=X+Wide-Pad-34,Py=V+6;const FLinearColor K=Tone(0x9A3B22,.62f*B);Pen.Ring(Px,Py,29,31.5f,0,5.7f,K);Pen.Ring(Px,Py,19,20.4f,.5f,2*PI,K);Pen.Say(Last?FString(TEXT("13")):FString::FromInt(Open+1),Px,Py+1,21,K,Heavy,0);for(int32 i=0;i<4;i++)Pen.Line(Px-92,Py-12+i*8,Px-38,Py-9+i*8,1.6f,Tone(0x9A3B22,.42f*B));}
    V+=66;const float Age=Face.SheetAge-.35f;Leaf(First,Lx,V,Inner,Size,Step,Age,0x1F1810,B);if(Was<90)Ear::Types(Me,First,FMath::FloorToInt32((Was-.35f)*62),FMath::FloorToInt32(Age*62));V+=a*Step;
    if(b){
        // What stood there, as one wrote it down in there.
        V+=12;const float Tall_=b*(Step-1)+28;Pen.Bar(Lx,V,Inner,Tall_,Tone(0xB9A981,.42f*B));Pen.Bar(Lx,V,3,Tall_,Tone(0x3A2D1C,.7f*B));Leaf(Found,Lx+20,V+22,Inner-34,Size-1,Step-1,99,0x2F2616,B);V+=Tall_+16;
    }
    if(c)Leaf(After,Lx,V+18,Inner,Size,Step,99,0x1F1810,B);
    // What one can do with it.
    const float Low=H-(Tall?100.f:84.f);
    if(Last&&Asked)Plate(320,TEXT("OPEN THE JARS"),TEXT("+1,500"),M,Low-54,Lw,TEXT("All nine go home, for good. Everything else you have stays yours, and there are always nine more."),4,true,true,46);
    Plate(0,TEXT("GO IN"),Late?Clock(State->Left()):FString(),M,Low,Lw*.62f,Late?TEXT("The doors are shut. Wait for the next run."):TEXT("Six crews, twenty-six minutes."),5,true,!Late&&!(Last&&Asked),46);Plate(1,TEXT("HOME"),TEXT(""),M+Lw*.62f+8,Low,Lw*.38f-8,TEXT(""),6);
}

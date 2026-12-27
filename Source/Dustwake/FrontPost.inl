// YOUR POST, page 14: the badge as large as a plate on the left, and three sheets beside it. One to draw it, one with everybody who wears it, and one with the badges of others. Part of Front.cpp.
void FFront::Medal(const FString& Text,float X,float Y,float R,float Alpha){const auto B=Badge::FBadge::Of(Text);if(B.Real())Badge::Draw(Pen,B.Look,X,Y,R,Alpha);else Badge::Blank(Pen,X,Y,R,Alpha);}
// Something one can write on. While it is being written on, it shows a mark at the end.
void FFront::Field(int32 Id,int32 Kind,const TCHAR* Name,const FString& Text,float X,float Y,float Wide_,const FString& Says,int32 Step,float High){
    const bool On=Me->Typing==Kind;const float A=In(Step),G=Glow(Id,Over(Id,X,Y-High*.5f,Wide_,High,Says)||On);
    Pen.Bar(X,Y-High*.5f,Wide_,High,Tone(Dark,(On?.86f:.58f)*A));if(G>.01f&&!On)Pen.Fade(X,Y-High*.5f,Wide_,High,Tone(Amber,.34f*G*A),Tone(Amber,.10f*G*A));Pen.Frame(X,Y-High*.5f,Wide_,High,On?2.f:1.2f,FMath::Lerp(Tone(Bone,.24f*A),Tone(Amber,.95f*A),G));
    const float L=Pen.Say(Name,X+14,Y,15,Tone(Muted,A),Strong,-1,.08f)+28;const FString Now=On?Me->Writing:Text;const float Size=Fit(Now,Kind==2?17:20,Wide_-L-24,Kind==2?Typed:Strong);
    const float To=X+L+Pen.Say(Now,X+L,Y,Size,Tone(On?Amber:Bone,A),Kind==2?Typed:Strong,-1);
    if(On&&FMath::Fmod(Face.Last,.9)<.55)Pen.Bar(To+3,Y-Size*.55f,2,Size*1.1f,Tone(Amber,A));
}
void FFront::Badges(){
    const auto Mine=Badge::FBadge::Of(P->Founded),Now=P->Own();const bool Has=Mine.Real(),Draws=Me->Sheet==0,Guest=!Has&&Now.Real()&&P->Wears>0;auto& Q=Me->Draft;      // Guest: the only badge they have was given to them
    Title(Has||!Draws?TEXT("YOUR POST"):TEXT("FOUND A POST"),Tone(Bone),Has||(Guest&&!Draws)?FString(TEXT("Everybody who wears it goes in for the others.")):FString(TEXT("People, and a badge. You draw it, and you wear number one.")));
    const float Top=Tall?232:186,Low=H-(Tall?104.f:94.f),Lw=FMath::Min(W*.29f,Tall?400.f:340.f),X=M+Lw+(Tall?56.f:40.f),Rw=FMath::Min(W-M-X,880.f);
    // ---- the badge itself. The light goes where the hand goes, and with nobody there it wanders.
    {
        const auto& B=Draws?Q:Now.Real()?Now:Q;const bool Gone=!Draws&&P->TakenBy>0&&Now.Real();const float A=In(1),U_=M+Lw*.5f,R=FMath::Min(Lw*.40f,(Low-Top-(Tall?178.f:132.f))*.5f),V=Top+R+(Tall?6.f:0.f);
        const FVector2D Hand=Me->Pad||MX<0?FVector2D(FMath::Sin(Face.Last*.7)*.7,.45+.3*FMath::Cos(Face.Last*.53)):FVector2D(FMath::Clamp((MX-U_)/600.,-1.,1.),FMath::Clamp((V-MY)/400.,-1.,1.));
        Face.Shine+=(Hand-Face.Shine)*FMath::Min(1.f,D*4);
        Pen.Smudge(U_-R*.9f,V-R*.62f,R*1.8f,R*1.72f,R*.34f,Tone(0x000000,.55f*A));
        if(Gone)Badge::Blank(Pen,U_,V,R*.92f,A);else Badge::Draw(Pen,B.Look,U_,V,R,A,true,Face.Shine);
        float Y=V+R+(Tall?46.f:32.f);Pen.Say(B.Name,U_,Y,Fit(B.Name,Tall?36:29,Lw,Heavy,.02f),Tone(Bone,A),Heavy,0,.02f);Y+=Tall?31:25;
        Pen.Say(B.Motto,U_,Y,Fit(B.Motto,Tall?17:15,Lw,Typed),Tone(Muted,A),Typed,0);Y+=Draws?(Tall?44:33):(Tall?33:26);
        if(Draws){
            // As it looks beside a name, which is how most people will ever see it.
            const float Long=Wide(TEXT("TAMSIN"),18,Strong);Badge::Draw(Pen,B.Look,U_-Long*.5f-46,Y,Tall?20:16,A);Badge::Draw(Pen,B.Look,U_-Long*.5f-10,Y,9,A);Pen.Say(TEXT("TAMSIN"),U_-Long*.5f+6,Y,18,Tone(Amber,A),Strong);
        }else Pen.Say(Gone?P->TakenBy<7?FString::Printf(TEXT("%s have it"),*Badge::OfCrew(P->TakenBy).Name):FString(TEXT("Something in there wears it")):B.Number?FString::Printf(TEXT("NUMBER %d"),B.Number):FString(TEXT("NOT FOUNDED YET")),U_,Y,16,Tone(Gone?Red:Amber,A),Strong,0,.06f);
        if(!Draws&&Now.Real())Field(433,4,TEXT("YOU ARE"),Now.Owner,M,Y+(Tall?38.f:31.f),Lw,TEXT("How the others read you. It costs nothing."),1,Tall?40:32);
    }
    // ---- three sheets
    int32 n=2;const float Tb=Tall?42:34,Tw=(Rw-16)/3;const TCHAR* Tabs[]={TEXT("THE BADGE"),TEXT("WHO WEARS IT"),TEXT("BADGES OF OTHERS")};
    for(int32 i=0;i<3;i++){
        const FString Many=i==1&&P->Roster.Num()?FString::FromInt(P->Roster.Num()+1):i==2&&P->Board.Num()?FString::FromInt(P->Board.Num()):FString();
        Plate(400+i,Tabs[i],Many,X+i*(Tw+8),Top-8,Tw,i==0?FString(TEXT("Metal, enamel, a sign.")):i==1?FString(TEXT("Two of them go in with you.")):FString(TEXT("What you took off the fallen, and what the six crews think of you.")),n++,true,Me->Sheet==i,Tb);
    }
    const float Y0=Top+Tb*.5f+(Tall?26.f:14.f);
    if(Me->Sheet==0){
        const float Gap=Tall?26:18,C=(Rw-Gap)*.5f,St=FMath::Min((Low-Y0)/7,Tall?52.f:46.f),Ph=St-(Tall?10.f:6.f);const auto& L=Q.Look;
        const TCHAR* Names[]={TEXT("SHAPE"),TEXT("PATTERN"),TEXT("SIGN"),TEXT("METAL"),TEXT("COLOUR"),TEXT("SECOND"),TEXT("SIGN IN")};
        const TCHAR* Values[]={Badge::ShapeName(L.Shape),Badge::FieldName(L.Field),Badge::SignName(L.Sign),Badge::MetalName(L.Metal),Badge::PaintName(L.Ground),Badge::PaintName(L.Second),L.Figure==Badge::Bare?TEXT("BARE METAL"):Badge::PaintName(L.Figure)};
        for(int32 i=0;i<7;i++){
            const float Y=Y0+St*(i+.5f),A=In(n);const bool Dull=i==5&&L.Field==0;
            Pen.Bar(X,Y-Ph*.5f,C,Ph,Tone(Dark,.58f*A));Pen.Say(Names[i],X+14,Y,15,Tone(Muted,A),Strong,-1,.08f);
            const float Bw=Ph*1.25f,Vx=X+C-2*Bw-10;Pen.Say(Values[i],Vx,Y,Fit(Values[i],19,Vx-X-118,Strong,.02f),Tone(Dull?Muted:Bone,(Dull?.5f:1.f)*A),Strong,1,.02f);
            if(i>=3){const FLinearColor K=i==3?Badge::Metal(L.Metal):i==6&&L.Figure==Badge::Bare?Badge::Metal(L.Metal):Badge::Paint(i==4?L.Ground:i==5?L.Second:L.Figure);FLinearColor Ink=K;Ink.A=(Dull?.3f:1.f)*A;Pen.Disc(X+96,Y,Ph*.24f+1.4f,Tone(Bone,.5f*A));Pen.Disc(X+96,Y,Ph*.24f,Ink);}
            for(int32 s=0;s<2;s++){
                const float Bx=X+C-(2-s)*Bw,G=Glow(410+2*i+s,Over(410+2*i+s,Bx,Y-Ph*.5f,Bw,Ph,i==5&&Dull?FString(TEXT("A plain ground has no second colour.")):FString(TEXT("One after the other."))));
                if(G>.01f)Pen.Bar(Bx,Y-Ph*.5f,Bw,Ph,Tone(Amber,.36f*G*A));const float Ax=Bx+Bw*.5f,k=s?1.f:-1.f;const FVector2D T[3]={{Ax+k*6.,double(Y)},{Ax-k*5.,Y-7.},{Ax-k*5.,Y+7.}};Pen.Shape(T,3,FMath::Lerp(Tone(Bone,.75f*A),Tone(Amber,A),G));
            }
        }
        n++;const float U_=X+C+Gap;float Y=Y0+St*.5f;
        Field(427,1,TEXT("NAME"),Q.Name,U_,Y,C,TEXT("Up to sixteen letters. Click, and write."),n++,Ph);Y+=St;
        Field(428,2,TEXT("WORDS"),Q.Motto,U_,Y,C,TEXT("What you say when somebody asks who you are."),n++,Ph);Y+=St;
        if(Has)Field(433,4,TEXT("YOU ARE"),Mine.Owner,U_,Y,C,TEXT("How the others read you. It costs nothing."),n++,Ph);
        else{const FString Free_=Badge::Reads(L)?TEXT("It costs nothing. You can change it later."):TEXT("From afar nobody could read that sign.");Pen.Say(Free_,U_+2,Y,Fit(Free_,Tall?16:14,C-4,Typed),Tone(Badge::Reads(L)?Muted:Red,In(n)),Typed);}
        Y+=St*1.12f;Head(TEXT("DICE"),U_,Y,In(n));Y+=St*.86f;const float Dw=(C-16)/3;
        Plate(424,TEXT("LOOK"),TEXT(""),U_,Y,Dw,TEXT("Another badge, out of nowhere."),n++,true,false,Ph);Plate(425,TEXT("NAME"),TEXT(""),U_+Dw+8,Y,Dw,TEXT("Another name."),n++,true,false,Ph);Plate(426,TEXT("WORDS"),TEXT(""),U_+2*(Dw+8),Y,Dw,TEXT("Other words."),n++,true,false,Ph);
        Y=Y0+St*6.5f;const bool Good=Badge::Reads(L),Same=Has&&L==Mine.Look&&Q.Name==Mine.Name&&Q.Motto==Mine.Motto,Can=Good&&!Same&&(!Has||P->Scrip>=150);
        // Whoever has none yet may have been given one: the letters from a friend belong here as well.
        if(!Has)Plate(431,TEXT("I WAS GIVEN ONE"),FString(),U_,Y-St,C,TEXT("Paste the letters somebody sent you."),n++,true,false,Ph);
        else if(!Good)Pen.Say(TEXT("From afar nobody could read that sign."),U_+2,Y-St*.80f,Tall?16:14,Tone(Red,In(n)),Typed);
        Plate(429,Has?Same?TEXT("STRUCK LIKE THIS"):TEXT("STRIKE IT ANEW"):TEXT("FOUND IT"),Has&&!Same?Money(150):FString(),U_,Y,C,Has?FString(TEXT("For everybody who wears one. The numbers stay.")):FString(TEXT("Number one is yours.")),n++,Can,Can,Ph+4);
    }else if(Me->Sheet==1){
        const float Gap=14,C=(Rw-Gap)*.5f,St=FMath::Min((Low-Y0-(Tall?150.f:104.f))/6,Tall?56.f:42.f),Ph=St-(Tall?8.f:5.f);
        if(Guest)Pen.Wrap(FString::Printf(TEXT("You are number %d of %s. Whoever founded it gives out the numbers. You can still found a Post of your own, on the first sheet."),Now.Number,*Now.Name),X,Y0+20,18,26,Rw*.8f,Tone(Bone,In(n)),Typed);
        else if(!Has)Pen.Wrap(TEXT("Nobody yet. Draw a badge first, then bring somebody home. Whoever walks out of there with you can have the next number."),X,Y0+20,18,26,Rw*.8f,Tone(Bone,In(n)),Typed);
        else if(!P->Roster.Num())Pen.Wrap(TEXT("Only you, so far. When somebody walks out of there with you, the page at the end lets you give them a badge. They come along the next time, by name."),X,Y0+20,18,26,Rw*.8f,Tone(Bone,In(n)),Typed);
        for(int32 i=0;i<P->Roster.Num()&&i<12;i++){
            const auto F=Badge::FMember::Of(P->Roster[i]);const float Px=X+(i%2)*(C+Gap),Y=Y0+St*(i/2+.5f),A=In(n);const bool Lost=F.State==Badge::FMember::Taken,Along=F.State==Badge::FMember::Along,Self=F.State==Badge::FMember::Free;
            const FString State_=Lost?TEXT("STILL IN THERE"):Along?TEXT("COMES ALONG"):Self?TEXT("A FRIEND"):TEXT("AT HOME"),Says=Lost?FString(TEXT("Something in there wears that badge now. Break it, and bring the badge home.")):Self?FString(TEXT("They have a game of their own. Go in with them through the door of one of you.")):Along?FString::Printf(TEXT("Home with you %d times. Their hands get steadier every time."),F.Raids):FString(TEXT("They wait for a word from you. Two can come along."));
            Plate(440+i,FString(),FString(),Px,Y,C,Says,n,!Lost&&!Self,false,Ph);
            if(Lost)Badge::Blank(Pen,Px+Ph*.5f+4,Y,Ph*.34f,A);else Badge::Draw(Pen,Mine.Look,Px+Ph*.5f+4,Y,Ph*.36f,A);
            const float Tx=Px+Ph+10;const float Sw=Wide(State_,15,Strong,.05f)+26;Pen.Say(F.Name,Tx,Y-Ph*.19f,Fit(F.Name,FMath::Min(19.f,Ph*.50f),Px+C-Sw-Tx,Strong,.03f),Tone(Lost?Muted:Bone,A),Strong,-1,.03f);Pen.Say(FString::Printf(TEXT("number %d"),F.Number),Tx,Y+Ph*.25f,FMath::Min(13.f,Ph*.36f),Tone(Muted,A),Typed);
            Pen.Say(State_,Px+C-14,Y,15,Tone(Lost?Red:Along?Amber:Self?Verdigris:Muted,A),Strong,1,.05f);
        }
        const float Pl=Tall?44:36;float Y=Low-Pl*.5f-(Tall?52.f:40.f);
        if(!Me->Slip.IsEmpty()&&Me->Typing!=5&&Me->Typing!=3){Pen.Bar(X,Y-Pl*.5f,Rw,Pl,Tone(Dark,.7f));Pen.Say(Me->Slip,X+10,Y,Fit(Me->Slip,Tall?17:15,Rw-20,Typed),Tone(Verdigris),Typed);}
        else if(Me->Typing==5)Field(435,5,TEXT("THEIR NAME"),FString(),X,Y,Rw,TEXT("Write it, then ENTER."),0,Pl);
        else if(Me->Typing==3)Field(435,3,TEXT("THE LETTERS"),FString(),X,Y,Rw,TEXT("CTRL and V, or by hand. Then ENTER."),0,Pl);
        else if(P->TakenBy)Plate(434,TEXT("STRIKE A NEW ONE FOR YOURSELF"),Money(60),X,Y,Rw,TEXT("The old one stays wherever it is, and means nothing any more."),n++,P->Scrip>=60,P->Scrip>=60,Pl);
        else if(P->Given.Num())Plate(432,TEXT("WEAR ANOTHER ONE"),FString::Printf(TEXT("%d of %d"),P->Wears+1,P->Given.Num()+1),X,Y,Rw,TEXT("Under somebody else's badge you go in with their people, not with yours."),n++,true,false,Pl);
        Y=Low-Pl*.5f+(Tall?2.f:4.f);
        Plate(430,TEXT("A BADGE FOR A FRIEND"),FString(),X,Y,C,TEXT("The next number, as a row of letters you can send them."),n++,Has&&P->Roster.Num()<12,false,Pl);Plate(431,TEXT("I WAS GIVEN ONE"),FString(),X+C+Gap,Y,C,TEXT("Paste the letters somebody sent you."),n++,true,false,Pl);
    }else{
        const float Gap=Tall?34:24,C=(Rw-Gap)*.60f,E=Rw-C-Gap,Wall=P->Trophies.Num()?(Tall?88.f:58.f):0.f;const int32 Rows=8;const float St=FMath::Min((Low-Y0-26-Wall)/Rows,Tall?52.f:38.f),Ph=St-(Tall?8.f:4.f);
        Head(TEXT("ON YOUR TABLE"),X,Y0+6,In(n));Rule(X,Y0+20,C,In(n));
        if(!P->Board.Num())Pen.Wrap(TEXT("Nothing. Whoever falls in there leaves a badge with everything else. Take it along, and here you decide: back to where it belongs, or onto your wall."),X,Y0+44,16,23,C,Tone(Bone,.85f*In(n)),Typed);
        for(int32 i=0;i<P->Board.Num()&&i<Rows;i++){
            const auto B=Badge::FBadge::Of(P->Board[i]);const float Y=Y0+26+St*(i+.5f),A=In(n),Bk=Tall?92:78,Kp=Tall?74:62;
            Badge::Draw(Pen,B.Look,X+Ph*.5f,Y,Ph*.42f,A);const float Tx=X+Ph+10,Tw_=C-Kp-Bk-(Tall?30.f:24.f)-Ph-10;const FString Whose=B.Owner.IsEmpty()?FString(TEXT("SOMEBODY")):B.Owner;Pen.Say(Whose,Tx,Y-(Tall?8.f:6.5f),Fit(Whose,Tall?18:16,Tw_,Strong,.03f),Tone(Bone,A),Strong,-1,.03f);Pen.Say(B.Name,Tx,Y+(Tall?11.f:8.f),Fit(B.Name,13,Tw_,Typed),Tone(Muted,A),Typed);
            Plate(461+2*i,TEXT("KEEP"),FString(),X+C-Kp,Y,Kp,B.Seal<=6?FString::Printf(TEXT("Onto your wall. %s will hear of it."),*B.Name):FString(TEXT("Onto your wall.")),n,true,false,Ph);
            Plate(460+2*i,TEXT("RETURN"),FString(),X+C-Kp-8-Bk-(Tall?14.f:8.f),Y,Bk+(Tall?14.f:8.f),B.Seal<=6?FString::Printf(TEXT("Back to %s. 30 scrip, and they do not forget it."),*B.Name):FString(TEXT("Into their hand, when they are on this line.")),n,true,false,Ph);
        }
        const float U_=X+C+Gap;Head(TEXT("THE SIX CREWS"),U_,Y0+6,In(n+1));Rule(U_,Y0+20,E,In(n+1));const float Cs=FMath::Min((Low-Y0-26-Wall)/6,Tall?58.f:42.f);
        for(int32 c=1;c<=6;c++){
            const auto& B=Badge::OfCrew(c);const float Y=Y0+26+Cs*(c-.5f),A=In(n+1);const int32 v=P->Ties.IsValidIndex(c)?P->Ties[c]:0;Badge::Draw(Pen,B.Look,U_+17,Y,Tall?17:14,A);
            Pen.Say(B.Name,U_+44,Y-(Tall?10.f:8.f),Fit(B.Name,16,E-44,Strong,.02f),Tone(Bone,A),Strong,-1,.02f);
            for(int32 k=-3;k<=3;k++){const float Bx=U_+44+(k+3)*17;const bool On=(v>0&&k>0&&k<=v)||(v<0&&k<0&&k>=v);if(!k)Pen.Bar(Bx+5,Y+3,2,12,Tone(Bone,.8f*A));else Pen.Bar(Bx,Y+6,13,6,On?Tone(k>0?Verdigris:Red,A):Tone(Bone,.18f*A));}
            Pen.Say(v>=3?TEXT("friends"):v==2?TEXT("trust you"):v==1?TEXT("know you"):v==0?TEXT("strangers"):v==-1?TEXT("careful"):v==-2?TEXT("angry"):TEXT("never again"),U_+E,Y+8,13,Tone(v>0?Verdigris:v<0?Red:Muted,A),Typed,1);
        }
        if(Wall>0){const float Y=Low-Wall*.5f+4;Head(TEXT("ON YOUR WALL"),X,Y-(Tall?22.f:15.f),In(n+1));const float R=Tall?16:12,Sp=FMath::Min(R*2+6,Rw/FMath::Max(1,P->Trophies.Num()));for(int32 i=0;i<P->Trophies.Num();i++)Medal(P->Trophies[i],X+R+i*Sp,Y+(Tall?12.f:11.f),R,In(n+1));}
        n+=2;
    }
    // Somebody in the same session holds one out.
    if(Me->Offers.Num()){
        const auto B=Badge::FBadge::Of(Me->Offers[0]);const float Y=Low+(Tall?34.f:24.f),Ph=Tall?36:30;Badge::Draw(Pen,B.Look,M+16,Y,15,1);Pen.Say(FString::Printf(TEXT("%s: number %d for you."),*B.Name,B.Number),M+40,Y,17,Tone(Amber),Strong);
        Plate(484,TEXT("TAKE IT"),FString(),X,Y,150,TEXT("You wear it from now on."),0,true,true,Ph);Plate(485,TEXT("NO"),FString(),X+158,Y,80,TEXT("They will understand."),0,true,false,Ph);
    }
    Plate(1,TEXT("HOME"),TEXT(""),W-M-146,Low+(Tall?34.f:24.f),146,TEXT(""),n,true,false,Tall?38:30);
}

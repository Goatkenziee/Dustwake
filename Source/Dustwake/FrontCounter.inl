// The lost property office, page 13: on the left what lies behind the window, on the right three slips that ask for something. Part of Front.cpp.
void FFront::Office(){
    int32 Mine=0;for(int32 i=0;i<P->Kept.Num();i++)Mine+=P->KeptFor.IsValidIndex(i)&&P->KeptFor[i]>0;
    Title(TEXT("LOST PROPERTY"),Tone(Bone),Mine?FString(TEXT("Something of yours has come in.")):P->Served?FString::Printf(TEXT("Everything here belonged to somebody. %d slips filled so far."),P->Served):FString(TEXT("Everything here belonged to somebody.")));
    const float Top=Tall?232:186,Low=H-(Tall?122.f:84.f),Lw=FMath::Min(Tall?450.f:400.f,W*.40f);const int32 Rows=Counter::Goods+(Mine?Mine:0),Heads=Mine?2:1;
    // Every row gets the same room, so that nothing is pushed off the sheet when one's own guns lie there as well.
    const float St=FMath::Min(Tall?54.f:44.f,(Low-Top-Heads*30.f-52.f)/float(Rows)),Ph=St-(Tall?8.f:5.f);float Y=Top;int32 n=1;
    if(Mine){
        Head(TEXT("YOURS"),M,Y);Rule(M,Y+15,Lw);Y+=26+St*.5f;
        for(int32 i=0;i<P->Kept.Num();i++)if(P->KeptFor.IsValidIndex(i)&&P->KeptFor[i]>0){
            const int32 Cost=Counter::Fee(P->Kept[i]),Left=Counter::Waits-P->KeptFor[i];const auto B=Smith::FBuild::Of(P->Kept[i]);int32 On=0;for(const uint8 k:B.Part)On+=k>0;
            Plate(150+i,FString::Printf(TEXT("YOUR %s"),Arsenal::Name(B.Gun)),Money(Cost),M,Y,Lw,FString::Printf(TEXT("%s %s"),On?TEXT("Found on the tracks, with everything that was on it."):TEXT("Found on the tracks."),Left>0?TEXT("It waits a little longer."):TEXT("After the next raid it belongs to the house.")),n++,P->Scrip>=Cost,P->Scrip>=Cost,Ph);Y+=St;
        }
        Y+=30-St*.5f+4;
    }
    Head(TEXT("BEHIND THE WINDOW"),M,Y);Rule(M,Y+15,Lw);Y+=26+St*.5f;
    for(int32 i=0;i<Counter::Goods;i++){
        const auto G=Counter::Good(P->Luck,i);const bool Gone=P->Sold>>i&1,Can=!Gone&&P->Scrip>=G.Price;
        Plate(141+i,FString(Counter::Name(G)).ToUpper(),Gone?FString(TEXT("GONE")):Money(G.Price),M,Y,Lw,Gone?FString(TEXT("Something else will lie there after the next raid.")):G.Ware==Counter::Medicine?FString::Printf(TEXT("Goes along into the next raid: %s."),Counter::Line(G)):FString(Counter::Line(G)),n++,Can,false,Ph);Y+=St;
    }
    // What is already in the coat for next time.
    if(P->Extra){FString In_;for(const int32 k:{P->Extra&7,P->Extra>>3&7})if(k)In_+=(In_.IsEmpty()?TEXT(""):TEXT(", "))+FString(Physic::Of(k-1).Name);Pen.Say(FString::Printf(TEXT("In your coat for the next raid: %s."),*In_),M,FMath::Min(Y-St*.5f+16,Low-4),Tall?17:15,Tone(Verdigris),Typed);}

    // Three slips on nails. Each has its own hand and hangs a little differently.
    const float X=M+Lw+(Tall?64.f:36.f),Rw=FMath::Min(W-M-X,620.f),Gap=Tall?16:9,High=(Low-Top+16-2*Gap)/3,Pad=Tall?20:12;
    for(int32 i=0;i<Counter::Open;i++){
        const float A=In(2+i*2),Up=Top-16+i*(High+Gap)+(1-A)*18,Off=(i==1?1.f:-1.f)*(Tall?6.f:2.f);const float U_=X+Off;
        if(!P->Asked.IsValidIndex(i)||P->Asked[i]<0){
            Pen.Frame(U_,Up,Rw,High,1.2f,Tone(Bone,.20f*A));Pen.Say(TEXT("A new slip comes after the next raid."),U_+Rw*.5f,Up+High*.5f,Tall?17:15,Tone(Muted,.8f*A),Typed,0);continue;
        }
        const auto& S=Counter::Slip(P->Asked[i]);const bool Goods_=S.Ask==Counter::Thing;const int32 Have=Goods_&&P->Store.IsValidIndex(S.Id)?P->Store[S.Id]:0;const bool Can=Goods_&&Have>=S.Many;
        Pen.Smudge(U_+5,Up+8,Rw-10,High-6,16,Tone(0x000000,.5f*A));Pen.Fade(U_,Up,Rw,High,Tone(0xE4DAC2,.97f*A),Tone(0xCFC3A6,.97f*A),true);Pen.Bar(U_,Up,3,High,Tone(Goods_?0x9A3B22:0x2F5148,A));
        Pen.Disc(U_+Rw*.5f,Up+7,3.4f,Tone(0x2A2118,.9f*A));Pen.Disc(U_+Rw*.5f-1,Up+6,1.3f,Tone(0xBFB49A,.8f*A));      // the nail
        const float Big=Tall?26:19,Small=Tall?17:14.5f,Next=Small*1.30f,Hand_=Goods_?(Tall?176.f:126.f):0;float V=Up+Pad+Big*.5f;
        const FString Pays=TEXT("+")+Money(S.Pays);const float Pw=Pen.Say(Pays,U_+Rw-Pad,V,Big*.95f,Tone(0x7A2E1A,A),Heavy,1);
        FString What=Counter::Wants(S);float Ws=Big;while(Ws>13&&Press::Wide(What,Ws,Strong)>Rw-Pad*2-Pw-16)Ws-=1;Pen.Say(What,U_+Pad,V,Ws,Tone(0x1F1810,A),Strong,-1);V+=Big*.5f+Small*.95f;
        FString Says=S.Says;const float Wide_=Rw-Pad*2-Hand_-(Hand_>0?12:0);Leaf(Says,U_+Pad,V,Wide_,Small,Next,Face.Age-.25f-.2f*i,0x3A2D1C,A);
        // What it takes, and what the hand can do about it.
        const float Bh=Tall?42:30,By=Up+High-Pad-Bh*.5f+(Tall?4.f:3.f);
        if(Goods_){
            Pen.Say(FString::Printf(TEXT("%d of %d in your locker"),FMath::Min(Have,int32(S.Many)),S.Many),U_+Rw-Pad,By-Bh*.5f-(Tall?14:10),Tall?15:13,Tone(Can?0x2F5148:0x6B5A3F,A),Typed,1);
            Plate(160+i,TEXT("HAND IT IN"),TEXT(""),U_+Rw-Pad-Hand_,By,Hand_,S.Gift?FString::Printf(TEXT("The counter pays, and adds a %s."),*FString(Haul::Thing(S.Gift-1).Name).ToLower()):FString(TEXT("The counter pays more than the junk dealer.")),n++,Can,Can,Bh);
        }else Pen.Say(TEXT("Paid at the door when you come home."),U_+Pad,Up+High-Pad+(Tall?0.f:2.f),Tall?15:13,Tone(0x2F5148,A),Typed);
    }
    const float By=H-(Tall?88.f:60.f);Plate(2,TEXT("LOCKER"),TEXT(""),W-M-300,By,146,TEXT("What you carried home."),n++,true,false,Tall?40:30);Plate(1,TEXT("HOME"),TEXT(""),W-M-146,By,146,TEXT(""),n++,true,false,Tall?40:30);
}

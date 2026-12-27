// The mixer of our own sounds: the bank, the messages, the voices, the rooms. It knows nothing of the game and nothing of Unreal's worlds.
// Hearing.cpp takes it in, and so does the browser page, where it runs in a thread by itself (Bench/web/thread/mixer.cpp).
// ---------------------------------------------------------------------------------------------- what is on the shelf
struct FFoundryBank
{
    struct FTake{int64 At=0;int32 Frames=0;};
    TArray<uint8> Raw;TArray<FTake> Takes;int32 Rate=48000,Ways=2;
    const int16* Data(int32 Take) const{return reinterpret_cast<const int16*>(Raw.GetData()+Takes[Take].At);}
    bool Read(){
        auto Word=[this](int64 At){uint32 V=0;FMemory::Memcpy(&V,Raw.GetData()+At,4);return V;};
        if(Raw.Num()<12)return false;
        if(Word(0)==0x31525744u)return Unfold();
        if(Word(0)==0x31545744u){                            // only how long each one is: the sounds themselves lie with a mixer elsewhere
            const int32 Num=int32(Word(8));Rate=int32(Word(4));Ways=0;if(Num!=Foundry::Total||Raw.Num()<12+Num*4||Rate<8000)return false;
            Takes.SetNum(Num);for(int32 i=0;i<Num;i++)Takes[i].Frames=int32(Word(12+i*4));
            return true;
        }
        const uint32 Magic=Word(0);Ways=Magic==0x31594446u?2:Magic==0x31594D46u?1:0;Rate=int32(Word(4));const int32 N=int32(Word(8));
        if(!Ways||Rate<8000||Rate>96000||N!=Foundry::Total)return false;
        int64 At=12;Takes.SetNum(N);
        for(auto& T:Takes){
            if(At+4>Raw.Num())return false;
            T.Frames=int32(Word(At));T.At=At+4;At=T.At+int64(T.Frames)*Ways*2;if(T.Frames<=0||At>Raw.Num())return false;
        }
        return true;
    }
    // The packed bank, see Art/Milestone1/Sound/squeeze.h: differences of the sound in Rice codes, nothing is lost.
    bool Unfold(){
        const TArray<uint8> In=MoveTemp(Raw);Raw.Reset();
        auto Word=[&In](int64 At){uint32 V=0;FMemory::Memcpy(&V,In.GetData()+At,4);return V;};
        Rate=int32(Word(4));Ways=2;const int32 N=int32(Word(8));if(Rate<8000||Rate>96000||N!=Foundry::Total||In.Num()<12+int64(N)*8)return false;
        TArray<int64> From;From.SetNum(N+1);Takes.SetNum(N);int64 At=12+int64(N)*8,Whole=0;
        for(int32 i=0;i<N;i++){const uint32 Long=Word(12+i*8);if(Long==0||Long>uint32(Rate)*120)return false;Takes[i].Frames=int32(Long);Takes[i].At=Whole;Whole+=int64(Long)*4;From[i]=At;At+=Word(16+i*8);}
        From[N]=At;if(At>In.Num())return false;
        Raw.SetNumUninitialized(int32(Whole));std::atomic<int32> Bad{0};
        ParallelFor(N,[&](int32 i){if(!Take(In.GetData()+From[i],In.GetData()+From[i+1],reinterpret_cast<int16*>(Raw.GetData()+Takes[i].At),Takes[i].Frames))++Bad;});
        return Bad.load()==0;
    }
    static bool Take(const uint8* P,const uint8* End,int16* Out,int32 Frames){
        uint64 Hold=0;int32 Have=0,Over=0;                       // the next bits stand at the top of Hold
        auto Fill=[&]{while(Have<=56){Hold|=uint64(P<End?*P:0)<<(56-Have);if(P<End)++P;else Over+=8;Have+=8;}};
        auto Bits=[&](int32 K){if(!K)return 0u;Fill();const uint32 V=uint32(Hold>>(64-K));Hold<<=K;Have-=K;return V;};
        const bool Joint=Bits(1)!=0;
        for(int32 c=0;c<2;c++){
            int32 A=0,B=0,C=0;
            for(int32 i=0;i<Frames;){
                const int32 Order=int32(Bits(2)),K=int32(Bits(4)),Stop=FMath::Min(Frames,i+512);
                for(;i<Stop;i++){
                    Fill();const int32 Ones=int32(FMath::CountLeadingZeros64(~Hold));uint32 V;
                    if(Ones>=40){Hold<<=40;Have-=40;V=Bits(24);}
                    else{Hold<<=Ones+1;Have-=Ones+1;V=(uint32(Ones)<<K)|Bits(K);}
                    int32 X=int32(V>>1)^-int32(V&1);
                    X+=Order==0?0:Order==1?A:Order==2?2*A-B:3*A-3*B+C;C=B;B=A;A=X;
                    if(!c)Out[i*2]=int16(X);                                                        // the first channel waits in its place
                    else if(!Joint)Out[i*2+1]=int16(X);
                    else{const int32 Both=int32(Out[i*2])*2+(X&1);Out[i*2]=int16((Both+X)>>1);Out[i*2+1]=int16((Both-X)>>1);}
                }
            }
        }
        return Over<=Have;                                       // it may not have read past its end
    }
};
// One message from the game to the mixer.
struct FAsk
{
    enum EKind:uint8{Start,Aim,Level,End,Space,Mood,Reset} Kind=Start;
    uint32 Id=0;int32 Take=-1;uint8 Bus=0;bool Loop=false,Placed=false;
    float Gain=1,Pitch=1,Delay=0,In=0,Long=0;uint32 Key=0;float Gap=0;
    float Side=0,Front=1;                                   // which way it is: the share to the right and the share ahead, -1 to 1
    float Loud=1,Cut=20000,Wet=0,Wide=1;
    float Decay=1,Bright=.3f,Size=1,Echo=.3f;               // the room
};
struct FHearing
{
    TSharedPtr<FFoundryBank,ESPMode::ThreadSafe> Bank;
    TQueue<FAsk,EQueueMode::Spsc> Asks;
    std::atomic<bool> Ready{false};
    std::atomic<float> Peak{0},All{1},Talk{1};
};
namespace {
constexpr int32 MixStep=64;                                    // the mixer works in pieces of 1.3 ms
constexpr float Rate=48000,Turnover=float(MixStep)/Rate;

// ---------------------------------------------------------------------------------------------- a room that answers
// Eight delays that feed each other, behind a handful of first reflections. Long and dark for the warehouse, short and hard for a tiled ward.
struct FEcho
{
    static constexpr int32 Lines=8,Size=16384,Mask=Size-1;
    TArray<float> Mem,Pre;TArray<float> Smear[4];int32 Head[4]={},W=0;
    int32 Len[Lines]={};float Back[Lines]={},Damp[Lines]={},Low[Lines]={};
    float Decay=0,Large=1,First=.5f,Lead=480,Dc=0,Level=0,In=0,InTo=0,Swing=0,Energy=0;
    bool Used=false;
    void Shape(float Seconds,float Bright,float Scale,float Gain){
        static constexpr int32 Prime[Lines]={1433,1667,1949,2213,2477,2749,3023,3301},Spread[4]={142,107,379,277};
        if(!Mem.Num()){Mem.SetNumZeroed(Lines*Size);Pre.SetNumZeroed(Size);for(int i=0;i<4;i++)Smear[i].SetNumZeroed(Spread[i]);}
        else{FMemory::Memzero(Mem.GetData(),Mem.Num()*4);FMemory::Memzero(Pre.GetData(),Pre.Num()*4);for(auto& S:Smear)FMemory::Memzero(S.GetData(),S.Num()*4);}
        for(int i=0;i<Lines;i++)Low[i]=0;
        W=0;Dc=0;Decay=Seconds;Large=Scale;Level=Gain;Lead=FMath::Clamp(Scale*.0115f,.002f,.06f)*Rate;First=.62f/FMath::Sqrt(FMath::Max(.4f,Scale));Used=true;In=0;InTo=1;Energy=1;
        for(int i=0;i<Lines;i++){
            Len[i]=FMath::Clamp(int32(Prime[i]*FMath::Clamp(.35f+Scale*.42f,.4f,2.2f)),180,Size-64);
            const float Loop=Len[i]/Rate,Slow=FMath::Pow(10.f,-3.f*Loop/Seconds),Fast=FMath::Pow(10.f,-3.f*Loop/FMath::Max(.08f,Seconds*Bright)),Ratio=Fast/Slow;
            Back[i]=Slow;Damp[i]=(1-Ratio)/(1+Ratio);       // high notes die first, by exactly as much as this room swallows
        }
    }
    void Run(const float* Send,float* L,float* R){
        if(!Used)return;
        static constexpr float When[10]={.0071f,.0113f,.0171f,.0237f,.0319f,.0083f,.0101f,.0193f,.0219f,.0347f},Much[5]={.50f,.43f,.36f,.29f,.23f};
        int32 Tap[10];for(int k=0;k<10;k++)Tap[k]=FMath::Clamp(int32(When[k]*Large*Rate),24,Size-64);
        const int32 LeadAt=int32(Lead);const float Sway=FMath::Sin(Swing)*5.5f,Sway2=FMath::Cos(Swing*.73f)*4.5f;Swing+=Turnover*2.6f;
        float* M=Mem.GetData();float* P=Pre.GetData();double Sum=0;
        for(int i=0;i<MixStep;i++){
            In+=(InTo-In)*.0018f;
            const float X=Send[i]*In;Dc+=(X-Dc)*.0105f;P[W]=X-Dc;      // no rumble into the room
            float EL=0,ER=0;for(int k=0;k<5;k++){EL+=P[(W-Tap[k])&Mask]*Much[k];ER+=P[(W-Tap[5+k])&Mask]*Much[k];}
            float D=P[(W-LeadAt)&Mask];
            for(int k=0;k<4;k++){auto& S=Smear[k];const float O=S[Head[k]],V=D+O*.62f;S[Head[k]]=V;D=O-V*.62f;if(++Head[k]>=S.Num())Head[k]=0;}
            float Y[Lines],All=0;
            for(int k=0;k<Lines;k++){
                float O;
                if(k<2){const float T=float(Len[k])+(k?Sway:Sway2)+6;const int32 n=int32(T);const float f=T-n;const float* Q=M+k*Size;O=Q[(W-n)&Mask]*(1-f)+Q[(W-n-1)&Mask]*f;}
                else O=M[k*Size+((W-Len[k])&Mask)];
                Low[k]=O*(1-Damp[k])+Low[k]*Damp[k];Y[k]=Low[k]*Back[k];All+=Y[k];
            }
            All*=.25f;
            for(int k=0;k<Lines;k++)M[k*Size+W]=(k&1?-D:D)*.36f+Y[k]-All+1e-18f;
            const float LateL=Y[0]-Y[2]+Y[4]-Y[6],LateR=Y[1]-Y[3]+Y[5]-Y[7];
            const float OL=(EL*First+LateL*.62f)*Level,OR=(ER*First+LateR*.62f)*Level;
            L[i]+=OL;R[i]+=OR;Sum+=OL*OL+OR*OR;W=(W+1)&Mask;
        }
        Energy=FMath::Max(float(Sum),Energy*.98f);if(InTo<=0&&In<.001f&&Energy<1e-8f)Used=false;
    }
};
// ---------------------------------------------------------------------------------------------- one sound
struct FVoice
{
    uint32 Id=0,Key=0;const int16* Data=nullptr;int32 Frames=0,Ways=2;double At=0;int64 Begin=0;
    bool Loop=false,Placed=false,Fresh=true;uint8 Bus=0;
    float Step=1,StepTo=1,Gain=1,GainTo=1,Fade=1,Slope=0;int64 FadeAt=MAX_int64;float FadeOut=0;
    float Side=0,Front=1,Loud=1,Cut=20000,Wet=0,Wide=1;
    float G[2]={},GTo[2]={},Lag[2]={},LagTo[2]={},Pass=1,PassTo=1,Send=0,SendTo=0,Open=0,OpenTo=0;
    float B0[2]={1,1},B1[2]={},A1[2]={},X1[2]={},Y1[2]={},Z[2][2]={};
    void Aim(){
        // A head between two ears: the far one hears it later, softer and without its edge.
        constexpr float Head=.0875f/343.f*Rate,Beta=2*343.f/.0875f,Fs2=2*Rate;
        const float S=FMath::Clamp(Side,-1.f,1.f),Behind=FMath::Max(0.f,-Front);
        for(int e=0;e<2;e++){
            const float C=e?S:-S,Phi=FMath::Acos(C);
            LagTo[e]=Phi<PI/2?Head*(1-C):Head*(1+Phi-PI/2);
            float A=1.05f+.95f*FMath::Cos(FMath::Min(PI,Phi*1.2f));A=FMath::Lerp(1.f,A/.756f,.60f)*(1-.36f*Behind);
            const float N=1/(Fs2+Beta);B0[e]=(Fs2*A+Beta)*N;B1[e]=(Beta-Fs2*A)*N;A1[e]=(Beta-Fs2)*N;
            GTo[e]=Loud*(1+.28f*C)*(1-.10f*Behind);
        }
        if(!Placed){GTo[0]=GTo[1]=Loud;LagTo[0]=LagTo[1]=0;}
        PassTo=Cut>=19000?1.f:1-FMath::Exp(-2*PI*FMath::Clamp(Cut,60.f,19000.f)/Rate);
        SendTo=Loud*Wet;OpenTo=Placed?Wide:1;
        if(Fresh){Fresh=false;for(int e=0;e<2;e++){G[e]=GTo[e];Lag[e]=LagTo[e];}Pass=PassTo;Send=SendTo;Open=OpenTo;Gain=GainTo;Step=StepTo;}
    }
};
// ---------------------------------------------------------------------------------------------- the mixer. It lives on the audio thread and touches nothing of the game.
class FHearingMix final : public ISoundGenerator
{
    TSharedRef<FHearing,ESPMode::ThreadSafe> Data;
    FVoice Voices[96];
    FEcho Echo[3];int32 Here=-1;
    float Mix[5][2][MixStep],Room[2][MixStep],Send[MixStep],Next[MixStep*2]={},Done[MixStep*2]={};
    int32 Left=0;int64 Now=0;
    float Guard=1,PeakWas=0,Blast=0,Air=1,Field=1,Dull=0,DullTo=0,Under[2][2]={},Loud=1,Talk=1;
    struct FLast{uint32 Key=0;int64 At=-1000000;} Last[16];
    void Begin(const FAsk& A){
        const auto& Bank=*Data->Bank;if(A.Take<0||A.Take>=Bank.Takes.Num())return;
        int64 When=Now+int64(FMath::Max(0.f,A.Delay)*Rate);
        if(A.Key){
            // Rounds of one gun. The picture comes in steps of a sixtieth of a second, a burst does not.
            FLast* L=nullptr;for(auto& Q:Last)if(Q.Key==A.Key){L=&Q;break;}
            if(!L){L=&Last[0];for(auto& Q:Last)if(Q.At<L->At)L=&Q;L->Key=A.Key;L->At=-1000000;}
            const int64 Gap=int64(A.Gap*Rate);
            if(Gap>0&&Now-L->At<Gap*2)When=FMath::Clamp<int64>(L->At+Gap,When,When+Gap);else if(Gap>0)When+=336;
            L->At=When;
            for(auto& V:Voices)if(V.Data&&V.Key==A.Key){V.FadeAt=FMath::Min(V.FadeAt,FMath::Max(V.Begin+960,When+int64(.012*Rate)));V.FadeOut=.055f;}
        }
        FVoice* V=nullptr;for(auto& Q:Voices)if(!Q.Data){V=&Q;break;}
        if(!V){for(auto& Q:Voices)if(!Q.Loop&&(!V||Q.Loud*Q.Gain*Q.Fade<V->Loud*V->Gain*V->Fade))V=&Q;if(!V)return;}
        *V=FVoice();const auto& T=Bank.Takes[A.Take];
        V->Id=A.Id;V->Key=A.Key;V->Data=Bank.Data(A.Take);V->Frames=T.Frames;V->Ways=Bank.Ways;V->Begin=When;V->Loop=A.Loop;V->Placed=A.Placed;V->Bus=A.Bus;
        V->StepTo=A.Pitch*Bank.Rate/Rate;V->GainTo=A.Gain;if(A.In>0){V->Fade=0;V->Slope=1/(A.In*Rate);}
        if(A.Loop&&A.Long>0){V->FadeAt=When+int64(A.Long*Rate);V->FadeOut=.22f;}
        Turn(*V,A);
    }
    void Turn(FVoice& V,const FAsk& A){V.Side=A.Side;V.Front=A.Front;V.Loud=A.Loud;V.Cut=A.Cut;V.Wet=A.Wet;V.Wide=A.Wide;V.Aim();}
    void Take(const FAsk& A){
        if(A.Kind==FAsk::Start){Begin(A);return;}
        if(A.Kind==FAsk::Space){
            // The old room rings out while the new one begins to answer.
            int32 Free=-1;for(int i=0;i<3;i++)if(i!=Here&&!Echo[i].Used){Free=i;break;}
            if(Free<0)for(int i=0;i<3;i++)if(i!=Here&&(Free<0||Echo[i].Energy<Echo[Free].Energy))Free=i;
            if(Here>=0)Echo[Here].InTo=0;
            Echo[Free].Shape(A.Decay,A.Bright,A.Size,A.Echo);Here=Free;return;
        }
        if(A.Kind==FAsk::Mood){DullTo=A.Gain;return;}
        if(A.Kind==FAsk::Reset){for(auto& V:Voices)if(V.Data&&V.Bus!=FTone::Own){V.FadeAt=Now;V.FadeOut=FMath::Max(.005f,A.In);if(V.Begin>Now)V.Data=nullptr;}return;}
        for(auto& V:Voices)if(V.Data&&V.Id==A.Id){
            if(A.Kind==FAsk::Aim)Turn(V,A);
            else if(A.Kind==FAsk::Level){V.GainTo=A.Gain;V.StepTo=A.Pitch*Data->Bank->Rate/Rate;}
            else if(V.FadeAt>Now){V.FadeAt=Now;V.FadeOut=FMath::Max(.003f,A.In);if(V.Begin>Now)V.Data=nullptr;}
        }
    }
    static float Point(const float* q,float f){           // a smooth curve through four samples
        const float a=q[1],b=.5f*(q[2]-q[0]),c=q[0]-2.5f*q[1]+2*q[2]-.5f*q[3],d=.5f*(q[3]-q[0])+1.5f*(q[1]-q[2]);return((d*f+c)*f+b)*f+a;
    }
    // Copies a stretch out of a take. Before its beginning and after its end there is silence, unless it goes round and round.
    static void Fetch(const FVoice& V,int64 n,int32 Count,float* L,float* R){
        constexpr float Q=1.f/32768;const int64 N=V.Frames;
        while(Count>0){
            if(V.Loop){n%=N;if(n<0)n+=N;}
            int32 k=int32(FMath::Min<int64>(Count,n<0?-n:n<N?N-n:Count));
            if(n<0||n>=N){FMemory::Memzero(L,k*sizeof(float));FMemory::Memzero(R,k*sizeof(float));}
            else if(V.Ways>1){const int16* S=V.Data+n*2;for(int i=0;i<k;i++){L[i]=S[i*2]*Q;R[i]=S[i*2+1]*Q;}}
            else{const int16* S=V.Data+n;for(int i=0;i<k;i++)L[i]=R[i]=S[i]*Q;}
            L+=k;R+=k;n+=k;Count-=k;
        }
    }
    void Sing(FVoice& V){
        if(V.Begin>=Now+MixStep)return;
        const int32 First=V.Begin>Now?int32(V.Begin-Now):0,Long=MixStep-First;
        if(V.FadeAt<=Now+First&&V.Slope>=0)V.Slope=-1/(V.FadeOut*Rate);
        constexpr float K=1.f/MixStep,Ease=.085f,Soft=.05f;constexpr int32 Most=1024;
        const float g0=V.Gain,g1=V.Gain+(V.GainTo-V.Gain)*Ease;V.Gain=g1;
        float e0[2],e1[2],l0[2],l1[2];for(int e=0;e<2;e++){e0[e]=V.G[e];V.G[e]+=(V.GTo[e]-V.G[e])*Ease;e1[e]=V.G[e];l0[e]=V.Lag[e];V.Lag[e]+=(V.LagTo[e]-V.Lag[e])*Soft;l1[e]=V.Lag[e];}
        const float s0=V.Send,s1=V.Send+(V.SendTo-V.Send)*Ease,p0=V.Pass,p1=V.Pass+(V.PassTo-V.Pass)*Ease,o0=V.Open,o1=V.Open+(V.OpenTo-V.Open)*Ease;V.Send=s1;V.Pass=p1;V.Open=o1;
        const float t0=V.Step,t1=V.Step+(V.StepTo-V.Step)*Ease;V.Step=t1;
        // Something that hums at the other end of the building goes on, but nobody works out how.
        const bool Mute=FMath::Max(g0,g1)*FMath::Max(FMath::Max(FMath::Max(e0[0],e1[0]),FMath::Max(e0[1],e1[1])),FMath::Max(s0,s1))<.00012f;
        if(!Mute){
            float A[Most],B[Most],OL[MixStep],OR[MixStep],Way[MixStep];
            const float Lead=V.Placed?FMath::Max(FMath::Max(l0[0],l1[0]),FMath::Max(l0[1],l1[1])):0.f;
            const int64 Base=int64(FMath::FloorToDouble(V.At-Lead))-2;const float X0=float(V.At-double(Base));
            const int32 Need=FMath::Min(Most,int32(X0+Long*FMath::Max(t0,t1))+4);Fetch(V,Base,Need,A,B);
            const float Turning=(t1-t0)*K*.5f;const float End=float(Most-3);
            for(int i=0;i<Long;i++)Way[i]=FMath::Min(End,X0+i*(t0+(First*2+i)*Turning));
            if(V.Placed){
                // What is in the middle comes from the place. What is at the sides opens up when one stands close to it.
                if(V.Ways>1)for(int i=0;i<Need;i++){const float l=A[i],r=B[i];A[i]=.5f*(l+r);B[i]=.5f*(l-r);}
                for(int e=0;e<2;e++){float* Out=e?OR:OL;const float d=(l1[e]-l0[e])*K;for(int i=0;i<Long;i++){const float x=Way[i]-(l0[e]+(First+i)*d);const int32 n=int32(x);Out[i]=Point(A+n-1,x-n);}}
                if(V.Ways>1&&FMath::Max(o0,o1)>.01f)for(int i=0;i<Long;i++){const float W=B[int32(Way[i])]*(o0+(o1-o0)*(First+i)*K);OL[i]+=W;OR[i]-=W;}
            }else for(int i=0;i<Long;i++){const int32 n=int32(Way[i]);const float f=Way[i]-n;OL[i]=Point(A+n-1,f);OR[i]=Point(B+n-1,f);}
            if(p0<.999f||p1<.999f)for(int e=0;e<2;e++){float* Out=e?OR:OL;float z0=V.Z[e][0],z1=V.Z[e][1];for(int i=0;i<Long;i++){const float p=p0+(p1-p0)*(First+i)*K;z0+=(Out[i]-z0)*p;z1+=(z0-z1)*p;Out[i]=z1;}V.Z[e][0]=z0;V.Z[e][1]=z1;}
            else for(int e=0;e<2;e++)V.Z[e][0]=V.Z[e][1]=(e?OR:OL)[Long-1];
            // How loud: the fade of the sound itself, its level, and what each ear and the room get of it.
            float Lift[MixStep];float f=V.Fade;for(int i=0;i<Long;i++){Lift[i]=f*(g0+(g1-g0)*(First+i)*K);if(V.Slope!=0)f=FMath::Clamp(f+V.Slope,0.f,1.f);}
            float* Hall=Send+First;for(int i=0;i<Long;i++)Hall[i]+=(OL[i]+OR[i])*.5f*Lift[i]*(s0+(s1-s0)*(First+i)*K);
            for(int e=0;e<2;e++){
                float* Out=e?OR:OL;float* To=Mix[V.Bus][e]+First;
                if(V.Placed){const float b0=V.B0[e],b1=V.B1[e],a1=V.A1[e];float x1=V.X1[e],y1=V.Y1[e];for(int i=0;i<Long;i++){const float x=Out[i],y=b0*x+b1*x1-a1*y1;x1=x;y1=y;Out[i]=y;}V.X1[e]=x1;V.Y1[e]=y1;}
                const float d=(e1[e]-e0[e])*K;for(int i=0;i<Long;i++)To[i]+=Out[i]*Lift[i]*(e0[e]+(First+i)*d);
            }
        }
        V.At+=double(Long)*(double(t0)+double(First*2+Long)*double(t1-t0)*K*.5);
        if(V.Loop){if(V.At>=2*double(V.Frames))V.At-=V.Frames*FMath::FloorToDouble(V.At/V.Frames-1);}else if(V.At>=V.Frames+48){V.Data=nullptr;return;}
        if(V.Slope!=0){V.Fade+=V.Slope*Long;if(V.Fade>=1){V.Fade=1;V.Slope=0;}else if(V.Fade<=0&&V.Slope<0)V.Data=nullptr;}
    }
    void Render(){
        FMemory::Memzero(Mix,sizeof(Mix));FMemory::Memzero(Send,sizeof(Send));FMemory::Memzero(Room,sizeof(Room));
        for(auto& V:Voices)if(V.Data)Sing(V);
        for(int i=0;i<3;i++){static const float None[MixStep]={};Echo[i].Run(i==Here?Send:None,Room[0],Room[1]);}
        // A shot pushes the quiet things back for a moment, the way an ear does it.
        float Top=0;for(int i=0;i<MixStep;i++)Top=FMath::Max(Top,FMath::Max(FMath::Abs(Mix[FTone::Guns][0][i]),FMath::Abs(Mix[FTone::Guns][1][i])));
        Blast=FMath::Max(Top,Blast*.9955f);
        const float AirTo=1/(1+2.6f*Blast),FieldTo=1/(1+.75f*Blast),a0=Air,f0=Field;Air+=(AirTo-Air)*(AirTo<Air?.4f:.02f);Field+=(FieldTo-Field)*(FieldTo<Field?.4f:.02f);
        Dull+=(DullTo-Dull)*.012f;const float Pass=1-FMath::Exp(-2*PI*FMath::Lerp(17000.f,620.f,FMath::Sqrt(FMath::Clamp(Dull,0.f,1.f)))/Rate);
        const float Loud0=Loud;Loud+=(Data->All.load()-Loud)*.03f;Talk+=(Data->Talk.load()-Talk)*.03f;
        float New[MixStep*2],Peak=0;
        for(int i=0;i<MixStep;i++){
            const float t=float(i)/MixStep,A=a0+(Air-a0)*t,F=f0+(Field-f0)*t;
            for(int e=0;e<2;e++){
                float X=Mix[FTone::Guns][e][i]+Room[e][i]+Mix[FTone::World][e][i]*F+Mix[FTone::Air][e][i]*A;
                if(Dull>.004f){Under[e][0]+=(X-Under[e][0])*Pass;Under[e][1]+=(Under[e][0]-Under[e][1])*Pass;X=FMath::Lerp(X,Under[e][1],FMath::Min(1.f,Dull*6));}
                X+=Mix[FTone::Voice][e][i]*Talk*(.55f+.45f*F)+Mix[FTone::Own][e][i];
                New[i*2+e]=X;Peak=FMath::Max(Peak,FMath::Abs(X));
            }
        }
        // Nothing gets louder than this. The gain is down before the blow arrives, one piece ahead.
        const float To=FMath::Min(1.f,.89f/FMath::Max(.89f,FMath::Max(Peak,PeakWas))),From=Guard;Guard=To<Guard?To:FMath::Min(To,Guard+Turnover*3.2f);
        for(int i=0;i<MixStep;i++){const float t=float(i)/MixStep,G=(From+(Guard-From)*t)*(Loud0+(Loud-Loud0)*t);Done[i*2]=Next[i*2]*G;Done[i*2+1]=Next[i*2+1]*G;}
        FMemory::Memcpy(Next,New,sizeof(New));PeakWas=Peak;Now+=MixStep;
        if(Peak>Data->Peak.load())Data->Peak=Peak;
    }
public:
    explicit FHearingMix(TSharedRef<FHearing,ESPMode::ThreadSafe> In):Data(In){}
    virtual int32 OnGenerateAudio(float* Out,int32 N) override{
        if(!Data->Ready.load()){FMemory::Memzero(Out,N*sizeof(float));return N;}
        FAsk A;while(Data->Asks.Dequeue(A))Take(A);
        for(int32 i=0;i<N;){
            if(!Left){Render();Left=MixStep*2;}
            const int32 n=FMath::Min(N-i,Left);FMemory::Memcpy(Out+i,Done+MixStep*2-Left,n*sizeof(float));i+=n;Left-=n;
        }
        return N;
    }
    virtual bool IsFinished() const override{return false;}
    virtual int32 GetDesiredNumSamplesToRenderPerCallback() const override{return 1024;}
};
}

#include "Hearing.h"
#include "Relay.h"
#include "Walk.h"
#include "Site.h"
#include "Async/Async.h"
#include "Async/ParallelFor.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Camera/PlayerCameraManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Containers/Queue.h"
#include <atomic>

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
        Raw.SetNumUninitialized(Whole);std::atomic<int32> Bad{0};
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
constexpr int32 Chunk=64;                                    // the mixer works in pieces of 1.3 ms
constexpr float Rate=48000,Turnover=float(Chunk)/Rate;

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
        for(int i=0;i<Chunk;i++){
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
    float Mix[5][2][Chunk],Room[2][Chunk],Send[Chunk],Next[Chunk*2]={},Done[Chunk*2]={};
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
        if(V.Begin>=Now+Chunk)return;
        const int32 First=V.Begin>Now?int32(V.Begin-Now):0,Long=Chunk-First;
        if(V.FadeAt<=Now+First&&V.Slope>=0)V.Slope=-1/(V.FadeOut*Rate);
        constexpr float K=1.f/Chunk,Ease=.085f,Soft=.05f;constexpr int32 Most=1024;
        const float g0=V.Gain,g1=V.Gain+(V.GainTo-V.Gain)*Ease;V.Gain=g1;
        float e0[2],e1[2],l0[2],l1[2];for(int e=0;e<2;e++){e0[e]=V.G[e];V.G[e]+=(V.GTo[e]-V.G[e])*Ease;e1[e]=V.G[e];l0[e]=V.Lag[e];V.Lag[e]+=(V.LagTo[e]-V.Lag[e])*Soft;l1[e]=V.Lag[e];}
        const float s0=V.Send,s1=V.Send+(V.SendTo-V.Send)*Ease,p0=V.Pass,p1=V.Pass+(V.PassTo-V.Pass)*Ease,o0=V.Open,o1=V.Open+(V.OpenTo-V.Open)*Ease;V.Send=s1;V.Pass=p1;V.Open=o1;
        const float t0=V.Step,t1=V.Step+(V.StepTo-V.Step)*Ease;V.Step=t1;
        // Something that hums at the other end of the building goes on, but nobody works out how.
        const bool Mute=FMath::Max(g0,g1)*FMath::Max(FMath::Max(FMath::Max(e0[0],e1[0]),FMath::Max(e0[1],e1[1])),FMath::Max(s0,s1))<.00012f;
        if(!Mute){
            float A[Most],B[Most],OL[Chunk],OR[Chunk],Way[Chunk];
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
            float Lift[Chunk];float f=V.Fade;for(int i=0;i<Long;i++){Lift[i]=f*(g0+(g1-g0)*(First+i)*K);if(V.Slope!=0)f=FMath::Clamp(f+V.Slope,0.f,1.f);}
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
        for(int i=0;i<3;i++){static const float None[Chunk]={};Echo[i].Run(i==Here?Send:None,Room[0],Room[1]);}
        // A shot pushes the quiet things back for a moment, the way an ear does it.
        float Top=0;for(int i=0;i<Chunk;i++)Top=FMath::Max(Top,FMath::Max(FMath::Abs(Mix[FTone::Guns][0][i]),FMath::Abs(Mix[FTone::Guns][1][i])));
        Blast=FMath::Max(Top,Blast*.9955f);
        const float AirTo=1/(1+2.6f*Blast),FieldTo=1/(1+.75f*Blast),a0=Air,f0=Field;Air+=(AirTo-Air)*(AirTo<Air?.4f:.02f);Field+=(FieldTo-Field)*(FieldTo<Field?.4f:.02f);
        Dull+=(DullTo-Dull)*.012f;const float Pass=1-FMath::Exp(-2*PI*FMath::Lerp(17000.f,620.f,FMath::Sqrt(FMath::Clamp(Dull,0.f,1.f)))/Rate);
        const float Loud0=Loud;Loud+=(Data->All.load()-Loud)*.03f;Talk+=(Data->Talk.load()-Talk)*.03f;
        float New[Chunk*2],Peak=0;
        for(int i=0;i<Chunk;i++){
            const float t=float(i)/Chunk,A=a0+(Air-a0)*t,F=f0+(Field-f0)*t;
            for(int e=0;e<2;e++){
                float X=Mix[FTone::Guns][e][i]+Room[e][i]+Mix[FTone::World][e][i]*F+Mix[FTone::Air][e][i]*A;
                if(Dull>.004f){Under[e][0]+=(X-Under[e][0])*Pass;Under[e][1]+=(Under[e][0]-Under[e][1])*Pass;X=FMath::Lerp(X,Under[e][1],FMath::Min(1.f,Dull*6));}
                X+=Mix[FTone::Voice][e][i]*Talk*(.55f+.45f*F)+Mix[FTone::Own][e][i];
                New[i*2+e]=X;Peak=FMath::Max(Peak,FMath::Abs(X));
            }
        }
        // Nothing gets louder than this. The gain is down before the blow arrives, one piece ahead.
        const float To=FMath::Min(1.f,.89f/FMath::Max(.89f,FMath::Max(Peak,PeakWas))),From=Guard;Guard=To<Guard?To:FMath::Min(To,Guard+Turnover*3.2f);
        for(int i=0;i<Chunk;i++){const float t=float(i)/Chunk,G=(From+(Guard-From)*t)*(Loud0+(Loud-Loud0)*t);Done[i*2]=Next[i*2]*G;Done[i*2+1]=Next[i*2+1]*G;}
        FMemory::Memcpy(Next,New,sizeof(New));PeakWas=Peak;Now+=Chunk;
        if(Peak>Data->Peak.load())Data->Peak=Peak;
    }
public:
    explicit FHearingMix(TSharedRef<FHearing,ESPMode::ThreadSafe> In):Data(In){}
    virtual int32 OnGenerateAudio(float* Out,int32 N) override{
        if(!Data->Ready.load()){FMemory::Memzero(Out,N*sizeof(float));return N;}
        FAsk A;while(Data->Asks.Dequeue(A))Take(A);
        for(int32 i=0;i<N;){
            if(!Left){Render();Left=Chunk*2;}
            const int32 n=FMath::Min(N-i,Left);FMemory::Memcpy(Out+i,Done+Chunk*2-Left,n*sizeof(float));i+=n;Left-=n;
        }
        return N;
    }
    virtual bool IsFinished() const override{return false;}
    virtual int32 GetDesiredNumSamplesToRenderPerCallback() const override{return 1024;}
};
// The bank takes 130 megabytes of memory: it is read once and kept, whatever map is opened next.
TSharedPtr<FFoundryBank,ESPMode::ThreadSafe> Shelf;
// A bank that somebody else has brought into memory, for a build without files.
TArray<uint8> Given;
// How loud something still is after this way. Five times as far as it is half as loud, and there is nothing left of it.
float Roll(double Path,float Reach){const double X=Path/FMath::Max(40.f,Reach);return float((1-FMath::SmoothStep(2.8,5.,X))/(1+FMath::Pow(X,1.32)));}
// What a room swallows of every sound that hits its walls. Tiles hardly anything, a padded cell nearly half.
float Swallows(int32 Style){
    switch(Style){
        case 0:case 1:return .085f;case 2:return .115f;case 3:return .19f;case 4:return .135f;case 5:case 6:return .062f;case 7:return .066f;case 8:return .08f;case 9:return .058f;
        case 10:return .095f;case 11:return .15f;case 12:return .18f;case 13:return .48f;case 14:return .11f;case 15:return .10f;case 16:return .15f;case 17:return .19f;case 19:return .17f;case 21:return .08f;case 22:return .085f;
        default:return .12f;
    }
}
}
// ---------------------------------------------------------------------------------------------- the side of the game
struct FEars
{
    struct FLive{
        uint32 Id=0;FVector At=FVector::ZeroVector,Off=FVector::ZeroVector;TWeakObjectPtr<const AActor> Who;bool Tied=false,Loop=false;
        float Reach=900,Wet=1;double Until=0,Again=0;UHearing::FWay Way;float Loud=0,Cut=20000,Side=9,Front=9,Sent=-1;
    };
    TArray<FLive> Live;uint32 Serial=0;int32 Was[Foundry::Total];
    FVector Ear=FVector::ZeroVector,Ahead=FVector::ForwardVector,Right=FVector::RightVector;
    const AActor* Self=nullptr;const Site::FRoom* Room=nullptr;const Site::FRoom* Stage=nullptr;
    double Now=0;float Mood=0,RoomFor=9,Open=-1;bool Set=false,Shaped=false,Roof=false;
    FEars(){for(int32& W:Was)W=-1;}
};
UHearing::FSpy UHearing::Spy=nullptr;
void UHearing::Offer(TArray<uint8>&& Raw){Given=MoveTemp(Raw);Shelf.Reset();}
bool UHearing::OpenBank(){
    Stream=MakeShared<FHearing,ESPMode::ThreadSafe>();Ears=MakeShared<FEars>();
    if(Shelf.IsValid()){Stream->Bank=Shelf;Stream->Ready=true;return true;}
    if(Given.Num()){
        auto New=MakeShared<FFoundryBank,ESPMode::ThreadSafe>();New->Raw=MoveTemp(Given);Given.Reset();if(!New->Read())return false;
        Shelf=New;Stream->Bank=New;Stream->Ready=true;return true;
    }
    const FString File=FPaths::ProjectContentDir()/TEXT("FieldTakes/Foundry.dwr");
    if(!FPaths::FileExists(File)){Stream.Reset();return false;}
    // 46 megabytes to read and 130 to unpack. The menu does not wait for them.
    AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask,[Line=Stream,File](){
        auto New=MakeShared<FFoundryBank,ESPMode::ThreadSafe>();
        if(!FFileHelper::LoadFileToArray(New->Raw,*File)||!New->Read()){UE_LOG(LogTemp,Warning,TEXT("EAR the sound bank cannot be read"));return;}
        Line->Bank=New;Line->Ready=true;
        AsyncTask(ENamedThreads::GameThread,[New](){Shelf=New;UE_LOG(LogTemp,Display,TEXT("EAR %d sounds ready"),New->Takes.Num());});
    });
    return true;
}
bool UHearing::Works() const{return Stream.IsValid()&&Stream->Ready.load();}
float UHearing::Peak() const{return Stream.IsValid()?Stream->Peak.exchange(0.f):0.f;}
float UHearing::Seconds(int32 Take) const{return Works()&&Stream->Bank->Takes.IsValidIndex(Take)?float(Stream->Bank->Takes[Take].Frames)/Stream->Bank->Rate:0.f;}
const int16* UHearing::Samples(int32 Take,int32& Frames) const{
    if(!Works()||!Stream->Bank->Takes.IsValidIndex(Take)||Stream->Bank->Ways!=2){Frames=0;return nullptr;}
    Frames=Stream->Bank->Takes[Take].Frames;return Stream->Bank->Data(Take);
}
float UHearing::Energy(int32 Take) const{
    if(!Works()||!Stream->Bank->Takes.IsValidIndex(Take))return 0;
    const auto& B=*Stream->Bank;const int64 N=int64(B.Takes[Take].Frames)*B.Ways;const int16* S=B.Data(Take);double E=0;for(int64 i=0;i<N;i++)E+=double(S[i])*S[i];
    return float(E/B.Ways/B.Rate/1.07374e9);
}
bool UHearing::Init(int32& SampleRate){NumChannels=2;SampleRate=48000;PreferredBufferLength=1024;return true;}
ISoundGeneratorPtr UHearing::CreateSoundGenerator(const FSoundGeneratorInitParams&){
    return Stream.IsValid()?ISoundGeneratorPtr(MakeShared<FHearingMix,ESPMode::ThreadSafe>(Stream.ToSharedRef())):nullptr;
}
UHearing::UHearing(){bAllowSpatialization=false;}
// Straight through the air, round the corner through the doors, or dull through the wall: whatever arrives louder.
UHearing::FWay UHearing::Through(const FVector& To,const FVector& From,const AActor* Skip) const{
    FWay W;W.Seems=From;const FVector Off=From-To;const double Plain=Off.Size();W.Path=Plain;
    W.Cut=float(20000/(1+FMath::Square(Plain/5600)));
    const UWorld* World=GetWorld();if(Plain<140||!World||!Ears.IsValid()||Ears->Stage)return W;
    const FVector Dir=Off/Plain;FCollisionQueryParams Q(NAME_None,false,Skip);if(Ears->Self)Q.AddIgnoredActor(Ears->Self);
    if(!World->LineTraceTestByChannel(To,From-Dir*FMath::Min(34.,Plain*.3),ECC_Visibility,Q))return W;
    const auto *A=Site::RoomAt(To),*B=Site::RoomAt(From);
    if(A&&A==B){W.Cut=FMath::Min(W.Cut,4600.f);W.Loud=.7f;return W;}               // a cupboard or a machine stands in between
    if(!A||!B){W.Cut=FMath::Min(W.Cut,Plain<900?1500.f:1100.f);W.Loud=.46f;return W;}
    // The wall itself lets through the deep notes, less of them the more walls there are.
    const float Wall=.34f*Roll(Plain,900)/(1+float(Plain)/2600);
    const auto* Map=UWalkMap::Of(World);FVector Door=From;
    if(Map&&Map->Ready()){
        const double L=Map->Far(From,To,&Door);
        if(L<Plain*4+2600){
            const double More=FMath::Max(0.,L-Plain);const float Round=.92f/(1+float(More)/2800);
            if(Round*Roll(L,900)>Wall*.8f){
                W.Path=L;W.Loud=Round;W.Cut=FMath::Min(float(20000/(1+FMath::Square(L/5600))),float(7600/(1+More/1100)));
                // It comes out of the doorway. Close behind the door it still points at the thing itself.
                W.Seems=FMath::Lerp(Door,From,FMath::Clamp(FVector::Dist(Door,From)/FMath::Max(60.,FVector::Dist(Door,To)),0.,1.)*.25);
                return W;
            }
        }
    }
    W.Loud=Wall/FMath::Max(.0001f,Roll(Plain,900));W.Cut=FMath::Min(W.Cut,FMath::Abs(Off.Z)>300?430.f:560.f);
    return W;
}
static void Point(FAsk& A,FEars& E,FEars::FLive& L){
    const FVector To=L.Way.Seems-E.Ear;const double Far=To.Size();const FVector Dir=Far>1?To/Far:E.Ahead;
    // Closer than half a metre it is no longer on one side.
    const float Near=float(FMath::Clamp(Far/70,0.,1.));
    A.Side=float(Dir|E.Right)*Near;A.Front=float(Dir|E.Ahead);A.Loud=Roll(L.Way.Path,L.Reach)*L.Loud;A.Cut=L.Cut;
    A.Wide=float(FMath::Clamp(1-L.Way.Path/1100,0.,1.));A.Wet=L.Wet*float(FMath::Clamp(FMath::Sqrt(L.Way.Path/340),.42,3.4));
    L.Side=A.Side;L.Front=A.Front;L.Sent=A.Loud;
}
uint32 UHearing::Play(int32 Take,const FVector* At,const FTone& T){
    if(!Works()||Take<0||Take>=Foundry::Total||T.Gain<=0)return 0;
    auto& E=*Ears;FAsk A;A.Kind=FAsk::Start;A.Id=++E.Serial?E.Serial:++E.Serial;A.Take=Take;A.Bus=T.Bus;A.Loop=T.Loop;A.Gain=T.Gain;A.Pitch=FMath::Clamp(T.Pitch,.05f,6.f);A.Delay=T.Delay;A.In=T.In;A.Long=T.Long;A.Key=T.Key;A.Gap=T.Gap;
    if(At){
        FEars::FLive L;L.Id=A.Id;L.At=*At;L.Reach=T.Reach;L.Wet=T.Wet;L.Loop=T.Loop;L.Who=T.Who;L.Tied=T.Who!=nullptr&&T.Stays;if(L.Tied)L.Off=*At-T.Who->GetActorLocation();
        if(!T.Loop&&FVector::DistSquared(E.Ear,*At)>FMath::Square(5.*FMath::Max(40.f,T.Reach)))return 0;       // no need to ask the walls
        L.Way=Through(E.Ear,*At,T.Who);L.Loud=L.Way.Loud;L.Cut=L.Way.Cut;
        A.Placed=true;Point(A,E,L);if(!T.Loop&&A.Loud*A.Gain<.0016f)return 0;
        const float Travel=T.Loop?0.f:float(L.Way.Path/34400);A.Delay+=Travel;
        L.Until=E.Now+(T.Loop?T.Long>0?A.Delay+T.Long+.3:1e12:A.Delay+Seconds(Take)/A.Pitch+.2);L.Again=E.Now+.12+.08*(A.Id%7)/7.;
        if(T.Loop||L.Until-E.Now>.25)E.Live.Add(L);
    }else{A.Wet=T.Wet*.5f;}
    if(Spy)Spy(Take,A.Gain*A.Loud,A.Pitch,A.Loop);
    Stream->Asks.Enqueue(A);return A.Id;
}
uint32 UHearing::Any(const Foundry::FSet& Set,const FVector* At,const FTone& T){
    if(!Ears.IsValid()||Set.Count<1)return 0;
    int32& Last=Ears->Was[Set.First];int32 n=FMath::RandHelper(Set.Count);if(Set.Count>1&&n==Last)n=(n+1+FMath::RandHelper(Set.Count-1))%Set.Count;Last=n;
    return Play(Set.First+n,At,T);
}
void UHearing::Move(uint32 Id,const FVector& At){if(Id&&Ears.IsValid())for(auto& L:Ears->Live)if(L.Id==Id){L.At=At;L.Tied=false;return;}}
void UHearing::Set(uint32 Id,float Gain,float Pitch){if(Id&&Works()){FAsk A;A.Kind=FAsk::Level;A.Id=Id;A.Gain=Gain;A.Pitch=FMath::Clamp(Pitch,.05f,6.f);Stream->Asks.Enqueue(A);}}
void UHearing::End(uint32 Id,float Out){
    if(!Id||!Works())return;
    FAsk A;A.Kind=FAsk::End;A.Id=Id;A.In=Out;Stream->Asks.Enqueue(A);
    for(auto& L:Ears->Live)if(L.Id==Id){L.Loop=false;L.Until=Ears->Now+Out+.05;break;}
}
bool UHearing::Runs(uint32 Id) const{return Id&&Ears.IsValid()&&Ears->Live.ContainsByPredicate([Id](const FEars::FLive& L){return L.Id==Id;});}
void UHearing::Clear(float Out){if(!Works())return;FAsk A;A.Kind=FAsk::Reset;A.In=Out;Stream->Asks.Enqueue(A);Ears->Live.Reset();}
const Site::FRoom* UHearing::Room() const{return Ears.IsValid()?Ears->Room:nullptr;}
bool UHearing::Roofed() const{return Ears.IsValid()&&Ears->Roof;}
FVector UHearing::Ear() const{return Ears.IsValid()?Ears->Ear:FVector::ZeroVector;}
void UHearing::Pretend(const Site::FRoom* There){if(Ears.IsValid()&&Ears->Stage!=There){Ears->Stage=There;Ears->RoomFor=9;Ears->Shaped=false;}}
void UHearing::Volume(float All,float Voices){if(Stream.IsValid()){Stream->All=FMath::Clamp(All,0.f,1.f);Stream->Talk=FMath::Clamp(Voices,0.f,1.f);}}
uint32 UHearing::Asked() const{return Ears.IsValid()?Ears->Serial:0;}
int32 UHearing::Going() const{return Ears.IsValid()?Ears->Live.Num():0;}
void UHearing::Stand(const FVector& Where,const FRotator& Head){if(!Ears.IsValid())return;Ears->Ear=Where;Ears->Ahead=Head.Vector();Ears->Right=Head.RotateVector(FVector::RightVector);}
void UHearing::Listen(ARelayPilot* Me,float D){
    if(!Works()||!Me||!Me->PlayerCameraManager)return;
    auto& E=*Ears;E.Now+=D;E.Self=Me->GetPawn();Stand(Me->PlayerCameraManager->GetCameraLocation(),Me->PlayerCameraManager->GetCameraRotation());
    // ---- the room around the listener
    E.RoomFor+=D;const auto* Here=E.Stage?E.Stage:Site::RoomAt(E.Ear);const bool Known=Here&&(Site::Hospital||E.Stage);
    if(!E.Shaped||(E.RoomFor>.3f&&(Here!=E.Room||(!Site::Hospital&&E.RoomFor>1.f)))){
        FAsk A;A.Kind=FAsk::Space;bool New=!E.Shaped||Here!=E.Room;E.RoomFor=0;
        if(Known){
            const double X=(Here->X1-Here->X0)/100,Y=(Here->Y1-Here->Y0)/100,Z=(Here->Z1-Here->Z0)/100,V=X*Y*Z,S=2*(X*Y+X*Z+Y*Z);
            const bool Air=Here->Kind==0&&Here->Style!=17;E.Roof=!Air;
            const double Eats=S*Swallows(Here->Style);
            A.Decay=Air?.62f:float(FMath::Clamp(.161*V/Eats,.32,4.6));A.Bright=Air?.3f:Here->Style==5||Here->Style==6||Here->Style==9?.52f:Here->Style==13?.2f:.36f;
            A.Size=Air?3.4f:float(FMath::Clamp(4*V/S/4.4,.42,3.6));A.Echo=Air?.12f:float(FMath::Clamp(1.84*FMath::Pow(V,-.0886),.50,1.36));     // a big hall answers more softly, but for much longer
        }else{
            // The street: a roof above means a workshop hall, otherwise it is a yard between walls.
            FHitResult Up;const bool Under=Me->GetWorld()->LineTraceSingleByChannel(Up,E.Ear,E.Ear+FVector(0,0,2600),ECC_Visibility,FCollisionQueryParams(NAME_None,false,E.Self));
            New|=Under!=E.Roof;E.Roof=Under;A.Decay=Under?1.7f:.85f;A.Bright=.36f;A.Size=Under?1.7f:3.1f;A.Echo=Under?.32f:.12f;
        }
        E.Room=Here;if(New){E.Shaped=true;Stream->Asks.Enqueue(A);}
    }
    if(FMath::Abs(Dull-E.Mood)>.015f){E.Mood=Dull;FAsk A;A.Kind=FAsk::Mood;A.Gain=Dull;Stream->Asks.Enqueue(A);}
    // ---- everything that sounds and has a place
    for(int32 i=E.Live.Num();i-->0;){
        auto& L=E.Live[i];
        if(E.Now>L.Until){E.Live.RemoveAtSwap(i);continue;}
        if(L.Tied){
            if(const auto* Who=L.Who.Get())L.At=Who->GetActorLocation()+L.Off;
            else{L.Tied=false;if(L.Loop){End(L.Id,.25f);continue;}}
        }
        if(E.Now>=L.Again){L.Again=E.Now+.14;L.Way=Through(E.Ear,L.At,L.Who.Get());}
        else if(L.Way.Loud>.99f||FVector::DistSquared(L.Way.Seems,L.At)<4e4){L.Way.Seems=L.At;L.Way.Path=FVector::Dist(E.Ear,L.At);}
        // Round a corner a sound opens up within a tenth of a second or two, not from one frame to the next.
        const float K=1-FMath::Exp(-11.f*D);L.Loud+=(L.Way.Loud-L.Loud)*K;L.Cut=FMath::Exp(FMath::Lerp(FMath::Loge(L.Cut),FMath::Loge(L.Way.Cut),K));
        FAsk A;A.Kind=FAsk::Aim;A.Id=L.Id;const float s=L.Side,f=L.Front,w=L.Sent;Point(A,E,L);
        if(FMath::Abs(s-L.Side)+FMath::Abs(f-L.Front)<.006f&&FMath::Abs(w-L.Sent)<.01f*FMath::Max(.02f,w)&&FMath::Abs(L.Way.Loud-L.Loud)<.02f){L.Side=s;L.Front=f;L.Sent=w;continue;}
        Stream->Asks.Enqueue(A);
    }
}

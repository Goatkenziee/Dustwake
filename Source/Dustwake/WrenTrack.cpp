#include "WrenTrack.h"
#include "Palette.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"
#include "Containers/Queue.h"

struct FWrenNote
{
    bool Linked=false, Empty=false, Reset=false;
    float Room=0, Pan=0, Metres=0;
    int32 Gear=0;
    int32 Sound=-1, Tone=-1;
    bool Covered=false;
    float Gap=.064f, Rapid=0;
    int Rank=-1;
    bool Drive=false;
    int Cut=-1;
};

struct FWrenStream
{
    TArray<float> Take[532];
    int32 ToolCycle[5]={};
    bool Switchyard=false, Resonance=false;
    bool Action=false;
    bool Weather=false;
    bool FieldPass=false;
    bool Studio=false;
    bool Hunt=false;
    bool Extended=false;
    TQueue<FWrenNote,EQueueMode::Spsc> Notes;
    int32 Queued=0;
    TAtomic<int32> Played{0};
    TAtomic<bool> Ready{false};
    TAtomic<float> Loud{1};
};

namespace {
struct FPlaying
{
    int32 Take=-1;
    int64 Begin=0;
    float L=0, R=0;
    bool LastOnly=false;
    int64 EndAt=MAX_int64;
    bool Covered=false;
    float XL=0,XR=0;
    bool IsReport=false;
};

// Owned by the audio thread. No UObject access, asset loads or file IO in the render callback.
class FWrenGenerator final : public ISoundGenerator
{
    TSharedRef<FWrenStream,ESPMode::ThreadSafe> Data;
    FPlaying Voices[112];
    int64 Now=0, Last=-48000, RapidLast=-48000;
    float Loud=1;
    int32 Lead=0, Step=0, Accent=0, Variation=0, Cylinder=0, BurstSlice=0;
    bool Armed=false;
    static constexpr int Rate=48000;
    void Layer(int32 Take,int64 Start,float Level,float Pan=0,bool LastOnly=false,bool Covered=false,bool IsReport=false)
    {
        if(Level<.0001f)return;
        for(auto& V:Voices)if(V.Take<0){
            V={Take,Start,Level*FMath::Sqrt(1.f-Pan),Level*FMath::Sqrt(1.f+Pan),LastOnly,MAX_int64,Covered,0,0,IsReport};
            break;
        }
    }
    void FadeRelease(int64 Start,bool All=false)
    {
        for(auto& V:Voices)if(V.Take>=0&&(All||V.LastOnly)){
            if(V.Begin>=Start)V.Take=-1;
            else V.EndAt=FMath::Min(V.EndAt,Start+432);
        }
    }
    void Schedule(const FWrenNote& N)
    {
        if(N.Reset){FadeRelease(Now,true);Armed=false;RapidLast=-48000;return;}
        if(N.Rapid!=0&&N.Sound>=508&&N.Sound<516){
            // Schedule only confirmed shots. Let the last report ring out.
            const int64 Spacing=FMath::RoundToInt(FMath::Abs(N.Rapid)*Rate);
            const bool Follow=N.Rapid>0&&Now-RapidLast<Spacing*2;
            const int64 When=Follow?FMath::Clamp<int64>(RapidLast+Spacing,Now,Now+Spacing):Now+432;
            for(auto& V:Voices)if(V.Take>=508&&V.Take<516&&V.Begin<When)
                V.EndAt=FMath::Min(V.EndAt,When+912);
            Layer(N.Sound,When,N.Room*(Follow?.91f:1.07f),0,false,false,true);
            RapidLast=When;
            return;
        }
        if(N.Sound>=34){
            // Reports are counted on the mixer thread, not at submission.
            Layer(N.Sound,Now+int64(N.Metres*Rate),N.Room,N.Pan,false,N.Covered,(N.Sound>=480&&N.Sound<504)||(N.Sound>=508&&N.Sound<524));
            return;
        }
        if(N.Gear){
            for(auto& V:Voices)if(V.Take==32||V.Take==33)V.EndAt=FMath::Min(V.EndAt,Now+480);
            if(N.Gear>0){
                Layer(32+Variation,Now,.47f);
                Variation^=1;
            }
            Armed=false;return;
        }
        const int32 Interval=FMath::RoundToInt(Rate*N.Gap);
        const bool Link=Armed && N.Linked && Now-Last<Interval*2;
        // Budget 11 ms for jitter. Never schedule a future round without a matching event.
        int64 At=Now+528;
        if(Link)At=FMath::Max(Now,Last+Interval);
        At=FMath::Min(At,Now+int64(Interval));
        if(Link)FadeRelease(At);
        else{Lead=(Lead+3)%5;Step=(Step+7)%20;}
        const int Block=N.Tone>=0?34+N.Tone*37:0;
        const int32 Take=Block+(Link?5+Step:Lead);
        if(Link)Step=(Step+1)%20;
        const float Room=N.Room;
        const int32 Gap=FMath::RoundToInt(FMath::Clamp(2.f*N.Metres/344.f,.008f,.155f)*Rate);
        const float Near=1.f-FMath::Clamp(N.Metres/27.f,0.f,1.f);
        if(N.Rank>=0&&Data->Studio&&N.Cut>=0&&N.Cut<6){
            const int Base=260+11*N.Cut;
            if(Data->Action){
                // Divide one live burst at its real wavefronts. Sequence in order
                // and release only the final report into the surrounding space.
                if(!Link){Cylinder=(Cylinder+5)%8;BurstSlice=(BurstSlice+7)%16;}
                const int Hit=BurstSlice;BurstSlice=(BurstSlice+1)%16;
                const int End=(Cylinder+3*Hit)%8;
                const float Body[]={.62f,.87f,.52f,.68f,.84f,.66f};
                const float Edge[]={.74f,.88f,.91f,.72f,.59f,.81f};
                const float Push=Link?(N.Drive?.69f:.8f):1.f;
                if(Link){
                    Layer(448+Hit,At,Edge[N.Cut]*(N.Drive?.91f:.93f),0,false,false,true);
                    // No second sharp attack. The open-air tail begins after the crack.
                    Layer(504+End%4,At+1536,.165f+Room*.115f,.06f,true);
                }else{
                    Layer(464+Cylinder,At,Edge[N.Cut],0,true,false,true);
                }
                Layer(472+End,At+81,(Body[N.Cut]+.085f)*Push+.025f*N.Rank);
                // The selected desk recording remains audible and distinct.
                Layer(Link?Base+(Step*3)%7:N.Rank==3?Base+10:206+N.Cut,At,N.Cut==1?.077f:.248f);
                Layer(384+Accent,At+(N.Drive?880:1260),N.Drive?.128f:.094f,.17f);
                Layer(Base+8,At+Gap,(.054f+.091f*Near+.122f*Room)*(Link?.38f:1.f),N.Pan);
                Layer(392+End%4,At+Gap,.062f+Room*.192f,N.Pan*.60f,true);
                Layer(396+Accent,At+8620,N.Empty?.125f:.049f,.38f,true);
                if(N.Drive)Layer(400+End%4,At+128,.082f,.08f);
                Accent=(Accent+1)%4;Last=At;Armed=true;return;
            }
            if(Data->Weather){
                // One distinct onset per actual firing event. Rapid fire leaves the
                // last natural decay intact without stacking a room tail per round.
                int Pick=(Step+Accent*2+N.Cut)%8;
                const float Low[]={.47f,.86f,.38f,.65f,.79f,.52f};
                const float Edge[]={.78f,.71f,.91f,.74f,.58f,.85f};
                Layer(408+Pick,At,Edge[N.Cut]*(Link?.87f:1.f),0,false,false,true);
                Layer(416+(Pick+3)%8,At+54,Low[N.Cut]*(Link?.72f:1.f)+.02f*N.Rank);
                Layer(Link?Base+(Step*3)%7:N.Rank==3?Base+10:206+N.Cut,At+26,N.Cut==1?.216f:.32f);
                Layer(384+Accent,At+(N.Drive?613:1087),N.Drive?.097f:.074f,.15f);
                Layer(424+Pick%4,At+2016,.098f+.129f*Room,.09f,true);
                Layer(Base+8,At+Gap,(.051f+.072f*Near+.064f*Room)*(Link?.45f:1.f),N.Pan);
                Layer(404+Accent,At+4490,N.Empty?.198f:.074f,-.17f,true);
                if(N.Drive)Layer(400+Pick%4,At+81,.147f,.07f);
                Accent=(Accent+1)%4;Last=At;Armed=true;return;
            }
            Layer(Link?Base+(Step*3)%7:N.Rank==3?Base+10:206+N.Cut,At,Link?.762f:.879f,0,false,false,true);
            if(N.Rank&&Link)Layer(Base+10,At+78,.029f*N.Rank);
            if(Data->FieldPass){
                // Keep the sharp report at the event. Let the lower body and ejection answer it.
                int Variety=(Accent+Step+N.Cut)%4;
                const float Mass=N.Cut==1||N.Cut==4?.51f:N.Cut==2?.215f:.346f;
                Layer(388+Variety,At+128,Mass*(Link?.98f:1.33f)+.025f*N.Rank);
                Layer(400+N.Cut%4,At+32,Link?.094f:.184f);
                Layer(384+Accent,At+(N.Drive?712:1024),N.Drive?.163f:.12f,.205f);
                Layer(392+Variety,At+2210,.216f+.17f*Room,-N.Pan,true);
                if(N.Drive)Layer(396+Variety,At+1048,.105f,.23f);
            }else if(N.Drive)Layer(28+(Step%4),At+471,.114f,Step%2?.24f:-.24f);
            // Only the last round opens the long stereo release.
            Layer(Base+7,At+1310,(.306f+.016f*N.Rank)*(1.f-.48f*Room),0,true);
            Layer(Base+8,At+Gap,(.092f+.137f*Near)*(Link?.53f:1.f),N.Pan);
            Layer(28+Accent,At+3610,N.Empty?.235f:.125f,.13f,true);
            if(N.Rank==3&&N.Empty)Layer(365,At+3610,.086f,-.10f,true);
            Accent=(Accent+1)%4;Last=At;Armed=true;return;
        }else if(N.Rank>=0&&Data->Extended){
            // A bright forward report, an offset low body, and a short, alternating bolt.
            const int Cycle=Take-Block;
            const int Body=Link?5+(Cycle*7+3)%20:(Cycle+3)%5;
            Layer(34+Cycle,At,(Link?.464f:.576f)*(N.Tone==2?.73f:1.f),0,false,false,true);
            Layer(71+Body,At+91,(Link?.314f:.44f)+N.Rank*.036f+(N.Tone==1?.09f:0));
            if(N.Tone==2)Layer(108+Body,At+180,.23f);
            Layer(28+(Step%4),At+(N.Drive?421:715),N.Drive?.152f:.089f,Step%2?.22f:-.22f);
            Layer(71+25,At+1230,(.092f+.022f*N.Rank)*(1.f-.55f*Room),0,true);
        }else Layer(Take,At,Link?.704f:.824f,0,false,false,true);
        // One exposed, stereo field decay when the last report clears. Each surface
        // can also answer during fire. The near wall determines delay and bearing.
        Layer(Block+25,At+1680,(Block?(Link?.194f:.213f):(Link?.138f:.110f))*(1.f-.52f*Room),0,true);
        Layer(Block+26,At+Gap,(.064f+.049f*Near)*(1.f-.71f*Room)*(Link?.44f:1.f),N.Pan);
        Layer(Block+27,At+830,Room*(Link?.062f:.145f),-.14f*N.Pan);
        Accent=(Accent+1)%4;
        Layer(28+Accent,At+4500,N.Empty?.20f:Link?.113f:.074f,.13f,true);
        Last=At;Armed=true;
    }
public:
    explicit FWrenGenerator(TSharedRef<FWrenStream,ESPMode::ThreadSafe> In):Data(In){}
    virtual int32 GetNumChannels() const override{return 2;}
    virtual int32 GetDesiredNumSamplesToRenderPerCallback() const override{return 1024;}
    virtual void OnBeginGenerate() override { Data->Ready.Store(true); }
    virtual void OnEndGenerate() override { Data->Ready.Store(false); }
    virtual int32 OnGenerateAudio(float* Out,int32 Count) override
    {
        FMemory::Memzero(Out,Count*sizeof(float));
        FWrenNote Note;
        while(Data->Notes.Dequeue(Note))Schedule(Note);
        const int32 Frames=Count/2;
        for(auto& V:Voices){
            if(V.Take<0||V.Begin>=Now+Frames)continue;
            const auto& Wave=Data->Take[V.Take];
            if(V.IsReport&&V.Begin>=Now)++Data->Played;
            const int64 Until=FMath::Min(V.EndAt,V.Begin+Wave.Num()/2);
            const int32 Stop=int32(FMath::Min(Until-Now,int64(Frames)));
            for(int32 i=int32(FMath::Max(int64(0),V.Begin-Now));i<Stop;++i){
                const int32 j=int32(Now+i-V.Begin)*2;
                float Fade=V.EndAt==MAX_int64?1.f:FMath::Min(1.f,float(V.EndAt-Now-i)/432.f);
                if(V.Covered){
                    V.XL+=.138f*(Wave[j]-V.XL);V.XR+=.138f*(Wave[j+1]-V.XR);
                    Out[2*i]+=V.XL*V.L*Fade;Out[2*i+1]+=V.XR*V.R*Fade;
                }else{Out[2*i]+=Wave[j]*V.L*Fade;Out[2*i+1]+=Wave[j+1]*V.R*Fade;}
            }
            if(Now+Frames>=Until)V.Take=-1;
        }
        // Reduce peaks from coincident reports, while preserving the quieter field recordings.
        for(int i=0;i<Count;++i){
            float A=FMath::Abs(Out[i]);
            if(A>.82f)Out[i]=FMath::Sign(Out[i])*(.82f+.17f*(1.f-FMath::Exp(-5.88f*(A-.82f))));
        }
        const float To=Data->Loud.Load();if(Loud!=1||To!=1)for(int i=0;i<Count;++i){if(!(i&63))Loud+=(To-Loud)*.03f;Out[i]*=Loud;}
        Now+=Frames;
        return Count;
    }
};
}

bool UWrenTrack::OpenBank()
{
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Performances/Wren.dwpcm")))||Bytes.Num()<12)return false;
    FMemoryReader File(Bytes);
    uint32 Magic=0,Rate=0,Count=0;
    File<<Magic<<Rate<<Count;
    if(Magic!=0x36435744u || Rate!=48000 || Count!=34)return false;
    auto Bank=MakeShared<FWrenStream,ESPMode::ThreadSafe>();
    for(int32 T=0;T<34;++T){
        auto& Wave=Bank->Take[T];
        uint32 Frames=0; File<<Frames;
        if(!Frames||Frames>96000||File.Tell()+Frames*4>File.TotalSize())return false;
        TArray<int16> PCM;
        PCM.SetNumUninitialized(Frames*2);
        File.Serialize(PCM.GetData(),Frames*4);
        Wave.SetNumUninitialized(PCM.Num());
        for(int32 i=0;i<PCM.Num();++i)Wave[i]=PCM[i]/32768.f;
    }
    if(File.IsError()||File.Tell()!=File.TotalSize())return false;
    {
        TArray<uint8> Extra;
        if(FFileHelper::LoadFileToArray(Extra,*(FPaths::ProjectContentDir()/TEXT("FieldTakes/Choir.dwpcm")))&&Extra.Num()>12){
            FMemoryReader Reads(Extra);
            uint32 Id=0,Hz=0,N=0;
            Reads<<Id<<Hz<<N;
            bool Valid=Id==0x38435744u&&Hz==48000&&N==160;
            for(int i=34;Valid&&i<194;i++){
                uint32 Frames=0;Reads<<Frames;
                if(!Frames||Frames>144000||Reads.Tell()+Frames*4>Reads.TotalSize()){Valid=false;break;}
                TArray<int16> Samples;
                Samples.SetNumUninitialized(Frames*2);
                Reads.Serialize(Samples.GetData(),Frames*4);
                auto& Wave=Bank->Take[i];
                Wave.SetNumUninitialized(Frames*2);
                for(int32 j=0;j<Samples.Num();j++)Wave[j]=Samples[j]/32768.f;
            }
            Bank->Extended=Valid&&!Reads.IsError()&&Reads.Tell()==Reads.TotalSize();
        }
        UE_LOG(LogTemp,Display,TEXT("FOUNDRY field bank=%d bytes=%d"),Bank->Extended,Extra.Num());
    }
    {
        TArray<uint8> Extra;
        if(FFileHelper::LoadFileToArray(Extra,*(FPaths::ProjectContentDir()/TEXT("FieldTakes/Hunt.dwpcm")))&&Extra.Num()>8){
            FMemoryReader In(Extra);
            uint32 Id=0,CountHunt=0;In<<Id<<CountHunt;
            bool Valid=Id==0x39544E48u&&CountHunt==12;
            for(int i=194;Valid&&i<206;++i){
                uint32 Frames=0;In<<Frames;
                if(In.IsError()||!Frames||Frames>288000||In.Tell()+Frames*4>In.TotalSize()){Valid=false;break;}
                auto& Wave=Bank->Take[i];Wave.SetNumUninitialized(Frames*2);
                TArray<int16> PCM;PCM.SetNumUninitialized(Frames*2);In.Serialize(PCM.GetData(),Frames*4);
                for(int j=0;j<PCM.Num();++j)Wave[j]=PCM[j]/32768.f;
            }
            Bank->Hunt=Valid&&!In.IsError()&&In.Tell()==In.TotalSize();
        }
        UE_LOG(LogTemp,Display,TEXT("SHIFT hunt bank=%d"),Bank->Hunt);
    }
    {
        TArray<uint8> BytesStudio;
        if(FFileHelper::LoadFileToArray(BytesStudio,*(FPaths::ProjectContentDir()/TEXT("FieldTakes/Studio.dwpcm")))&&BytesStudio.Num()>8){
            FMemoryReader In(BytesStudio);
            uint32 Tag=0,Items=0;In<<Tag<<Items;
            bool Ok=Tag==0x31445453u&&Items==160;
            for(int i=206;Ok&&i<366;++i){
                uint32 Frames=0;In<<Frames;
                if(In.IsError()||!Frames||Frames>384000||In.Tell()+Frames*4>In.TotalSize()){Ok=false;break;}
                auto& Wave=Bank->Take[i];Wave.SetNumUninitialized(Frames*2);
                TArray<int16> PCM;PCM.SetNumUninitialized(Frames*2);In.Serialize(PCM.GetData(),Frames*4);
                for(int j=0;j<PCM.Num();++j)Wave[j]=PCM[j]/32768.f;
            }
            Bank->Studio=Ok&&!In.IsError()&&In.Tell()==In.TotalSize();
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO bank=%d bytes=%d"),Bank->Studio,BytesStudio.Num());
    }
    {
        TArray<uint8> BytesFeel;
        if(FFileHelper::LoadFileToArray(BytesFeel,*(FPaths::ProjectContentDir()/TEXT("FieldTakes/Feel.dwpcm")))&&BytesFeel.Num()>8){
            FMemoryReader In(BytesFeel);
            uint32 Tag=0,Items=0;In<<Tag<<Items;
            bool Ok=Tag==0x4c454546u&&Items==42;
            for(int i=366;Ok&&i<408;++i){
                uint32 Frames=0;In<<Frames;
                if(In.IsError()||!Frames||Frames>96000||In.Tell()+Frames*4>In.TotalSize()){Ok=false;break;}
                auto& Wave=Bank->Take[i];Wave.SetNumUninitialized(Frames*2);
                TArray<int16> PCM;PCM.SetNumUninitialized(Frames*2);In.Serialize(PCM.GetData(),Frames*4);
                for(int j=0;j<PCM.Num();++j)Wave[j]=PCM[j]/32768.f;
            }
            Bank->FieldPass=Ok&&!In.IsError()&&In.Tell()==In.TotalSize();
        }
        UE_LOG(LogTemp,Display,TEXT("FOLEY loaded=%d"),int(Bank->FieldPass));
    }
    {
        TArray<uint8> BytesWind;
        if(FFileHelper::LoadFileToArray(BytesWind,*(FPaths::ProjectContentDir()/TEXT("FieldTakes/Weather.dwpcm")))&&BytesWind.Num()>4){
            FMemoryReader In(BytesWind);
            uint32 Tag=0;In<<Tag;
            bool Ok=Tag==0x31444E57u;
            for(int i=408;Ok&&i<448;++i){
                uint32 Frames=0;In<<Frames;
                if(In.IsError()||!Frames||Frames>480000||In.Tell()+Frames*4>In.TotalSize()){Ok=false;break;}
                auto& Wave=Bank->Take[i];Wave.SetNumUninitialized(Frames*2);
                TArray<int16> PCM;PCM.SetNumUninitialized(Frames*2);In.Serialize(PCM.GetData(),Frames*4);
                for(int j=0;j<PCM.Num();++j)Wave[j]=PCM[j]/32768.f;
            }
            Bank->Weather=Ok&&!In.IsError()&&In.Tell()==In.TotalSize();
        }
        UE_LOG(LogTemp,Display,TEXT("SQUALL loaded=%d"),int(Bank->Weather));
    }
    {
        TArray<uint8> Raw;
        if(FFileHelper::LoadFileToArray(Raw,*(FPaths::ProjectContentDir()/TEXT("FieldTakes/Works.dwpcm")))&&Raw.Num()>8){
            FMemoryReader In(Raw);uint32 Tag=0,Items=0;In<<Tag<<Items;
            bool Ok=Tag==0x314B5257u&&Items==60;
            for(int k=448;Ok&&k<508;k++){
                uint32 Frames=0;In<<Frames;
                if(In.IsError()||!Frames||Frames>96000||In.Tell()+Frames*4>In.TotalSize()){Ok=false;break;}
                TArray<int16> PCM;PCM.SetNumUninitialized(Frames*2);In.Serialize(PCM.GetData(),Frames*4);
                auto& Wave=Bank->Take[k];Wave.SetNumUninitialized(Frames*2);
                for(int j=0;j<PCM.Num();j++)Wave[j]=PCM[j]/32768.f;
            }
            Bank->Action=Ok&&Bank->Weather&&Bank->FieldPass&&!In.IsError()&&In.Tell()==In.TotalSize();
        }
        UE_LOG(LogTemp,Display,TEXT("HANDLING sampler=%d takes=60"),int(Bank->Action));
    }
    {
        TArray<uint8> Raw;
        if(FFileHelper::LoadFileToArray(Raw,*(FPaths::ProjectContentDir()/TEXT("FieldTakes/Switchyard.dwpcm")))&&Raw.Num()>8){
            FMemoryReader In(Raw);uint32 Tag=0,Items=0;In<<Tag<<Items;
            bool Ok=Tag==0x314B5257u&&Items==16;
            for(int k=508;Ok&&k<524;k++){
                uint32 Frames=0;In<<Frames;
                if(In.IsError()||!Frames||Frames>96000||In.Tell()+Frames*4>In.TotalSize()){Ok=false;break;}
                TArray<int16> PCM;PCM.SetNumUninitialized(Frames*2);In.Serialize(PCM.GetData(),Frames*4);
                auto& Wave=Bank->Take[k];Wave.SetNumUninitialized(Frames*2);
                for(int j=0;j<PCM.Num();j++)Wave[j]=PCM[j]/32768.f;
            }
            Bank->Switchyard=Ok&&Bank->Weather&&Bank->FieldPass&&!In.IsError()&&In.Tell()==In.TotalSize();
        }
        UE_LOG(LogTemp,Display,TEXT("SWITCHYARD sampler=%d takes=16"),int(Bank->Switchyard));
    }
    {
        TArray<uint8> Raw;
        if(FFileHelper::LoadFileToArray(Raw,*(FPaths::ProjectContentDir()/TEXT("FieldTakes/Resonance.dwpcm")))&&Raw.Num()>8){
            FMemoryReader In(Raw);uint32 Tag=0,Items=0;In<<Tag<<Items;
            bool Ok=Tag==0x314B5257u&&Items==8;
            for(int k=524;Ok&&k<532;k++){
                uint32 Frames=0;In<<Frames;
                if(In.IsError()||!Frames||Frames>96000||In.Tell()+Frames*4>In.TotalSize()){Ok=false;break;}
                TArray<int16> PCM;PCM.SetNumUninitialized(Frames*2);In.Serialize(PCM.GetData(),Frames*4);
                auto& Wave=Bank->Take[k];Wave.SetNumUninitialized(Frames*2);
                for(int j=0;j<PCM.Num();j++)Wave[j]=PCM[j]/32768.f;
            }
            Bank->Resonance=Ok&&Bank->Weather&&Bank->FieldPass&&!In.IsError()&&In.Tell()==In.TotalSize();
        }
        UE_LOG(LogTemp,Display,TEXT("RESONANCE sampler=%d takes=8"),int(Bank->Resonance));
    }
    Stream=Bank;
    bAllowSpatialization=false;
    UE_LOG(LogTemp,Display,TEXT("WREN stereo performance loaded %d bytes"),Bytes.Num());
    return true;
}
bool UWrenTrack::Init(int32& SampleRate)
{
    NumChannels=2;SampleRate=48000;PreferredBufferLength=1024;return true;
}
ISoundGeneratorPtr UWrenTrack::CreateSoundGenerator(const FSoundGeneratorInitParams& Params)
{
    if(!Stream)return nullptr;
    return MakeShared<FWrenGenerator,ESPMode::ThreadSafe>(Stream.ToSharedRef());
}
bool UWrenTrack::Strike(bool Linked,float Room,float Pan,float Distance,bool Empty,float Gap,int Rank,bool Drive,int Cut)
{
    if(!Stream||!Stream->Ready.Load())return false;
    FWrenNote Note{Linked,Empty,false,Room,FMath::Clamp(Pan,-.83f,.83f),Distance};
    Note.Cut=Cut;Note.Gap=Gap;Note.Rank=Rank;Note.Drive=Drive;
    Note.Tone=Stream->Extended&&Tone>=0&&Tone<3?Tone:-1;
    Stream->Notes.Enqueue(Note);
    ++Stream->Queued;
    return true;
}
bool UWrenTrack::ReloadSound()
{
    if(!Stream||!Stream->Ready.Load())return false;
    FWrenNote Cue;Cue.Gear=1;Stream->Notes.Enqueue(Cue);InReload=true;
    return true;
}
void UWrenTrack::CancelReload()
{
    if(InReload&&Stream&&Stream->Ready.Load()){
        FWrenNote Cue;Cue.Gear=-1;Stream->Notes.Enqueue(Cue);
    }
    InReload=false;
}
void UWrenTrack::ResetTrack()
{
    InReload=false;
    if(Stream&&Stream->Ready.Load())Stream->Notes.Enqueue(FWrenNote{false,false,true});
}
int32 UWrenTrack::QueuedCount() const {return Stream?Stream->Queued:0;}
int32 UWrenTrack::PlayedCount() const {return Stream?Stream->Played.Load():0;}

void UWrenTrack::Volume(float All){if(Stream.IsValid())Stream->Loud.Store(FMath::Clamp(All,0.f,1.f));}
bool UWrenTrack::HasStudio() const{return HasField()&&Stream->Studio;}
bool UWrenTrack::HasField() const{return Stream&&Stream->Extended&&Stream->Ready.Load();}
bool UWrenTrack::Clip(int Index,float Level,float Pan,float Seconds,bool Muffled,float Rapid)
{
    if(!HasField()||Index<34||Index>=503||(Index>=495?!Stream->Resonance:Index>=489?!Stream->Switchyard:Index>=448?!Stream->Action:Index>=408?!Stream->Weather:Index>=366?!Stream->FieldPass:Index>=206?!Stream->Studio:Index>=194&&!Stream->Hunt))return false;
    FWrenNote Note;
    if(Index>=480&&Index<495){
        const int Kind=(Index-480)/3;
        int& Cursor=Stream->ToolCycle[Kind];
        const int Sequence[]={0,4,1,6,3,5,2,7,4,2,5,0,7,1,3,6};
        Index=(Kind<3?480+Kind*8:508+(Kind-3)*8)+Sequence[Cursor];
        Cursor=(Cursor+1)%16;++Stream->Queued;
        if(FParse::Param(FCommandLine::Get(),TEXT("DistrictLine")))UE_LOG(LogTemp,Display,TEXT("WORKS sampler tool=%d slot=%d"),Kind,Index);
    }else if(Index>=495)Index=524+(Index-495);
    Note.Rapid=Rapid;
    Note.Sound=Index;Note.Room=FMath::Clamp(Level,0.f,1.4f);
    Note.Pan=FMath::Clamp(Pan,-.95f,.95f);
    Note.Metres=FMath::Clamp(Seconds,0.f,4.0f);Note.Covered=Muffled;
    Stream->Notes.Enqueue(Note);
    return true;
}

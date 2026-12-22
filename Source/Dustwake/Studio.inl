#include "Misc/FileHelper.h"
#include "Misc/Crc.h"

bool FDWDesk::Save(){
    if(File.IsEmpty())return true;
    TArray<uint8> B;B.Add(1);B.Append(Track,9);B.Append(Stars,54);B.Append(Fav,54);B.Add(Rank);B.Add(Look);B.Add(Pack);
    uint32 CRC=FCrc::MemCrc32(B.GetData(),B.Num());
    B.Append(reinterpret_cast<const uint8*>(&CRC),4);
    const FString Temp=File+TEXT(".pending");
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(File),true);
    Dirty=!FFileHelper::SaveArrayToFile(B,*Temp)||!IFileManager::Get().Move(*File,*Temp,true);
    return !Dirty;
}
void FDWDesk::Load(const FString& Slot,bool Testing){
    const bool Check=FParse::Param(FCommandLine::Get(),TEXT("StudioReview"));
    if(Testing&&!Check)return;
    File=FPaths::ProjectSavedDir()/TEXT("SaveGames")/((Testing?FString(TEXT("QA-Desk")):Slot)+TEXT(".studio"));
    TArray<uint8> B;
    if(!FFileHelper::LoadFileToArray(B,*File)||B.Num()!=125||B[0]!=1)return;
    uint32 Expected=0;FMemory::Memcpy(&Expected,B.GetData()+121,4);
    if(Expected!=FCrc::MemCrc32(B.GetData(),121))return;
    for(int i=0;i<9;i++)Track[i]=B[i+1]%6;
    for(int i=0;i<54;i++){Stars[i]=B[i+10]%6;Fav[i]=B[i+64]&1;}
    Rank=B[118]%4;Look=B[119]%3;Pack=B[120]%2;
    Index=Track[0];
}
void FDWDesk::Play(ARelayPilot* P,int Take){
    auto* Audio=P->CloseTrack.Get();
    if(!Audio||!Audio->HasStudio())return;
    Audio->ResetTrack();
    const int Ticket=++P->ListenSerial;
    Sounding=Take;
    P->PreviewLength=P->DemoVoice=Row==7?7.25f:Row==5?3.25f:Row==0?2.24f:Row==1?1.73f:1.82f;
    if(Row==0){
        const bool Max=Mode==1,Indoor=Mode==2;
        const float Gap=Max?.03552f:.064f;
        for(int k=0;k<(Max?13:8);k++){
            FTimerHandle H;
            P->GetWorldTimerManager().SetTimer(H,FTimerDelegate::CreateWeakLambda(P,[P,k,Gap,Take,Max,Indoor,Ticket](){
                if(P->Screen!=6||P->ListenSerial!=Ticket||!P->CloseTrack)return;
                if(P->Deck.Mode==3)P->CloseTrack->Clip(269+Take*11,.315f,.28f,.14f);
                else P->CloseTrack->Strike(k>1,Indoor?.94f:.08f,-.35f,Indoor?3.4f:15.f,false,Gap,Max?3:0,Max,Take);
            }),k==0?.012f:.624f+(k-1)*Gap,false);
        }
    }else if(Row==1){
        for(int k=0;k<4;k++){
            Audio->Clip(k?326+Take*3+k-1:212+Take,.41f,k%2?.125f:-.125f,.015f+k*.38f);
            if(Mode)Audio->Clip(169+(Mode-1)*6+k,.26f,0,.031f+k*.38f);
        }
    }else if(Row==8){
        for(int k=0;k<4;k++)Audio->Clip(k?344+Take*3+k-1:254+Take,.46f,k%2?.31f:-.26f,.01f+.254f*k);
    }else Audio->Clip(206+Row*6+Take,Row==7?.23f:Row==6?.39f:.64f,0);
    UE_LOG(LogTemp,Display,TEXT("DESK listen row=%d take=%d mode=%d"),Row,Take,Mode);
}
void FDWDesk::Click(ARelayPilot* P,int Id){
    if(Id==50){Index=Track[Row];Pin=-1;Sounding=-1;P->Page(6);return;}
    if(Id==51){
        if(Rank<3&&P->Profile->Scrip>=75*(Rank+1)){
            P->Profile->Scrip-=75*(Rank+1);++Rank;
            if(Save())P->Commit();else{P->Profile->Scrip+=75*Rank;--Rank;}
        }return;
    }
    if(Id==52){Style=P->Profile->Dye;Carry=Pack;Spin=30;Zoom=0;P->Page(7);return;}
    if(Id>=90&&P->Screen==7){
        if(Id==90)Style=(Style+1)%3;
        if(Id==91)Carry=1-Carry;
        if(Id==92)Spin=FMath::Fmod(Spin+60.f,360.f);
        if(Id==93)Zoom=1-Zoom;
        if(Id==94){Look=Style;Pack=Carry;P->Profile->Dye=Style;P->Commit();Save();P->Page(2);}
        if(Id==95)P->Page(2);
        return;
    }
    if(P->Screen!=6)return;
    if(Id>=60&&Id<69){Row=Id-60;Index=Track[Row];Mode=0;Pin=-1;Play(P,Index);return;}
    if(Id>=70&&Id<76){Index=Id-70;Play(P,Index);return;}
    if(Id==76){Pin=Index;Play(P,Pin);}
    if(Id==77)Play(P,Pin<0?Track[Row]:Pin);
    if(Id==78)Play(P,Index);
    if(Id==79){Track[Row]=Index;Save();Play(P,Index);}
    if(Id==80){Fav[6*Row+Index]^=1;Save();}
    if(Id>=81&&Id<=85){Stars[6*Row+Index]=Id-80;Save();}
    if(Id==86){Mode=(Mode+1)%4;Play(P,Index);}
    if(Id==87)P->Page(3);
    if(Id==88){++P->ListenSerial;if(P->CloseTrack)P->CloseTrack->ResetTrack();Sounding=-1;P->DemoVoice=0;}
}
void FDWDesk::Test(ARelayPilot* P){
#if !UE_BUILD_SHIPPING
    if(P->DemoElapsed*10.f<float(P->DemoStep+1))return;
    if(P->DemoStep==0&&FParse::Param(FCommandLine::Get(),TEXT("FitOnly"))){P->DemoStep=381;P->DemoElapsed=38.2f;P->Page(2);}
    const int N=++P->DemoStep;
    auto Shot=[](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(FString(Name),false,false);};
    if(FParse::Param(FCommandLine::Get(),TEXT("KitPrint"))){
        if(N==2){P->Profile->Music=0;if(P->Music)P->Music->Stop();P->Pick(50);Row=0;}
        if(N==9)UAudioMixerBlueprintLibrary::StartRecordingOutput(P,40.f);
        if(N>=11&&N<311&&(N-11)%25==0){
            int i=(N-11)/25;Mode=i/6;Click(P,70+i%6);
        }
        if(N==311)UAudioMixerBlueprintLibrary::StopRecordingOutput(P,EAudioRecordingExportType::WavFile,TEXT("KitPrint"),TEXT(""));
        if(N==324)FPlatformMisc::RequestExit(false);
        return;
    }
    if(N==2){Rank=0;Pack=0;P->Profile->Music=0;P->Profile->Scrip=500;P->Pick(50);}
    if(N==7)UAudioMixerBlueprintLibrary::StartRecordingOutput(P,48.f);
    if(N==9)Click(P,71);
    if(N==12)Click(P,76);
    if(N==14)Click(P,73);
    if(N==16)Click(P,85);
    if(N==17){Fav[3]=0;Click(P,80);}
    if(N==18)Click(P,79);
    if(N==20)Click(P,86);
    if(N==28)Shot(TEXT("Studio"));
    if(N==32)Click(P,77);
    if(N>=43&&N<367&&(N-43)%6==0){
        int i=(N-43)/6;Row=i/6;Mode=0;Click(P,70+i%6);
    }
    if(N==368)UAudioMixerBlueprintLibrary::StopRecordingOutput(P,EAudioRecordingExportType::WavFile,TEXT("StudioReview"),TEXT(""));
    if(N==371){
        FDWDesk Copy;Copy.Load(TEXT(""),true);
        UE_LOG(LogTemp,Display,TEXT("DESK persistence=%d rating=%d favorite=%d"),Copy.Track[0],Copy.Stars[3],Copy.Fav[3]);
        P->Page(2);
    }
    if(N==374||N==377||N==380)P->Pick(51);
    if(N==383)Shot(TEXT("Locker"));
    if(N==386)P->Pick(52);
    if(N==396)Shot(TEXT("Fitting"));
    if(N==398){Click(P,90);Click(P,92);Click(P,93);}
    if(N==407)Shot(TEXT("Fitting2"));
    if(N==409)Click(P,94);
    if(N==412)P->Pick(0);
    if(N==420)if(auto* R=Cast<ARunner>(P->GetPawn())){
        UE_LOG(LogTemp,Display,TEXT("DESK rank=%d gap=%.5f active=%d"),R->AnimalStage(),R->FireGap(),R->Active);
        R->Act(16);
    }
    if(N==428)if(auto* R=Cast<ARunner>(P->GetPawn())){Shot(TEXT("Ready"));UE_LOG(LogTemp,Display,TEXT("DESK flux=%d gap=%.5f"),R->RelayDrive,R->FireGap());}
    if(N==435)FPlatformMisc::RequestExit(false);
#endif
}


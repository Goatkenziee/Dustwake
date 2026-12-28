#pragma once
#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "WrenTrack.generated.h"

struct FWrenStream;

// The component hosts a sampler. The generator only plays recorded audio.
UCLASS()
class UWrenTrack final : public USynthComponent
{
    GENERATED_BODY()
public:
    bool OpenBank();
    bool Strike(bool Linked, float Room, float Pan, float Distance, bool Empty,float Gap=.064f,int Rank=-1,bool Drive=false,int Cut=-1);
    bool HasField() const;
    bool HasStudio() const;
    void Volume(float All);
    bool Clip(int Index,float Level,float Pan=0,float Seconds=0,bool Muffled=false,float Rapid=0);
    int32 Tone=0;
    void ResetTrack();
    bool ReloadSound();
    void CancelReload();
    bool InReload=false;
    int32 QueuedCount() const;
    int32 PlayedCount() const;
protected:
    virtual bool Init(int32& SampleRate) override;
    virtual ISoundGeneratorPtr CreateSoundGenerator(const FSoundGeneratorInitParams& Params) override;
private:
    TSharedPtr<FWrenStream, ESPMode::ThreadSafe> Stream;
};

// The game's own mixer (Source/Dustwake/Mixer.inl) by itself, for the browser: it runs in the thread that feeds the loudspeakers,
// so that a slow picture can neither tear the sound nor hold it back. page/mixer.js brings it the bank and the messages of the game.
#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "Takes.h"
#include "Hearing.h"
#include "Async/ParallelFor.h"
#include "Containers/Queue.h"
#include <atomic>
#include "Mixer.inl"
#include <emscripten.h>
// The two things it touches of the stand-in engine, and needs nothing of: names, and what to do when something is broken.
uint32 FName::Put(std::wstring){return 0;}
void Bench::Broken(const char*,const char*,int){__builtin_trap();}
#define WEB extern "C" EMSCRIPTEN_KEEPALIVE
namespace {
TArray<uint8> Raw;std::vector<FAsk> In;std::vector<float> Out;
TSharedPtr<FHearing,ESPMode::ThreadSafe> Line;TSharedPtr<FHearingMix,ESPMode::ThreadSafe> Mix;
}
WEB uint8* mix_bank(int Bytes){Raw.SetNumUninitialized(Bytes);return Raw.GetData();}
WEB int mix_open(){auto B=MakeShared<FFoundryBank,ESPMode::ThreadSafe>();B->Raw=MoveTemp(Raw);if(!B->Read())return 0;Line=MakeShared<FHearing,ESPMode::ThreadSafe>();Line->Bank=B;Line->Ready=true;Mix=MakeShared<FHearingMix,ESPMode::ThreadSafe>(Line.ToSharedRef());return B->Takes.Num();}
WEB int mix_size(){return int(sizeof(FAsk));}
WEB void* mix_asks(int n){if(In.size()<size_t(n))In.resize(size_t(n)+64);return In.data();}
WEB void mix_take(int n,float All,float Talk){if(!Line)return;for(int i=0;i<n;i++)Line->Asks.Enqueue(In[size_t(i)]);Line->All=All;Line->Talk=Talk;}
WEB const float* mix_render(int Frames){if(Out.size()<size_t(Frames)*2)Out.assign(size_t(Frames)*2,0.f);if(Mix)Mix->OnGenerateAudio(Out.data(),Frames*2);return Out.data();}
WEB float mix_peak(){return Line?Line->Peak.exchange(0.f):0.f;}

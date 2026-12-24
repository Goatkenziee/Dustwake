// Most tests need the finished walk map and do not ask how it came about. Measuring the hospital takes ten seconds, so the first test that needs it writes it down
// and all others read it. The name of the file holds the fingerprint of this very program and of the building: whatever changes in either of them, the map is measured anew.
// hospital.cpp and gates.cpp look at the map itself and always measure it.
#include <cstdio>
#include <filesystem>
#include <unistd.h>
#define private public
#include "Walk.h"
#undef private
#include "Site.h"
#include "../walkfile.inl"
#include "stage.h"
namespace fs=std::filesystem;
static uint64 Print(const char* Name){
    uint64 k=1469598103934665603ull;if(FILE* f=std::fopen(Name,"rb")){static uint64 Buf[1<<16];size_t n;while((n=std::fread(Buf,1,sizeof Buf,f))>0){if(n%8)std::memset((char*)Buf+n,0,8-n%8);for(size_t i=0;i<(n+7)/8;i++)k=(k^Buf[i])*1099511628211ull^(k>>29);}std::fclose(f);}return k;
}
int32 Stage::Paths(UWalkMap* Map){
    if(!Map)return 0;if(Map->Ready())return Map->Num();
    static const uint64 Me=Print("/proc/self/exe"),House=Print("Saved/Bench/cecilia.soup");char Key[80];std::snprintf(Key,sizeof Key,"%s_%016llx%016llx.bin",Site::Hospital?"hospital":"street",(unsigned long long)Me,(unsigned long long)House);
    const fs::path Dir="Saved/Bench/walk",File=Dir/Key;std::error_code e;fs::create_directories(Dir,e);
    if(fs::exists(File,e))if(const int32 n=WalkFile::Load(Map,File.string()))return n;
    Map->Finish();const fs::path Mine=Dir/(std::string(Key)+"."+std::to_string(getpid()));if(WalkFile::Save(Map,Mine.string()))fs::rename(Mine,File,e);
    // Only the maps of the last few programs are worth keeping.
    std::vector<std::pair<fs::file_time_type,fs::path>> Old;for(const auto& f:fs::directory_iterator(Dir,e))Old.push_back({f.last_write_time(e),f.path()});std::sort(Old.begin(),Old.end());for(size_t i=0;i+8<Old.size();i++)fs::remove(Old[i].second,e);
    return Map->Num();
}

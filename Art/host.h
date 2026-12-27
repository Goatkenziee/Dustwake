// What the art and sound tools ask of the operating system. The same source builds with Visual C++ on Windows and with g++ on Linux.
#pragma once
#include <cstdio>
#include <cstdint>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <direct.h>
#include <intrin.h>
#include <psapi.h>
#pragma comment(lib,"psapi.lib")
#undef far
#undef near
#undef FAR   // the art tools use these four as names of their own (IN, OUT: the inside and the outside of a thing)
#undef NEAR
#undef IN
#undef OUT
namespace host {
inline void polite(){SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);} // the PC stays usable while a tool works
inline bool replace(const char* From,const char* To){return MoveFileExA(From,To,MOVEFILE_REPLACE_EXISTING)!=0;}
inline void folder(const char* Path){_mkdir(Path);}
inline double memory(){PROCESS_MEMORY_COUNTERS M{};GetProcessMemoryInfo(GetCurrentProcess(),&M,sizeof M);return double(M.PeakWorkingSetSize);}
}
#else
#include <sys/resource.h>
#include <sys/stat.h>
#include <unistd.h>
#include <immintrin.h>
namespace host {
inline void polite(){setpriority(PRIO_PROCESS,0,5);}
inline bool replace(const char* From,const char* To){return std::rename(From,To)==0;}
inline void folder(const char* Path){mkdir(Path,0755);}
inline double memory(){rusage U{};getrusage(RUSAGE_SELF,&U);return double(U.ru_maxrss)*1024.;}
}
// Names Visual C++ brings along
inline unsigned char _BitScanForward(unsigned long* At,unsigned long Mask){if(!Mask)return 0;*At=(unsigned long)__builtin_ctzl(Mask);return 1;}
inline unsigned char _BitScanForward64(unsigned long* At,uint64_t Mask){if(!Mask)return 0;*At=(unsigned long)__builtin_ctzll(Mask);return 1;}
inline int _fseeki64(FILE* F,int64_t To,int Way){return fseeko(F,off_t(To),Way);}
inline int64_t _ftelli64(FILE* F){return ftello(F);}
#define _stat64 stat
#endif

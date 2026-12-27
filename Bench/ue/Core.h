// Bench: a stand-in for the parts of Unreal this game uses, written from scratch so the game code can be compiled and run
// on a machine without the engine. Nothing here comes from Epic. Names and meanings follow the public API; the insides do not.
// Where the engine is strict (mixed number types, string literals in Printf, private members) this file is at least as strict.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <deque>
#include <functional>
#include <initializer_list>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

typedef int8_t int8; typedef int16_t int16; typedef int32_t int32; typedef long long int64;
typedef uint8_t uint8; typedef uint16_t uint16; typedef uint32_t uint32; typedef unsigned long long uint64;
typedef wchar_t TCHAR; typedef char ANSICHAR; typedef wchar_t WIDECHAR; typedef size_t SIZE_T; typedef std::intptr_t PTRINT; typedef std::uintptr_t UPTRINT;
#define TEXT_(x) L##x
#define TEXT(x) TEXT_(x)
#define FORCEINLINE inline
#define UE_BUILD_SHIPPING 0
#define UE_BUILD_DEVELOPMENT 1
#define PLATFORM_WINDOWS 0
#ifndef WITH_EDITOR
#define WITH_EDITOR 0
#endif
#define WITH_SERVER_CODE 1
#define PI (3.1415926535897932f)
#define HALF_PI (1.57079632679f)
#define UE_PI PI
#define UE_TWO_PI (6.28318530717f)
#define TWO_PI UE_TWO_PI
#define UE_DOUBLE_PI (3.141592653589793238462643383279502884197169399)
#define SMALL_NUMBER (1.e-8f)
#define KINDA_SMALL_NUMBER (1.e-4f)
#define UE_SMALL_NUMBER SMALL_NUMBER
#define UE_KINDA_SMALL_NUMBER KINDA_SMALL_NUMBER
#define BIG_NUMBER (3.4e+38f)
#define UE_BIG_NUMBER BIG_NUMBER
#define MAX_flt (3.402823466e+38F)
#define MAX_FLT MAX_flt
#define MAX_int32 ((int32)0x7fffffff)
#define MAX_uint32 ((uint32)0xffffffff)
#define INDEFINITELY_LOOPING_DURATION 10000.f
#define UE_ARRAY_COUNT(a) (sizeof(::Bench::CountOf(a)))
#define ARRAY_COUNT UE_ARRAY_COUNT
#define check(x) do{if(!(x))::Bench::Broken(#x,__FILE__,__LINE__);}while(0)
#define checkf(x,...) check(x)
#define ensure(x) (::Bench::Ensure(!!(x),#x,__FILE__,__LINE__))
#define ensureMsgf(x,...) ensure(x)
#define verify(x) check(x)
#define checkNoEntry() check(false)
#define UE_NODISCARD [[nodiscard]]
#define UE_INLINE_CONSTEXPR inline constexpr
#define LIKELY(x) (x)
#define UNLIKELY(x) (x)
#define UE_DISABLE_OPTIMIZATION
#define UE_ENABLE_OPTIMIZATION
#define PRAGMA_DISABLE_DEPRECATION_WARNINGS
#define PRAGMA_ENABLE_DEPRECATION_WARNINGS
#define LOCTEXT(k,t) FText::FromString(TEXT(t))
#define NSLOCTEXT(n,k,t) FText::FromString(TEXT(t))
#define INVTEXT(t) FText::FromString(TEXT(t))
#define LOCTEXT_NAMESPACE_OK 1
constexpr int32 INDEX_NONE=-1;
enum EForceInit_ { ForceInit, ForceInitToZero };
enum ENoInit { NoInit };

namespace Bench {
template<class T,size_t N> char (&CountOf(const T(&)[N]))[N];
[[noreturn]] void Broken(const char* What,const char* File,int Line);
bool Ensure(bool Ok,const char* What,const char* File,int Line);
void Log(const char* Category,int Verbosity,const std::wstring& Text);
std::wstring Format(const TCHAR* Fmt,...);
std::wstring FormatV(const TCHAR* Fmt,va_list Args);
std::string Narrow(const std::wstring& W);
std::wstring Widen(const std::string& S);
// What may stand for %s and friends. Handing an FString to %s without the star is a compile error, as in the engine.
// The engine reads every format text while compiling and refuses a value that does not fit its place. So does this.
enum class EArg:uint8_t{Int,Long,Real,Text,Pointer,Other};
template<class T> consteval EArg ArgOf(){using D=std::decay_t<T>;
    if constexpr(std::is_same_v<D,const TCHAR*>||std::is_same_v<D,TCHAR*>)return EArg::Text;
    else if constexpr(std::is_floating_point_v<D>)return EArg::Real;
    else if constexpr(std::is_integral_v<D>)return sizeof(D)>4?EArg::Long:EArg::Int;
    else if constexpr(std::is_pointer_v<D>||std::is_null_pointer_v<D>)return EArg::Pointer;
    else return EArg::Other;}
void FormatTextIsWrong(const char* Why);  // never runs: reaching it stops the compile
template<class... A> struct TFormat{const TCHAR* P;
    template<size_t N> consteval TFormat(const TCHAR(&F)[N]):P(F){
        const EArg Args[]={ArgOf<A>()...,EArg::Other};size_t k=0;
        auto Next=[&]{if(k>=sizeof...(A))FormatTextIsWrong("more places than values");return Args[k++];};
        auto Digit=[&](size_t i){return F[i]>=L'0'&&F[i]<=L'9';};
        for(size_t i=0;i+1<N;++i){
            if(F[i]!=L'%')continue;
            if(F[++i]==L'%')continue;
            while(F[i]==L'-'||F[i]==L'+'||F[i]==L' '||F[i]==L'#'||F[i]==L'0')++i;
            if(F[i]==L'*'){if(Next()!=EArg::Int)FormatTextIsWrong("* wants an int32");++i;}else while(Digit(i))++i;
            if(F[i]==L'.'){++i;if(F[i]==L'*'){if(Next()!=EArg::Int)FormatTextIsWrong("* wants an int32");++i;}else while(Digit(i))++i;}
            int l=0;while(F[i]==L'l'){++l;++i;}
            const EArg Got=Next();
            switch(F[i]){
            case L'd':case L'i':case L'u':case L'x':case L'X':case L'o':if(Got!=(l==2?EArg::Long:EArg::Int))FormatTextIsWrong("a whole number of the other size, or no whole number at all: %d takes 32 bits, %lld takes 64");break;
            case L'c':if(Got!=EArg::Int)FormatTextIsWrong("%c wants a letter");break;
            case L'f':case L'F':case L'e':case L'E':case L'g':case L'G':if(Got!=EArg::Real)FormatTextIsWrong("%f wants a float or a double");break;
            case L's':if(Got!=EArg::Text)FormatTextIsWrong("%s wants a TCHAR*: an FString needs a star");break;
            case L'p':if(Got!=EArg::Pointer)FormatTextIsWrong("%p wants a pointer");break;
            default:FormatTextIsWrong("unknown letter after the percent sign");}
        }
        if(k!=sizeof...(A))FormatTextIsWrong("more values than places");
    }
};
template<class T> struct TPrintable : std::bool_constant<std::is_arithmetic_v<std::decay_t<T>>||std::is_enum_v<std::decay_t<T>>||std::is_pointer_v<std::decay_t<T>>||std::is_null_pointer_v<std::decay_t<T>>>{};
}

// ---------------------------------------------------------------- traits and small helpers
template<class T> constexpr std::remove_reference_t<T>&& MoveTemp(T&& X) noexcept {
    static_assert(std::is_lvalue_reference_v<T>,"MoveTemp called on an rvalue");
    static_assert(!std::is_const_v<std::remove_reference_t<T>>,"MoveTemp called on a const object");
    return static_cast<std::remove_reference_t<T>&&>(X);
}
template<class T> constexpr std::remove_reference_t<T>&& MoveTempIfPossible(T&& X) noexcept {return static_cast<std::remove_reference_t<T>&&>(X);}
template<class T> constexpr T&& Forward(std::remove_reference_t<T>& X) noexcept {return static_cast<T&&>(X);}
template<class T> constexpr T&& Forward(std::remove_reference_t<T>&& X) noexcept {return static_cast<T&&>(X);}
template<class T> void Swap(T& A,T& B){T C=MoveTempIfPossible(A);A=MoveTempIfPossible(B);B=MoveTempIfPossible(C);}
template<class T> T CopyTemp(const T& V){return V;}
template<bool B,class T=void> using TEnableIf=std::enable_if<B,T>;
template<class A,class B> struct TIsDerivedFrom{enum{Value=std::is_base_of_v<B,A>,IsDerived=Value};};
template<class E> constexpr auto operator_flag(E a){return a;}
#define ENUM_CLASS_FLAGS(E) inline constexpr E operator|(E a,E b){return E(std::underlying_type_t<E>(a)|std::underlying_type_t<E>(b));} \
    inline constexpr E operator&(E a,E b){return E(std::underlying_type_t<E>(a)&std::underlying_type_t<E>(b));} \
    inline constexpr E operator~(E a){return E(~std::underlying_type_t<E>(a));} inline constexpr bool operator!(E a){return !std::underlying_type_t<E>(a);} \
    inline E& operator|=(E& a,E b){return a=a|b;} inline E& operator&=(E& a,E b){return a=a&b;}

template<class T> uint32 GetTypeHash(const T& V) requires(std::is_arithmetic_v<T>||std::is_enum_v<T>||std::is_pointer_v<T>) {
    if constexpr(std::is_pointer_v<T>){const uint64 P=uint64(reinterpret_cast<std::uintptr_t>(V))>>4;return uint32(P)*2654435761u^uint32(P>>32);}   // 64 bits on purpose: in the browser a pointer has 32, and shifting it by 32 is undefined, so nothing was ever found again
    else if constexpr(std::is_floating_point_v<T>){double D=double(V);uint64 B;std::memcpy(&B,&D,8);return uint32(B)*2654435761u^uint32(B>>32);}
    else{const uint64 B=uint64(V);return uint32(B)*2654435761u^uint32(B>>32);}
}
inline uint32 HashCombine(uint32 A,uint32 C){return A^(C+0x9e3779b9+(A<<6)+(A>>2));}
inline uint32 HashCombineFast(uint32 A,uint32 C){return HashCombine(A,C);}

template<class K,class V> struct TPair{
    K Key;V Value;
    TPair()=default;
    template<class A,class B> TPair(A&& a,B&& b):Key(std::forward<A>(a)),Value(std::forward<B>(b)){}
};
template<class K,class V> TPair<std::decay_t<K>,std::decay_t<V>> MakeTuple(K&& k,V&& v){return {std::forward<K>(k),std::forward<V>(v)};}
struct FNullOpt{explicit constexpr FNullOpt(int){}}; inline constexpr FNullOpt NullOpt{0};
template<class T> struct TOptional{
    TOptional()=default; TOptional(FNullOpt){} TOptional(const T& V):Has(true),Item(V){} TOptional(T&& V):Has(true),Item(std::move(V)){}
    bool IsSet()const{return Has;} explicit operator bool()const{return Has;} const T& GetValue()const{check(Has);return Item;} T& GetValue(){check(Has);return Item;}
    const T& Get(const T& D)const{return Has?Item:D;} void Reset(){Has=false;Item=T();} T& operator*(){return GetValue();} const T& operator*()const{return GetValue();} T* operator->(){return &GetValue();} const T* operator->()const{return &GetValue();}
    template<class... A> T& Emplace(A&&... a){Item=T(std::forward<A>(a)...);Has=true;return Item;}
private: bool Has=false; T Item{};
};

// ---------------------------------------------------------------- arrays
struct FDefaultAllocator{}; struct FHeapAllocator{}; template<int N> struct TInlineAllocator{}; template<int N> struct TFixedAllocator{};
enum class EAllowShrinking:uint8{No,Yes,Default=Yes};
template<class T> struct TLess{bool operator()(const T& A,const T& B)const{return A<B;}};
template<class T> struct TGreater{bool operator()(const T& A,const T& B)const{return B<A;}};
template<class E> struct TEnumAsByte{uint8 V=0;TEnumAsByte()=default;TEnumAsByte(E e):V(uint8(e)){}operator E()const{return E(V);}E GetValue()const{return E(V);}};
template<class T> class TArrayView;
template<class T,class Allocator=FDefaultAllocator> class TArray{
    // std::vector<bool> has no real elements, so bool gets a box of its own.
    struct Box{bool B; Box(bool b=false):B(b){} operator bool&(){return B;} operator const bool&()const{return B;}};
    typedef std::conditional_t<std::is_same_v<T,bool>,Box,T> S; std::vector<S> D;
    void Look(int64 i)const{if(i<0||i>=int64(D.size()))::Bench::Broken("array index out of range",__FILE__,int(i));}
    template<class U,class A> friend class TArray;
public:
    typedef T ElementType; typedef int32 SizeType;
    TArray()=default; TArray(std::initializer_list<T> L){D.reserve(L.size());for(const T& x:L)D.push_back(x);}
    TArray(const T* P,int32 N){Append(P,N);}
    template<class A> TArray(const TArray<T,A>& O){Append(O);} template<class A> explicit TArray(TArray<T,A>&& O){D=std::move(O.D);}
    TArray(const TArray&)=default; TArray(TArray&&)=default; TArray& operator=(const TArray&)=default; TArray& operator=(TArray&&)=default;
    TArray& operator=(std::initializer_list<T> L){D.clear();for(const T& x:L)D.push_back(x);return *this;}
    template<class A> TArray& operator=(const TArray<T,A>& O){D.clear();Append(O);return *this;}
    int32 Num()const{return int32(D.size());} bool IsEmpty()const{return D.empty();} int32 Max()const{return int32(D.capacity());} SIZE_T GetAllocatedSize()const{return D.capacity()*sizeof(T);} static constexpr uint32 GetTypeSize(){return sizeof(T);}
    bool IsValidIndex(int32 i)const{return i>=0&&i<Num();}
    T& operator[](int32 i){Look(i);return (T&)D[i];} const T& operator[](int32 i)const{Look(i);return (const T&)D[i];}
    T* GetData(){return (T*)D.data();} const T* GetData()const{return (const T*)D.data();}
    T& Last(int32 k=0){Look(int64(D.size())-1-k);return (T&)D[D.size()-1-k];} const T& Last(int32 k=0)const{Look(int64(D.size())-1-k);return (const T&)D[D.size()-1-k];} T& Top(){return Last();} const T& Top()const{return Last();}
    int32 Add(const T& V){D.push_back(V);return Num()-1;} int32 Add(T&& V){D.push_back(std::move(V));return Num()-1;}
    template<class... A> int32 Emplace(A&&... a){D.emplace_back(std::forward<A>(a)...);return Num()-1;} template<class... A> T& Emplace_GetRef(A&&... a){D.emplace_back(std::forward<A>(a)...);return Last();}
    T& Add_GetRef(const T& V){D.push_back(V);return Last();} T& AddDefaulted_GetRef(){D.emplace_back();return Last();} int32 AddDefaulted(int32 N=1){const int32 i=Num();D.resize(D.size()+N);return i;} int32 AddZeroed(int32 N=1){return AddDefaulted(N);} T& AddZeroed_GetRef(){return AddDefaulted_GetRef();} int32 AddUninitialized(int32 N=1){return AddDefaulted(N);}
    int32 AddUnique(const T& V){const int32 i=Find(V);return i>=0?i:Add(V);}
    void Append(const T* P,int32 N){D.reserve(D.size()+N);for(int32 i=0;i<N;i++)D.push_back(P[i]);} void Append(std::initializer_list<T> L){for(const T& x:L)D.push_back(x);}
    template<class A> void Append(const TArray<T,A>& O){Append(O.GetData(),O.Num());} template<class A> void Append(TArray<T,A>&& O){Append(O.GetData(),O.Num());O.Empty();}
    template<class A> TArray& operator+=(const TArray<T,A>& O){Append(O);return *this;}
    void Reserve(int32 N){D.reserve(N);} void Reset(int32=0){D.clear();} void Empty(int32 N=0){D.clear();if(!N)D.shrink_to_fit();else D.reserve(N);} void Shrink(){D.shrink_to_fit();}
    void SetNum(int32 N,EAllowShrinking=EAllowShrinking::Yes){D.resize(N);} void SetNumZeroed(int32 N,EAllowShrinking=EAllowShrinking::Yes){D.resize(N);} void SetNumUninitialized(int32 N,EAllowShrinking=EAllowShrinking::Yes){D.resize(N);}
    void Init(const T& V,int32 N){D.assign(N,V);}
    int32 Insert(const T& V,int32 i){D.insert(D.begin()+i,V);return i;} void Insert(const TArray& O,int32 i){D.insert(D.begin()+i,O.D.begin(),O.D.end());} int32 EmplaceAt_(int32 i,T V){return Insert(V,i);}
    void RemoveAt(int32 i){Look(i);D.erase(D.begin()+i);} void RemoveAt(int32 i,EAllowShrinking){RemoveAt(i);} void RemoveAt(int32 i,int32 N,EAllowShrinking=EAllowShrinking::Yes){if(N<=0)return;Look(i);Look(i+N-1);D.erase(D.begin()+i,D.begin()+i+N);}
    void RemoveAtSwap(int32 i){Look(i);if(i!=Num()-1)D[i]=std::move(D.back());D.pop_back();} void RemoveAtSwap(int32 i,EAllowShrinking){RemoveAtSwap(i);} void RemoveAtSwap(int32 i,int32 N,EAllowShrinking=EAllowShrinking::Yes){for(int32 k=0;k<N;k++)RemoveAtSwap(i);}
    int32 Remove(const T& V){const int32 N=Num();D.erase(std::remove_if(D.begin(),D.end(),[&](const S& x){return (const T&)x==V;}),D.end());return N-Num();} int32 RemoveSwap(const T& V){return Remove(V);} int32 RemoveSingle(const T& V){const int32 i=Find(V);if(i<0)return 0;RemoveAt(i);return 1;} int32 RemoveSingleSwap(const T& V){return RemoveSingle(V);}
    template<class P> int32 RemoveAll(P&& Is){const int32 N=Num();D.erase(std::remove_if(D.begin(),D.end(),[&](const S& x){return Is((const T&)x);}),D.end());return N-Num();} template<class P> int32 RemoveAllSwap(P&& Is){return RemoveAll(std::forward<P>(Is));}
    T Pop(EAllowShrinking=EAllowShrinking::Yes){Look(int64(D.size())-1);T V=std::move((T&)D.back());D.pop_back();return V;} void Push(const T& V){D.push_back(V);} void Push(T&& V){D.push_back(std::move(V));}
    int32 Find(const T& V)const{for(int32 i=0;i<Num();i++)if((const T&)D[i]==V)return i;return INDEX_NONE;} bool Find(const T& V,int32& i)const{return (i=Find(V))>=0;} bool Contains(const T& V)const{return Find(V)>=0;} template<class K> bool Contains(const K& V)const{for(auto& x:D)if((const T&)x==V)return true;return false;} int32 IndexOfByKey(const T& V)const{return Find(V);} template<class K> T* FindByKey(const K& V){for(auto& x:D)if((T&)x==V)return &(T&)x;return nullptr;}
    template<class P> T* FindByPredicate(P&& Is){for(auto& x:D)if(Is((const T&)x))return &(T&)x;return nullptr;} template<class P> const T* FindByPredicate(P&& Is)const{for(auto& x:D)if(Is((const T&)x))return &(const T&)x;return nullptr;}
    template<class P> int32 IndexOfByPredicate(P&& Is)const{for(int32 i=0;i<Num();i++)if(Is((const T&)D[i]))return i;return INDEX_NONE;} template<class P> bool ContainsByPredicate(P&& Is)const{return IndexOfByPredicate(Is)>=0;}
    template<class P> TArray<T> FilterByPredicate(P&& Is)const{TArray<T> R;for(auto& x:D)if(Is((const T&)x))R.Add((const T&)x);return R;}
    // The engine hands pointers to the predicate as references, so Sort on an array of pointers compares pointees.
    void Sort(){std::sort(D.begin(),D.end(),[](const S& A,const S& B){return (const T&)A<(const T&)B;});}
    template<class P> void Sort(const P& Less){std::sort(D.begin(),D.end(),[&](const S& A,const S& B){if constexpr(std::is_pointer_v<T>)return Less(*(const T&)A,*(const T&)B);else return Less((const T&)A,(const T&)B);});} template<class P> void StableSort(const P& Less){std::stable_sort(D.begin(),D.end(),[&](const S& A,const S& B){if constexpr(std::is_pointer_v<T>)return Less(*(const T&)A,*(const T&)B);else return Less((const T&)A,(const T&)B);});}
    void Swap(int32 A,int32 B){Look(A);Look(B);std::swap(D[A],D[B]);} void SwapMemory(int32 A,int32 B){Swap(A,B);}
    template<class P> void HeapPush(const T& V,const P& Less){D.push_back(V);std::push_heap(D.begin(),D.end(),[&](const S& A,const S& B){return Less((const T&)B,(const T&)A);});}
    int32 HeapPush(const T& V){D.push_back(V);std::push_heap(D.begin(),D.end(),[](const S& A,const S& B){return (const T&)B<(const T&)A;});return 0;} void HeapPop(T& V,EAllowShrinking=EAllowShrinking::Yes){Look(0);std::pop_heap(D.begin(),D.end(),[](const S& A,const S& B){return (const T&)B<(const T&)A;});V=(T&)D.back();D.pop_back();}
    template<class P> void HeapPop(T& V,const P& Less,EAllowShrinking=EAllowShrinking::Yes){std::pop_heap(D.begin(),D.end(),[&](const S& A,const S& B){return Less((const T&)B,(const T&)A);});V=(T&)D.back();D.pop_back();}
    template<class P> void Heapify(const P& Less){std::make_heap(D.begin(),D.end(),[&](const S& A,const S& B){return Less((const T&)B,(const T&)A);});}
    bool operator==(const TArray& O)const{if(Num()!=O.Num())return false;for(int32 i=0;i<Num();i++)if(!((const T&)D[i]==(const T&)O.D[i]))return false;return true;} bool operator!=(const TArray& O)const{return !(*this==O);}
    T* begin(){return (T*)D.data();} T* end(){return (T*)D.data()+D.size();} const T* begin()const{return (const T*)D.data();} const T* end()const{return (const T*)D.data()+D.size();}
};
template<class T> class TArrayView{T* P=nullptr;int32 N=0;public: TArrayView()=default; TArrayView(T* p,int32 n):P(p),N(n){} template<size_t K> TArrayView(T (&a)[K]):P(a),N(int32(K)){} template<class A> TArrayView(TArray<std::remove_const_t<T>,A>& O):P(O.GetData()),N(O.Num()){} template<class A> TArrayView(const TArray<std::remove_const_t<T>,A>& O):P(O.GetData()),N(O.Num()){} int32 Num()const{return N;} bool IsEmpty()const{return !N;} T* GetData()const{return P;} T& operator[](int32 i)const{check(i>=0&&i<N);return P[i];} T* begin()const{return P;} T* end()const{return P+N;}};
template<class T> using TConstArrayView=TArrayView<const T>;
template<class T> TArrayView<T> MakeArrayView(T* P,int32 N){return {P,N};} template<class T,class A> TArrayView<T> MakeArrayView(TArray<T,A>& O){return {O.GetData(),O.Num()};} template<class T,class A> TArrayView<const T> MakeArrayView(const TArray<T,A>& O){return {O.GetData(),O.Num()};}
template<class T,uint32 N> struct TStaticArray{T D[N]{}; T& operator[](uint32 i){check(i<N);return D[i];} const T& operator[](uint32 i)const{check(i<N);return D[i];} static constexpr int32 Num(){return N;} T* begin(){return D;} T* end(){return D+N;} const T* begin()const{return D;} const T* end()const{return D+N;}};

// ---------------------------------------------------------------- maps and sets, in the order things were added
template<class K,class V> class TMap{
    struct H{size_t operator()(const K& k)const{return GetTypeHash(k);}}; struct E{bool operator()(const K& a,const K& b)const{return a==b;}};
    TArray<TPair<K,V>> D; std::unordered_map<K,int32,H,E> I; void Index(){I.clear();for(int32 i=0;i<D.Num();i++)I[D[i].Key]=i;}
public:
    TMap()=default; TMap(std::initializer_list<TPair<K,V>> L){for(auto& p:L)Add(p.Key,p.Value);}
    int32 Num()const{return D.Num();} bool IsEmpty()const{return D.IsEmpty();} void Empty(int32=0){D.Empty();I.clear();} void Reset(){Empty();} void Reserve(int32 N){D.Reserve(N);I.reserve(N);}
    V& Add(const K& k,const V& v){auto it=I.find(k);if(it!=I.end())return D[it->second].Value=v;I[k]=D.Num();D.Emplace(k,v);return D.Last().Value;} V& Add(const K& k){return Add(k,V());} template<class A,class B> V& Emplace(A&& a,B&& b){return Add(K(std::forward<A>(a)),V(std::forward<B>(b)));} void Append(const TMap& O){for(auto& p:O)Add(p.Key,p.Value);}
    V& FindOrAdd(const K& k){auto it=I.find(k);if(it!=I.end())return D[it->second].Value;return Add(k,V());} V& FindOrAdd(const K& k,const V& v){auto it=I.find(k);if(it!=I.end())return D[it->second].Value;return Add(k,v);}
    V* Find(const K& k){auto it=I.find(k);return it==I.end()?nullptr:&D[it->second].Value;} const V* Find(const K& k)const{auto it=I.find(k);return it==I.end()?nullptr:&D[it->second].Value;} V FindRef(const K& k)const{auto* v=Find(k);return v?*v:V();} bool Contains(const K& k)const{return I.count(k)>0;}
    V& operator[](const K& k){auto* v=Find(k);check(v);return *v;} const V& operator[](const K& k)const{auto* v=Find(k);check(v);return *v;}
    int32 Remove(const K& k){auto it=I.find(k);if(it==I.end())return 0;D.RemoveAt(it->second);Index();return 1;} bool RemoveAndCopyValue(const K& k,V& Out){auto* v=Find(k);if(!v)return false;Out=*v;Remove(k);return true;}
    template<class A> int32 GetKeys(TArray<K,A>& Out)const{Out.Reset();for(auto& p:D)Out.Add(p.Key);return Out.Num();} template<class A> void GenerateKeyArray(TArray<K,A>& Out)const{GetKeys(Out);} template<class A> void GenerateValueArray(TArray<V,A>& Out)const{Out.Reset();for(auto& p:D)Out.Add(p.Value);}
    template<class P> void KeySort(P Less){D.Sort([&](const TPair<K,V>& a,const TPair<K,V>& b){return Less(a.Key,b.Key);});Index();} template<class P> void ValueSort(P Less){D.Sort([&](const TPair<K,V>& a,const TPair<K,V>& b){return Less(a.Value,b.Value);});Index();}
    TPair<K,V>* begin(){return D.begin();} TPair<K,V>* end(){return D.end();} const TPair<K,V>* begin()const{return D.begin();} const TPair<K,V>* end()const{return D.end();}
    struct Iter{TMap& M;int32 i=0;bool Gone=false; explicit operator bool()const{return i<M.D.Num();} Iter& operator++(){if(!Gone)i++;Gone=false;return *this;} K& Key(){return M.D[i].Key;} V& Value(){return M.D[i].Value;} TPair<K,V>& operator*(){return M.D[i];} TPair<K,V>* operator->(){return &M.D[i];} void RemoveCurrent(){M.D.RemoveAt(i);M.Index();Gone=true;}}; Iter CreateIterator(){return {*this};}
};
template<class T> class TSet{ struct H{size_t operator()(const T& k)const{return GetTypeHash(k);}}; TArray<T> D; std::unordered_map<T,int32,H> I; void Index(){I.clear();for(int32 i=0;i<D.Num();i++)I[D[i]]=i;}
public: TSet()=default; TSet(std::initializer_list<T> L){for(auto& x:L)Add(x);} int32 Num()const{return D.Num();} bool IsEmpty()const{return D.IsEmpty();} void Empty(int32=0){D.Empty();I.clear();} void Reset(){Empty();} void Reserve(int32 N){D.Reserve(N);} void Add(const T& V,bool* Was=nullptr){const bool H0=I.count(V)>0;if(Was)*Was=H0;if(!H0){I[V]=D.Num();D.Add(V);}} bool Contains(const T& V)const{return I.count(V)>0;} int32 Remove(const T& V){auto it=I.find(V);if(it==I.end())return 0;D.RemoveAt(it->second);Index();return 1;} TArray<T> Array()const{return D;} T* begin(){return D.begin();} T* end(){return D.end();} const T* begin()const{return D.begin();} const T* end()const{return D.end();}};
enum class EQueueMode{Mpsc,Spsc,SingleThreaded};
template<class T,EQueueMode M=EQueueMode::Spsc> class TQueue{std::deque<T> D;mutable std::mutex L;public: bool Enqueue(const T& V){std::lock_guard<std::mutex> g(L);D.push_back(V);return true;} bool Dequeue(T& V){std::lock_guard<std::mutex> g(L);if(D.empty())return false;V=std::move(D.front());D.pop_front();return true;} bool Peek(T& V)const{std::lock_guard<std::mutex> g(L);if(D.empty())return false;V=D.front();return true;} bool IsEmpty()const{std::lock_guard<std::mutex> g(L);return D.empty();} void Empty(){std::lock_guard<std::mutex> g(L);D.clear();} bool Pop(){std::lock_guard<std::mutex> g(L);if(D.empty())return false;D.pop_front();return true;}};

// ---------------------------------------------------------------- strings
namespace ESearchCase{enum Type{CaseSensitive,IgnoreCase};} namespace ESearchDir{enum Type{FromStart,FromEnd};}
struct FCString{
    static float Atof(const TCHAR* S){return float(std::wcstod(S,nullptr));} static double Atod(const TCHAR* S){return std::wcstod(S,nullptr);} static int32 Atoi(const TCHAR* S){return int32(std::wcstol(S,nullptr,10));} static int64 Atoi64(const TCHAR* S){return std::wcstoll(S,nullptr,10);} static uint64 Strtoui64(const TCHAR* S,TCHAR** E,int32 B){return std::wcstoull(S,E,B);}
    static int32 Strlen(const TCHAR* S){return int32(std::wcslen(S));} static int32 Strcmp(const TCHAR* A,const TCHAR* B){return std::wcscmp(A,B);} static int32 Stricmp(const TCHAR* A,const TCHAR* B){return wcscasecmp(A,B);}
};
class FString{
    std::wstring S; static std::wstring Up(std::wstring s){for(auto& c:s)c=std::towupper(c);return s;}
    explicit FString(std::wstring s,int):S(std::move(s)){}
public:
    FString()=default; FString(const TCHAR* P):S(P?P:L""){} explicit FString(const char* P):S(Bench::Widen(P?P:"")){} FString(int32 N,const TCHAR* P):S(P,N){}
    static FString From_(std::wstring s){return FString(std::move(s),0);} const std::wstring& Std_()const{return S;}
    const TCHAR* operator*()const{return S.c_str();} int32 Len()const{return int32(S.size());} bool IsEmpty()const{return S.empty();} void Reset(int32=0){S.clear();} void Empty(int32=0){S.clear();} void Reserve(int32 N){S.reserve(N);}
    TCHAR& operator[](int32 i){check(i>=0&&i<Len());return S[i];} const TCHAR& operator[](int32 i)const{check(i>=0&&i<Len());return S[i];} bool IsValidIndex(int32 i)const{return i>=0&&i<Len();}
    FString& operator+=(const TCHAR* P){S+=P;return *this;} FString& operator+=(const FString& O){S+=O.S;return *this;} FString& operator+=(TCHAR c){S+=c;return *this;} FString& AppendChar(TCHAR c){S+=c;return *this;} FString& Append(const FString& O){S+=O.S;return *this;} FString& Append(const TCHAR* P){S+=P;return *this;} void AppendInt(int32 N){S+=std::to_wstring(N);}
    friend FString operator+(const FString& A,const FString& B){return From_(A.S+B.S);} friend FString operator+(const FString& A,const TCHAR* B){return From_(A.S+B);} friend FString operator+(const TCHAR* A,const FString& B){return From_(A+B.S);} friend FString operator+(const FString& A,TCHAR B){return From_(A.S+B);}
    friend FString operator/(const FString& A,const FString& B){return From_(A.S.empty()||A.S.back()=='/'?A.S+B.S:A.S+L"/"+B.S);} friend FString operator/(const FString& A,const TCHAR* B){return A/FString(B);} FString& operator/=(const TCHAR* B){return *this=*this/B;}
    // Comparisons ignore case, as in the engine.
    friend bool operator==(const FString& A,const FString& B){return Up(A.S)==Up(B.S);} friend bool operator==(const FString& A,const TCHAR* B){return A==FString(B);} friend bool operator<(const FString& A,const FString& B){return Up(A.S)<Up(B.S);}
    bool Equals(const FString& O,ESearchCase::Type C=ESearchCase::CaseSensitive)const{return C==ESearchCase::CaseSensitive?S==O.S:Up(S)==Up(O.S);} int32 Compare(const FString& O,ESearchCase::Type=ESearchCase::CaseSensitive)const{return S.compare(O.S);}
    bool StartsWith(const FString& P,ESearchCase::Type C=ESearchCase::IgnoreCase)const{return C==ESearchCase::IgnoreCase?Up(S).rfind(Up(P.S),0)==0:S.rfind(P.S,0)==0;} bool EndsWith(const FString& P,ESearchCase::Type C=ESearchCase::IgnoreCase)const{if(P.S.size()>S.size())return false;auto T=S.substr(S.size()-P.S.size());return C==ESearchCase::IgnoreCase?Up(T)==Up(P.S):T==P.S;}
    int32 Find(const FString& P,ESearchCase::Type C=ESearchCase::IgnoreCase,ESearchDir::Type D=ESearchDir::FromStart,int32 From=INDEX_NONE)const{auto A=C==ESearchCase::IgnoreCase?Up(S):S,B=C==ESearchCase::IgnoreCase?Up(P.S):P.S;auto r=D==ESearchDir::FromStart?A.find(B,From<0?0:From):A.rfind(B);return r==std::wstring::npos?INDEX_NONE:int32(r);} bool Contains(const FString& P,ESearchCase::Type C=ESearchCase::IgnoreCase,ESearchDir::Type D=ESearchDir::FromStart)const{return Find(P,C,D)>=0;} bool FindChar(TCHAR c,int32& i)const{auto r=S.find(c);i=r==std::wstring::npos?INDEX_NONE:int32(r);return i>=0;} bool FindLastChar(TCHAR c,int32& i)const{auto r=S.rfind(c);i=r==std::wstring::npos?INDEX_NONE:int32(r);return i>=0;}
    FString Left(int32 N)const{return From_(S.substr(0,std::clamp(N,0,Len())));} FString Right(int32 N)const{N=std::clamp(N,0,Len());return From_(S.substr(Len()-N));} FString Mid(int32 i,int32 N=MAX_int32)const{if(i<0){N+=i;i=0;}if(i>=Len()||N<=0)return {};return From_(S.substr(i,N));} FString LeftChop(int32 N)const{return Left(Len()-N);} FString RightChop(int32 N)const{return Mid(N);}
    FString ToUpper()const{return From_(Up(S));} FString ToLower()const{auto T=S;for(auto& c:T)c=std::towlower(c);return From_(T);} FString TrimStart()const{size_t a=0;while(a<S.size()&&std::iswspace(S[a]))a++;return From_(S.substr(a));} FString TrimEnd()const{size_t b=S.size();while(b&&std::iswspace(S[b-1]))b--;return From_(S.substr(0,b));} FString TrimStartAndEnd()const{return TrimStart().TrimEnd();} void TrimStartAndEndInline(){*this=TrimStartAndEnd();} void ToUpperInline(){S=Up(S);}
    FString Replace(const TCHAR* A,const TCHAR* B,ESearchCase::Type=ESearchCase::IgnoreCase)const{std::wstring T=S,a=A;for(size_t p=0;(p=T.find(a,p))!=std::wstring::npos;p+=std::wcslen(B))T.replace(p,a.size(),B);return From_(T);} int32 ReplaceInline(const TCHAR* A,const TCHAR* B){auto T=Replace(A,B);const bool c=T.S!=S;*this=T;return c;} FString Reverse()const{return From_(std::wstring(S.rbegin(),S.rend()));}
    bool Split(const FString& P,FString* L,FString* R,ESearchCase::Type C=ESearchCase::IgnoreCase,ESearchDir::Type D=ESearchDir::FromStart)const{const int32 i=Find(P,C,D);if(i<0)return false;FString a=Left(i),b=Mid(i+P.Len());if(L)*L=a;if(R)*R=b;return true;}
    int32 ParseIntoArray(TArray<FString>& Out,const TCHAR* D,bool Cull=true)const{Out.Reset();std::wstring d=D;size_t a=0;for(;;){size_t b=S.find(d,a);auto T=S.substr(a,b==std::wstring::npos?b:b-a);if(!Cull||!T.empty())Out.Add(From_(T));if(b==std::wstring::npos)break;a=b+d.size();}return Out.Num();} int32 ParseIntoArrayLines(TArray<FString>& Out,bool Cull=true)const{return Replace(TEXT("\r"),TEXT("")).ParseIntoArray(Out,TEXT("\n"),Cull);}
    static FString FromInt(int32 N){return From_(std::to_wstring(N));} static FString SanitizeFloat(double D,int32=1){TCHAR B[64];std::swprintf(B,64,L"%g",D);return B;} static FString Chr(TCHAR c){return From_(std::wstring(1,c));} static FString ChrN(int32 N,TCHAR c){return From_(std::wstring(N,c));} bool IsNumeric()const{if(S.empty())return false;for(size_t i=S[0]=='-';i<S.size();i++)if(!std::iswdigit(S[i])&&S[i]!='.')return false;return true;} FString LeftPad(int32 N)const{return From_(int(S.size())<N?std::wstring(N-S.size(),' ')+S:S);}
    template<class... A> static FString Printf(Bench::TFormat<std::type_identity_t<A>...> F,A... a){static_assert((Bench::TPrintable<A>::value&&...),"Printf was given something it cannot print. An FString needs a star.");return From_(Bench::Format(F.P,a...));}
    template<class C> static FString Join(const C& L,const TCHAR* D){FString R;bool f=true;for(auto& x:L){if(!f)R+=D;f=false;R+=x;}return R;}
    const TCHAR* begin()const{return S.data();} const TCHAR* end()const{return S.data()+S.size();} const TArray<TCHAR> GetCharArray()const{TArray<TCHAR> A;A.Append(S.c_str(),Len()+1);return A;}
};
inline uint32 GetTypeHash(const FString& S){const FString Up=S.ToUpper();uint32 h=2166136261u;for(TCHAR c:Up.Std_())h=(h^uint32(c))*16777619u;return h;}
template<class... A> inline FString Bench_LogText(Bench::TFormat<std::type_identity_t<A>...> F,A... a){static_assert((Bench::TPrintable<A>::value&&...),"A log line was given something it cannot print. An FString needs a star.");return FString::From_(Bench::Format(F.P,a...));}
namespace Bench{enum{Fatal=1,Error,Warning,Display,Log_,Verbose,VeryVerbose};extern int Kept_;extern size_t Lines_;}      // Kept_: what is chattier than this is not even written; Lines_: no more lines than this are remembered, 0 all of them
#define BENCH_V_Fatal 1
#define BENCH_V_Error 2
#define BENCH_V_Warning 3
#define BENCH_V_Display 4
#define BENCH_V_Log 5
#define BENCH_V_Verbose 6
#define BENCH_V_VeryVerbose 7
#define UE_LOG(Category,Verbosity,Format,...) (BENCH_V_##Verbosity<=::Bench::Kept_?::Bench::Log(#Category,BENCH_V_##Verbosity,Bench_LogText(Format,##__VA_ARGS__).Std_()):(void)0)
#define UE_CLOG(Cond,Category,Verbosity,Format,...) do{if(Cond)UE_LOG(Category,Verbosity,Format,##__VA_ARGS__);}while(0)
#define DECLARE_LOG_CATEGORY_EXTERN(C,D,M)
#define DEFINE_LOG_CATEGORY(C)
#define DEFINE_LOG_CATEGORY_STATIC(C,D,M)
struct FTCHARToUTF8{std::string S; FTCHARToUTF8(const TCHAR* P):S(Bench::Narrow(P)){} const char* Get()const{return S.c_str();} int32 Length()const{return int32(S.size());}}; struct FUTF8ToTCHAR{std::wstring S; FUTF8ToTCHAR(const char* P):S(Bench::Widen(P)){} FUTF8ToTCHAR(const char* P,int32 N):S(Bench::Widen(std::string(P,N))){} const TCHAR* Get()const{return S.c_str();} int32 Length()const{return int32(S.size());}};
#define TCHAR_TO_UTF8(x) (FTCHARToUTF8(x).Get())
#define TCHAR_TO_ANSI(x) (FTCHARToUTF8(x).Get())
#define UTF8_TO_TCHAR(x) (FUTF8ToTCHAR(x).Get())
#define ANSI_TO_TCHAR(x) (FUTF8ToTCHAR(x).Get())
class FName{
    uint32 Id=0; static uint32 Put(std::wstring S);static const std::wstring& Look(uint32 i);
public: FName()=default; FName(const TCHAR* S):Id(Put(S)){} FName(const char* S):Id(Put(Bench::Widen(S))){} explicit FName(const FString& S):Id(Put(S.Std_())){} FName(const TCHAR* S,int32 N):Id(Put(std::wstring(S)+L"_"+std::to_wstring(N-1))){}
    FString ToString()const{return FString::From_(Look(Id));} bool IsNone()const{return !Id;} bool IsValid()const{return true;} bool operator==(const FName& O)const{return Id==O.Id;} bool operator!=(const FName& O)const{return Id!=O.Id;} bool operator==(const TCHAR* S)const{return *this==FName(S);} bool LexicalLess(const FName& O)const{return Look(Id)<Look(O.Id);} bool FastLess(const FName& O)const{return Id<O.Id;} uint32 Key_()const{return Id;}
}; inline const FName NAME_None; inline uint32 GetTypeHash(const FName& N){return N.Key_()*2654435761u;}
class FText{FString S;public: static FText FromString(const FString& s){FText T;T.S=s;return T;} static FText FromName(const FName& n){return FromString(n.ToString());} static FText AsNumber(int32 N){return FromString(FString::FromInt(N));} static FText GetEmpty(){return {};} const FString& ToString()const{return S;} bool IsEmpty()const{return S.IsEmpty();}};

// ---------------------------------------------------------------- smart pointers and delegates
enum class ESPMode:uint8{NotThreadSafe,ThreadSafe};
template<class T,ESPMode M=ESPMode::ThreadSafe> class TSharedPtr; template<class T,ESPMode M=ESPMode::ThreadSafe> class TWeakPtr;
template<class T,ESPMode M=ESPMode::ThreadSafe> class TSharedRef{public: std::shared_ptr<T> P; explicit TSharedRef(T* p):P(p){} TSharedRef(std::shared_ptr<T> p):P(std::move(p)){} template<class U> requires std::is_convertible_v<U*,T*> TSharedRef(const TSharedRef<U,M>& O):P(O.P){} T& Get()const{return *P;} T* operator->()const{return P.get();} T& operator*()const{return *P;} TSharedPtr<T,M> ToSharedPtr()const{return TSharedPtr<T,M>(*this);}};
template<class T,ESPMode M> class TSharedPtr{public: std::shared_ptr<T> P; TSharedPtr()=default; TSharedPtr(std::nullptr_t){} explicit TSharedPtr(T* p):P(p){} TSharedPtr(std::shared_ptr<T> p):P(std::move(p)){} template<class U> requires std::is_convertible_v<U*,T*> TSharedPtr(const TSharedPtr<U,M>& O):P(O.P){} template<class U> requires std::is_convertible_v<U*,T*> TSharedPtr(const TSharedRef<U,M>& O):P(O.P){}
    T* Get()const{return P.get();} bool IsValid()const{return !!P;} explicit operator bool()const{return !!P;} T* operator->()const{check(P);return P.get();} T& operator*()const{check(P);return *P;} void Reset(){P.reset();} TSharedRef<T,M> ToSharedRef()const{check(P);return TSharedRef<T,M>(P);} bool operator==(const TSharedPtr& O)const{return P==O.P;} bool operator==(std::nullptr_t)const{return !P;} int32 GetSharedReferenceCount()const{return int32(P.use_count());}};
template<class T,ESPMode M> class TWeakPtr{public: std::weak_ptr<T> P; TWeakPtr()=default; template<class U> TWeakPtr(const TSharedPtr<U,M>& O):P(O.P){} template<class U> TWeakPtr(const TSharedRef<U,M>& O):P(O.P){} TSharedPtr<T,M> Pin()const{return TSharedPtr<T,M>(P.lock());} bool IsValid()const{return !P.expired();} void Reset(){P.reset();}};
template<class T,ESPMode M=ESPMode::ThreadSafe,class... A> TSharedRef<T,M> MakeShared(A&&... a){return TSharedRef<T,M>(std::make_shared<T>(std::forward<A>(a)...));}
template<class T> std::shared_ptr<T> MakeShareable(T* P){return std::shared_ptr<T>(P);}
template<class T> class TUniquePtr{std::unique_ptr<T> P;public: TUniquePtr()=default; TUniquePtr(std::nullptr_t){} explicit TUniquePtr(T* p):P(p){} TUniquePtr(TUniquePtr&&)=default; TUniquePtr& operator=(TUniquePtr&&)=default; template<class U> TUniquePtr(TUniquePtr<U>&& O):P(O.Release()){} T* Get()const{return P.get();} T* Release(){return P.release();} bool IsValid()const{return !!P;} explicit operator bool()const{return !!P;} T* operator->()const{return P.get();} T& operator*()const{return *P;} void Reset(T* p=nullptr){P.reset(p);}};
template<class T,class... A> TUniquePtr<T> MakeUnique(A&&... a){return TUniquePtr<T>(new T(std::forward<A>(a)...));}
template<class F> class TFunction; template<class R,class... A> class TFunction<R(A...)>{std::function<R(A...)> F;public: TFunction()=default; TFunction(std::nullptr_t){} template<class L> requires(!std::is_same_v<std::decay_t<L>,TFunction>) TFunction(L&& l):F(std::forward<L>(l)){} R operator()(A... a)const{return F(a...);} explicit operator bool()const{return !!F;}};
template<class F> class TFunctionRef; template<class R,class... A> class TFunctionRef<R(A...)>{std::function<R(A...)> F;public: template<class L> TFunctionRef(L&& l):F(std::forward<L>(l)){} R operator()(A... a)const{return F(a...);}};
class UObject; namespace Bench{bool Alive(const UObject* O);} struct FDelegateHandle{uint64 Id=0; bool IsValid()const{return Id;} void Reset(){Id=0;} bool operator==(const FDelegateHandle& O)const{return Id==O.Id;}};
template<class R,class... A> class TDelegateBase_{public: std::function<R(A...)> F; std::function<bool()> Ok; bool IsBound()const{return F&&(!Ok||Ok());} R Execute(A... a)const{check(IsBound());return F(a...);} bool ExecuteIfBound(A... a)const{if(!IsBound())return false;F(a...);return true;} void Unbind(){F=nullptr;Ok=nullptr;}};
template<class D,class R,class... A> class TDelegateMake_:public TDelegateBase_<R,A...>{public:
    template<class L> static D CreateLambda(L&& l){D d;d.F=std::forward<L>(l);return d;} template<class U,class L> static D CreateWeakLambda(U* O,L&& l){D d;d.F=std::forward<L>(l);const UObject* o=O;d.Ok=[o]{return Bench::Alive(o);};return d;} template<class U,class C,class... V> static D CreateUObject(U* O,R(C::*m)(A...,V...),V... v){D d;d.F=[O,m,v...](A... a)->R{return (O->*m)(a...,v...);};const UObject* o=O;d.Ok=[o]{return Bench::Alive(o);};return d;} template<class U,class C> static D CreateUObject(U* O,R(C::*m)(A...)const){D d;d.F=[O,m](A... a)->R{return (O->*m)(a...);};const UObject* o=O;d.Ok=[o]{return Bench::Alive(o);};return d;} template<class U,class C> static D CreateRaw(U* O,R(C::*m)(A...)){D d;d.F=[O,m](A... a)->R{return (O->*m)(a...);};return d;}
    template<class L> void BindLambda(L&& l){this->F=std::forward<L>(l);} template<class U,class L> void BindWeakLambda(U* O,L&& l){*static_cast<D*>(this)=CreateWeakLambda(O,std::forward<L>(l));} template<class U,class C,class... V> void BindUObject(U* O,R(C::*m)(A...,V...),V... v){*static_cast<D*>(this)=CreateUObject(O,m,v...);}};
template<class... A> class TMulticast_{struct E{uint64 Id;std::function<void(A...)> F;std::function<bool()> Ok;const void* O;};std::vector<E> L;uint64 N=0;public: template<class T> FDelegateHandle AddLambda(T&& t){L.push_back({++N,std::forward<T>(t),nullptr,nullptr});return {N};} template<class U,class T> FDelegateHandle AddWeakLambda(U* O,T&& t){const UObject* o=O;L.push_back({++N,std::forward<T>(t),[o]{return Bench::Alive(o);},O});return {N};} template<class U,class C> FDelegateHandle AddUObject(U* O,void(C::*m)(A...)){const UObject* o=O;L.push_back({++N,[O,m](A... a){(O->*m)(a...);},[o]{return Bench::Alive(o);},O});return {N};} void Broadcast(A... a){auto C=L;for(auto& e:C)if(!e.Ok||e.Ok())e.F(a...);} bool Remove(FDelegateHandle h){for(size_t i=0;i<L.size();i++)if(L[i].Id==h.Id){L.erase(L.begin()+i);return true;}return false;} void RemoveAll(const void* O){for(size_t i=L.size();i--;)if(L[i].O==O)L.erase(L.begin()+i);} bool IsBound()const{return !L.empty();} void Clear(){L.clear();}};
#define DECLARE_DELEGATE(N) class N:public TDelegateMake_<N,void>{}
#define DECLARE_DELEGATE_OneParam(N,A) class N:public TDelegateMake_<N,void,A>{}
#define DECLARE_DELEGATE_RetVal_OneParam(R,N,A) class N:public TDelegateMake_<N,R,A>{}
#define DECLARE_MULTICAST_DELEGATE(N) class N:public TMulticast_<>{}
#define DECLARE_MULTICAST_DELEGATE_OneParam(N,A) class N:public TMulticast_<A>{}
DECLARE_DELEGATE(FSimpleDelegate); DECLARE_DELEGATE(FTimerDelegate); DECLARE_DELEGATE(FStreamableDelegate);

struct FCriticalSection{std::recursive_mutex M; void Lock(){M.lock();} void Unlock(){M.unlock();}}; struct FScopeLock{FCriticalSection* C; explicit FScopeLock(FCriticalSection* c):C(c){C->Lock();} ~FScopeLock(){C->Unlock();}};
template<class T> class TAtomic{std::atomic<T> V;public: TAtomic(T v=T()):V(v){} T Load()const{return V.load();} void Store(T v){V.store(v);} operator T()const{return V.load();} T operator=(T v){V=v;return v;} T operator++(){return ++V;} T operator++(int){return V++;} T operator+=(T d){return V+=d;} T Exchange(T v){return V.exchange(v);}};
struct FMemory{static void* Memcpy(void* A,const void* B,SIZE_T N){return std::memcpy(A,B,N);} static void* Memmove(void* A,const void* B,SIZE_T N){return std::memmove(A,B,N);} static void* Memzero(void* A,SIZE_T N){return std::memset(A,0,N);} template<class T> static void Memzero(T& V){std::memset((void*)&V,0,sizeof(T));} static void* Memset(void* A,uint8 C,SIZE_T N){return std::memset(A,C,N);} static int32 Memcmp(const void* A,const void* B,SIZE_T N){return std::memcmp(A,B,N);} static void* Malloc(SIZE_T N,uint32=0){return std::malloc(N);} static void Free(void* P){std::free(P);}};
struct FCrc{static uint32 MemCrc32(const void* D,int32 N,uint32 C=0);static uint32 StrCrc32(const TCHAR* S,uint32 C=0){return MemCrc32(S,int32(std::wcslen(S)*sizeof(TCHAR)),C);}};
struct FPlatformTime{static double Seconds();static uint64 Cycles64();static double ToMilliseconds(uint32 C){return C*1e-6;} static double ToMilliseconds64(uint64 C){return double(C)*1e-6;} static double ToSeconds64(uint64 C){return double(C)*1e-9;} static uint32 Cycles(){return uint32(Cycles64());}};
struct FPlatformApplicationMisc{static inline FString Board_;static void ClipboardCopy(const TCHAR* S){Board_=S;}static void ClipboardPaste(FString& O){O=Board_;}};
struct FPlatformMisc{static void RequestExit(bool Force,const TCHAR* Where=nullptr);static FString GetEnvironmentVariable(const TCHAR* N);}; struct FPlatformProcess{static void Sleep(float){}};
struct FApp{static bool CanEverRender();static bool CanEverRenderAudio(){return CanEverRender();} static void SetFixedDeltaTime(double){} static void SetUseFixedTimeStep(bool){} static double GetDeltaTime();static double GetCurrentTime();};
struct FCommandLine{static const TCHAR* Get();}; struct FParse{static bool Param(const TCHAR* S,const TCHAR* P);static bool Value(const TCHAR* S,const TCHAR* M,FString& V,bool=true);static bool Value(const TCHAR* S,const TCHAR* M,int32& V);static bool Value(const TCHAR* S,const TCHAR* M,float& V);};
struct FPaths{static FString ConvertRelativePathToFull(const FString& P){return P;} static FString ProjectContentDir();static FString ProjectSavedDir();static FString ProjectDir();static FString GetCleanFilename(const FString& P){int32 i;return P.FindLastChar('/',i)?P.Mid(i+1):P;} static FString GetPath(const FString& P){int32 i;return P.FindLastChar('/',i)?P.Left(i):FString();} static FString GetBaseFilename(const FString& P){FString F=GetCleanFilename(P);int32 i;return F.FindLastChar('.',i)?F.Left(i):F;} static FString MakeValidFileName(const FString& P,TCHAR=0){FString R;for(TCHAR c:P)if(!std::wcschr(L"<>:\"/\\|?*",c))R+=c;return R;} static bool FileExists(const FString& P);static bool DirectoryExists(const FString& P);static FString Combine(const FString& A,const FString& B){return A/B;} static FString Combine(const FString& A,const FString& B,const FString& C){return A/B/C;}};
struct FFileHelper{static bool LoadFileToArray(TArray<uint8>& Out,const TCHAR* Path,uint32=0);static bool SaveArrayToFile(const TArray<uint8>& In,const TCHAR* Path);static bool LoadFileToString(FString& Out,const TCHAR* Path);static bool SaveStringToFile(const FString& In,const TCHAR* Path);static bool LoadFileToStringArray(TArray<FString>& Out,const TCHAR* Path);};
struct IFileManager{static IFileManager& Get();bool MakeDirectory(const TCHAR* P,bool Tree=false);bool Delete(const TCHAR* P,bool=false,bool=false,bool=false);bool Move(const TCHAR* To,const TCHAR* From,bool=true,bool=false,bool=false,bool=false);uint32 Copy(const TCHAR* To,const TCHAR* From,bool=true,bool=false);int64 FileSize(const TCHAR* P);};
// Work for another thread. Here it is done at once.
template<class F> inline void ParallelFor(int32 N,F&& Body,bool=false){for(int32 i=0;i<N;i++)Body(i);}
namespace ENamedThreads{enum Type{GameThread,AnyThread,AnyBackgroundThreadNormalTask,AnyBackgroundHiPriTask};} template<class F> using TUniqueFunction=TFunction<F>; inline void AsyncTask(ENamedThreads::Type,TUniqueFunction<void()> F){F();}
namespace Bench{inline bool Audible=false,Watched=false;}                      // true: this machine has ears, so the game starts its mixers
extern uint64 GFrameCounter; inline bool IsInGameThread(){return true;}

inline constexpr int64 MAX_int64=0x7fffffffffffffffLL,MIN_int64=-0x7fffffffffffffffLL-1;
// ---------------------------------------------------------------- reading and writing bytes
class FArchive{protected: bool Bad=false,In=false;public: virtual ~FArchive()=default; virtual void Serialize(void* P,int64 N)=0; bool IsError()const{return Bad;} void SetError(){Bad=true;} bool IsLoading()const{return In;} bool IsSaving()const{return !In;} virtual int64 Tell(){return 0;} virtual int64 TotalSize(){return 0;} virtual void Seek(int64){} bool AtEnd(){return Tell()>=TotalSize();}
    template<class T> requires(std::is_arithmetic_v<T>||std::is_enum_v<T>) friend FArchive& operator<<(FArchive& A,T& V){A.Serialize(&V,sizeof(T));return A;} friend FArchive& operator<<(FArchive& A,FString& S){int32 N=S.Len();A<<N;if(A.In){std::wstring w(size_t(std::clamp(N,0,1<<20)),0);A.Serialize(w.data(),w.size()*sizeof(TCHAR));S=FString::From_(w);}else A.Serialize((void*)*S,N*sizeof(TCHAR));return A;} template<class T,class L> friend FArchive& operator<<(FArchive& A,TArray<T,L>& V){int32 N=V.Num();A<<N;if(A.In)V.SetNum(std::clamp(N,0,1<<26));for(auto& x:V)A<<x;return A;}};
class FMemoryReader:public FArchive{const TArray<uint8>& B;int64 P=0;public: explicit FMemoryReader(const TArray<uint8>& b,bool=false):B(b){In=true;} void Serialize(void* D,int64 N)override{if(N<0||P+N>B.Num()){Bad=true;std::memset(D,0,size_t(std::max<int64>(0,N)));return;}std::memcpy(D,B.GetData()+P,size_t(N));P+=N;} int64 Tell()override{return P;} int64 TotalSize()override{return B.Num();} void Seek(int64 p)override{P=p;}};
class FMemoryWriter:public FArchive{TArray<uint8>& B;public: explicit FMemoryWriter(TArray<uint8>& b,bool=false,bool=false):B(b){} void Serialize(void* D,int64 N)override{B.Append((const uint8*)D,int32(N));} int64 Tell()override{return B.Num();} int64 TotalSize()override{return B.Num();}};
class FArchiveFileReader{}; inline FArchive& operator<<(FArchive& A,FName& N){FString S=N.ToString();A<<S;N=FName(S);return A;}
#include "Math.h"

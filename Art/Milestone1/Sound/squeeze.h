#pragma once
// Packs 16-bit stereo sound without losing a bit: about a third of the size. The game unpacks it in Hearing.cpp (FFoundryBank::Unfold).
// A take is cut into blocks of 512 frames. A block of one channel starts with 2 bits (how many differences were taken) and 4 bits (k);
// every number follows as a Rice code: its upper part in ones ended by a zero, its lower k bits as they are. Forty ones mean: 24 plain bits follow.
#include <cstdint>
#include <cstdlib>
#include <vector>
namespace ricebank {
struct Bits{std::vector<uint8_t> Out;uint64_t Hold=0;int Have=0;
    void put(uint32_t V,int N){Hold=(Hold<<N)|(uint64_t(V)&((1ull<<N)-1));Have+=N;while(Have>=8){Have-=8;Out.push_back(uint8_t(Hold>>Have));}}
    void done(){if(Have)put(0,8-Have);}
};
inline uint32_t fold(int32_t V){return V<0?uint32_t(-2*V-1):uint32_t(2*V);}
inline int64_t cost(const std::vector<uint32_t>& R,int K){int64_t S=0;for(uint32_t V:R){const uint32_t Q=V>>K;S+=Q<40?Q+1+K:64;}return S;}
inline void channel(Bits& B,const std::vector<int32_t>& X){
    constexpr int Block=512;const int N=int(X.size());auto At=[&](int i){return i<0?0:X[size_t(i)];};
    for(int a=0;a<N;a+=Block){
        const int E=a+Block<N?a+Block:N;std::vector<uint32_t> R[4];int Order=0,Best=0;int64_t Least=INT64_MAX;
        for(int o=0;o<4;o++){
            R[o].reserve(size_t(E-a));
            for(int i=a;i<E;i++)R[o].push_back(fold(o==0?At(i):o==1?At(i)-At(i-1):o==2?At(i)-2*At(i-1)+At(i-2):At(i)-3*At(i-1)+3*At(i-2)-At(i-3)));
            for(int k=0;k<16;k++){const int64_t C=cost(R[o],k);if(C<Least){Least=C;Order=o;Best=k;}}
        }
        B.put(uint32_t(Order),2);B.put(uint32_t(Best),4);
        for(uint32_t V:R[Order]){uint32_t Q=V>>Best;if(Q>=40){B.put(0xFFFFF,20);B.put(0xFFFFF,20);B.put(V,24);continue;}
            while(Q>=16){B.put(0xFFFF,16);Q-=16;}B.put((1u<<(Q+1))-2,int(Q)+1);if(Best)B.put(V,Best);}
    }
}
inline std::vector<uint8_t> pack(const int16_t* S,uint32_t Frames){
    std::vector<int32_t> L(Frames),R(Frames),M(Frames),D(Frames);
    for(uint32_t i=0;i<Frames;i++){L[i]=S[i*2];R[i]=S[i*2+1];M[i]=(L[i]+R[i])>>1;D[i]=L[i]-R[i];}
    Bits A,B;A.put(1,1);channel(A,M);channel(A,D);A.done();B.put(0,1);channel(B,L);channel(B,R);B.done();
    return A.Out.size()<=B.Out.size()?A.Out:B.Out;
}
}

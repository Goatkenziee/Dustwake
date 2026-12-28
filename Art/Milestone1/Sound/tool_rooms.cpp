// Readings of the three places: how long each octave takes to fall 60 dB, and when the first strong answers come.
//   PROGRAM=rooms build.sh
#include "draw.h"
#include "rooms.h"
#include <chrono>
#include "../../host.h"
#undef far
#undef near
static void read(const char* Name,const Ste& R){
    std::printf("%-6s RT60:",Name);double Mid[]={63,125,250,500,1000,2000,4000,8000};for(double F:Mid){Buf X=through(R.L,{Bq::bp(F,1.4),Bq::bp(F,1.4)});std::vector<double> S(X.size()+1,0.);for(int i=int(X.size())-1;i>=0;i--)S[i]=S[i+1]+double(X[i])*X[i];
        auto At=[&](double D){double T=S[0]*std::pow(10,-D/10);size_t i=0;while(i<X.size()&&S[i]>T)i++;return i/SR;};std::printf(" %.0f:%.2f",F,(At(35)-At(5))*2);}
    Buf A=half(R.L),B=half(R.R);auto E=envelope(A,B,96,48);std::vector<std::pair<double,int>> P;for(size_t i=2;i+2<E.size();i++)if(E[i]>=E[i-1]&&E[i]>E[i+1])P.push_back({E[i],int(i)});std::sort(P.rbegin(),P.rend());std::vector<int> At;for(auto& X:P){bool New=true;for(int j:At)New=New&&std::abs(j-X.second)>8;if(New)At.push_back(X.second);if(At.size()==7)break;}
    std::sort(At.begin(),At.end());std::printf("  strongest answers ms:");for(int i:At)std::printf(" %d(%.0f)",i,toDb(E[i]/P[0].first));std::printf("  cor %.2f\n",together(A,B,0,int(A.size())));
}
int main(){host::polite();quiet();std::vector<Tile2> T;auto Add=[&](const char* Name,Ste R,double S){read(Name,R);{std::string To=std::string("Saved/Sound/work/room_")+Name+".f32";for(char& c:To)if(c==' ')c='_';FILE* F=std::fopen(To.c_str(),"wb");for(int i=0;i<R.n();i++){float V[2]={R.L[i],R.R[i]};std::fwrite(V,4,2,F);}std::fclose(F);}Buf A=half(R.L),B=half(R.R);double P=std::max(peak(A),peak(B));T.push_back({Name,"",scale(A,1/P),scale(B,1/P),S});};
    auto T0=std::chrono::steady_clock::now();auto Lap=[&]{auto N1=std::chrono::steady_clock::now();std::printf("   %.0f ms\n",std::chrono::duration<double,std::milli>(N1-T0).count());T0=std::chrono::steady_clock::now();};
    {Rng C(11);Add("Hall 0",hall(C,2.4,0),2.4);Lap();}{Rng C(12);Add("Hall 1",hall(C,2.4,1),2.4);Lap();}{Rng C(13);Add("Nave 0",nave(C,5),5);Lap();}{Rng C(14);Add("Nave 1",nave(C,5),5);Lap();}{Rng C(15);Add("Court 0",court(C,1.2),1.2);Lap();}{Rng C(16);Add("Court 1",court(C,1.2),1.2);Lap();}{Rng C(19);Ste J=jars(C,Buf(1,1.f),5);Add("Jars",J,5);Lap();}{Rng C(17);Add("Near",near1(C),.1);}{Rng C(18);Add("Far",far(C,2.5),2.5);}
    sheet("Saved/Sound/work/rooms",T,3);return 0;}

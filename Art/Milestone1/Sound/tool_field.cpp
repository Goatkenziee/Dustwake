// Readings from real recordings and from the banks already in the game, so our own takes have something true to stand beside.
//   PROGRAM=field build.sh wav FILE...      finds each shot in a field recording
//   PROGRAM=field build.sh bank FILE FIRST COUNT HEADER   reads takes from a bank with a header of that many bytes
//   PROGRAM=field build.sh long FILE SECONDS   shows a whole recording, so many seconds to a row
#include "draw.h"
#include <windows.h>
static std::vector<Tile2> Tiles;static double Zoom=1;
static void print(const std::string& Name,const Buf& L,const Buf& R){
    double Show=std::min(L.size()/48000.,Zoom);if(Tiles.size()<12)Tiles.push_back({Name,"",L,R,Show});
    Reading Z=measure(L,R);auto Early=octaves(L,R,0,2400),Late=octaves(L,R,4800,int(L.size()));
    std::printf("%-22s %5.2fs pk%6.1f lufs%6.1f cr%5.1f at%5.2f d20%5.0f d40%5.0f cen%6.0f cor%5.2f |",Name.c_str(),Z.Seconds,Z.Peak,Z.Lufs,Z.Crest,Z.Attack,Z.Drop20,Z.Drop40,Z.Centroid,Z.Corr);
    for(double X:Early)std::printf("%4.0f",X);std::printf(" |");for(double X:Late)std::printf("%4.0f",X);std::printf("\n");
}
int main(int Args,char** Arg){
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);quiet();std::string Mode=Args>1?Arg[1]:"";if(const char* Z=std::getenv("ZOOM"))Zoom=atof(Z);
    std::printf("octaves 31 63 125 250 500 1k 2k 4k 8k 16k: first 50 ms | after 100 ms\n");
    if(Mode=="wav")for(int a=2;a<Args;a++){
        Clip W;if(!readWav(Arg[a],W)){std::printf("cannot read %s\n",Arg[a]);continue;}if(W.Rate==96000){W.L=half(W.L);W.R=half(W.R);W.Rate=48000;}
        std::string Name=Arg[a];Name=Name.substr(Name.find_last_of("/\\")+1);double Top=std::max(peak(W.L),peak(W.R));int C=int(W.L.size()),Found=0;
        for(int i=0;i<C&&Found<6;i++)if(std::max(std::fabs(W.L[i]),std::fabs(W.R[i]))>Top*.22){int A=std::max(0,i-48),B=std::min(C,i+67200);Buf X(W.L.begin()+A,W.L.begin()+B),Y(W.R.begin()+A,W.R.begin()+B);int Near=std::min(int(X.size()),9600);double P=std::max(peak(Buf(X.begin(),X.begin()+Near)),peak(Buf(Y.begin(),Y.begin()+Near)));
            for(int k=Near;k<int(X.size());k++)if(std::max(std::fabs(X[k]),std::fabs(Y[k]))>P*.5){X.resize(k-240);Y.resize(k-240);break;}
            print(Name+"@"+std::to_string(i/48),X,Y);Found++;i=A+std::max(int(X.size()),9600);}}
    if(Mode=="bank"&&Args>5){FILE* F=std::fopen(Arg[2],"rb");int First=atoi(Arg[3]),Count=atoi(Arg[4]);std::fseek(F,atoi(Arg[5]),SEEK_SET);uint32_t Fr;
        for(int i=0;i<First+Count&&std::fread(&Fr,4,1,F)==1;i++){std::vector<int16_t> D(Fr*2);std::fread(D.data(),4,Fr,F);if(i<First)continue;Buf L(Fr),R(Fr);for(uint32_t k=0;k<Fr;k++){L[k]=D[2*k]/32768.f;R[k]=D[2*k+1]/32768.f;}print("take "+std::to_string(i),L,R);}std::fclose(F);}
    if(Mode=="long"&&Args>3){Clip W;double Row=atof(Arg[3]);if(!readWav(Arg[2],W))return 1;if(W.Rate==96000){W.L=half(W.L);W.R=half(W.R);W.Rate=48000;}int C=int(W.L.size()),K=int(Row*W.Rate);for(int O=0;O<C&&Tiles.size()<9;O+=K){int E=std::min(C,O+K);Tiles.push_back({"from "+std::to_string(O/W.Rate)+" s","",Buf(W.L.begin()+O,W.L.begin()+E),Buf(W.R.begin()+O,W.R.begin()+E),Row});}sheet("Saved/Sound/work/field",Tiles,1,1300,60,150);return 0;}
    if(!Tiles.empty())sheet("Saved/Sound/work/field",Tiles,3);
    return 0;
}

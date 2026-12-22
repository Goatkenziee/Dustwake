// Pictures of sound: a waveform over a spectrogram with a musical frequency scale. sheet.py adds the words.
#pragma once
#include "measure.h"
struct Picture{
    int W,H;std::vector<uint8_t> P;Picture(int A,int B):W(A),H(B),P(size_t(A)*B*3,14){}
    void dot(int X,int Y,double R,double G,double B){if(X<0||Y<0||X>=W||Y>=H)return;uint8_t* Q=&P[(size_t(Y)*W+X)*3];Q[0]=uint8_t(clamp(R,0,255));Q[1]=uint8_t(clamp(G,0,255));Q[2]=uint8_t(clamp(B,0,255));}
    bool save(const std::string& Path)const{FILE* F=std::fopen(Path.c_str(),"wb");if(!F)return false;std::fprintf(F,"P6\n%d %d\n255\n",W,H);std::fwrite(P.data(),1,P.size(),F);return std::fclose(F)==0;}
};
// Three window lengths, long for low notes and short for clicks, so both stay sharp.
inline void panel(Picture& Pic,int X0,int Y0,int W,int Wave,int H,const Buf& L,const Buf& R,double Seconds,double Range=78){
    int C=int(L.size()),Total=int(Seconds*48000);
    for(int y=0;y<Wave;y++)for(int x=0;x<W;x++)Pic.dot(X0+x,Y0+y,22,24,28);
    for(int x=0;x<W;x++){int A=int(double(x)*Total/W),B=std::max(A+1,int(double(x+1)*Total/W));float Lo=0,Hi=0;for(int i=A;i<B&&i<C;i++){float S=.5f*(L[i]+R[i]);Lo=std::min(Lo,S);Hi=std::max(Hi,S);}
        int Y1=int(Wave*(.5-.5*Hi)),Y2=int(Wave*(.5-.5*Lo));for(int y=std::max(0,Y1);y<=std::min(Wave-1,Y2);y++)Pic.dot(X0+x,Y0+y,236,186,104);}
    std::vector<float> Map(size_t(W)*H,0.f);const int Win[3]={4096,1024,256};const double Edge[2]={420,3000};
    for(int b=0;b<3;b++){int S=Win[b];const Fft& F=Fft::of(S);Buf A(S),B(S);double Norm=0;for(int i=0;i<S;i++){double w=.5-.5*std::cos(TAU*i/S);Norm+=w*w;}
        for(int x=0;x<W;x++){int Mid=int((x+.5)*Total/W);for(int i=0;i<S;i++){int k=Mid-S/2+i;float w=float(.5-.5*std::cos(TAU*i/S));A[i]=k>=0&&k<C?.5f*(L[k]+R[k])*w:0;B[i]=k>=0&&k<C?.5f*(L[k]-R[k])*w:0;}
            F.run(A.data(),B.data());
            for(int y=0;y<H;y++){double Fr=30*std::pow(20000./30,1-(y+.5)/H);double A0=clamp(.5+std::log2(Fr/Edge[0])/1.4,0,1),A1=clamp(.5+std::log2(Fr/Edge[1])/1.4,0,1),Share=b==0?1-A0:b==1?A0*(1-A1):A1;if(Share<=0)continue;double Hi=30*std::pow(20000./30,1-double(y)/H),Lo=30*std::pow(20000./30,1-(y+1.)/H);double K0=Lo*S/48000,K1=Hi*S/48000,E=0;
                auto Pow=[&](int k){k=std::max(1,std::min(S/2-1,k));return double(A[k])*A[k]+double(B[k])*B[k]+double(A[S-k])*A[S-k]+double(B[S-k])*B[S-k];};
                if(K1-K0<1){double K=(K0+K1)/2;int i=int(K);E=mix(Pow(i),Pow(i+1),K-i);}else{int n=0;for(int k=int(std::ceil(K0));k<=int(K1);k++){E+=Pow(k);n++;}E/=std::max(1,n);}
                Map[size_t(y)*W+x]+=float(Share*10*std::log10(E*Fr/1000/Norm+1e-14));}}}
    float Top=-200;for(float V:Map)Top=std::max(Top,V);
    static const double Ramp[7][3]={{8,8,16},{48,14,84},{128,30,108},{206,62,72},{246,132,48},{252,206,92},{255,252,226}};
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){double V=clamp((Map[size_t(y)*W+x]-Top+Range)/Range,0,1)*6;int K=std::min(5,int(V));double T=V-K;Pic.dot(X0+x,Y0+Wave+y,mix(Ramp[K][0],Ramp[K+1][0],T),mix(Ramp[K][1],Ramp[K+1][1],T),mix(Ramp[K][2],Ramp[K+1][2],T));}
    for(double Fr:{100.,1000.,10000.}){int y=int(H*(1-std::log(Fr/30)/std::log(20000./30)));for(int x=0;x<W;x+=6)Pic.dot(X0+x,Y0+Wave+y,150,150,150);}
}
struct Tile2{std::string Name,Words;Buf L,R;double Seconds;};
// One sheet: PPM plus a list of words and places, turned into a PNG by sheet.py.
inline void sheet(const std::string& Path,const std::vector<Tile2>& T,int Columns,int W=430,int Wave=64,int H=190){
    int Row=Wave+H+44,Rows=(int(T.size())+Columns-1)/Columns;Picture P(Columns*(W+14)+14,Rows*Row+10);FILE* F=std::fopen((Path+".txt").c_str(),"wb");
    for(size_t i=0;i<T.size();i++){int X=14+int(i%Columns)*(W+14),Y=8+int(i/Columns)*Row+30;panel(P,X,Y,W,Wave,H,T[i].L,T[i].R,T[i].Seconds);std::fprintf(F,"%d\t%d\t%s\t%s\t%.3f\t%d\n",X,Y-30,T[i].Name.c_str(),T[i].Words.c_str(),T[i].Seconds,W);}
    std::fclose(F);P.save(Path+".ppm");}

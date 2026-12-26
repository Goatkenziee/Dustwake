// Cuts single shots out of the field recordings, takes the wind and hiss off their tails, and files them as layers for the guns.
// The boots, the gun handling and the steel gates the project already owned are filed as layers too.
//   PROGRAM=cut build.sh find    lists every shot in the files used
//   PROGRAM=cut build.sh         writes Saved/Sound/source/<Gun>/<Layer>/
//   PROGRAM=cut build.sh Timmy   only the layers of that gun
#include "measure.h"
#include <filesystem>
#include "../../host.h"
static const std::string Shelf="Supply/firearms/files/Prepared SFX Library/",Fetched="Supply/sound/the-free-firearm-sound-library/"; // as downloaded by hand, or by takes.py
static bool open(const std::string& File,Clip& W){return readWav(Shelf+File+".wav",W)||readWav(Fetched+File.substr(File.find('/')+1)+".wav",W);}
struct Job{const char *Gun,*Layer,*File;int Drop=0;};               // Drop: shots of this file that are left out, one bit each. The first shot of two shotguns sounds like a whip
static const Job Jobs[]={
    {"Cinder","Body","AK-47/C_28P"},{"Cinder","Body","AK-47/C_29P"},{"Cinder","Body","AK-47/C_27P"},{"Cinder","Crack","AR-15/D_32P"},{"Cinder","Tail","AK-47/C_31P"},{"Cinder","Tail","AK-47/C_34P"},{"Cinder","Tail","AR-15/D_24P"},
    {"Vespers","Body","Model 12/K_22P"},{"Vespers","Body","Nova/O_21P"},{"Vespers","Body","CD/H_21P"},{"Vespers","Body","Mossberg/N_30P"},{"Vespers","Tail","Model 12/K_17P"},{"Vespers","Tail","Nova/O_17P"},{"Vespers","Tail","CD/H_16P"},{"Vespers","Tail","Mossberg/N_26P"},
    {"Knell","Body","Mosin Nagant/M_21P"},{"Knell","Body","Tikka/W_29P"},{"Knell","Body","1917/B_24P"},{"Knell","Tail","Mosin Nagant/M_26P"},{"Knell","Tail","Tikka/W_24P"},{"Knell","Tail","1917/B_16P"},
    {"Wren","Body","Carl Gustav M45/G_31P"},{"Wren","Body","Carl Gustav M45/G_33P"},{"Wren","Tail","Carl Gustav M45/G_20P"},{"Wren","Tail","Carl Gustav M45/G_22P"},
    {"Rush","Body","PPSh/P_30P"},{"Rush","Body","PPSh/P_32P"},{"Rush","Body","PPSh/P_34P"},{"Rush","Tail","PPSh/P_16P"},{"Rush","Tail","PPSh/P_18P"},{"Rush","Tail","PPSh/P_22P"},
    {"Oxide","Body","SKS/U_14P"},{"Oxide","Body","Marlin 336/I_22P"},{"Oxide","Tail","SKS/U_19P"},{"Oxide","Tail","Marlin 336/I_17P"},
    {"Reed","Body","Model 1894/L_23P"},{"Reed","Body","Arisaka/E_25P"},{"Reed","Tail","Model 1894/L_17P"},{"Reed","Tail","Arisaka/E_18P"},
    {"Timmy","Body","1911/A_42P"},{"Timmy","Body","Carl Gustav M45/G_35P"},{"Timmy","Tail","1911/A_34P"},{"Timmy","Tail","Carl Gustav M45/G_24P"},
    {"Shrike","Tail","Bersa/F_41P"},{"Shrike","Tail","PPSh/P_18P"},{"Shrike","Tail","Carl Gustav M45/G_20P"},{"Tocsin","Tail","SKS/U_19P"},{"Tocsin","Tail","Mosin Nagant/M_26P"},{"Tocsin","Tail","Arisaka/E_18P"},
    {"Litany","Tail","Mossberg/N_26P"},{"Litany","Tail","Model 12/K_17P"},{"Litany","Tail","CD/H_16P"},
    {"Prism","Tail","CD/H_16P"},{"Prism","Tail","Nova/O_17P"},{"Prism","Tail","Tikka/W_24P"},
    {"Chain","Body","1911/A_42P"},{"Chain","Body","Smith & Wesson 642/V_27P"},
    // The same guns near by, every shot with all of its tail: what the player's own guns are made of (roar.h).
    {"Cinder","Whole","AK-47/C_28P"},{"Cinder","Whole","SKS/U_14P"},{"Vespers","Whole","Model 12/K_22P"},{"Vespers","Whole","Nova/O_21P",1},{"Vespers","Whole","CD/H_21P",1},{"Vespers","Whole","Mossberg/N_30P"},
    {"Knell","Whole","Mosin Nagant/M_21P"},{"Knell","Whole","Tikka/W_29P"},{"Knell","Whole","1917/B_24P"},{"Wren","Whole","Carl Gustav M45/G_31P"},{"Wren","Whole","Bersa/F_47P"},{"Rush","Whole","PPSh/P_30P"},{"Rush","Whole","AR-15/D_32P"},
    {"Oxide","Whole","SKS/U_14P"},{"Oxide","Whole","Marlin 336/I_22P"},{"Reed","Whole","Model 1894/L_23P"},{"Reed","Whole","Arisaka/E_25P"},{"Timmy","Whole","1911/A_42P"},{"Timmy","Whole","Carl Gustav M45/G_31P"},{"Snap","Whole","AR-15/D_32P"},{"Snap","Whole","Tikka/W_29P"},
    {"Shrike","Whole","Bersa/F_47P"},{"Shrike","Whole","PPSh/P_30P"},{"Shrike","Whole","Smith & Wesson 642/V_27P"},{"Tocsin","Whole","SKS/U_14P"},{"Tocsin","Whole","Mosin Nagant/M_21P"},{"Litany","Whole","Mossberg/N_30P"},{"Litany","Whole","Nova/O_21P",1},{"Litany","Whole","Model 12/K_22P"},
    {"Vigil","Whole","Marlin 336/I_22P"},{"Vigil","Whole","Model 1894/L_23P"},{"Vigil","Tail","Marlin 336/I_17P"},{"Vigil","Tail","Model 1894/L_17P"},
    {"Harrow","Whole","AK-47/C_28P"},{"Harrow","Whole","Mosin Nagant/M_21P"},{"Harrow","Whole","1917/B_24P"},{"Harrow","Tail","AK-47/C_34P"},{"Harrow","Tail","1917/B_16P"},
    {"Compline","Whole","1911/A_42P"},{"Compline","Whole","Bersa/F_47P"},{"Compline","Whole","Smith & Wesson 642/V_27P"},{"Compline","Tail","1911/A_34P"},{"Compline","Tail","Bersa/F_41P"},
    {"Prism","Whole","CD/H_21P",1},{"Prism","Whole","Nova/O_21P",1},{"Prism","Whole","Mossberg/N_30P"},{"Lance","Whole","Tikka/W_29P"},{"Lance","Whole","Mosin Nagant/M_21P"}};
struct Walk{const char* Place;int First,Last;};
static const Walk Walks[]={{"Step/Boot",145,168},{"StepSand/Boot",169,174},{"StepMetal/Boot",175,180},{"StepTile/Boot",181,186}}; // numbers in Art/Field/Masters
struct Piece{const char *Place,*File;std::vector<std::array<double,2>> Cuts;}; // seconds from, seconds to
static const Piece Pieces[]={
    {"Hands/Click","Seat0",{{.854,.974},{1.185,1.305},{1.367,1.487}}},{"Hands/Click","Seat1",{{.242,.362},{.515,.635},{.878,.978},{.986,1.066},{1.220,1.340}}},{"Hands/Click","Seat2",{{.196,.316},{.832,.952},{1.159,1.279},{1.486,1.606}}},
    {"Gate/Groan","rec184935",{{.04,1.40},{1.40,2.02},{1.96,2.62},{2.58,3.40},{3.36,3.95}}},{"Gate/Clank","rec184935",{{3.84,4.20},{4.20,4.95}}},{"Gate/Clank","rec767058",{{3.56,4.05},{4.18,5.00}}}}; // files in Art/Production/Cuts
struct Shot{int At,Next;double Top;};
static std::vector<Shot> shots(const Clip& W){ // a shot is a jump of 14 dB over the 12 ms before it, close to the loudest in the file
    int C=int(W.L.size()),Hop=96;std::vector<float> E;for(int i=0;i<C;i+=Hop){float P=0;for(int k=i;k<i+Hop&&k<C;k++)P=std::max(P,std::max(std::fabs(W.L[k]),std::fabs(W.R[k])));E.push_back(P);}
    float Top=*std::max_element(E.begin(),E.end());std::vector<Shot> S;for(int i=1;i<int(E.size());i++){if(E[i]<Top*.32f)continue;float Before=0;int K=0;for(int k=std::max(0,i-14);k<i-1;k++){Before+=E[k];K++;}if(K&&E[i]<5*Before/K)continue;if(!S.empty()&&i*Hop-S.back().At<N(.045))continue;
        int O=(i-1)*Hop;while(O<C-1&&std::max(std::fabs(W.L[O]),std::fabs(W.R[O]))<E[i]*.2f)O++;S.push_back({O,C,E[i]});}
    for(size_t i=0;i+1<S.size();i++)S[i].Next=S[i+1].At;return S;}
// The room tone of the field: per frequency, the level the file sinks to when nothing happens.
static std::vector<float> floorOf(const Buf& X){const int S=4096;const Fft& F=Fft::of(S);std::vector<std::vector<float>> P(S/2+1);Buf A(S),B(S);for(size_t O=0;O+S<X.size();O+=S/2){for(int i=0;i<S;i++){A[i]=float(X[O+i]*std::sin(PI*(i+.5)/S));B[i]=0;}F.run(A.data(),B.data());for(int k=0;k<=S/2;k++)P[k].push_back(A[k]*A[k]+B[k]*B[k]);}
    std::vector<float> Low(S/2+1);for(int k=0;k<=S/2;k++){size_t Q=P[k].size()/8;std::nth_element(P[k].begin(),P[k].begin()+Q,P[k].end());Low[k]=P[k][Q]*4.2f;}std::vector<float> Out(Low);for(int k=2;k<S/2-1;k++)Out[k]=(Low[k-2]+Low[k-1]+Low[k]+Low[k+1]+Low[k+2])/5;return Out;}
static void clean(Buf& X,const std::vector<float>& Low,int Keep){ // what is under the floor is turned down, smoothly in time and pitch; the first Keep samples stay as they are
    const int S=4096,Hop=S/4,C=int(X.size());const Fft& F=Fft::of(S);Buf A(S),B(S),Out(C);std::vector<float> G(S/2+1,1.f),H(S/2+1);
    for(int O=-S+Hop;O<C;O+=Hop){for(int i=0;i<S;i++){int k=O+i;A[i]=k>=0&&k<C?float(X[k]*std::sin(PI*(i+.5)/S)):0;B[i]=0;}F.run(A.data(),B.data());
        for(int k=0;k<=S/2;k++){float P=A[k]*A[k]+B[k]*B[k],W=std::max(.03f,1-1.6f*Low[k]/(P+1e-12f));H[k]=W;}
        for(int k=0;k<=S/2;k++){float M=0;int n=0;for(int j=std::max(0,k-3);j<=std::min(S/2,k+3);j++){M+=H[j];n++;}M/=n;G[k]=M>G[k]?M:G[k]*.55f+M*.45f;}
        for(int k=0;k<=S/2;k++){A[k]*=G[k];B[k]*=G[k];if(k&&k<S/2){A[S-k]*=G[k];B[S-k]*=G[k];}}F.run(A.data(),B.data(),true);for(int i=0;i<S;i++){int k=O+i;if(k>=0&&k<C)Out[k]+=float(A[i]*std::sin(PI*(i+.5)/S)*.5);}}
    for(int i=0;i<C;i++){float T=float(ease(i,Keep*.6,Keep));X[i]=mix(X[i],Out[i],T);}}
static void save(const std::string& Path,const Buf& L,const Buf& R,uint32_t Rate=96000){ // 24 bit, stereo
    std::vector<uint8_t> D;D.reserve(L.size()*6);for(size_t i=0;i<L.size();i++)for(float V:{L[i],R[i]}){int32_t S=int32_t(clamp(V,-1,.9999999)*8388607);D.push_back(uint8_t(S));D.push_back(uint8_t(S>>8));D.push_back(uint8_t(S>>16));}
    FILE* F=std::fopen(Path.c_str(),"wb");if(!F)return;uint32_t Len=uint32_t(D.size()),Riff=36+Len,Fmt=16,Bytes=Rate*6;uint16_t K=1,Ch=2,Al=6,Bits=24;std::fwrite("RIFF",1,4,F);std::fwrite(&Riff,4,1,F);std::fwrite("WAVEfmt ",1,8,F);std::fwrite(&Fmt,4,1,F);std::fwrite(&K,2,1,F);std::fwrite(&Ch,2,1,F);std::fwrite(&Rate,4,1,F);std::fwrite(&Bytes,4,1,F);std::fwrite(&Al,2,1,F);std::fwrite(&Bits,2,1,F);std::fwrite("data",1,4,F);std::fwrite(&Len,4,1,F);std::fwrite(D.data(),1,D.size(),F);std::fclose(F);}
int main(int Args,char** Arg){
    host::polite();quiet();const std::string Word=Args>1?Arg[1]:"";const bool Find=Word=="find",Rest=Word.empty();int Files=0;double Bytes=0;auto Skip=[&](const Job& J){return !Find&&!Rest&&Word!=J.Gun;};
    if(!Find){std::error_code E;for(auto& J:Jobs)if(!Skip(J))for(std::string Layer:{std::string(J.Layer),std::string("Distance")})if(Layer!="Distance"||!std::strcmp(J.Layer,"Tail"))std::filesystem::remove_all(std::string("Saved/Sound/source/")+J.Gun+"/"+Layer,E);}
    for(auto& J:Jobs){if(Skip(J))continue;Clip W;if(!open(J.File,W)||W.Rate!=96000){std::printf("cannot read %s\n",J.File);return 1;}auto S=shots(W);bool Tail=!std::strcmp(J.Layer,"Tail"),All=!std::strcmp(J.Layer,"Whole");
        if(Find){std::printf("%-8s %-6s %-22s %5.1f s :",J.Gun,J.Layer,J.File,W.L.size()/SR);for(auto& s:S)std::printf(" %.3f(%.0f,%.2f)",s.At/SR,(s.Next-s.At)/96.,s.Top);std::printf("\n");continue;}
        std::string Name=J.File;Name=Name.substr(Name.find('/')+1);std::string Dir=std::string("Saved/Sound/source/")+J.Gun+"/"+J.Layer;std::filesystem::create_directories(Dir);auto LowL=floorOf(W.L),LowR=floorOf(W.R);
        for(int Pass=0;Pass<(Tail?2:1);Pass++){ // a tail begins at the last boom; Distance begins at the bullet's crack before it
        if(Pass){Dir=std::string("Saved/Sound/source/")+J.Gun+"/Distance";std::filesystem::create_directories(Dir);}
        double Need=Tail?1.2:All?.75:.055,Want=Tail?3.2:All?2.2:.42;std::vector<Shot> Good;for(size_t i=0;i<S.size();i++)if((S[i].Next-S[i].At)/SR>=Need){Shot s=S[i];if(Pass){size_t k=i;while(k>0&&S[k].At-S[k-1].At<N(.21)&&i-k<2)k--;if(k==i||(k>0&&S[k].At-S[k-1].At<N(.21)))continue;s.At=S[k].At;}Good.push_back(s);}size_t Most=Tail?3:All?5:4;std::vector<Shot> Pick;for(size_t i=0;i<Most&&i<Good.size();i++)Pick.push_back(Good[Good.size()<=Most?i:i*Good.size()/Most]);
        int n=0;for(auto& s:Pick){if(J.Drop>>n&1){n++;continue;}int A=std::max(0,s.At-N(.002)),E=std::min({int(W.L.size()),s.Next-N(.0025),A+N(Want)});Buf L(W.L.begin()+A,W.L.begin()+E),R(W.R.begin()+A,W.R.begin()+E);clean(L,LowL,N(Tail?.09:.05));clean(R,LowR,N(Tail?.09:.05));
            for(Buf* X:{&L,&R}){run(*X,Bq::hp(32,.7));int C=int(X->size()),O=std::min(C/4,N(Tail?.5:All?.3:.012));for(int i=0;i<O;i++)(*X)[C-1-i]*=float(ease(double(i)/O));for(int i=0;i<48;i++)(*X)[i]*=float(i)/48;}
            double T=std::max(peak(L),peak(R));scale(L,.89/T);scale(R,.89/T);char P[40];std::snprintf(P,40,"_%d.wav",n++);save(Dir+"/"+Name+P,L,R);Files++;Bytes+=L.size()*6.;}}}
    if(Rest)for(auto& J:Walks){std::string Dir=std::string("Saved/Sound/source/")+J.Place;std::error_code E;std::filesystem::remove_all(Dir,E);std::filesystem::create_directories(Dir);
        for(auto& X:std::filesystem::directory_iterator("Art/Field/Masters",E)){std::string Name=X.path().stem().string();int Id=std::atoi(Name.c_str());Clip W;if(Id<J.First||Id>J.Last||!readWav(X.path().generic_string(),W))continue;save(Dir+"/"+Name+".wav",W.L,W.R,uint32_t(W.Rate));Files++;Bytes+=W.L.size()*6.;}}
    if(Rest){std::error_code E;for(const char* D:{"Hands","Gate"})std::filesystem::remove_all(std::string("Saved/Sound/source/")+D,E);for(auto& P:Pieces){Clip W;if(!readWav(std::string("Art/Production/Cuts/")+P.File+".wav",W))continue;std::string Dir=std::string("Saved/Sound/source/")+P.Place;std::filesystem::create_directories(Dir);int n=0;
        for(auto& T:P.Cuts){int A=int(T[0]*W.Rate),B=std::min(int(W.L.size()),int(T[1]*W.Rate));if(B<=A)continue;Buf L(W.L.begin()+A,W.L.begin()+B),R(W.R.begin()+A,W.R.begin()+B);for(Buf* X:{&L,&R}){int C=int(X->size()),O=C/5;for(int i=0;i<O;i++)(*X)[C-1-i]*=float(ease(double(i)/O));for(int i=0;i<24;i++)(*X)[i]*=float(i)/24;}double Top=std::max(peak(L),peak(R));scale(L,.89/Top);scale(R,.89/Top);save(Dir+"/"+P.File+"_"+std::to_string(n++)+".wav",L,R,uint32_t(W.Rate));Files++;Bytes+=L.size()*6.;}}}
    if(!Find)std::printf("%d layers cut, %.0f MB\n",Files,Bytes/1e6);return 0;
}

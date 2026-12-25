// foundry            makes every take, checks it, writes the WAV files, the game bank and Takes.h
// foundry only A,B   makes only the groups whose names start like that: WAV files and readings, no bank
// foundry mean A,B   the same, but prints one line of averages per group
// foundry sheets A,B pictures of the finished takes
#include "squeeze.h"
#include "bank.h"
#include "desk.h"
#include "draw.h"
#include "source.h"
#include <chrono>
#include <omp.h>
#include "../../host.h"

struct Take{int Group,Index;Final Out;Reading Z;std::vector<std::string> Faults;std::vector<int16_t> Pcm;};
static Bank Everything(){Bank B;guns(B);hands(B);hits(B);chain(B);vielle(B);choir(B);player(B);world(B);counter(B);mend(B);mail(B);loose(B);doors(B);engines(B);return B;}
static bool wanted(const std::string& Name,const std::string& List){if(List.empty())return true;size_t A=0;while(A<=List.size()){size_t E=List.find(',',A);if(E==std::string::npos)E=List.size();std::string W=List.substr(A,E-A);if(!W.empty()&&Name.compare(0,W.size(),W)==0)return true;A=E+1;}return false;}

static void trim(Ste& X){ // begin at the first sound, end when nothing is left
    double Top=X.peak(),In=Top*dB(-54),Out=Top*dB(-63);int A=0,B=X.n();auto Loud=[&](int i,double T){return std::fabs(X.L[i])>T||std::fabs(X.R[i])>T;};while(A<B&&!Loud(A,In))A++;while(B>A&&!Loud(B-1,Out))B--;
    A=std::max(0,A-N(.0006));B=std::min(X.n(),B+N(.004));X.L.assign(X.L.begin()+A,X.L.begin()+B);X.R.assign(X.R.begin()+A,X.R.begin()+B);
    int C=X.n(),I=std::min(C/4,N(.0004)),E=std::min(C/3,std::max(N(.006),C/14));for(int i=0;i<I;i++){float G=float(ease(double(i)/I));X.L[i]*=G;X.R[i]*=G;}for(int i=0;i<E;i++){float G=float(ease(double(i)/E));X.L[C-1-i]*=G;X.R[C-1-i]*=G;}}
static double brief(const Final& F){return loudness(F.L,F.R,2880);} // loudness of the strongest 60 ms: how hard a short sound hits
static int lands(const std::vector<int16_t>& P){ // the ms in which it hits hardest, so that the game can put exactly that on the moment one sees
    const int W=240,n=int(P.size()/2);std::vector<double> C(n+1,0);for(int i=0;i<n;i++)C[i+1]=C[i]+double(P[i*2])*P[i*2]+double(P[i*2+1])*P[i*2+1];double Top=0;int At=0;for(int i=0;i+W<=n;i+=24)if(C[i+W]-C[i]>Top){Top=C[i+W]-C[i];At=i;}return std::min(255,int((At+W*.25)/48));}
static void amplify(Final& F,double G){for(auto* C:{&F.L,&F.R})for(float& S:*C)S*=float(G);}
static double top(const Final& F){return std::max(peak(F.L),peak(F.R));}

static void make(const Group& G,Take& T){
    Rng C(tag(G.Name)+uint64_t(T.Index)*7919+1);Ste X=G.Make(C,T.Index);
    if(G.Loop){{double A=0,B=0;for(int i=0;i<X.n();i++){A+=X.L[i];B+=X.R[i];}A/=X.n();B/=X.n();for(int i=0;i<X.n();i++){X.L[i]-=float(A);X.R[i]-=float(B);}}narrow(X,.72,true);X.size(X.n()&~7);}
    else{X.eq({Bq::hp(24,.6)});narrow(X);trim(X);if(G.How==Level::Loud){X=settle(X,G.A,G.B);X.eq({Bq::hp(18,.6)});}}
    T.Out=down(X,G.Loop);double P=top(T.Out);if(P>0&&G.How==Level::Loud)amplify(T.Out,std::min(1/P,dB(G.A)/P));else if(P>0)amplify(T.Out,1/P);
    if(P>0&&G.How==Level::Loud){double Over=loudness(T.Out.L,T.Out.R)-G.B;if(Over>0)amplify(T.Out,dB(-Over));}
}
static void level(const std::vector<Group>& G,std::vector<Take>& All){ // short sounds of one group hit equally hard, inside the peaks they were given
    for(size_t g=0;g<G.size();g++){std::vector<Take*> Set;for(Take& T:All)if(T.Group==int(g))Set.push_back(&T);if(Set.empty())continue;
        if(G[g].How==Level::Peak){double Mean=0;for(Take* T:Set)Mean+=brief(T->Out)/Set.size();double Mid=(G[g].A+G[g].B)/2;for(Take* T:Set)amplify(T->Out,dB(clamp(Mid+(Mean-brief(T->Out)),G[g].A,G[g].B)));}
        if(G[g].How==Level::Bed)for(Take* T:Set)amplify(T->Out,dB(std::min(G[g].A-loudness(T->Out.L,T->Out.R),G[g].B)));}}
static void finish(const Group& G,Take& T){ // to 16 bits, with a grain of noise so that quiet tails do not turn to gravel
    Rng C(tag(G.Name)^uint64_t(T.Index+77));int F=int(T.Out.L.size());T.Pcm.resize(size_t(F)*2);for(int i=0;i<F;i++)for(int c=0;c<2;c++){float V=(c?T.Out.R:T.Out.L)[i]*32767.f;V+=float(C.u()-C.u());T.Pcm[2*size_t(i)+c]=int16_t(clamp(std::floor(V+.5),-32767,32767));}
    for(int i=0;i<F;i++){T.Out.L[i]=T.Pcm[2*size_t(i)]/32768.f;T.Out.R[i]=T.Pcm[2*size_t(i)+1]/32768.f;}T.Z=measure(T.Out.L,T.Out.R,G.Loop);
    auto Bad=[&](bool Wrong,const char* Why){if(Wrong)T.Faults.push_back(Why);};const Reading& Z=T.Z;
    Bad(!F||Z.Peak<-45||!std::isfinite(Z.Lufs),"silent");Bad(Z.Peak>-.2,"clipped");Bad(!G.Loop&&Z.Start>G.Late,"starts late");Bad(Z.Dc>.0008,"DC");Bad(Z.Corr<0,"ears opposed");Bad(Z.CorrMin<-.08,"ears opposed for a moment");
    if(G.Loop)Bad(Z.Seam>1.35,"seam");if(G.How==Level::Loud){Bad(Z.Peak>G.A+.35||(Z.Peak<G.A-.35&&Z.Lufs<G.B-.4),"peak off");Bad(Z.Lufs>G.B+.4||Z.Lufs<G.B-3.6,"loudness off");}if(G.How==Level::Peak)Bad(Z.Peak<G.A-.3||Z.Peak>G.B+.3,"peak off");if(G.How==Level::Bed)Bad(std::fabs(Z.Lufs-G.A)>1.2&&Z.Peak<G.B-.3,"loudness off");
    Bad(Z.Crest<1.5,"flat wave");for(int i=0;i<F;i++)if(!std::isfinite(T.Out.L[i])||!std::isfinite(T.Out.R[i])){Bad(true,"broken number");break;}}
static std::string words(const Reading& Z,bool Loop){char S[200];if(Loop)std::snprintf(S,200,"%.1f dB  %.1f LUFS  cen %.0f  seam %.2f  cor %.2f",Z.Peak,Z.Lufs,Z.Centroid,Z.Seam,Z.Corr);else std::snprintf(S,200,"%.1f dB %.1f LUFS cr %.0f at %.1f -20 %.0f -40 %.0f cen %.0f cor %.2f",Z.Peak,Z.Lufs,Z.Crest,Z.Attack,Z.Drop20,Z.Drop40,Z.Centroid,Z.Corr);return S;}
static bool swap(const std::string& Path){return host::replace((Path+".new").c_str(),Path.c_str());}

static void sheets(const std::vector<Group>& G,const std::string& List,double Zoom){
    std::vector<std::pair<std::string,std::vector<Tile2>>> S;
    for(auto& g:G)if(wanted(g.Name,List)){std::vector<Tile2> T;double Long=0;for(int i=0;i<g.Count;i++){Clip W;if(!readWav("Saved/Sound/wav/"+g.Name+"_"+std::to_string(i)+".wav",W))continue;Long=std::max(Long,W.L.size()/48000.);T.push_back({g.Name+" "+std::to_string(i),words(measure(W.L,W.R,g.Loop),g.Loop),W.L,W.R,0});}
        for(Tile2& t:T)t.Seconds=Zoom>0?std::min(Zoom,Long):Long;if(!T.empty())S.push_back({g.Name,T});}
    std::vector<Tile2> Page;std::string Name;int Part=0;auto Flush=[&]{if(!Page.empty())sheet("Saved/Sound/work/"+Name+(Part?"_"+std::to_string(Part+1):""),Page,3);Page.clear();};
    for(auto& s:S){if(Page.size()+s.second.size()>12)Flush();if(Page.empty()){Name=s.first;Part=0;}for(Tile2& t:s.second){if(Page.size()==12){Flush();Part++;}Page.push_back(std::move(t));}}Flush();
}
int main(int Args,char** Arg){
    host::polite();omp_set_num_threads(3);auto Begin=std::chrono::steady_clock::now();
    std::string Mode=Args>1?Arg[1]:"all",List=Args>2?Arg[2]:"";Bank B=Everything();auto& G=B.G;
    if(Mode=="sheets"){sheets(G,List,Args>3?atof(Arg[3]):0);return 0;}
    std::vector<Take> All;for(size_t g=0;g<G.size();g++)if(Mode=="all"||wanted(G[g].Name,List))for(int i=0;i<G[g].Count;i++)All.push_back({int(g),i});
    std::vector<double> Cost(All.size());
#pragma omp parallel
    {quiet();
#pragma omp for schedule(dynamic,1)
        for(int i=0;i<int(All.size());i++){auto T0=std::chrono::steady_clock::now();make(G[All[i].Group],All[i]);Cost[i]=std::chrono::duration<double>(std::chrono::steady_clock::now()-T0).count();}}
    level(G,All);
#pragma omp parallel
    {quiet();
#pragma omp for schedule(dynamic,4)
        for(int i=0;i<int(All.size());i++){finish(G[All[i].Group],All[i]);writeWav("Saved/Sound/wav/"+G[All[i].Group].Name+"_"+std::to_string(All[i].Index)+".wav",All[i].Pcm);}}
    for(size_t a=0;a<All.size();a++){ // no two takes of a group may be the same sound
        std::vector<float> Pa;for(size_t b=a+1;b<All.size()&&All[b].Group==All[a].Group;b++){if(Pa.empty())Pa=portrait(All[a].Out.L,All[a].Out.R);double Far=apart(Pa,portrait(All[b].Out.L,All[b].Out.R)),Same=alike(All[a].Out.L,All[b].Out.L);
            if(Far<1.1||Same>.96){char S[80];std::snprintf(S,80,"twin of %d (%.1f dB apart, %.2f alike)",All[b].Index,Far,Same);All[a].Faults.push_back(S);}}}
    int Faults=0;double Seconds=0;FILE* Report=std::fopen(Mode=="all"?"Saved/Sound/report.csv":"Saved/Sound/work/part.csv","wb");std::fprintf(Report,"take,seconds,peak_db,lufs_momentary,crest_db,attack_ms,decay20_ms,decay40_ms,centroid_hz,dc,start_ms,correlation,lowest_correlation,seam,o31,o63,o125,o250,o500,o1k,o2k,o4k,o8k,o16k,faults\n");
    for(size_t i=0;i<All.size();i++){Take& T=All[i];const Reading& Z=T.Z;const Group& g=G[T.Group];Seconds+=Z.Seconds;std::string Why;for(auto& F:T.Faults)Why+=(Why.empty()?"":"; ")+F;
        std::fprintf(Report,"%s_%d,%.3f,%.2f,%.2f,%.2f,%.2f,%.0f,%.0f,%.0f,%.6f,%.2f,%.3f,%.3f,%.3f",g.Name.c_str(),T.Index,Z.Seconds,Z.Peak,Z.Lufs,Z.Crest,Z.Attack,Z.Drop20,Z.Drop40,Z.Centroid,Z.Dc,Z.Start,Z.Corr,Z.CorrMin,Z.Seam);for(double O:Z.Oct)std::fprintf(Report,",%.1f",O);std::fprintf(Report,",%s\n",Why.c_str());
        if(Mode=="only"||!T.Faults.empty()){std::printf("%-14s %5.2fs pk%6.1f lufs%6.1f cr%5.1f at%6.2f d20%5.0f d40%5.0f cen%6.0f cor%5.2f/%5.2f",(g.Name+"_"+std::to_string(T.Index)).c_str(),Z.Seconds,Z.Peak,Z.Lufs,Z.Crest,Z.Attack,Z.Drop20,Z.Drop40,Z.Centroid,Z.Corr,Z.CorrMin);if(g.Loop)std::printf(" seam%5.2f",Z.Seam);std::printf(" |");auto E=octaves(T.Out.L,T.Out.R,0,2400),L=octaves(T.Out.L,T.Out.R,4800,int(T.Out.L.size()));for(double O:g.Loop?Z.Oct:E)std::printf("%4.0f",O);if(!g.Loop&&Z.Seconds>.2){std::printf(" |");for(double O:L)std::printf("%4.0f",O);}std::printf("  %.0fms%s%s\n",Cost[i]*1000,Why.empty()?"":"  FAULT ",Why.c_str());}
        Faults+=!T.Faults.empty();}
    std::fclose(Report);
    if(Mode=="mean")for(size_t g=0;g<G.size();g++){double K=0,V[8]={};std::array<double,10> E{},L{};for(Take& T:All)if(T.Group==int(g)){const Reading& Z=T.Z;K++;double R[8]={Z.Seconds,Z.Peak,Z.Lufs,Z.Crest,Z.Attack,Z.Drop20,Z.Drop40,Z.Centroid};for(int i=0;i<8;i++)V[i]+=R[i];auto X=octaves(T.Out.L,T.Out.R,0,2400),Y=octaves(T.Out.L,T.Out.R,4800,int(T.Out.L.size()));for(int i=0;i<10;i++){E[i]+=X[i];L[i]+=Y[i];}}
        if(K){std::printf("%-14s x%d %5.2fs pk%6.1f lufs%6.1f cr%5.1f at%6.2f d20%5.0f d40%5.0f cen%6.0f |",G[g].Name.c_str(),int(K),V[0]/K,V[1]/K,V[2]/K,V[3]/K,V[4]/K,V[5]/K,V[6]/K,V[7]/K);for(double O:E)std::printf("%4.0f",O/K);if(V[0]/K>.2){std::printf(" |");for(double O:L)std::printf("%4.0f",O/K);}std::printf("\n");}}
    if(Mode=="all"&&!Faults){
        std::string P="Saved/Sound/Foundry.dwpcm",Z="Content/FieldTakes/Foundry.dwr",H="Source/Dustwake/Takes.h"; // plain for the tools here, packed for the game
        FILE* F=std::fopen((P+".new").c_str(),"wb");uint32_t Head[3]={0x31594446,48000,uint32_t(All.size())};bool Ok=F&&std::fwrite(Head,4,3,F)==3;
        for(Take& T:All){uint32_t Fr=uint32_t(T.Pcm.size()/2);Ok=Ok&&std::fwrite(&Fr,4,1,F)==1&&std::fwrite(T.Pcm.data(),4,Fr,F)==Fr;}if(F)Ok=std::fclose(F)==0&&Ok;
        std::vector<std::vector<uint8_t>> Small(All.size());
#pragma omp parallel for schedule(dynamic,4)
        for(int i=0;i<int(All.size());i++)Small[i]=ricebank::pack(All[i].Pcm.data(),uint32_t(All[i].Pcm.size()/2));
        F=std::fopen((Z+".new").c_str(),"wb");Head[0]=0x31525744;Ok=Ok&&F&&std::fwrite(Head,4,3,F)==3;
        for(size_t i=0;i<All.size();i++){uint32_t W[2]={uint32_t(All[i].Pcm.size()/2),uint32_t(Small[i].size())};Ok=Ok&&std::fwrite(W,4,2,F)==2;}
        for(auto& S:Small)Ok=Ok&&std::fwrite(S.data(),1,S.size(),F)==S.size();if(F)Ok=std::fclose(F)==0&&Ok;
        F=std::fopen((H+".new").c_str(),"wb");Ok=Ok&&F;if(F){std::fprintf(F,"#pragma once\n// Where each group of takes lies in Content/FieldTakes/Foundry.dwr. Written by Art/Milestone1/Sound; build the bank again instead of editing this.\nnamespace Foundry {\nstruct FSet{int First,Count;};\n");int First=0;for(auto& g:G){std::fprintf(F,"constexpr FSet %s{%d,%d};%s\n",g.Name.c_str(),First,g.Count,g.Loop?" // loop":"");First+=g.Count;}std::fprintf(F,"constexpr int Total=%d;\n// The ms after its beginning in which a take hits hardest.\nconstexpr unsigned char Lands[Total]={",First);for(size_t i=0;i<All.size();i++)std::fprintf(F,"%s%d",i?(i%32?",":",\n    "):"\n    ",G[All[i].Group].Loop?0:lands(All[i].Pcm));std::fprintf(F,"};\n}\n");Ok=std::fclose(F)==0&&Ok;}
        if(!Ok||!swap(P)||!swap(Z)||!swap(H)){std::printf("could not write the bank\n");return 1;}}
    {std::vector<std::pair<double,std::string>> Slow;for(size_t g=0;g<G.size();g++){double S=0;for(size_t i=0;i<All.size();i++)if(All[i].Group==int(g))S+=Cost[i];Slow.push_back({S,G[g].Name});}std::sort(Slow.rbegin(),Slow.rend());std::printf("most work:");for(int i=0;i<8&&i<int(Slow.size())&&Slow[i].first>.2;i++)std::printf(" %s %.1f s",Slow[i].second.c_str(),Slow[i].first);std::printf("\n");}
    double Bytes=12;for(Take& T:All)Bytes+=4+T.Pcm.size()*2.;
    std::printf("%s: %d takes, %d groups, %.1f s of sound, %.1f MB, %d recorded layers, %d faults, %.1f s, %.0f MB of memory\n",Mode=="all"?(Faults?"NOT WRITTEN":"bank written"):"part",int(All.size()),int(G.size()),Seconds,Bytes/1e6,int(shelf::Used),Faults,std::chrono::duration<double>(std::chrono::steady_clock::now()-Begin).count(),host::memory()/1e6);
    return Faults?1:0;
}

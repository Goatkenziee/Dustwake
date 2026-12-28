// Bench: a very small test runner. Every TEST in this folder is one raid, or one rule of the game, played without a screen.
#include "stage.h"
#include <chrono>
#include <csignal>
#include <filesystem>
std::vector<Stage::Case>& Stage::All(){static std::vector<Case> L;return L;}
int main(int n,char** v){
    std::vector<std::string> Want;for(int i=1;i<n;i++){const std::string a=v[i];if(a=="-v")Bench::Set.Loud=5;else if(a=="-trap")Bench::Set.Trap=true;else if(a=="-only"&&i+1<n){Want.push_back("="+std::string(v[++i]));}else if(a=="-list"){for(auto& c:Stage::All())std::printf("%s\n",c.Name);return 0;}else Want.push_back(a);}
    int Good=0,Bad=0;std::sort(Stage::All().begin(),Stage::All().end(),[](auto& a,auto& b){return std::strcmp(a.Name,b.Name)<0;});
    for(auto& c:Stage::All()){
        if(!Want.empty()&&std::none_of(Want.begin(),Want.end(),[&](auto& w){return w[0]=='='?w.substr(1)==c.Name:std::string(c.Name).find(w)!=std::string::npos;}))continue;
        Stage::Fails.clear();Bench::Ensures=0;{const std::string n=c.Name;Bench::Set.Play=std::wstring(n.begin(),n.end());std::error_code e;std::filesystem::remove_all("Saved/Bench/play/"+n,e);}Bench::Missing.clear();const auto t0=std::chrono::steady_clock::now();std::string Threw;
        try{c.Run();}catch(const std::exception& e){Threw=e.what();}
        const double s=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
        if(!Threw.empty())Stage::Fails.push_back("stopped: "+Threw);if(Bench::Ensures)Stage::Fails.push_back("ensure failed "+std::to_string(Bench::Ensures)+" times");
        std::printf("%s %-44s %5.1f s%s%s\n",Stage::Fails.empty()?"ok  ":"FAIL",c.Name,s,Stage::Note.empty()?"":"   ",Stage::Note.c_str());for(auto& f:Stage::Fails)std::printf("       %s\n",f.c_str());
        Stage::Note.clear();(Stage::Fails.empty()?Good:Bad)++;std::fflush(stdout);}
    std::printf("%d passed, %d failed\n",Good,Bad);return Bad?1:0;}

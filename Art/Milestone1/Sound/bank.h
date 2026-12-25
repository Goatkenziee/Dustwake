// What the bank holds: one line per group, in the order the game will read them.
#pragma once
#include "sound.h"

enum class Level{Loud,Peak,Bed}; // pressed to a loudness under a ceiling, set by its peak, set by its loudness
struct Group{std::string Name;int Count;Level How;double A,B;bool Loop;std::function<Ste(Rng&,int)> Make;double Late=5;};
struct Bank{
    std::vector<Group> G;
    using Make=std::function<Ste(Rng&,int)>;
    void loud(std::string Name,int Count,double Peak,double Lufs,Make M){G.push_back({std::move(Name),Count,Level::Loud,Peak,Lufs,false,std::move(M)});}
    void set(std::string Name,int Count,double Low,double High,Make M){G.push_back({std::move(Name),Count,Level::Peak,Low,High,false,std::move(M)});}
    void bed(std::string Name,int Count,double Lufs,Make M){G.push_back({std::move(Name),Count,Level::Bed,Lufs,-3,false,std::move(M)});}
    void loop(std::string Name,int Count,double Lufs,Make M){G.push_back({std::move(Name),Count,Level::Bed,Lufs,-1.5,true,std::move(M)});}
};
void guns(Bank&);void chain(Bank&);void vielle(Bank&);void hands(Bank&);void hits(Bank&);void player(Bank&);void choir(Bank&);void world(Bank&);void counter(Bank&);void mend(Bank&);void mail(Bank&);void loose(Bank&);void doors(Bank&);void engines(Bank&);

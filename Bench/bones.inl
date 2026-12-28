// The skeleton the stand-in and our own preview body share: the joint names of a third person mannequin with proportions of our own.
// Component space in centimetres: x to the left hand, y ahead, z up, arms held a little away from the body.
#pragma once
#include <array>
#include <cmath>
#include <map>
#include <string>
#include <vector>
namespace Own{
struct P3{double x=0,y=0,z=0;};
inline P3 operator+(P3 a,P3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};} inline P3 operator-(P3 a,P3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};} inline P3 operator*(P3 a,double s){return {a.x*s,a.y*s,a.z*s};}
inline double dot(P3 a,P3 b){return a.x*b.x+a.y*b.y+a.z*b.z;} inline P3 cross(P3 a,P3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};} inline P3 unit(P3 a){const double l=std::sqrt(dot(a,a));return l>1e-9?a*(1/l):P3{1,0,0};}
struct Joint{std::string name;int up=-1;P3 p,x,y,z;};
inline const std::vector<Joint>& joints(){
    static const std::vector<Joint> All=[]{
        std::vector<Joint> o;std::map<std::string,int> id;
        auto add=[&](const std::string& n,const std::string& up,P3 p,P3 x,P3 y){Joint j;j.name=n;j.up=up.empty()?-1:id[up];j.p=p;j.x=unit(x);j.y=unit(y-j.x*dot(y,j.x));j.z=cross(j.x,j.y);id[n]=int(o.size());o.push_back(j);};
        const P3 Up{0,0,1},Ahead{0,1,0},Left{1,0,0};
        add("root","",{0,0,0},Left,Ahead);add("pelvis","root",{0,0,97},Up,Ahead);
        const struct{const char* n;double y,z;} Back[]={{"spine_01",1,101},{"spine_02",1.5,108},{"spine_03",1,116},{"spine_04",-1,125},{"spine_05",-3,138},{"neck_01",-3,152},{"neck_02",-1,158},{"head",1,164}};
        std::string was="pelvis";for(auto& b:Back){add(b.n,was,{0,b.y,b.z},Up,Ahead);was=b.n;}
        // One side is written down, the other is its mirror with every axis turned round, as on the mannequin.
        struct Half{std::string n,up;P3 p,x,y;};std::vector<Half> L;
        const P3 Sh{17,-4,147},El{36,-6,126},Wr{54,3,109};
        const P3 A1=unit(El-Sh),A2=unit(Wr-El),Out{.66,.11,.75};
        auto put=[&](const char* n,const char* up,P3 p,P3 x,P3 y){L.push_back({n,up,p,x,y});};
        put("clavicle","spine_05",{2,-2,146},{1,-.12,.05},Up);put("upperarm","clavicle",Sh,A1,Out);put("lowerarm","upperarm",El,A2,Out);put("hand","lowerarm",Wr,A2,Out);
        const P3 F=A2,D=unit(Out-F*dot(Out,F)),S=cross(D,F); // along the fingers, back of the hand, towards the thumb
        auto at=[&](double f,double s,double d){return Wr+F*f+S*s+D*d;};
        struct Ray{const char* n;double m[3],k[3];double seg[2];double curl[3];double fan;};
        const Ray Rays[]={{"index",{3,2.1,.3},{9.3,2.9,.5},{4.4,2.7},{10,17,10},.10},{"middle",{3,.6,.4},{9.7,.75,.7},{4.9,3.1},{12,19,11},.02},{"pinky",{2.7,-2.1,0},{8.3,-3.3,.05},{3.5,2.1},{15,21,12},-.15},{"ring",{2.9,-.9,.3},{9.1,-1.35,.5},{4.5,2.9},{14,20,12},-.06}};
        std::vector<std::array<std::string,3>> Keep;
        for(auto& r:Rays){const std::string n=r.n;const P3 m=at(r.m[0],r.m[1],r.m[2]),k=at(r.k[0],r.k[1],r.k[2]);L.push_back({n+"_metacarpal","hand",m,k-m,D});P3 p=k;double a=0;std::string up=n+"_metacarpal";
            for(int i=0;i<3;i++){a+=r.curl[i]*3.14159265/180;const P3 f=unit(F*std::cos(a)+S*r.fan*std::cos(a)-D*std::sin(a));const std::string me=n+"_0"+std::to_string(i+1);L.push_back({me,up,p,f,D*std::cos(a)+F*std::sin(a)});if(i<2)p=p+f*r.seg[i];up=me;}}
        {P3 p=at(2.5,2.5,-1.1);const P3 f1=unit(F*.70+S*.60-D*.38),f2=unit(F*.86+S*.36-D*.36),f3=unit(F*.93+S*.16-D*.33);const P3 y=unit(S*.55+D*.75);L.push_back({"thumb_01","hand",p,f1,y});p=p+f1*4.5;L.push_back({"thumb_02","thumb_01",p,f2,y});p=p+f2*3.4;L.push_back({"thumb_03","thumb_02",p,f3,y});}
        put("lowerarm_twist_02","lowerarm",El+(Wr-El)*.36,A2,Out);put("lowerarm_twist_01","lowerarm",El+(Wr-El)*.72,A2,Out);put("upperarm_twist_01","upperarm",Sh+(El-Sh)*.02,A1,Out);put("upperarm_twist_02","upperarm",Sh+(El-Sh)*.5,A1,Out);
        const P3 Hi{10,0,94},Kn{12,0,51},An{14,-3,9},To{14.6,11,2.2};const P3 T1=unit(Hi-Kn),T2=unit(Kn-An);
        std::vector<Half> G;auto leg=[&](const char* n,const char* up,P3 p,P3 x,P3 y){G.push_back({n,up,p,x,y});};
        leg("thigh","pelvis",Hi,T1*-1,Ahead);leg("calf","thigh",Kn,T2*-1,Ahead);leg("foot","calf",An,{0,0,-1},Ahead);leg("ball","foot",To,Ahead,Up);
        leg("calf_twist_02","calf",Kn+(An-Kn)*.36,T2*-1,Ahead);leg("calf_twist_01","calf",Kn+(An-Kn)*.72,T2*-1,Ahead);leg("thigh_twist_01","thigh",Hi+(Kn-Hi)*.33,T1*-1,Ahead);leg("thigh_twist_02","thigh",Hi+(Kn-Hi)*.66,T1*-1,Ahead);
        auto both=[&](const std::vector<Half>& H,bool Right){for(auto& h:H){auto side=[&](const std::string& s){return s.rfind("spine",0)==0||s=="pelvis"?s:s+(Right?"_r":"_l");};auto m=[&](P3 v){return Right?P3{-v.x,v.y,v.z}:v;};const double k=Right?-1:1;add(h.n+(Right?"_r":"_l"),side(h.up),m(h.p),m(h.x)*k,m(h.y)*k);}};
        both(L,false);both(L,true);both(G,false);both(G,true);
        add("ik_foot_root","root",{0,0,0},Left,Ahead);add("ik_foot_l","ik_foot_root",An,Left,Ahead);add("ik_foot_r","ik_foot_root",{-An.x,An.y,An.z},Left,Ahead);
        add("ik_hand_root","root",{0,0,0},Left,Ahead);add("ik_hand_gun","ik_hand_root",{-Wr.x,Wr.y,Wr.z},Left,Ahead);add("ik_hand_l","ik_hand_gun",Wr,Left,Ahead);add("ik_hand_r","ik_hand_gun",{-Wr.x,Wr.y,Wr.z},Left,Ahead);
        return o;}();
    return All;
}
}

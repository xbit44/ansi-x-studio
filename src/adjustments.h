#pragma once
#include "engine.h"
#include <algorithm>
#include <string_view>

namespace ax {
struct Adjustment {
    const char* name;
    int Options::* member;
    int low=-100, high=100, initial=0;
    int limit(int v) const {return std::clamp(v,low,high);}
    int step(int value,int count,bool fast=false) const {return limit(value+count*(fast?10:1));}
    template<class C> bool parse(std::basic_string_view<C> text,int& value) const {
        bool neg=!text.empty() && text.front()=='-';
        if(neg || (!text.empty() && text.front()=='+'))text.remove_prefix(1);
        if(text.empty() || text.size()>8)return false;
        int v=0;
        for(auto c:text) {
            if(c<'0'||c>'9')return false;
            v=v*10+int(c-'0');
        }
        v=neg?-v:v;
        if(limit(v)!=v)return false;
        value=v;
        return true;
    }
    static std::string format(int v){return (v>0?"+":"")+std::to_string(v);}
};
inline constexpr Adjustment adjustments[]={
    {"Brightness",&Options::brightness},{"Contrast",&Options::contrast},{"Saturation",&Options::saturation},
    {"Strength",&Options::strength,0,100,55},{"Edge guard",&Options::guard,0,100,65},
    {"Flat guard",&Options::flatness,0,100,50},{"Detail",&Options::detail},
    {"Gamma",&Options::gamma},{"Warmth",&Options::warmth},
    {"Shadows",&Options::shadows},{"Highlights",&Options::highlights}
};
inline constexpr int sliderCount=sizeof(adjustments)/sizeof(Adjustment);
inline const char* defaultName(bool rich,bool both){
    return rich&&!both?"ansi-x-256.ans":"ansi-x.ans";
}
}

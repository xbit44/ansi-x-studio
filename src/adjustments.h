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
// Keep the same guidance on the Windows and GTK inspectors.
inline const char* conversionHint(std::string_view title){
    if(title=="Format")return "Choose the output palette. Use Enhance to add new shades to a menu.";
    if(title=="Size")return "Set columns and rows. Auto keeps proportions. Try 80 x 24 to leave a prompt row.";
    if(title=="Framing")return "Fit keeps the picture. Fill trims edges. Manual crop lets you choose the area.";
    if(title=="Preset")return "Start with a picture style. Changing presets resets the conversion sliders.";
    if(title=="Blocks")return "Choose which block and shade characters can draw the picture.";
    if(title=="Use")return "Limit Custom blocks to horizontal, vertical or shaded characters.";
    if(title=="Backdrop")return "Fills transparent pixels and empty margins in the ANSI output. Try Black for a BBS.";
    if(title=="Font")return "Preview character proportions. The caller chooses the terminal font.";
    if(title=="Dithering")return "Mix nearby colors to smooth gradients. Choose None for clean, flat areas.";
    return "";
}
inline std::string sliderHint(int i){
    static constexpr const char* tips[]={
        "Lighten or darken the picture.",
        "Increase or soften the difference between light and dark.",
        "Reduce or boost color. Use -100 for grayscale.",
        "Set the amount of dithering. Zero disables it.",
        "Reduce dithering near edges to keep outlines crisp.",
        "Reduce speckling in areas of solid color.",
        "Raise to sharpen detail or lower to soften it.",
        "Raise to lighten midtones or lower to darken them.",
        "Shift colors toward blue or red.",
        "Lighten or darken the darker areas.",
        "Adjust the brighter areas of the picture."
    };
    static_assert(sizeof(tips)/sizeof(*tips)==sliderCount);
    return std::string(tips[i])+" Arrows 1, Shift 10. Double-click track to reset.";
}
}

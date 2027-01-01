#pragma once
#include "formats.h"
#include "../src/engine.h"
#include <fstream>
#include <set>
#include <stdexcept>

namespace ax {
inline void qualityChecks(const Image& src,const std::filesystem::path& dir,const std::string& stem){
    formatChecks(src,dir.parent_path()/"formats",stem);
    auto require=[](bool ok){if(!ok)throw std::runtime_error("Preview quality check failed");};
    std::filesystem::create_directories(dir);
    auto emit=[&](const std::string& suffix,const Options& o){
        auto frame=convert(src,o);
        require(frame.w==80&&frame.h==o.rows&&frame.rich==o.rich);
        for(auto cell:frame.cells){
            if(!o.rich)require(cell.bg<8&&cell.fg<16);
            if(o.style==FullBlock)require(cell.ch==32||cell.ch==219);
            if(o.style==HalfBlock)require(cell.ch==32||cell.ch==219||cell.ch==220||cell.ch==223);
            if(o.style==SolidEdge)require(cell.ch<176||cell.ch>178);
        }
        auto bytes=encode(frame);
        auto path=dir/(stem+"_"+suffix+"_"+std::to_string(o.rows)+(o.rich==True24?"_24bit.ans":o.rich?"_256.ans":"_16.ans"));
        std::ofstream file(path,std::ios::binary);
        file<<bytes;file.close();require(file.good());
    };
    Options o;
    for(int color:{0,1,True24}){
        o.rich=color;
        for(int height:{24,25}){
            o.rows=height;
            for(int p=0;p<8;++p){
                applyPreset(o,p);
                if(p==Cartoon||p==Logo)require(o.style==SolidEdge);
                emit("preset"+std::to_string(p),o);
            }
        }
        applyPreset(o,Auto);
        for(int i=0;i<7;++i){
            o.style=i;
            emit("style"+std::to_string(i),o);
        }
        for(int i=0;i<5;++i){
            o.custom=i;
            emit("custom"+std::to_string(i),o);
        }
        applyPreset(o,Auto);
        for(int i=0;i<8;++i){
            o.pattern=i;
            emit("dither"+std::to_string(i),o);
        }
        applyPreset(o,SmallScreen);
        o.gamma=-8;o.warmth=14;o.highlights=9;
        auto ref=encode(convert(src,o));
        for(int font=0;font<5;++font){
            o.font=font;
            auto frame=convert(src,o);
            require(frame.bitmap.w==80*fontWidths[font]&&frame.bitmap.h==25*fontHeights[font]);
            require(encode(frame)==ref);
        }
        o.font=0;
        for(bool colors:{false,true}){
            auto frame=convert(src,o);
            comparison(frame,src,o,colors);
            require(frame.bitmap.w==(colors?1944:1292)&&frame.bitmap.h==400&&encode(frame)==ref);
        }
    }
}
}

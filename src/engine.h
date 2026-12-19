#pragma once
#include <cstdint>
#include <vector>
#include <string>
#include <atomic>
#include <memory>
#include <filesystem>

namespace ax {
using Pixel=uint32_t; // 0xAARRGGBB, straight alpha on input
struct Image {
    int w=0,h=0;
    std::vector<Pixel> pixels;
    int frames=1;
};
using Source=std::shared_ptr<const Image>;
Source openImage(const std::filesystem::path& path,int frame=0);
Source clipboardImage(void* owner);
struct Box {int x=0,y=0,w=0,h=0;};
enum Fit {Contain,Cover,Stretch,Manual};
struct Options {
    int columns=80, rows=0;
    Fit fit=Contain;
    Box crop{};
    bool rich=false,solid=false;
    int brightness=0,contrast=0,saturation=0;
    Pixel paper=0;
};
struct Geometry { int w,h; double x,y,sx,sy; Box area; };
struct Cell {uint8_t ch,fg,bg;};
struct Frame {
    int w=0,h=0;
    bool rich=false;
    std::vector<Cell> cells;
    Image bitmap;
};
Pixel palette(int index,bool rich);
Geometry geometry(const Image&,const Options&);
Frame convert(const Image&,const Options&,const std::atomic<unsigned>* ticket=nullptr,unsigned id=0,
              std::atomic<int>* progress=nullptr,bool draft=false);
std::string encode(const Frame&);
void saveAnsi(const std::filesystem::path&,const std::string&,bool replace);
}

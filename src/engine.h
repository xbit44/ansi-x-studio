#pragma once
#include <cstdint>
#include <vector>
#include <string>
#include <atomic>
#include <memory>
#include <filesystem>

namespace ax {
using Pixel=uint32_t; // 0xAARRGGBB, straight alpha on input
// Keep palette indices distinct from direct RGB, including RGB black.
inline constexpr int True24=2, rgbTag=0x1000000;
inline constexpr int direct(int r,int g,int b){return rgbTag|(r<<16)|(g<<8)|b;}
inline constexpr int colorsFor(int mode,int classic=16){return mode==True24?rgbTag:mode?256:classic;}
inline constexpr const char* formatName(int mode){return mode==True24?"24-Bit":mode?"ANSI-256":"ANSI-16";}
inline std::string hexColor(Pixel value){
    std::string out="#000000";
    for(int i=6;i>0;--i,value>>=4)out[i]="0123456789ABCDEF"[value&15];
    return out;
}
inline int parseHex(std::string str){
    if(!str.empty()&&str.front()=='#')str.erase(0,1);
    if(str.size()!=6||str.find_first_not_of("0123456789abcdefABCDEF")!=std::string::npos)
        return -1;
    return rgbTag|std::stoi(str,nullptr,16);
}
struct ArtworkGrid;
struct Image {
    std::shared_ptr<const ArtworkGrid> original;
    int w=0,h=0;
    std::vector<Pixel> pixels;
    int frames=1;
    bool risky=false,ignoredControls=false;
};
using Source=std::shared_ptr<const Image>;
Source openImage(const std::filesystem::path& path,int frame=0);
Source clipboardImage(void* owner);
struct Box {int x=0,y=0,w=0,h=0;};
enum Fit {Contain,Cover,Stretch,Manual};
enum Style {Adaptive,SolidEdge,SoftShade,RetroBlend,HalfBlock,FullBlock,CustomBlock};
enum Preset {Auto,Photograph,Logo,Cartoon,PixelArt,ClassicAnsi,HighDetail,SmallScreen};
enum Pattern {Automatic,Disabled,Ordered2,Ordered4,Ordered8,Floyd,Atkinson,Sierra};
inline constexpr const char* styleNames[]={"Adaptive","Solid Edge","Soft Shade","Retro Blend","Half Block","Full Block","Custom"};
inline constexpr const char* presetNames[]={"Auto","Photograph","Logo","Cartoon","Pixel Art","Classic ANSI","High Detail","Small Screen"};
inline constexpr const char* patternNames[]={"Auto","None","Ordered 2x2","Ordered 4x4","Ordered 8x8","Floyd-Steinberg","Atkinson","Sierra Lite"};
inline constexpr const char* fontNames[]={"VGA 8x16","Wide 9x16","EGA 8x14","Compact 8x8","Mini 6x10"};
inline constexpr const char* customNames[]={"Horizontal + shade","Vertical + shade","Horizontal only","Vertical only","Shades only"};
inline constexpr int fontWidths[]={8,9,8,8,6},fontHeights[]={16,16,14,8,10};
struct Layers;
struct Effects;
struct Library5;
struct Options {
    std::shared_ptr<const Effects> effects;
    std::shared_ptr<const Library5> variations;
    std::shared_ptr<const Layers> layers;
    bool visible=true;
    int swatches=0;
    std::vector<int> favorites;
    int columns=80, rows=0;
    Fit fit=Contain;
    Box crop{};
    int rich=0;bool ice=false;
    int preset=Auto,style=Adaptive,pattern=Automatic,font=0,custom=0;
    int strength=55,guard=65,flatness=50;
    int detail=0,gamma=0,warmth=0,shadows=0,highlights=0;
    int brightness=0,contrast=0,saturation=0;
    Pixel paper=0;
};
void applyPreset(Options&,int preset);
struct Frame;
void comparison(Frame&,const Image&,const Options&,bool colors,bool draft=false,
                const std::atomic<unsigned>* ticket=nullptr,unsigned id=0);
struct Geometry { int w,h; double x,y,sx,sy; Box area; };
struct Cell {uint8_t ch;int fg,bg;bool blink=false;};
struct ArtworkGrid {
    int w=0,h=0;
    int rich=0;bool ice=false;
    std::vector<Cell> cells;
};
struct Frame {
    int w=0,h=0;
    int rich=0;
    std::vector<Cell> cells;
    Image bitmap,hidden;
    int used=0,alternateUsed=0,counts[3]={};
    const Image& display(bool off) const {return off&&hidden.w?hidden:bitmap;}
};
bool glyph(int ch,int x,int y);
Pixel palette(int index,bool rich);
Geometry geometry(const Image&,const Options&);
Frame convert(const Image&,const Options&,const std::atomic<unsigned>* ticket=nullptr,unsigned id=0,
              std::atomic<int>* progress=nullptr,bool draft=false);
enum Output {CurrentANSI,IceANSI,PlainASCII,RawBIN,PicturePNG,SpitfireCLR};
inline constexpr const char* outputTitles[]={"ANSI (current colors)","iCE (bright backgrounds)","ASCII text","BIN (character + attribute)","PNG image","Spitfire ANSI (.clr)"};
inline constexpr const char* profileTitles[]={"BBS Display","Art Pack","Custom"};
inline constexpr const char* extensions[]={".ans",".ans",".asc",".bin",".png",".clr"};
inline constexpr const char* exportLabels[]={"Export ANSI","Export iCE","Export ASCII","Export BIN","Export PNG","Export CLR"};
inline constexpr char mixedHint[]="Use SyncTERM t codes for RGB and classic ANSI for 16-color cells. Applies to 24-Bit exports, including Export All and Batch.";
struct Delivery {
    bool mixed=false; // Local output preference, never loaded from project data.
    int format=CurrentANSI,profile=0;
    bool optimize=true,sauce=false,clear=false,home=false,ask=false;
    std::string title,author,group,suffix="-256";
    void preset(int n){
        profile=n;
        if(n<2){optimize=true;sauce=n==1;clear=home=false;}
    }
    void validate() const;
};
inline constexpr int blinkPhaseMs=266;
enum Attributes {Detect,ClassicBlink,BrightPaper};
inline constexpr const char* attributeNames[]={"Auto","Classic ANSI (blink)","iCE (bright backgrounds)"};
struct Artwork {
    int attributes=Detect;
    std::string data,title,author,group;
    int width=80,height=0;
    bool bin=false,ice=false,sauce=false;
};
bool artworkPath(const std::filesystem::path&);
Artwork readArtwork(const std::filesystem::path&);
Image importGrid(const Artwork&,int width);
void useGrid(Options&,const Image&);
struct Playback52 {
    Frame frame;
    std::vector<size_t> ends;
    size_t bytes=0,fileBytes=0;
};
Playback52 playback52(const Image&,Options,Delivery);
void paintTerminal52(Frame&,int font);
std::string capture52(const Frame&);
std::string encode(const Frame&,bool mixed=false);
std::string deliver(const Image&, Options, const Delivery&);
std::filesystem::path pairedPath(const std::filesystem::path&,const Delivery&);
void validateTarget(const std::filesystem::path&,const std::filesystem::path&,int,
                    const std::filesystem::path& first={});
void saveAnsi(const std::filesystem::path&,const std::string&,bool replace);
}

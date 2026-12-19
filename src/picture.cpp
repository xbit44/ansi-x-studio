#include "engine.h"
#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <webp/decode.h>
#include <fstream>
#include <stdexcept>
#include <algorithm>
using Microsoft::WRL::ComPtr;
using namespace std;
namespace ax {
namespace {
void require(bool ok,const char* reason="Image could not be decoded. Check the format or try another file."){
    if(!ok)throw runtime_error(reason);
}
using Buffer=vector<unsigned char>;
shared_ptr<Image> allocate(unsigned w,unsigned h){
    require(w>0&&h>0&&w<=65535&&h<=65535&&uint64_t(w)*h<=48000000,"Please use an image of up to 48 megapixels.");
    auto p=make_shared<Image>();p->w=w;p->h=h;p->pixels.resize(w*h);return p;
}
unsigned word(const unsigned char* p){return p[0]+256u*p[1];}
Buffer readFile(const filesystem::path& path){
    ifstream f(path,ios::binary|ios::ate);auto length=f.tellg();
    require(length>0&&length<=192*1024*1024,"Cannot open file or file exceeds 192 MiB.");
    Buffer data(static_cast<size_t>(length)); f.seekg(0);
    require(bool(f.read((char*)data.data(),streamsize(data.size()))));return data;
}
Source pcx(const Buffer& b){
    require(b.size()>128&&b[0]==10&&b[2]==1&&b[3]==8,"Use 8-bit indexed or 24-bit PCX.");
    auto p=allocate(word(&b[8])-word(&b[4])+1,word(&b[10])-word(&b[6])+1);
    unsigned planes=b[65],stride=word(&b[66]),n=stride*planes;
    require((planes==3||(planes==1&&b.size()>897&&b[b.size()-769]==12))&&stride>=unsigned(p->w));
    Buffer line(n);size_t i=128;
    for(int y=0;y<p->h;y++){
        for(unsigned j=0;j<n;){
            require(i<b.size());auto ch=b[i++];unsigned count=1;
            if(ch>=192){count=ch&63;require(count&&i<b.size()&&j+count<=n);ch=b[i++];}
            fill_n(line.begin()+j,count,ch);j+=count;
        }
        for(int x=0;x<p->w;x++){
            auto c=planes==1?b.data()+b.size()-768+3*line[x]:line.data()+x;
            unsigned k=planes==1?1:stride;
            p->pixels[y*p->w+x]=0xff000000u|(c[0]<<16)|(c[k]<<8)|c[k*2];
        }
    }return p;
}
Source tga(const Buffer& b){
    require(b.size()>=18&&b[1]==0&&(b[2]==2||b[2]==10)&&(b[16]==24||b[16]==32),"Use 24-bit or 32-bit truecolor TGA.");
    auto p=allocate(word(&b[12]),word(&b[14]));
    size_t i=18+b[0],n=0;
    int bytes=b[16]/8;
    while(n<p->pixels.size()){
        require(i<b.size());int token=b[2]==10?b[i++]:0;
        Pixel value=0;
        for(int j=0;j<=(token&127);j++){
            if(j==0||token<128){
                require(i+bytes<=b.size());
                value=b[i]|(b[i+1]<<8)|(b[i+2]<<16)|((bytes==4&& (b[17]&15)?Pixel(b[i+3]):255u)<<24);i+=bytes;
            }
            require(n<p->pixels.size());int x=int(n%p->w),y=int(n/p->w);
            if(b[17]&16)x=p->w-1-x;if(!(b[17]&32))y=p->h-1-y;
            p->pixels[y*p->w+x]=value;n++;
        }
    }return p;
}
ComPtr<IWICImagingFactory> factory(){
    ComPtr<IWICImagingFactory> f;
    require(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&f))));
    return f;
}
shared_ptr<Image> getPixels(IWICImagingFactory* f,IWICBitmapSource* src){
    UINT w,h;require(SUCCEEDED(src->GetSize(&w,&h)));auto out=allocate(w,h);
    ComPtr<IWICFormatConverter> c;require(SUCCEEDED(f->CreateFormatConverter(&c)));
    require(SUCCEEDED(c->Initialize(src,GUID_WICPixelFormat32bppBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom)));
    require(SUCCEEDED(c->CopyPixels(nullptr,w*4,w*h*4,(BYTE*)out->pixels.data())));
    return out;
}
}
Source openImage(const filesystem::path& path,int frame){
    auto ext=path.extension().wstring();for(auto& c:ext)c=wchar_t(towlower(c));
    if(ext==L".pcx")return pcx(readFile(path));
    if(ext==L".tga")return tga(readFile(path));
    if(ext==L".webp"){
        Buffer b=readFile(path);int w,h;
        require(WebPGetInfo(b.data(),b.size(),&w,&h)!=0);
        auto p=allocate(w,h);
        require(WebPDecodeBGRAInto(b.data(),b.size(),(BYTE*)p->pixels.data(),4*w*h,4*w)!=nullptr);
        return p;
    }
    auto f=factory();ComPtr<IWICBitmapDecoder> decoder;
    require(SUCCEEDED(f->CreateDecoderFromFilename(path.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder)));
    UINT count=0;require(SUCCEEDED(decoder->GetFrameCount(&count))&&unsigned(frame)<count);
    ComPtr<IWICBitmapFrameDecode> first;require(SUCCEEDED(decoder->GetFrame(frame,&first)));
    auto p=getPixels(f.Get(),first.Get());p->frames=count;return p;
}
Source clipboardImage(void* owner){
    require(OpenClipboard((HWND)owner)!=0,"Clipboard busy. Try again.");
    struct Close{~Close(){CloseClipboard();}} close;
    auto bitmap=(HBITMAP)GetClipboardData(CF_BITMAP);require(bitmap!=nullptr,"Copy a bitmap image, then paste it here.");
    auto f=factory();ComPtr<IWICBitmap> src;
    require(SUCCEEDED(f->CreateBitmapFromHBITMAP(bitmap,nullptr,WICBitmapIgnoreAlpha,&src)));
    return getPixels(f.Get(),src.Get());
}
void saveAnsi(const filesystem::path& path,const string& bytes,bool replace){
    auto tmp=path.wstring()+L"."+to_wstring(GetCurrentProcessId())+L".tmp";
    HANDLE h=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    require(h!=INVALID_HANDLE_VALUE,"Cannot create a file in this directory.");
    DWORD written=0;
    bool ok=WriteFile(h,bytes.data(),DWORD(bytes.size()),&written,nullptr)&&written==bytes.size();
    ok=CloseHandle(h)&&ok;
    if(!ok||!MoveFileExW(tmp.c_str(),path.c_str(),replace?MOVEFILE_REPLACE_EXISTING:0)){
        DeleteFileW(tmp.c_str());throw runtime_error("Export failed. Check the destination and write permissions.");
    }
}
}

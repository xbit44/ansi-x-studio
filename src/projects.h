#pragma once
#include "effects.h"
#include "adjustments.h"
#include <fstream>
#include <cstring>
#include <sstream>
#include <iomanip>
#include <set>
#include <chrono>
#include <thread>
#include <mutex>
#include <cmath>
namespace ax {
namespace fs=std::filesystem;
inline std::string ext4(const fs::path& f){
    auto s=f.extension().u8string();
    for(char& c:s)if(c>='A'&&c<='Z')c+=32;
    return s;
}
inline void require4(bool ok){
    if(!ok)throw std::runtime_error("Invalid or incomplete Studio data. Check the file and version.");
}
inline std::string read4(const fs::path& file,size_t cap=256u<<20){
    std::ifstream in(file,std::ios::binary|std::ios::ate);
    auto n=in.tellg();
    if(n<0||uint64_t(n)>cap)throw std::runtime_error("Cannot read the selected file or it exceeds the size limit.");
    std::string data(size_t(n),'\0');in.seekg(0);
    require4(bool(in.read(data.data(),n)));return data;
}
struct Stream4 {
    std::string data;
    size_t pos=0;
    bool reading=false,fullColor=false;
    Stream4()=default;
    explicit Stream4(std::string d):data(std::move(d)),reading(true){}
    void raw(void* p,size_t n){
        if(!n)return;
        if(reading){require4(n<=data.size()-pos);std::memcpy(p,data.data()+pos,n);pos+=n;}
        else {require4(n<=(256u<<20)-data.size());data.append(static_cast<const char*>(p),n);}
    }
    template<class T> void num(T& n,int lo,int hi){
        int32_t v=int32_t(n);raw(&v,4);require4(v>=lo&&v<=hi);n=T(v);
    }
    int count(size_t n,int limit){int v=int(n);num(v,0,limit);return v;}
    void flag(bool& f){num(f,0,1);}
    void str(std::string& s,int limit=4096){
        int n=count(s.size(),limit);if(reading)s.resize(n);
        raw(s.data(),n);require4(s.find('\0')==s.npos);
    }
    void magic(std::string expected){
        auto val=expected;raw(val.data(),val.size());require4(val==expected);
    }
    void end(){require4(!reading||pos==data.size());}
    void format(int& mode){num(mode,0,fullColor?True24:1);}
    void color(int& value){
        if(fullColor){
            num(value,0,2*rgbTag-1);
            require4(value<256||value>=rgbTag);
        }else{
            uint8_t index=uint8_t(value);raw(&index,1);value=index;
        }
    }
    void cell(Cell& c){
        raw(&c.ch,1);color(c.fg);color(c.bg);flag(c.blink);
    }
    void options(Options& o,bool project){
        num(o.columns,1,320);num(o.rows,0,1000);
        if(project){
            num(o.fit,0,3);flag(o.visible);
            for(int* v:{&o.crop.x,&o.crop.y,&o.crop.w,&o.crop.h})num(*v,0,48000000);
        }
        format(o.rich);flag(o.ice);num(o.preset,0,7);num(o.style,0,6);num(o.pattern,0,7);
        num(o.font,0,4);num(o.custom,0,4);num(o.paper,0,0xffffff);
        for(auto& a:adjustments)num(o.*a.member,a.low,a.high);
        num(o.swatches,0,5);
        int n=count(o.favorites.size(),256);if(reading)o.favorites.resize(n);
        for(auto& v:o.favorites)color(v);
    }
    void delivery(Delivery& d){
        num(d.format,0,5);num(d.profile,0,2);
        for(auto ptr:{&d.optimize,&d.sauce,&d.clear,&d.home,&d.ask})flag(*ptr);
        str(d.title,35);str(d.author,20);str(d.group,20);str(d.suffix,32);d.validate();
    }
    void layers(Options& o){
        int n=count(o.layers?o.layers->grids.size():0,1024);
        if(!reading){
            if(o.layers)for(auto& g:o.layers->grids){
                for(auto k:g.first)num(k,0,48000000);
                count(g.second->size(),100000);
                for(auto& entry:*g.second){
                    int i=entry.first;Patch p=entry.second;
                    num(i,0,99999);num(p.mask,1,15);cell(p.cell);
                }
            }
        }else{
            auto all=std::make_shared<Layers>();int total=0;
            for(int j=0;j<n;j++){
                GridKey key{};for(auto& k:key)num(k,0,48000000);
                require4(key[0]>=1&&key[0]<=320&&key[1]>=1&&key[1]<=1000&&key[0]*key[1]<=100000);
                int len=count(0,key[0]*key[1]);total+=len;require4(total<=1000000);
                auto cells=std::make_shared<Layer>();
                for(int z=0;z<len;z++){
                    int i=0;Patch p;num(i,0,key[0]*key[1]-1);num(p.mask,1,15);cell(p.cell);
                    require4(cells->emplace(i,p).second);
                }
                require4(all->grids.emplace(key,cells).second);
            }
            if(n)o.layers=all;
        }
    }
};
inline void box5(Stream4& s,Box& b){
    s.num(b.x,0,320);s.num(b.y,0,1000);s.num(b.w,0,320);s.num(b.h,0,1000);
}
inline void effects5(Stream4& s,Options& o,bool preset=false){
    bool yes=bool(o.effects);s.flag(yes);if(!yes){if(s.reading)o.effects.reset();return;}
    auto p=std::make_shared<Effects>();if(!s.reading)*p=*o.effects;
    auto& e=*p;
    s.flag(e.text);s.flag(e.black);s.flag(e.blink);s.num(e.profile,0,4);s.num(e.optimization,0,2);
    s.num(e.target,0,100000000);s.num(e.baud,1,10000000);s.str(e.tokens,512);
    int n=s.count(e.stack.size(),64);e.stack.resize(n);
    for(auto& a:e.stack){
        if(preset)a.area={};
        box5(s,a.area);
        s.flag(a.linked);s.flag(a.on);s.flag(a.combine);
        if(!s.fullColor&&s.reading)a.grade[2]=Grade{};
        for(int m=0;m<(s.fullColor?3:2);++m){
            auto& g=a.grade[m];
            s.num(g.look,0,8);
            for(int j=0;j<21;j++)s.num(g.k[j],j>0&&j<12?-100:0,j==13?7:j>=18?255:100);
            s.num(g.px,0,100);s.num(g.py,0,100);s.flag(g.shade);s.flag(g.light);s.flag(g.directional);
        }
    }
    if(!s.fullColor&&s.reading)for(auto& a:e.stack)a.grade[2]=a.grade[1];
    if(preset)e.guards.clear();
    n=s.count(e.guards.size(),512);e.guards.resize(n);
    for(auto& a:e.guards){box5(s,a.area);s.num(a.mask,1,3);s.flag(a.protect);}
    n=s.count(e.maps.size(),256);e.maps.resize(n);
    for(auto& a:e.maps){
        if(preset)a.area={};
        box5(s,a.area);s.num(a.parts,1,3);if(s.fullColor){s.color(a.from);s.color(a.to);}else{s.num(a.from,0,255);s.num(a.to,0,255);}
        s.num(a.tolerance,0,100);s.flag(a.swap);
    }
    if(s.reading)o.effects=p;
}
inline void books51(Stream4& s,Options& o){
    int count=s.count(o.layers?o.layers->books.size():0,1024);
    if(!count)return;
    require4(bool(o.layers));
    auto all=std::make_shared<Layers>(*o.layers);
    auto it=all->books.begin();
    int total=0;
    for(int j=0;j<count;j++){
        GridKey key{};Book b;
        if(!s.reading){key=it->first;b=it->second;++it;}
        for(auto& k:key)s.num(k,0,48000000);
        require4(all->grids.count(key)&&(!s.reading||!all->books.count(key)));
        int len=key[0]*key[1];
        bool base=bool(b.base);s.flag(base);
        if(base){
            auto g=std::make_shared<ArtworkGrid>();g->w=key[0];g->h=key[1];
            if(!s.reading)*g=*b.base;
            s.format(g->rich);s.flag(g->ice);g->cells.resize(len);
            for(auto& c:g->cells)s.cell(c);
            b.base=g;
        }
        int n=s.count(b.sheets.size(),32);require4(n>0);
        s.num(b.index,0,n-1);b.sheets.resize(n);
        for(int z=0;z<n;z++){
            auto& sh=b.sheets[z];s.str(sh.name,64);s.flag(sh.shown);s.flag(sh.locked);s.num(sh.effect,0,7);
            if(z==b.index){sh.marks=all->grids.at(key);continue;}
            int size=s.count(sh.marks->size(),len);total+=size;require4(total<=1000000);
            auto marks=std::make_shared<Layer>();auto entry=sh.marks->begin();
            for(int k=0;k<size;k++){
                int i=0;Patch p;
                if(!s.reading){i=entry->first;p=entry->second;++entry;}
                s.num(i,0,len-1);s.num(p.mask,1,15);s.cell(p.cell);
                if(s.reading)require4(marks->emplace(i,p).second);
            }
            if(s.reading)sh.marks=marks;
        }
        if(s.reading)all->books.emplace(key,std::move(b));
    }
    if(s.reading)o.layers=all;
}
inline void collection5(Stream4& s,Options& o,bool modern=true){
    if(modern)books51(s,o);
    effects5(s,o);
    int n=s.count(o.variations?o.variations->items.size():0,32);
    if(!n)return;
    auto lib=std::make_shared<Library5>();
    if(!s.reading)*lib=*o.variations;
    lib->items.resize(n);
    for(auto& v:lib->items){
        s.str(v.name,64);s.flag(v.favorite);s.options(v.options,true);s.layers(v.options);if(modern)books51(s,v.options);effects5(s,v.options);
    }
    if(s.reading)o.variations=lib;
}
struct Page4 {
    bool legacy=false,previous5=false,previous52=false,risky=false;
    fs::path enhancedCopy;
    Source image;
    fs::path path,project,recovery;
    Options opts;
    Delivery output;
    std::vector<Options> past,future;
    Painter paint;
    bool edit=false,linked=false,grid=false,smooth=false,advanced=false;
    double zoom=0,x=0,y=0,split=.5;
    int mode=0,page=0;
    bool cropMode=false;
    Box pendingCrop{};
    Options before;
    std::string saved;
    std::shared_ptr<const Layers> savedLayers;
    std::shared_ptr<const Effects> savedEffects;
    std::shared_ptr<const Library5> savedVariations;
    std::string signature()const{
        Stream4 s;s.fullColor=true;auto o=opts;auto d=output;
        s.options(o,true);s.delivery(d);return s.data;
    }
    // An embedded recovery copy only has a display name, never a save destination.
    bool hasSaveTarget(bool asProject)const{return (asProject?project:path).is_absolute();}
    void clean(){saved=signature();savedLayers=opts.layers;savedEffects=opts.effects;savedVariations=opts.variations;}
    bool changed()const{return savedEffects!=opts.effects||savedVariations!=opts.variations||savedLayers!=opts.layers||saved!=signature();}
    std::string name()const{
        return (changed()?"* ":"")+(!project.empty()?project.filename().u8string():path.empty()?"Clipboard":path.filename().u8string());
    }
};
inline std::string presetBytes(Options o){
    Stream4 s;s.fullColor=true;s.magic("AXPRESET3");s.options(o,false);effects5(s,o,true);return std::move(s.data);
}
inline Options fromPreset(const std::string& bytes,Options o){
    Stream4 s(bytes);bool old=s.data.substr(0,9)=="AXPRESET1";
    s.fullColor=s.data.substr(0,9)=="AXPRESET3";s.magic(old?"AXPRESET1":s.fullColor?"AXPRESET3":"AXPRESET2");s.options(o,false);if(!old)effects5(s,o,true);s.end();return o;
}
inline void pageFields(Stream4& s,Page4& d){
    d.legacy=s.reading&&s.data.substr(0,8)=="AXP4.01\n";
    d.previous5=s.reading&&s.data.substr(0,8)=="AXP5.01\n";
    d.previous52=s.reading&&s.data.substr(0,8)=="AXP5.10\n";
    s.fullColor=!d.legacy&&!d.previous5&&!d.previous52;
    if(s.reading&&s.fullColor&&s.data.substr(0,8)!="AXP6.00\n")
        throw std::runtime_error("Unknown project version. Try a newer ANSI-X Studio or check the file.");
    s.magic(d.legacy?"AXP4.01\n":d.previous5?"AXP5.01\n":d.previous52?"AXP5.10\n":"AXP6.00\n");s.flag(d.linked);s.options(d.opts,true);s.delivery(d.output);
    s.layers(d.opts);if(!d.legacy){collection5(s,d.opts,!d.previous5);s.flag(d.risky);}s.flag(d.edit);s.flag(d.grid);s.flag(d.smooth);s.flag(d.advanced);
    s.num(d.mode,0,4);s.num(d.page,0,65535);
    for(double* v:{&d.zoom,&d.x,&d.y,&d.split}){
        s.raw(v,sizeof(double));require4(std::isfinite(*v)&&std::abs(*v)<=100000000);
    }
    require4(d.zoom>=0&&d.zoom<=128&&d.split>=0&&d.split<=1);
    auto name=(d.linked?d.path:d.path.filename()).u8string();s.str(name,32768);
    if(s.reading)d.path=d.linked?fs::u8path(name):fs::u8path(name).filename();
}
inline std::string projectBytes(Page4 d){
    require4(bool(d.image));
    Stream4 s;pageFields(s,d);
    auto& im=*d.image;
    int w=im.w,h=im.h;bool grid=bool(im.original);
    s.num(w,1,48000000);s.num(h,1,48000000);s.flag(grid);
    if(grid){
        int rich=im.original->rich;bool ice=im.original->ice;
        s.format(rich);s.flag(ice);
        if(!d.linked)for(auto c:im.original->cells)s.cell(c);
    }
    // Store the full-resolution decoded source, including alpha, independently of platform codecs.
    if(!d.linked){
        require4(im.pixels.size()==size_t(w)*h);
        s.data.append(reinterpret_cast<const char*>(im.pixels.data()),im.pixels.size()*4);
    }
    return std::move(s.data);
}
template<class Loader> Page4 fromProject(std::string bytes,Loader load){
    Stream4 s(std::move(bytes));Page4 d;pageFields(s,d);
    int w=0,h=0;int rich=0;bool grid=false,ice=false;
    s.num(w,1,48000000);s.num(h,1,48000000);s.flag(grid);
    require4(int64_t(w)*h<=48000000);
    if(grid){
        require4(w%8==0&&h%16==0&&w<=2560&&h<=16000&&int64_t(w)*h<=12800000);
        s.format(rich);s.flag(ice);
    }
    if(d.linked){
        s.end();d.image=load(d.path,grid?w/8:0,ice,d.page);
        require4(d.image&&d.image->w==w&&d.image->h==h&&grid==bool(d.image->original));
    }else{
        auto im=std::make_shared<Image>();im->w=w;im->h=h;
        if(grid){
            auto g=std::make_shared<ArtworkGrid>();g->w=w/8;g->h=h/16;g->ice=ice;g->rich=rich;
            g->cells.resize(g->w*g->h);for(auto& c:g->cells)s.cell(c);
            im->original=g;
        }
        require4(s.data.size()-s.pos==size_t(w)*h*4);
        im->pixels.resize(w*h);s.raw(im->pixels.data(),im->pixels.size()*4);d.image=im;
    }
    s.end();geometry(*d.image,d.opts);if(d.opts.variations)for(auto& v:d.opts.variations->items)geometry(*d.image,v.options);d.clean();return d;
}

template<class Writer> void writeWithBackup(const fs::path& file,const std::string& data,Writer write){
    bool exists=fs::exists(file);
    if(exists){
        auto backup=file;backup+=".bak";
        if(fs::is_symlink(file)||fs::is_symlink(backup)||!fs::is_regular_file(file))
            throw std::runtime_error("Choose Save As for links and special files.");
        try{
            auto old=read4(file);
            write(backup,old,fs::exists(backup));
            if(read4(backup)!=old)throw std::runtime_error("Backup did not match.");
        }catch(...){throw std::runtime_error("Cannot verify the backup. Original untouched. Choose Save As.");}
    }
    write(file,data,exists);
}
inline bool batchIncludes(int choice,int mode){
    // Keep the old pair at position 2. The extra options follow it.
    return choice==4 || (choice==2 ? mode<True24 : mode==(choice==3?True24:choice));
}
struct BatchItem {fs::path input,dest;bool skip=false;int mode=0;};
inline std::vector<BatchItem> planBatch(const std::vector<fs::path>& inputs,const fs::path& dir,int mode){
    std::set<fs::path> seen;
    std::vector<BatchItem> list;
    for(auto& file:inputs){
        for(int rich=0;rich<3;rich++){
            if(!batchIncludes(mode,rich))continue;
            auto name=file.stem();name+=rich==True24?"-24bit.ans":rich?"-256.ans":".ans";
            fs::path dest=dir/name;
            bool skip=!seen.insert(dest).second||fs::exists(dest);
            list.push_back({file,dest,skip,rich});
        }
    }
    return list;
}
}

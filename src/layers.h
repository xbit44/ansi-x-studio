#pragma once
#include "engine.h"
#include <map>
#include <array>
#include <algorithm>
#include <climits>
#include <stdexcept>
namespace ax {
struct Patch { Cell cell{}; int mask=0; };
using Layer=std::map<int,Patch>;
using GridKey=std::array<int,7>;
struct Sheet {
    std::string name="Artwork";
    bool shown=true,locked=false;
    int effect=0;
    std::shared_ptr<const Layer> marks=std::make_shared<Layer>();
};
struct Book {
    int index=0;
    std::vector<Sheet> sheets{Sheet{}};
    // A resized canvas has its own cell grid. Undo still owns the previous one.
    std::shared_ptr<const ArtworkGrid> base;
    Sheet& current(){return sheets.at(index);}
};
struct Layers {
    std::map<GridKey,std::shared_ptr<const Layer>> grids;
    std::map<GridKey,Book> books;
};
inline Book bookAt(const Options& o,const GridKey& key){
    Book b;
    if(o.layers){
        auto it=o.layers->books.find(key);
        if(it!=o.layers->books.end())return it->second;
        auto flat=o.layers->grids.find(key);
        if(flat!=o.layers->grids.end())b.current().marks=flat->second;
    }
    return b;
}
inline void editable(const Sheet& sh){
    if(sh.locked||!sh.shown)throw std::runtime_error("Show and unlock this layer in Advanced before editing.");
}
inline void setBook(Options& o,const GridKey& key,Book b){
    auto all=o.layers?std::make_shared<Layers>(*o.layers):std::make_shared<Layers>();
    if(b.sheets.empty()||b.sheets.size()>32)throw std::runtime_error("Use 1 to 32 layers per canvas.");
    all->grids[key]=b.current().marks;
    all->books[key]=std::move(b);
    o.layers=all;o.visible=true;
}
inline GridKey gridKey(const Geometry& g){
    auto r=g.area;
    // Distinguish fill, fit and stretch even when the output size is unchanged.
    int k=g.sx!=g.sy?2:(g.x>r.x+1e-6||g.y>r.y+1e-6?1:0);
    return {g.w,g.h,r.x,r.y,r.w,r.h,k};
}
inline const Layer* activeLayer(const Options& o,const Geometry& g){
    if(!o.layers)return nullptr;
    auto it=o.layers->grids.find(gridKey(g));
    return it==o.layers->grids.end()?nullptr:it->second.get();
}
inline int mappedInk(int n,int limit){
    if(limit==rgbTag)return n;
    if(n<limit)return n;
    auto color=palette(n,true);
    int best=INT_MAX;uint8_t which=0;
    for(int i=0;i<limit;i++){
        int cost=0;
        for(int s:{0,8,16}){
            int d=int(color>>s&255)-int(palette(i,true)>>s&255);
            cost+=d*d;
        }
        if(cost<best){best=cost;which=uint8_t(i);}
    }
    return which;
}
inline void applyPatch(Cell& c,const Patch& p,const Options& o){
    if(p.mask&1)c.ch=p.cell.ch;
    if(p.mask&2)c.fg=mappedInk(p.cell.fg,colorsFor(o.rich));
    if(p.mask&4)c.bg=mappedInk(p.cell.bg,colorsFor(o.rich,o.ice?16:8));
    if(p.mask&8)c.blink=p.cell.blink&&!o.ice;
}
inline void putLayer(Options& o,const GridKey& key,Layer cells){
    auto set=o.layers?std::make_shared<Layers>(*o.layers):std::make_shared<Layers>();
    if(set->books.count(key)){
        auto& b=set->books.at(key);editable(b.current());
        b.current().marks=std::make_shared<Layer>(std::move(cells));
        set->grids[key]=b.current().marks;
    }else if(cells.empty())set->grids.erase(key);
    else set->grids[key]=std::make_shared<Layer>(std::move(cells));
    o.layers=set->grids.empty()?nullptr:set;
    o.visible=true;
}
inline std::string layerNotice(const Image& image,const Options& o){
    if(!o.layers)return {};
    if(!activeLayer(o,geometry(image,o)))return "Edits set aside. Restore the previous size and crop to see them.";
    if(!o.visible)return "Touch-ups hidden from view and export.";
    return o.layers->grids.size()>1?"Other edits are stored at a different size or crop.":"";
}
enum Brush {Pencil,Erase,Type,Sample,SelectBox,DrawLine,DrawBox,Flood};
struct Clip {int w=0,h=0;std::vector<Cell> data;};
struct Painter {
    Brush tool=Pencil;
    Cell ink{219,15,0,false};
    int mask=15,cx=0,cy=0,startX=0,startY=0,bank=192,inkPage=0;
    bool clear=false,transparent=false,drag=false,pasting=false,background=false,details=false;
    Box selection{};
    Layer stroke;
    void stop(){stroke.clear();drag=pasting=false;selection={};}
    void clampTo(int w,int h){
        cx=std::clamp(cx,0,w-1);cy=std::clamp(cy,0,h-1);
        if(selection.x+selection.w>w||selection.y+selection.h>h)selection={};
    }
    static Box region(int x,int y,int a,int b){
        return {std::min(x,a),std::min(y,b),1+std::abs(x-a),1+std::abs(y-b)};
    }
    void line(int a,int b,int x,int y,int width){
        int dx=std::abs(x-a),dy=-std::abs(y-b),err=dx+dy;
        for(;;){
            stroke[b*width+a]={ink,mask};
            if(a==x&&b==y)return;
            int e=2*err;
            if(e>=dy){err+=dy;a+=a<x?1:-1;}
            if(e<=dx){err+=dx;b+=b<y?1:-1;}
        }
    }
    void move(int x,int y,int w){
        if(drag&&!pasting){
            if(tool==SelectBox)selection=region(startX,startY,x,y);
            if(tool==DrawLine||tool==DrawBox){
                stroke.clear();
                if(tool==DrawLine)line(startX,startY,x,y,w);
                else{
                    line(startX,startY,x,startY,w);line(startX,y,x,y,w);
                    line(startX,startY,startX,y,w);line(x,startY,x,y,w);
                }
            }
            if(tool==Pencil||tool==Erase)line(cx,cy,x,y,w);
        }
        cx=x;cy=y;
    }
    void begin(int x,int y,const Frame& f){
        stroke.clear();drag=true;selection={};cx=startX=x;cy=startY=y;
        if(tool==Sample&&!pasting)ink=f.cells[y*f.w+x];
        move(x,y,f.w);
    }
    void copy(const Frame& f,Clip& clip){
        clampTo(f.w,f.h);
        Box r=selection.w?selection:Box{cx,cy,1,1};
        clip={r.w,r.h,{}};
        for(int y=0;y<r.h;y++)for(int x=0;x<r.w;x++)
            clip.data.push_back(f.cells[(r.y+y)*f.w+r.x+x]);
    }
    void floatClip(const Clip& clip,int w,int h){
        stroke.clear();
        for(int y=0;y<clip.h&&cy+y<h;y++)for(int x=0;x<clip.w&&cx+x<w;x++){
            Cell cell=clip.data[y*clip.w+x];
            if(!transparent||cell.ch!=32)stroke[(cy+y)*w+cx+x]={cell,15};
        }
    }
    void fillSelection(int w){
        auto r=selection.w?selection:Box{cx,cy,1,1};
        for(int y=r.y;y<r.y+r.h;y++)for(int x=r.x;x<r.x+r.w;x++)stroke[y*w+x]={ink,mask};
    }
    bool commit(const Geometry& geo,Options& o,bool erase){
        drag=false;pasting=false;
        if(stroke.empty())return false;
        auto before=activeLayer(o,geo);
        Layer next=before?*before:Layer{};
        bool changed=false;
        for(auto [i,p]:stroke){
            if(i<0||i>=geo.w*geo.h)continue;
            if(erase&&!clear){changed|=next.erase(i)>0;continue;}
            if(erase)p={Cell{32,ink.fg,ink.bg,false},15};
            if(!p.mask)continue;
            auto& entry=next[i];
            applyPatch(entry.cell,p,o);
            entry.mask|=p.mask;changed=true;
        }
        stroke.clear();
        if(changed)putLayer(o,gridKey(geo),std::move(next));
        return changed;
    }
};
}

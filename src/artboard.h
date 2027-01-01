#pragma once
#include "surface.h"
#include <queue>
namespace ax {
inline std::string usage51(const Frame& f,int mode){
    int used=f.rich==mode?f.used:f.counts[mode];
    return std::string(formatName(mode))+"  |  "+std::to_string(used)
        +(mode==True24?" colors used":mode?" of 256 colors used":" of 16 colors used");
}
inline Page4 blank51(int w,int h,int mode,int bg,int font){
    if(w<1||h<1||w>320||h>1000||w*h>100000)
        throw std::runtime_error("Choose 1-320 columns and 1-1000 rows, up to 100,000 cells.");
    Page4 d;d.edit=true;d.path="Untitled.ans";
    auto g=std::make_shared<ArtworkGrid>();g->w=w;g->h=h;g->rich=mode==3?True24:int(mode==1);g->ice=mode==2;
    auto paper=mappedInk(uint8_t(bg),g->rich?256:g->ice?16:8);
    g->cells.assign(w*h,Cell{32,7,paper});
    auto im=std::make_shared<Image>();im->original=g;im->w=w*8;im->h=h*16;
    im->pixels.assign(w*h*128,palette(paper,g->rich)|0xff000000);
    d.image=im;useGrid(d.opts,*im);d.opts.font=font;d.paint.ink.bg=paper;
    if(g->ice)d.output.format=IceANSI;
    d.clean();return d;
}
// Each CP437 junction encodes the weight of its north, east, south and west arms.

inline int junction51(int n,int e,int s,int w){
    int a=std::max(n,s),b=std::max(e,w);
    if(!a)return b==2?205:196;
    if(!b)return a==2?186:179;
    static constexpr int code[4][9]={
        {218,191,192,217,195,180,194,193,197},
        {213,184,212,190,198,181,209,207,216},
        {214,183,211,189,199,182,210,208,215},
        {201,187,200,188,204,185,203,202,206}};
    int k=!n?(!w?0:!e?1:6):!s?(!w?2:!e?3:7):!w?4:!e?5:8;
    return code[(a-1)*2+b-1][k];
}
inline std::array<int,4> legs51(int ch){
    for(int i=1;i<=15;i++){
        if(i==1||i==2||i==4||i==8)continue;
        for(int a=1;a<=2;a++)for(int b=1;b<=2;b++){
            std::array<int,4> v{(i&1)?a:0,(i&2)?b:0,(i&4)?a:0,(i&8)?b:0};
            if(junction51(v[0],v[1],v[2],v[3])==ch)return v;
        }
    }
    return {};
}
inline uint8_t flip51(int ch,bool horizontal){
    auto v=legs51(ch);
    if(v!=std::array<int,4>{}){
        if(horizontal)std::swap(v[1],v[3]);else std::swap(v[0],v[2]);
        return uint8_t(junction51(v[0],v[1],v[2],v[3]));
    }
    std::string pairs=horizontal?"()[]{}<>/\\\xdd\xde":"/\\\xdc\xdf^v";
    auto k=pairs.find(char(ch));return k==pairs.npos?uint8_t(ch):uint8_t(pairs[k^1]);
}
inline bool occupied51(Cell c){return (c.ch!=32&&c.ch!=255)||(c.bg&&c.bg!=rgbTag)||c.blink;}
inline int column51(const Frame& f){
    int n=0;if(f.w>=80)for(int y=0;y<f.h;y++)if(occupied51(f.cells[y*f.w+79]))n++;
    return n;
}
inline Box bounds51(const Frame& f){
    int l=f.w,r=-1,t=f.h,b=-1;
    for(int i=0;i<int(f.cells.size());i++)if(occupied51(f.cells[i])){
        int x=i%f.w,y=i/f.w;l=std::min(l,x);t=std::min(t,y);r=std::max(r,x);b=std::max(b,y);
    }
    return r<0?Box{0,0,1,1}:Box{l,t,r-l+1,b-t+1};
}
struct Canvas51 {
    int w,h,dx=0,dy=0,row=-1,col=-1,delta=0;
    int position(int x,int y)const{
        if(row>=0&&y>=row){if(y==row&&delta<0)return -1;y+=delta;}
        if(col>=0&&x>=col){if(x==col&&delta<0)return -1;x+=delta;}
        x+=dx;y+=dy;return x<0||x>=w||y<0||y>=h?-1:y*w+x;
    }
    int apply(const Image& src,Options& o)const{
        if(w<1||h<1||w>320||h>1000||w*h>100000)throw std::runtime_error("Canvas must fit 320 x 1000 and 100,000 cells.");
        auto key=gridKey(geometry(src,o));Book book=bookAt(o,key);
        auto raw=o;raw.effects.reset();raw.layers.reset();
        auto cells=book.base?book.base->cells:convert(src,raw).cells;
        int dropped=0;
        auto g=std::make_shared<ArtworkGrid>();g->w=w;g->h=h;g->rich=o.rich;g->ice=o.ice;
        g->cells.assign(w*h,Cell{32,7,0});
        auto dest=[&](int i){return position(i%key[0],i/key[0]);};
        for(int i=0;i<int(cells.size());i++){
            int p=dest(i);if(p>=0)g->cells[p]=cells[i];else if(occupied51(cells[i]))dropped++;
        }
        book.base=g;
        for(auto& sh:book.sheets){
            auto moved=std::make_shared<Layer>();
            for(auto& [i,p]:*sh.marks){
                int k=dest(i);if(k>=0)(*moved)[k]=p;else dropped++;
            }
            sh.marks=moved;
        }
        if(o.effects){
            auto fx=std::make_shared<Effects>(*o.effects);
            auto translate=[&](auto& list){
                list.erase(std::remove_if(list.begin(),list.end(),[&](auto& entry){
                    auto& a=entry.area;if(!a.w)return false;
                    auto axis=[](int& x,int& len,int insert,int offset,int change,int limit){
                        int end=x+len;
                        if(insert>=0&&end>insert)end+=change;
                        if(insert>=0&&(x>insert||(x==insert&&change>0)))x+=change;
                        x=std::max(0,x+offset);len=std::min(end+offset,limit)-x;
                    };
                    axis(a.x,a.w,col,dx,delta,w);axis(a.y,a.h,row,dy,delta,h);
                    return a.w<=0||a.h<=0;
                }),list.end());
            };
            translate(fx->stack);translate(fx->guards);translate(fx->maps);o.effects=fx;
        }
        auto all=o.layers?std::make_shared<Layers>(*o.layers):std::make_shared<Layers>();
        all->grids.erase(key);all->books.erase(key);
        o.columns=w;o.rows=h;auto next=gridKey(geometry(src,o));
        if(all->grids.count(next))throw std::runtime_error("That size already has parked edits. Save a separate copy first.");
        o.layers=all;setBook(o,next,book);return dropped;
    }
};
struct Style51 {
    int pattern=0,second=14,density=40,tolerance=0,parts=0,weight=0,align=0,spacing=0,accent=0;
    bool bevel=false,solid=false,join=true,shadow=false,protect=true,connected=true,insert=false,keep=true,wrap=true,vertical=false,large=false;
    std::string title;
    void stream(Stream4& s){
        s.num(pattern,0,11);s.num(second,0,255);s.num(density,0,100);s.num(tolerance,0,100);
        s.num(parts,0,3);s.num(weight,0,4);s.num(align,0,2);s.num(spacing,0,8);s.num(accent,0,255);
        for(auto p:{&bevel,&solid,&join,&shadow,&protect,&connected,&insert,&keep,&wrap,&vertical,&large})s.flag(*p);
        s.str(title,64);
    }
    int tint(Cell ink,int x,int y,Box b,int rich)const{
        auto a=ink.fg;
        if(!pattern)return a;
        if(pattern==5)return (x+y)%2?uint8_t(second):a;
        double u=double(x)/std::max(1,b.w-1),v=double(y)/std::max(1,b.h-1);
        double t=pattern==1?u:pattern==2?v:pattern==3?(u+v)*.5:std::min(1.,std::hypot(2*u-1,2*v-1));
        Pixel p=palette(a,true),q=palette(second,true);
        if(rich==True24){
            auto mix=[&](int k){return int(std::round((1-t)*((p>>k)&255)+t*((q>>k)&255)));};
            return direct(mix(16),mix(8),mix(0));
        }
        int best=INT_MAX,index=0;
        for(int i=0;i<(rich?256:16);i++){
            int d=0;auto col=palette(i,true);
            for(int k:{0,8,16}){
                int e=int((col>>k)&255)-int(std::round((1-t)*((p>>k)&255)+t*((q>>k)&255)));
                d+=e*e;
            }
            if(d<best){index=i;best=d;}
        }
        return uint8_t(index);
    }
};
inline void box51(const Frame& f,Painter& p,Box r,const Style51& st){
    p.stroke.clear();
    int a=st.weight==1||st.weight==3?2:1,b=st.weight==1||st.weight==2?2:1;
    auto put=[&](int x,int y,Cell c){if(x>=0&&x<f.w&&y>=0&&y<f.h)p.stroke[y*f.w+x]={c,p.mask};};
    if(st.shadow){
        for(int x=1;x<=r.w;x++)put(r.x+x,r.y+r.h,{176,8,0});
        for(int y=1;y<r.h;y++)put(r.x+r.w,r.y+y,{176,8,0});
    }
    for(int y=0;y<r.h;y++)for(int x=0;x<r.w;x++){
        bool vert=!x||x==r.w-1,hor=!y||y==r.h-1;
        Cell c=p.ink;
        if(!vert&&!hor){
            if(st.solid){c.fg=uint8_t(st.second);put(r.x+x,r.y+y,c);}
            continue;
        }
        c.fg=st.tint(c,x,y,r,f.rich);
        if(st.bevel)c.fg=(!y||(!x&&y+1<r.h))?p.ink.fg:uint8_t(st.second);
        if(st.weight==4||r.w+r.h==2)c.ch=p.ink.ch;
        else{
            std::array<int,4> v{vert&&y?a:0,hor&&x+1<r.w?b:0,vert&&y+1<r.h?a:0,hor&&x?b:0};
            if(st.join){
                auto old=legs51(f.cells[(r.y+y)*f.w+x+r.x].ch);
                for(int i=0;i<4;i++)if(!v[i])v[i]=old[i];
            }
            c.ch=uint8_t(junction51(v[0],v[1],v[2],v[3]));
        }
        put(r.x+x,r.y+y,c);
    }
    int n=std::min(int(st.title.size()),r.w-2);
    for(int i=0;i<n;i++){auto c=p.ink;c.ch=uint8_t(st.title[i]);put(r.x+1+(r.w-2-n)*st.align/2+i,r.y,c);}
}
inline void flood51(const Frame& f,Painter& p,const Style51& s,const Options& o,const Clip& tile){
    auto box=p.selection.w?p.selection:Box{0,0,f.w,f.h};
    int origin=covers5(box,p.cx,p.cy)?p.cy*f.w+p.cx:box.y*f.w+box.x;
    auto ref=f.cells[origin];
    auto m=masks5(f,o.effects?*o.effects:Effects{});
    std::queue<int> todo;
    std::vector<bool> seen(f.cells.size());
    if(s.connected)todo.push(origin);
    else for(int y=box.y;y<box.y+box.h;y++)for(int x=box.x;x<box.x+box.w;x++)todo.push(y*f.w+x);
    auto matches=[&](int a,int b){return a==b||(s.tolerance&&difference5(a,b)<=s.tolerance*s.tolerance*19);};
    if(s.pattern==11&&s.title.empty())throw std::runtime_error("Enter repeating characters first.");
    if(s.pattern==10&&tile.data.empty())throw std::runtime_error("Copy a selection for the repeating pattern first.");
    p.stroke.clear();
    while(!todo.empty()){
        int i=todo.front();todo.pop();
        if(seen[i])continue;
        seen[i]=true;
        int x=i%f.w,y=i/f.w;
        if(!covers5(box,x,y)||(s.protect&&m.mask[i]))continue;
        auto c=f.cells[i];
        if((s.parts==0||s.parts==1)&&!matches(c.fg,ref.fg))continue;
        if((s.parts==0||s.parts==2)&&!matches(c.bg,ref.bg))continue;
        if((s.parts==0||s.parts==3)&&c.ch!=ref.ch)continue;
        if(s.connected){
            if(x)todo.push(i-1);
            if(x+1<f.w)todo.push(i+1);
            if(y)todo.push(i-f.w);
            if(y+1<f.h)todo.push(i+f.w);
        }
        x-=box.x;y-=box.y;c=p.ink;
        if(s.pattern<=5)c.fg=s.tint(c,x,y,box,f.rich);
        else if(s.pattern<=8)c.ch=uint8_t(170+s.pattern);
        else if(s.pattern==9){
            uint32_t k=(uint32_t(i)+1)*2654435769u;k^=k>>16;
            if(int(k%100)>=s.density)continue;
            c.ch=k%3==0?'*':k%3==1?'.':250;
        }else if(s.pattern==10)c=tile.data[(y%tile.h)*tile.w+x%tile.w];
        else if(!s.title.empty())c.ch=uint8_t(s.title[(x+y)%s.title.size()]);
        p.stroke[i]={c,s.parts==0?p.mask:s.parts==1?2:s.parts==2?4:1};
    }
}
} // namespace ax

#include <climits>
#include <unordered_set>
#include <fstream>
#include <ctime>
#include <cctype>
#include <cstring>
#include "engine.h"
#include "effects.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <thread>
using namespace std;
namespace ax {
constexpr Pixel dos[]={0,0xaa,0xaa00,0xaaaa,0xaa0000,0xaa00aa,0xaa5500,0xaaaaaa,
    0x555555,0x5555ff,0x55ff55,0x55ffff,0xff5555,0xff55ff,0xffff55,0xffffff};
constexpr int cube[]={0,95,135,175,215,255};
Pixel palette(int n,bool rich) {
    if(n>=rgbTag)return Pixel(n&0xffffff);
    if(!rich || n<16) return dos[n&15];
    if(n>=232) return (8+(n-232)*10)*0x010101;
    n-=16;
    return (cube[n/36]<<16)|(cube[n/6%6]<<8)|cube[n%6];
}
Geometry geometry(const Image& src,const Options& o) {
    Box r=o.crop.w>0 && o.fit==Manual?o.crop:Box{0,0,src.w,src.h};
    if(r.w<=0||r.h<=0||r.x<0||r.y<0||r.x>src.w-r.w||r.y>src.h-r.h||
       o.columns<1||o.columns>320||o.rows<0||o.rows>1000) throw runtime_error("Invalid crop or dimensions.");
    int w=o.columns,h=o.rows?o.rows:max(1,int(lround(double(w)*r.h/(2.*r.w))));
    if(h>1000 || h*w>100000) throw runtime_error("Too many cells. Reduce the width, use a fixed height or crop the source.");
    double dx=double(r.w)/(2*w),dy=double(r.h)/(4*h);
    if(o.rows && o.fit!=Stretch) dx=dy=(o.fit==Cover?min(dx,dy):max(dx,dy));
    return {w,h,r.x+(r.w-2*w*dx)*.5,r.y+(r.h-4*h*dy)*.5,dx,dy,r};
}
void applyPreset(Options& o,int preset){
    // Keep placement, output format, backdrop and terminal preview independent.
    Options n;
    n.layers=o.layers;n.visible=o.visible;n.swatches=o.swatches;n.favorites=o.favorites;
    n.columns=o.columns;n.rows=o.rows;n.fit=o.fit;n.crop=o.crop;
    n.rich=o.rich;n.ice=o.ice;n.paper=o.paper;n.font=o.font;
    n.preset=preset;
    switch(preset){
    case Photograph:n.style=SoftShade;n.detail=18;n.shadows=10;n.strength=42;break;
    case Logo:n.style=SolidEdge;n.contrast=18;n.saturation=12;n.detail=24;break;
    case Cartoon:n.style=SolidEdge;n.contrast=9;n.saturation=18;n.detail=14;n.shadows=6;break;
    case PixelArt:n.style=HalfBlock;n.saturation=6;break;
    case ClassicAnsi:n.style=RetroBlend;n.contrast=8;n.strength=45;break;
    case HighDetail:n.detail=55;n.contrast=5;n.guard=85;n.strength=32;break;
    case SmallScreen:n.detail=72;n.contrast=8;n.shadows=12;n.saturation=8;n.guard=90;break;
    }
    o=n;
}
namespace {
struct RGB {
    int r,g,b;
    RGB operator-(RGB c)const{return {r-c.r,g-c.g,b-c.b};}
    RGB operator+(RGB c)const{return {r+c.r,g+c.g,b+c.b};}
    RGB operator*(int k)const{return {r*k,g*k,b*k};}
    RGB operator/(int k)const{return {(r+k/2)/k,(g+k/2)/k,(b+k/2)/k};}
    int lum() const {return (r*54+g*183+b*19+128)/256;}
};
RGB unpack(Pixel p){return {int(p>>16&255),int(p>>8&255),int(p&255)};}
int distance2(RGB a,RGB b){
    int r=a.r-b.r,g=a.g-b.g,d=a.b-b.b;
    return (512+a.r+b.r)*r*r/256+5*g*g+(1024-a.r-b.r)*d*d/256;
}
int level(int x){return x<48?0:min(5,(x-35)/40);}
struct Matcher {
    int rich;bool ice,horizontal,vertical,shades;
    int texture;
    RGB ink[256]{};
    explicit Matcher(const Options& o):rich(o.rich),ice(o.ice){
        horizontal=o.style!=FullBlock&&(o.style!=CustomBlock||o.custom==0||o.custom==2);
        vertical=o.style!=FullBlock&&o.style!=HalfBlock&&(o.style!=CustomBlock||o.custom==1||o.custom==3);
        shades=o.style==Adaptive||o.style==SoftShade||o.style==RetroBlend||
               (o.style==CustomBlock&&(o.custom<=1||o.custom==4));
        texture=o.style==SoftShade?1:o.style==RetroBlend?2:0;
        for(int n=0;n<256;n++) ink[n]=unpack(palette(n,rich));
    }
    // Fit direct colors to the sampled halves without going through a palette.
    Cell directCell(RGB a,RGB b,RGB c,RGB d)const{
        auto pack=[](RGB v){return direct(v.r,v.g,v.b);};
        RGB mean=(a+b+c+d)/4;
        Cell result{219,pack(mean),rgbTag};
        int best=distance2(a,mean)+distance2(b,mean)+distance2(c,mean)+distance2(d,mean);
        auto split=[&](RGB x,RGB y,RGB z,RGB w,uint8_t ch){
            RGB ink1=(x+y)/2,ink2=(z+w)/2;
            int cost=distance2(x,ink1)+distance2(y,ink1)+distance2(z,ink2)+distance2(w,ink2);
            if(cost<best){result={ch,pack(ink1),pack(ink2)};best=cost;}
        };
        if(horizontal)split(a,b,c,d,223);
        if(vertical)split(a,c,b,d,221);
        return result;
    }
    int nearest(RGB c,bool background=false)const{
        if(rich){
            int k=16+level(c.r)*36+level(c.g)*6+level(c.b);
            int grey=232+clamp((c.lum()-3)/10,0,23);
            return distance2(c,ink[k])<=distance2(c,ink[grey])?k:grey;
        }
        int chosen=0,d=INT_MAX;
        for(int n=0;n<(background&&!ice?8:16);n++){
            int e=distance2(c,ink[n]); if(e<d){chosen=n;d=e;}
        }
        return chosen;
    }
    // Fit solid and split blocks to four equally weighted quadrants. Both
    // orientations matter in DOS mode where only the foreground can be bright.
    Cell pick(RGB a,RGB b,RGB c,RGB d)const{
        RGB mean=(a+b+c+d)/4;
        int fg=nearest(mean),best=distance2(mean,ink[fg])*4;
        Cell choice{uint8_t(fg==0||fg==16?32:219),uint8_t(fg),uint8_t(rich?16:0)};
        int variance=distance2(a,mean)+distance2(b,mean)+distance2(c,mean)+distance2(d,mean);
        best+=variance;
        auto edge=[&](RGB x,RGB y,RGB z,RGB w,int ch){
            int f=nearest((x+y)/2),g=nearest((z+w)/2,true);
            if(f==g)return;
            int err=distance2(x,ink[f])+distance2(y,ink[f])+distance2(z,ink[g])+distance2(w,ink[g])+950;
            if(err<best){best=err;choice={uint8_t(ch),uint8_t(f),uint8_t(g)};}
        };
        if(horizontal){edge(a,b,c,d,223);edge(c,d,a,b,220);}
        if(vertical){edge(a,c,b,d,221);edge(b,d,a,c,222);}
        if(shades && best>variance+(texture?400:1800)){
            // Approximate smooth, intermediate tones with a sparse halftone.
            // Penalize high contrast pairs so flat shadows stay quiet.
            auto tone=[&](int f,int g,int amount){
                RGB mix=(ink[f]*amount+ink[g]*(4-amount))/4;
                int err=variance+4*distance2(mean,mix)+distance2(ink[f],ink[g])/(texture==2?80:texture?22:10)+(texture?450:1900);
                if(err<best){best=err;choice={uint8_t(175+amount),uint8_t(f),uint8_t(g)};}
            };
            if(!rich){
                for(int f=0;f<16;f++)for(int g=0;g<(ice?16:8);g++)if(f!=g)
                    for(int k=1;k<=3;k++)tone(f,g,k);
            }else{
                for(int k=1;k<=3;k++){
                    auto rem=[&](int m,int v){return clamp((4*m-(4-k)*v)/k,0,255);};
                    RGB p=ink[fg];
                    int other=nearest({rem(mean.r,p.r),rem(mean.g,p.g),rem(mean.b,p.b)});
                    tone(other,fg,k);
                }
            }
        }
        return choice;
    }
};
RGB limited(RGB c){
    return {clamp(c.r,0,255),clamp(c.g,0,255),clamp(c.b,0,255)};
}
struct ToneCurve {
    bool active;
    int lut[256]{};
    explicit ToneCurve(const Options& o):active(o.gamma||o.shadows||o.highlights||o.warmth){
        if(!active)return;
        double power=exp2(-o.gamma/100.);
        for(int i=0;i<256;++i){
            double t=pow(i/255.,power);
            lut[i]=clamp(int(lround(255*t+(o.shadows*(1-t)+o.highlights*t)*3*t*(1-t))),0,255);
        }
    }
    RGB apply(RGB c,int warmth)const{
        if(!active)return c;
        int w=warmth/2;
        return limited({lut[c.r]+w,lut[c.g],lut[c.b]-w});
    }
};
// Ordered thresholds in [-32,32]. Expand the 2x2 rank matrix by bit pairs.
int threshold(int x,int y,int size){
    int n=0;
    for(int s=1;s<size;s*=2)
        n=n*4+(((x^y)&s)?2:0)+((y&s)?1:0);
    return (2*n+1)*32/(size*size)-32;
}
int patternFor(const Options& o){
    if(!o.strength)return Disabled;
    if(o.pattern!=Automatic)return o.pattern;
    if(o.style==SolidEdge)return Disabled;
    if(o.style==RetroBlend)return Ordered4;
    if(o.style==SoftShade)return Floyd;
    if(o.preset==HighDetail)return Sierra;
    return Disabled;
}
RGB sample(const Image& src,const Options& o,const Geometry& g,int x,int y,bool draft){
    // Pixel-area integration keeps thin source details when reducing to 80 columns.
    double l=g.x+x*g.sx,t=g.y+y*g.sy,r=l+g.sx,b=t+g.sy;
    if(draft){l=floor((l+r)/2);t=floor((t+b)/2);r=l+1;b=t+1;}
    double R=0,G=0,B=0;
    auto paper=unpack(o.paper);
    double mass=(r-l)*(b-t);
    double covered=0;
    int right=min(g.area.x+g.area.w,int(ceil(r)));
    int bottom=min(g.area.y+g.area.h,int(ceil(b)));
    for(int j=max(g.area.y,int(floor(t)));j<bottom;j++){
        double sy=min(b,j+1.)-max(t,double(j));
        for(int i=max(g.area.x,int(floor(l)));i<right;i++){
            Pixel p=src.pixels[j*src.w+i];
            double w=sy*(min(r,i+1.)-max(l,double(i)))*(p>>24)/255.;
            R+=w*(p>>16&255);G+=w*(p>>8&255);B+=w*(p&255);covered+=w;
        }
    }
    double unused=mass-covered;
    R=(R+paper.r*unused)/mass;G=(G+paper.g*unused)/mass;B=(B+paper.b*unused)/mass;
    double lum=.2126*R+.7152*G+.0722*B;
    double contrast=(100.+o.contrast)/(100.-o.contrast*.85);
    auto adjust=[&](double v){
        v=lum+(v-lum)*(100.+o.saturation)/100.;
        return clamp(int(lround((v-127.5)*contrast+127.5+o.brightness*2.55)),0,255);
    };
    return {adjust(R),adjust(G),adjust(B)};
}
#include "glyphs.inc"
bool mark(int ch,int x,int y,int width,int height){
    // VGA repeats column eight for line graphics in nine-dot mode.
    if(width==9&&x==8&&(ch<192||ch>223))return false;
    int bit=7-(width==9?min(7,x):x*8/width);
    auto row=height==14?vga14[ch][y]:height==8?vga8[ch][y]:vga16[ch][y*16/height];
    return (row>>bit)&1;

}
}
bool glyph(int c,int x,int y){return mark(c,x,y,8,16);}
static void paintEdits(Frame& f,const Geometry& geo,const Options& o){
    auto layer=activeLayer(o,geo);
    Book book;
    bool stacked=layer&&o.layers->books.count(gridKey(geo));
    if(stacked){
        book=bookAt(o,gridKey(geo));
        if(book.base){
            f.cells=book.base->cells;
            for(auto& c:f.cells)applyPatch(c,{c,15},o);
        }
    }
    if(enhanced5(o)){
        enhance5(f,o);
        auto& bitmap=f.bitmap;
        const int cw=bitmap.w/f.w,ch=bitmap.h/f.h;
        for(int i=0;i<int(f.cells.size());i++){
            auto c=f.cells[i];
            for(int y=0;y<ch;y++)for(int x=0;x<cw;x++)
                bitmap.pixels[(i/f.w*ch+y)*bitmap.w+i%f.w*cw+x]=palette(mark(c.ch,x,y,cw,ch)?c.fg:c.bg,f.rich);
        }
        f.hidden={};
        for(int i=0;i<int(f.cells.size());i++)if(f.cells[i].blink){
            if(!f.hidden.w)f.hidden=bitmap;
            for(int j=0;j<ch;j++)fill_n(&f.hidden.pixels[(i/f.w*ch+j)*bitmap.w+i%f.w*cw],cw,palette(f.cells[i].bg,f.rich));
        }
    }
    if(!layer||(!o.visible&&!stacked))return;
    if(stacked&&o.visible){
        for(auto& sh:book.sheets)if(sh.shown&&!sh.marks->empty()){
            for(auto& [i,p]:*sh.marks)applyPatch(f.cells[i],p,o);
            if(sh.effect){
                Frame tmp;tmp.w=f.w;tmp.h=f.h;tmp.rich=f.rich;tmp.cells=f.cells;
                auto fx=make_shared<Effects>();fx->stack.emplace_back().grade[0].look=sh.effect;
                Options settings=o;settings.effects=fx;
                enhance5(tmp,settings);
                for(auto& [i,p]:*sh.marks)f.cells[i]=tmp.cells[i];
            }
        }
    }
    auto& b=f.bitmap;
    const int cw=b.w/f.w,ch=b.h/f.h;
    auto repaint=[&](int i){
        auto c=f.cells[i];
        for(int y=0;y<ch;y++)for(int x=0;x<cw;x++)
            b.pixels[(i/f.w*ch+y)*b.w+i%f.w*cw+x]=palette(mark(c.ch,x,y,cw,ch)?c.fg:c.bg,f.rich);
    };
    if(stacked){for(int i=0;i<f.w*f.h;i++)repaint(i);}
    else for(auto& [i,p]:*layer){applyPatch(f.cells[i],p,o);repaint(i);}
    f.hidden={};
    for(int i=0;i<int(f.cells.size());i++)if(f.cells[i].blink){
        if(!f.hidden.w)f.hidden=b;
        for(int j=0;j<ch;j++)fill_n(&f.hidden.pixels[(i/f.w*ch+j)*b.w+i%f.w*cw],cw,palette(f.cells[i].bg,f.rich));
    }
}
static void touch(Frame& f,const Geometry& geo,const Options& o){
    paintEdits(f,geo,o);
    // Count the visible phase only, with duplicate palette RGB values folded.
    if(f.rich==True24){
        std::unordered_set<Pixel> unique;
        for(auto p:f.bitmap.pixels)unique.insert(p);
        f.used=int(unique.size());return;
    }
    bool seen[256]={};
    const int w=f.bitmap.w/f.w,h=f.bitmap.h/f.h;
    for(auto c:f.cells){
        if(seen[c.fg]&&seen[c.bg])continue;
        for(int y=0;y<h&&!(seen[c.fg]&&seen[c.bg]);++y)
            for(int x=0;x<w;++x)seen[mark(c.ch,x,y,w,h)?c.fg:c.bg]=true;
    }
    std::array<Pixel,256> colors{};
    for(int n=0;n<256;++n)if(seen[n]){
        auto p=palette(n,f.rich);
        if(find(colors.begin(),colors.begin()+f.used,p)==colors.begin()+f.used)colors[f.used++]=p;
    }
}
Frame convert(const Image& src,const Options& o,const atomic<unsigned>* ticket,unsigned id,atomic<int>* progress,bool draft){
    auto geo=geometry(src,o);
    Frame out;
    out.w=geo.w;out.h=geo.h;out.rich=o.rich;
    out.cells.resize(out.w*out.h);
    Image& bm=out.bitmap;
    const int cw=fontWidths[o.font],ch=fontHeights[o.font];
    bm.w=out.w*cw;bm.h=out.h*ch;bm.pixels.resize(bm.w*bm.h);
    // Canvas edits operate on cells, including after loading a layered project.
    if(o.layers){
        auto it=o.layers->books.find(gridKey(geo));
        if(it!=o.layers->books.end()&&it->second.base){
            touch(out,geo,o);return out;
        }
    }
    if(src.original && o.columns==src.original->w && out.h==src.original->h &&
       o.fit!=Manual && o.preset==Auto && o.style==Adaptive && o.pattern==Automatic &&
       !o.brightness&&!o.contrast&&!o.saturation&&!o.detail&&!o.warmth&&!o.gamma&&!o.shadows&&!o.highlights){
        out.cells=src.original->cells;
        auto mapColor=[&](int v,bool bg)->int{
            if(o.rich==True24)return v;
            if(v>=rgbTag)return mappedInk(v,colorsFor(o.rich,bg&&!o.ice?8:16));
            if(o.rich==src.original->rich&&(o.rich||!bg||o.ice||!src.original->ice||v<8))return uint8_t(v);
            auto color=unpack(palette(v,src.original->rich));
            if(o.rich){
                int k=16+level(color.r)*36+level(color.g)*6+level(color.b);
                int grey=232+clamp((color.lum()-3)/10,0,23);
                return uint8_t(distance2(color,unpack(palette(k,true)))<=distance2(color,unpack(palette(grey,true)))?k:grey);
            }
            int best=INT_MAX,pick=0;
            for(int j=0;j<(bg&&!o.ice?8:16);j++){
                auto d=distance2(color,unpack(dos[j]));
                if(d<best){pick=j;best=d;}
            }
            return uint8_t(pick);
        };
        for(int y=0;y<out.h;y++)for(int x=0;x<out.w;x++){
            auto& c=out.cells[y*out.w+x];
            c.fg=mapColor(c.fg,false);c.bg=mapColor(c.bg,true);
            if(o.ice&&!o.rich)c.blink=false;
            for(int j=0;j<ch;j++)for(int i=0;i<cw;i++)
                bm.pixels[(ch*y+j)*bm.w+cw*x+i]=palette(mark(c.ch,i,j,cw,ch)?c.fg:c.bg,o.rich);
        }
        if(any_of(out.cells.begin(),out.cells.end(),[](Cell c){return c.blink;})){
            out.hidden=bm;
            for(int i=0;i<int(out.cells.size());i++){
                auto c=out.cells[i];
                if(!c.blink)continue;
                for(int j=0;j<ch;j++)
                    fill_n(&out.hidden.pixels[(i/out.w*ch+j)*bm.w+i%out.w*cw],cw,palette(c.bg,o.rich));
            }
        }
        touch(out,geo,o);return out;
    }
    Matcher matcher(o);
    ToneCurve curve(o);
    atomic<int> row=0,done=0;
    auto cancelled=[&]{return ticket&&ticket->load()!=id;};
    const int pattern=o.rich==True24 && o.pattern==Automatic?Disabled:patternFor(o);
    const bool diffuse=pattern>=Floyd;
    const int pitch=2*out.w;
    auto sampleQuad=[&](int i,int j){
        RGB a=sample(src,o,geo,i,2*j,draft),b=sample(src,o,geo,i,2*j+1,draft);
        return curve.apply((a+b)/2,o.warmth);
    };
    // Local contrast at the final resolution keeps thin features visible
    // without sharpening the original multi-megapixel image.
    vector<RGB> samples;
    if(o.detail){
        samples.resize(2*out.h*pitch);
        for(int j=0;j<2*out.h;++j){
            if(cancelled())return {};
            for(int i=0;i<pitch;++i)samples[j*pitch+i]=sampleQuad(i,j);
        }
    }
    auto quad=[&](int i,int j){
        if(!o.detail)return sampleQuad(i,j);
        int k=j*pitch+i;
        RGB center=samples[k];
        RGB around=(samples[k-(i>0)]+samples[k+(i+1<pitch)]+
                    samples[k-(j?pitch:0)]+samples[k+(j+1<2*out.h?pitch:0)])/4;
        auto scaled=[&](int n){return clamp(n*o.detail/100,-68,68);};
        RGB diff=center-around;
        return limited(center+RGB{scaled(diff.r),scaled(diff.g),scaled(diff.b)});
    };
    // Diffusion has a row dependency. Other methods are parallel and share
    // no mutable error buffers. Three rows suffice for the Atkinson stencil.
    vector<RGB> errors(diffuse?3*out.w:0);
    auto run=[&]{
        while(!cancelled()){
            int y=row++;if(y>=out.h)break;
            int dir=diffuse&&(y&1)?-1:1;
            for(int col=0;col<out.w;col++){
                if(cancelled())return;
                int x=dir==1?col:out.w-1-col;
                RGB a=quad(2*x,2*y),b=quad(2*x+1,2*y),c=quad(2*x,2*y+1),d=quad(2*x+1,2*y+1);
                if(pattern!=Disabled){
                    int spread=max({distance2(a,b),distance2(c,d),distance2(a,c),distance2(b,d)});
                    int edge=min(100,spread/160);
                    int gain=o.strength*(100-o.guard*edge/100)*(100-o.flatness*(100-edge)/100)/10000;
                    RGB offset{};
                    if(diffuse){
                        auto& e=errors[y%3*out.w+x];
                        offset={e.r*gain/100,e.g*gain/100,e.b*gain/100};e={};
                    }else{
                        int v=threshold(x,y,2<<(pattern-Ordered2))*gain/(o.rich?200:65);
                        offset={v,v,v};
                    }
                    a=limited(a+offset);b=limited(b+offset);c=limited(c+offset);d=limited(d+offset);
                }
                Cell cell=o.rich==True24?matcher.directCell(a,b,c,d):matcher.pick(a,b,c,d);
                if(diffuse){
                    int amount=cell.ch==32?0:cell.ch==219?4:cell.ch<179?cell.ch-175:2;
                    auto ink=[&](int n){return o.rich==True24?unpack(palette(n,true)):matcher.ink[n];};
                    RGB actual=(ink(cell.fg)*amount+ink(cell.bg)*(4-amount))/4;
                    RGB e=(a+b+c+d)/4-actual;
                    auto send=[&](int dx,int dy,int weight){
                        int xx=x+dir*dx;
                        if(xx<0||xx>=out.w)return;
                        auto& dest=errors[(y+dy)%3*out.w+xx];
                        dest=dest+RGB{e.r*weight/16,e.g*weight/16,e.b*weight/16};
                    };
                    if(pattern==Floyd){send(1,0,7);send(-1,1,3);send(0,1,5);send(1,1,1);}
                    if(pattern==Atkinson){send(1,0,2);send(2,0,2);send(-1,1,2);send(0,1,2);send(1,1,2);send(0,2,2);}
                    if(pattern==Sierra){send(1,0,8);send(-1,1,4);send(0,1,4);}
                }
                out.cells[y*out.w+x]=cell;
                Pixel fg=palette(cell.fg,o.rich),bg=palette(cell.bg,o.rich);
                for(int j=0;j<ch;j++)for(int i=0;i<cw;i++)
                    bm.pixels[(ch*y+j)*bm.w+x*cw+i]=mark(cell.ch,i,j,cw,ch)?fg:bg;
            }
            if(progress)*progress=++done*100/out.h;
        }
    };
    array<thread,3> pool;
    unsigned count=diffuse?1u:clamp(thread::hardware_concurrency(),1u,4u);
    try{for(unsigned i=1;i<count;i++)pool[i-1]=thread(run);}catch(const system_error&){}
    run();
    for(auto& worker:pool)if(worker.joinable())worker.join();
    if(cancelled())return {};
    touch(out,geo,o);return out;
}
#include "compare.inc"
#include "artwork.inc"
#include "delivery.inc"
}

#include <climits>
#include "engine.h"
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
namespace {
struct RGB {
    int r,g,b;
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
    bool rich,solid;
    RGB ink[256]{};
    Matcher(bool indexed,bool flat):rich(indexed),solid(flat){
        for(int n=0;n<256;n++) ink[n]=unpack(palette(n,rich));
    }
    int nearest(RGB c,bool background=false)const{
        if(rich){
            int k=16+level(c.r)*36+level(c.g)*6+level(c.b);
            int grey=232+clamp((c.lum()-3)/10,0,23);
            return distance2(c,ink[k])<=distance2(c,ink[grey])?k:grey;
        }
        int chosen=0,d=INT_MAX;
        for(int n=0;n<(background?8:16);n++){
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
        edge(a,b,c,d,223);edge(c,d,a,b,220);edge(a,c,b,d,221);edge(b,d,a,c,222);
        if(!solid && best>variance+1800){
            // Approximate smooth, intermediate tones with a sparse halftone.
            // Penalize high contrast pairs so flat shadows stay quiet.
            auto tone=[&](int f,int g,int amount){
                RGB mix=(ink[f]*amount+ink[g]*(4-amount))/4;
                int err=variance+4*distance2(mean,mix)+distance2(ink[f],ink[g])/10+1900;
                if(err<best){best=err;choice={uint8_t(175+amount),uint8_t(f),uint8_t(g)};}
            };
            if(!rich){
                for(int f=0;f<16;f++)for(int g=0;g<8;g++)if(f!=g)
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
bool mark(int ch,int x,int y){
    switch(ch){
    case 219:return true;case 220:return y>=8;case 223:return y<8;
    case 221:return x<4;case 222:return x>=4;
    case 176:return (x+2*y)%4==0;
    case 177:return (x+y)%2==0;
    case 178:return (x+2*y)%4!=0;
    default:return false;
    }
}
}
Frame convert(const Image& src,const Options& o,const atomic<unsigned>* ticket,unsigned id,atomic<int>* progress,bool draft){
    auto geo=geometry(src,o);
    Frame out;
    out.w=geo.w;out.h=geo.h;out.rich=o.rich;
    out.cells.resize(out.w*out.h);
    Image& bm=out.bitmap;
    bm.w=out.w*8;bm.h=out.h*16;bm.pixels.resize(bm.w*bm.h);
    Matcher matcher(o.rich,o.solid);
    atomic<int> row=0,done=0;
    auto cancelled=[&]{return ticket&&ticket->load()!=id;};
    auto run=[&]{
        while(!cancelled()){
            int y=row++;if(y>=out.h)break;
            for(int x=0;x<out.w;x++){
                if(cancelled())return;
                auto q=[&](int i,int j){
                    return (sample(src,o,geo,2*x+i,4*y+j,draft)+sample(src,o,geo,2*x+i,4*y+j+1,draft))/2;
                };
                Cell cell=matcher.pick(q(0,0),q(1,0),q(0,2),q(1,2));
                out.cells[y*out.w+x]=cell;
                Pixel fg=palette(cell.fg,o.rich),bg=palette(cell.bg,o.rich);
                for(int j=0;j<16;j++)for(int i=0;i<8;i++)
                    bm.pixels[(16*y+j)*bm.w+x*8+i]=mark(cell.ch,i,j)?fg:bg;
            }
            if(progress)*progress=++done*100/out.h;
        }
    };
    array<thread,3> pool;
    unsigned count=clamp(thread::hardware_concurrency(),1u,4u);
    try{for(unsigned i=1;i<count;i++)pool[i-1]=thread(run);}catch(const system_error&){}
    run();
    for(auto& worker:pool)if(worker.joinable())worker.join();
    return cancelled()?Frame{}:std::move(out);
}
string encode(const Frame& frame){
    string raw="\033[0m";
    int fg=-1,bg=-1;
    auto number=[&](int n){raw+=to_string(n);};
    static const int order[]={0,4,2,6,1,5,3,7};
    for(int y=0;y<frame.h;y++){
        // Full-width pictures stream continuously. Narrow art explicitly ends rows.
        if(y && frame.w<80)raw+="\r\n";
        for(int x=0;x<frame.w;x++){
            auto [ch,f,b]=frame.cells[y*frame.w+x];
            bool changeF=ch!=32&&fg!=f,changeB=ch!=219&&bg!=b;
            if(changeF||changeB){
                raw+="\033[";
                if(changeF){
                    if(frame.rich)raw+="38;5;",number(f);
                    else{
                        if(fg<0||((fg^f)&8)){
                            if(f&8)raw+="1;";
                            else if(fg>=8){raw+="0;";bg=0;changeB=ch!=219&&b!=0;}
                        }
                        number(30+order[f&7]);
                    }
                    fg=f;
                }
                if(changeB){
                    if(changeF)raw+=';';
                    if(frame.rich)raw+="48;5;",number(b);
                    else number(40+order[b]);
                    bg=b;
                }
                raw+='m';
            }
            // SyncTERM scrolls immediately when a full screen ends in the
            // bottom right. Inhibit autowrap for that cell only.
            bool guard=frame.w>=80 && frame.h>=25 && y==frame.h-1 && x==frame.w-1;
            if(guard)raw+="\033[?7l";
            raw+=char(ch);
            if(guard)raw+="\033[?7h";
        }
    }
    return raw+"\033[0m";
}
}

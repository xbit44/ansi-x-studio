#pragma once
#include "layers.h"
#include <cmath>
#include <cctype>
#include <string_view>
namespace ax {
inline constexpr const char* looks5[]={"Original","Subtle","Vivid","Smooth","Metallic","Neon","Atmospheric","Retro Glow","Custom"};
inline constexpr const char* knobs5[]={"Strength","Vibrance","Contrast","Highlights","Shadows","Smoothness","Depth","Warmth","Color spread","Edge emphasis","Glow","Black level","Substitution","Direction","Intensity","Shadow depth","Highlight","Radius","Light R","Light G","Light B"};
inline constexpr const char* profiles5[]={"Auto","Generic ANSI","Spitfire","Spitfire-X","Synchronet"};
using Knobs5=std::array<int,21>;
struct Grade {
    int look=0;
    Knobs5 k={50,0,0,0,0,0,0,0,0,0,0,0,50,7,60,40,60,65,255,235,190};
    bool shade=false,light=false,directional=false;
    int px=30,py=18;
};
struct Effect5 {
    Grade grade[3];
    bool linked=true,on=true,combine=false;
    Box area{};
    Grade& at(int rich){return grade[linked?0:int(rich)];}
    const Grade& at(int rich)const{return grade[linked?0:int(rich)];}
};
struct Guard5 {Box area; int mask=3; bool protect=true;};
struct Match5 {int from=0,to=0,parts=1,tolerance=0;Box area{};bool swap=false;};
struct Effects {
    std::vector<Effect5> stack;
    std::vector<Guard5> guards;
    std::vector<Match5> maps;
    bool text=true,black=true,blink=false;
    int profile=0,optimization=0,target=0,baud=115200;
    std::string tokens;
    bool active()const{return !stack.empty()||!maps.empty()||optimization;}
};
inline bool enhanced5(const Options& o){return o.effects&&o.effects->active();}
struct Variation5 {std::string name;Options options;bool favorite=false;};
struct Library5 {std::vector<Variation5> items;};
inline bool covers5(Box b,int x,int y){return !b.w||(x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h);}
inline bool word5(int c){return c<128&&std::isalnum(c);}
inline bool shade5(int ch){return (ch>=176&&ch<=178)||(ch>=219&&ch<=223);}
inline bool rules5(std::string_view s){
    for(size_t i=0;i<s.size();i++){
        unsigned c=uint8_t(s[i]);
        if(c==27){
            if(++i>=s.size()||s[i]!='[')return true;
            while(++i<s.size()&&((s[i]>='0'&&s[i]<='9')||s[i]==';'||s[i]=='?')){}
            // importGrid already rejected all CSI t forms except valid CT24BC colors.
            if(i>=s.size()||std::string_view("mtHfABCDEFGdsuJKXbhl").find(s[i])==s.npos)return true;
        }else if(c<32&&c!=2&&c!=3&&c!=9&&c!=10&&c!=13&&c!=8)return true;
        else if(c=='@'&&i+1<s.size()&&word5(uint8_t(s[i+1])))return true;
    }
    return false;
}
struct Marks5 {
    std::vector<unsigned char> mask,change;
    bool commands=false;
    int matched=0;
};
inline Marks5 masks5(const Frame& f,const Effects& e){
    Marks5 out;out.mask.resize(f.cells.size());out.change.resize(f.cells.size());
    for(int y=0;y<f.h;y++){
        std::string row;for(int x=0;x<f.w;x++)row+=char(f.cells[y*f.w+x].ch);
        auto lock=[&](int a,int b){for(int i=a;i<b;i++)out.mask[y*f.w+i]|=7;out.commands=true;};
        for(int x=0;x<f.w;x++){
            auto& m=out.mask[y*f.w+x];auto c=f.cells[y*f.w+x];
            if(e.text&&word5(c.ch)){
                m|=3;
                for(int dir:{-1,1})for(int j=x+dir;j>=0&&j<f.w&&std::ispunct(uint8_t(row[j]));j+=dir)
                    out.mask[y*f.w+j]|=3;
            }
            if(c.ch==1&&x+1<f.w)lock(x,x+2);
            if(c.ch=='@'&&x+1<f.w&&word5(uint8_t(row[x+1]))){
                auto j=row.find('@',x+1);lock(x,j==row.npos?f.w:int(j+1));
            }
            if((e.profile==0||e.profile==2||e.profile==3)&&c.ch=='|'&&x+2<f.w&&
                std::isdigit(uint8_t(row[x+1]))&&std::isdigit(uint8_t(row[x+2])))lock(x,x+3);
            if((e.profile==0||e.profile==2||e.profile==3)&&c.ch=='%'&&x+1<f.w&&word5(uint8_t(row[x+1]))){
                auto j=row.find('%',x+1);lock(x,j==row.npos?x+2:int(j+1));
            }
        }
        for(size_t a=0;a<e.tokens.size();){
            auto b=e.tokens.find(',',a);auto token=e.tokens.substr(a,b-a);
            if(!token.empty())for(auto j=row.find(token);j!=row.npos;j=row.find(token,j+token.size()))lock(int(j),int(j+token.size()));
            if(b==e.tokens.npos)break;
            a=b+1;
        }
        for(int x=0;x<f.w;x++){
            int i=y*f.w+x;auto& m=out.mask[i];
            if(!(m&4))for(auto& g:e.guards)if(covers5(g.area,x,y))m=uint8_t(g.protect?m|g.mask:m&~g.mask);
            if(f.cells[i].blink&&!e.blink)m|=3;
        }
    }
    return out;
}
inline int difference5(int a,int b){
    auto p=palette(a,true),q=palette(b,true);int n=0;
    for(int s:{0,8,16}){int v=int(p>>s&255)-int(q>>s&255);n+=v*v;}
    return n;
}
inline int closest5(int r,int g,int b,int limit){
    if(limit==rgbTag)return direct(r,g,b);
    int best=INT_MAX,choice=0;
    auto test=[&](int n){
        auto c=palette(n,true);
        int dr=r-int(c>>16),dg=g-int(c>>8&255),db=b-int(c&255);
        int score=dr*dr*3+dg*dg*4+db*db*2;
        if(score<best){best=score;choice=n;}
    };
    if(limit==256){
        auto level=[](int x){return x<48?0:std::clamp((x-35)/40,1,5);};
        test(16+36*level(r)+6*level(g)+level(b));test(232+std::clamp(((3*r+4*g+2*b)/9-3)/10,0,23));
    }else for(int n=0;n<limit;n++)test(n);
    return choice;
}
inline int luma5(int n){
    auto c=palette(n,true);return ((c>>16)*3+(c>>8&255)*6+(c&255))/10;
}
inline void enhance5(Frame& f,const Options& o,Marks5* report=nullptr){
    if(!o.effects)return;
    const auto& e=*o.effects;auto marks=masks5(f,e);
    const auto base=f.cells;
    const int w=f.w,h=f.h,lim=colorsFor(o.rich),bgl=colorsFor(o.rich,o.ice?16:8);
    for(auto& layer:e.stack){
        if(!layer.on)continue;
        auto& g=layer.at(o.rich);auto& k=g.k;
        auto region=layer.area;
        int top=region.w?region.y:0,left=region.w?region.x:0;
        int bottom=region.w?std::min(h,region.y+region.h):h,right=region.w?std::min(w,region.x+region.w):w;
        auto input=layer.combine?f.cells:base;
        for(int y=top;y<bottom;y++)for(int x=left;x<right;x++){
            int i=y*w+x,mask=marks.mask[i];if((mask&3)==3)continue;
            auto src=input[i];auto& cell=f.cells[i];
            cell=src;
            if(!g.look||!k[0])continue;
            int u=(x-left)*100/std::max(1,right-left-1),v=(y-top)*100/std::max(1,bottom-top-1);
            int dx=u-g.px,dy=v-g.py;
            static constexpr int vx[]={0,1,1,1,0,-1,-1,-1},vy[]={-1,-1,0,1,1,1,0,-1};
            int lighting=0;
            if(g.light){
                int exposure=g.directional?((u-50)*vx[k[13]]+(v-50)*vy[k[13]]):
                    100-int(std::sqrt(double(dx*dx+dy*dy))*125/std::max(1,k[17]));
                lighting=std::clamp(exposure,-100,100)*k[14]/100;
                lighting=lighting*(lighting>0?k[16]:k[15])/65;
            }
            auto paint=[&](bool paper){
                int n=paper?src.bg:src.fg,limit=paper?bgl:lim;
                if(mask&(paper?2:1))return n;
                int l=luma5(n);if(!l&&e.black)return n;
                auto lum=[&](int a,int b){
                    auto c=input[std::clamp(b,0,h-1)*w+std::clamp(a,0,w-1)];
                    return luma5(paper?c.bg:c.fg);
                };
                int a=lum(x-1,y),b=lum(x+1,y),t=lum(x,y-1),d=lum(x,y+1);
                int avg=(a+b+t+d)/4,edge=l-avg;
                int lift=0,sat=0,blue=0,contrast=0;
                switch(g.look){
                case 1: lift=(52-v)/3-edge/7;break;
                case 2: sat=60;contrast=35;lift=22+edge/6;break;
                case 3: lift=-edge*3/4;break;
                case 4:{
                    int band=std::abs((v+u/4)%44-20);
                    lift=(band<8?130-band*14:46-band*5)+(b-a+d-t)/5;
                    sat=-30;blue=24;contrast=25;break;}
                case 5:sat=90;lift=(l>80?56:10)+std::max(0,-edge)*2/3;contrast=32;break;
                case 6:lift=35-v*4/5+(d-t)/4;blue=48-v/5;sat=-14;break;
                case 7:lift=28+std::max(0,-edge)/2-(y%2)*25;blue=-32;sat=25;break;
                default:break;
                }
                // Classic VGA has large gaps between neighboring colors. Push
                // highlights across one step without changing the cell shape.
                if(!o.rich){
                    if(g.look==1)lift+=std::clamp(-edge*2,-64,96)+std::max(0,23-v);
                    if(g.look==2)lift+=l<172?90:24;
                    if(g.look==3)lift-=edge*2;
                    if(g.look==6)lift+=(50-v)*2;
                    if(g.look==7)lift+=std::max(0,92-v)+std::max(0,-edge)/2;
                }
                lift+=(k[3]*l+k[4]*(255-l))/310+((k[9]-k[5])*edge+k[6]*(b-a+d-t)/2)/100+
                    k[10]*std::max(l/4,-edge)/100+k[11]*(255-l)/255;
                int steps=std::max(1,100+k[8]);
                auto p=palette(n,true);
                auto channel=[&](int j){
                    int c=int(p>>(16-8*j)&255);
                    int delta=(c-l)*(sat+k[1])/100+(contrast+k[2])*(l-120)/100+
                        (j-1)*(blue-k[7]/2)+lift+lighting*(lighting>0?k[18+j]:220)/220;
                    int out=std::clamp(c+delta*k[0]/100,0,255);
                    if(steps<100)out=std::min(255,(out+50/steps)/(100/steps)*(100/steps));
                    else if(steps>100)out=std::clamp(out+(out-128)*(steps-100)/160,0,255);
                    return out;
                };
                int result=closest5(channel(0),channel(1),channel(2),limit);
                if(!o.rich&&l&&!result&&e.black)return n;
                return result;
            };
            cell.fg=paint(false);cell.bg=paint(true);
            if(!o.rich&&g.shade&&!mask&&!cell.blink&&shade5(src.ch)&&
                k[12]*k[0]>(x*37+y*73)%100*100){
                int level=std::clamp((luma5(cell.fg)+luma5(src.fg)+lighting+u/3-v/3)/2,0,255);
                if(src.ch>=176&&src.ch<=178)cell.ch=uint8_t(176+level/86);
                else if(src.ch==219&&level<150&&cell.fg!=cell.bg)cell.ch=178;
            }
        }
    }
    for(int i=0;i<w*h;i++){
        int x=i%w,y=i/w;auto& c=f.cells[i];int mask=marks.mask[i];auto before=c;
        bool used=false;
        for(auto& r:e.maps){
            if(!covers5(r.area,x,y))continue;
            auto set=[&](bool bg){
                int bit=bg?2:1;if(!(bit&r.parts)||(mask&bit))return;
                auto from=bg?before.bg:before.fg;
                if(!r.swap&&(r.tolerance?difference5(from,r.from)>r.tolerance*r.tolerance*3:o.rich==True24?difference5(from,r.from)!=0:from!=r.from))return;
                auto& dest=bg?c.bg:c.fg;
                dest=mappedInk(r.swap?(bg?before.fg:before.bg):r.to,bg?bgl:lim);used=true;
            };
            set(false);set(true);
        }
        if(used){marks.change[i]|=2;marks.matched++;}
        if(e.optimization&&x&&!(mask&4)){
            auto prev=f.cells[i-1];int threshold=e.optimization==1?1800:8000;
            if(!(mask&1)&&difference5(c.fg,prev.fg)<threshold)c.fg=prev.fg;
            if(!(mask&2)&&(!e.black||luma5(c.bg))&&difference5(c.bg,prev.bg)<threshold)c.bg=prev.bg;
        }
        if(base[i].ch!=c.ch)marks.change[i]|=1;
    }
    if(report)*report=std::move(marks);
}
}

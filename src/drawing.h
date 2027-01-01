#pragma once
#include "artboard.h"
namespace ax {
inline void move51(const Frame& f,Painter& p,int dx,int dy,int flip=0){
    auto b=p.selection;
    if(!b.w)return;
    dx=std::clamp(dx,-b.x,f.w-b.x-b.w);dy=std::clamp(dy,-b.y,f.h-b.y-b.h);
    p.stroke.clear();
    for(int y=0;y<b.h;y++)for(int x=0;x<b.w;x++)
        p.stroke[(b.y+y)*f.w+x+b.x]={{32,7,0},15};
    for(int y=0;y<b.h;y++)for(int x=0;x<b.w;x++){
        auto c=f.cells[(b.y+y)*f.w+x+b.x];
        if(flip)c.ch=flip51(c.ch,flip==1);
        p.stroke[(b.y+dy+(flip==2?b.h-y-1:y))*f.w+b.x+dx+(flip==1?b.w-x-1:x)]={c,15};
    }
    p.selection.x+=dx;p.selection.y+=dy;
    p.cx+=dx;p.cy+=dy;p.startX+=dx;p.startY+=dy;
}
inline void type51(const Frame& f,Painter& p,const Style51& st,std::string text,bool place=false){
    Box b=p.selection.w?p.selection:Box{0,0,f.w,f.h};
    int x=p.cx,y=p.cy;
    if(place&&p.selection.w){x=b.x;y=b.y;}
    int step=(st.large?8:1)+st.spacing,down=(st.large?16:1)+st.spacing;
    int origin=x;
    if(place&&st.align&&!st.vertical)
        x+=std::max(0,(b.x+b.w-x-int(text.find('\n')==text.npos?text.size():text.find('\n'))*step)*st.align/2);
    auto read=[&](int i){return p.stroke.count(i)?p.stroke[i].cell:f.cells[i];};
    auto put=[&](int u,int v,int ch,bool shadow){
        if(!covers5(b,u,v))return;
        int i=v*f.w+u;
        Cell c=st.keep?read(i):p.ink;
        c.ch=uint8_t(ch);
        if(st.pattern)c.fg=st.tint(p.ink,u-b.x,v-b.y,b,f.rich);
        if(st.accent&&u>b.x&&read(i-1).ch=='[')c.fg=uint8_t(st.accent);
        if(shadow)c.fg=8;
        p.stroke[i]={c,st.keep&&!st.pattern&&!shadow&&!st.accent&&!p.stroke.count(i)?1:p.mask};
    };
    for(unsigned char ch:text){
        if(ch=='\r')continue;
        if(ch=='\n'){x=origin;y+=down;continue;}
        if(ch=='\t')ch=' ';
        if(ch<32&&ch!=2&&ch!=3)continue;
        if(x>=b.x+b.w&&st.wrap){x=b.x;y+=down;}
        if(y>=b.y+b.h||x>=b.x+b.w)break;
        if(st.insert&&!st.large){
            for(int j=b.x+b.w-1;j>x;j--)p.stroke[y*f.w+j]={read(y*f.w+j-1),15};
        }
        for(int v=0;v<(st.large?16:1);v++)for(int u=0;u<(st.large?8:1);u++){
            if(st.large&&!glyph(ch,u,v))continue;
            if(st.shadow)put(x+u+1,y+v+1,176,true);
            put(x+u,y+v,st.large?219:ch,false);
        }
        if(st.vertical)y+=down;else x+=step;
    }
    if(x>=b.x+b.w&&st.wrap&&y+down<b.y+b.h){x=b.x;y+=down;}
    p.cx=std::clamp(x,b.x,b.x+b.w-1);p.cy=std::clamp(y,b.y,b.y+b.h-1);
}
inline void replace51(const Frame& f,Painter& p,std::string word,std::string replacement,int casing){
    Box b=p.selection.w?p.selection:Box{0,0,f.w,f.h};
    if(!casing&&word.empty())throw std::runtime_error("Type the text to find.");
    for(int y=b.y;y<b.y+b.h;++y){
        std::string row;
        for(int x=0;x<b.w;x++)row+=char(f.cells[y*f.w+b.x+x].ch);
        if(casing){
            for(char& c:row)if(uint8_t(c)<128)c=char(casing==1?std::toupper(c):std::tolower(c));
        }else{
            for(auto k=row.find(word);k!=row.npos;k=row.find(word,k+replacement.size())){
                if(replacement.size()>word.size()&&row.find_last_not_of(' ')!=row.npos&&
                    row.find_last_not_of(' ')+replacement.size()-word.size()>=size_t(b.w))
                    throw std::runtime_error("Replacement would cut text off the right edge. Widen the selection.");
                row.replace(k,word.size(),replacement);row.resize(b.w,' ');
            }
        }
        for(int x=0;x<b.w;x++){
            int i=y*f.w+x+b.x;auto c=f.cells[i];
            if(c.ch!=uint8_t(row[x])){c.ch=uint8_t(row[x]);p.stroke[i]={c,1};}
        }
    }
}
struct Keys51 {
    int profile=0,set=0;
    bool strip=false,tray=true,hidden=false;
    std::array<std::array<int,10>,4> codes{{
        {{218,191,192,217,196,179,195,180,194,193}},
        {{201,187,200,188,205,186,204,185,203,202}},
        {{176,177,178,219,220,223,221,222,254,249}},
        {{197,206,216,215,213,184,212,190,198,181}}
    }};
    std::string bindings="PTLBRISF";
    std::string bytes(){
        Stream4 s;s.magic("AXKEYS1");stream(s);return s.data;
    }
    void stream(Stream4& s){
        s.num(profile,0,2);s.num(set,0,3);s.flag(strip);s.flag(tray);s.flag(hidden);
        for(auto& group:codes)for(int& n:group)s.num(n,32,255);
        s.str(bindings,8);require4(bindings.size()==8);
        std::set<char> unique;
        for(auto ch:bindings)if(ch<'A'||ch>'Z'||!unique.insert(ch).second)
            throw std::runtime_error("Assign each tool a different letter A-Z.");
    }
    void load(const std::string& data){Stream4 s(data);s.magic("AXKEYS1");Keys51 k;k.stream(s);s.end();*this=k;}
};
inline std::string cellInfo51(const Frame* f,const Painter& p){
    if(!f||p.cx<0||p.cy<0||p.cx>=f->w||p.cy>=f->h)return {};
    auto c=f->cells[p.cy*f->w+p.cx];
    return "Col "+std::to_string(p.cx+1)+"  Row "+std::to_string(p.cy+1)+"   CP437 "+std::to_string(c.ch)+
        "   FG "+(c.fg>=rgbTag?hexColor(c.fg):std::to_string(c.fg))+"  BG "+(c.bg>=rgbTag?hexColor(c.bg):std::to_string(c.bg))+(c.blink?"  Blink on":"  Blink off");
}
inline void shiftLayer51(Sheet& sh,int width,int height,int dx,int dy){
    editable(sh);auto next=std::make_shared<Layer>();
    for(auto& [i,p]:*sh.marks){
        int x=i%width+dx,y=i/width+dy;
        if(x<0||x>=width||y<0||y>=height)throw std::runtime_error("Move would clip the layer. Enlarge the canvas first.");
        (*next)[y*width+x]=p;
    }
    sh.marks=next;
}
inline void merge51(Book& b,int top,const Options& o){
    if(!top)throw std::runtime_error("Select a layer above the bottom layer.");
    auto& a=b.sheets[top-1];auto& c=b.sheets[top];
    editable(a);editable(c);
    if(a.effect||c.effect)throw std::runtime_error("Clear the layer effects first, or flatten the visible artwork.");
    auto marks=std::make_shared<Layer>(*a.marks);
    for(auto& [i,p]:*c.marks){auto& v=(*marks)[i];applyPatch(v.cell,p,o);v.mask|=p.mask;}
    a.marks=marks;b.sheets.erase(b.sheets.begin()+top);b.index=top-1;
}
} // namespace ax

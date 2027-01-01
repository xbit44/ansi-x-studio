#pragma once
#include "projects.h"
#include <functional>
namespace ax {
struct Surface {
    using Color=uint32_t;
    static constexpr Color base=0x111519,bar=0x1a1e23,section=0x292e35,ink=0xf0f4fb,muted=0xbac5d3,edge=0x45505b,cyan=0x39e3ee;
    std::function<void(int,int,int,int,Color)> rect;
    std::function<void(int,int,int,int,const std::string&,Color)> text;
    struct Hit{int x,y,w,h,id;};
    std::vector<Hit>* hits=nullptr;
    int unit=1;
    void hit(int x,int y,int w,int h,int id){if(hits)hits->push_back({x,y,w,h,id});}
    void border(int x,int y,int w,int h,Color c){
        rect(x,y,w,1,c);rect(x,y+h-1,w,1,c);rect(x,y,1,h,c);rect(x+w-1,y,1,h,c);
    }
    void button(int x,int y,int w,int h,int id,std::string label,bool on=false){
        rect(x,y,w,h,on?cyan:bar);border(x,y,w,h,on?cyan:edge);
        text(x,y,w,h,label,on?base:ink);hit(x,y,w,h,id);
    }
    void character(int x,int y,int w,int h,Cell c){
        rect(x,y,w,h,palette(c.bg,true));
        Color fg=palette(c.fg,true);
        for(int j=0;j<16;j++)for(int i=0;i<8;){
            if(!glyph(c.ch,i,j)){i++;continue;}
            int l=i;while(i<8&&glyph(c.ch,i,j))i++;
            rect(x+l*w/8,y+j*h/16,std::max(1,i*w/8-l*w/8),std::max(1,(j+1)*h/16-j*h/16),fg);
        }
    }
    static int pick(const std::vector<Hit>& list,int x,int y){
        for(auto a:list)if(x>=a.x&&y>=a.y&&x<a.x+a.w&&y<a.y+a.h)return a.id;
        return -1;
    }
};
inline std::vector<int> inks(const Options& o,const Painter& p,const Frame* f){
    // The paged palette lists indexed swatches. RGB is chosen by picker or HEX.
    const int limit=o.rich?256:(p.background&&!o.ice?8:16);
    std::vector<int> result;
    auto add=[&](int i){
        i=mappedInk(i,o.rich==True24?rgbTag:limit);
        if(std::find(result.begin(),result.end(),i)==result.end())result.push_back(i);
    };
    if(o.swatches==4&&f){
        std::set<int> seen;
        for(auto c:f->cells){seen.insert(c.fg);seen.insert(c.bg);}
        result.assign(seen.begin(),seen.end());
    }else if(o.swatches==5){for(auto i:o.favorites)add(i);}
    else if(o.swatches==3){
        for(int i:{0,8,7,15})add(i);
        if(o.rich)for(int i=232;i<256;i++)add(i);
    }else{
        for(int i=o.swatches==2&&o.rich?16:0;i<(o.swatches==1?16:o.swatches==2?std::min(232,limit):limit);i++)add(i);
    }
    return result;
}
inline int inspector4(Surface& s,int width,const Painter& p,const Options& o,const Frame* frame,bool tray=true,bool insert=false){
    int x=12,y=0,w=width-24;
    auto head=[&](const std::string& title){
        s.rect(0,y,width,27,s.section);s.text(x,y,w,27,title,s.ink);y+=34;
    };
    auto btn=[&](int i,int total,int id,const std::string& str,bool on=false){
        s.button(x+i*w/total,y,w/total-3,26,id,str,on);
    };
    static const char* tools[]={"Pencil","Eraser","Text","Picker","Selection","Line","Box","Fill"};
    head(std::string(tools[p.tool])+(p.tool==Type?(insert?"   /   Insert":"   /   Overwrite"):"   /   Settings"));
    if(p.tool==Type){btn(0,1,62,"Text options and placement");y+=30;btn(0,2,66,"Replace text");btn(1,2,67,"Paste text");y+=30;}
    if(p.tool==DrawBox){btn(0,1,63,"Border options and title");y+=30;}
    if(p.tool==Flood){btn(0,1,64,"Fill options and patterns");y+=30;}
    if(p.tool==SelectBox){
        btn(0,2,68,"Flip horizontal");btn(1,2,69,"Flip vertical");y+=30;
        btn(0,3,62,"Text");btn(1,3,63,"Border");btn(2,3,64,"Fill");y+=30;
    }
    if(p.tool==Erase||p.tool==SelectBox){
        btn(0,3,9,"Restore",!p.clear);btn(1,3,10,"Clear",p.clear);btn(2,3,52,"Erase");y+=32;
    }
    head("Ink and paper");
    for(int i=0;i<2;i++){
        auto n=mappedInk(i?p.ink.bg:p.ink.fg,colorsFor(o.rich,i&&!o.ice?8:16));
        btn(i,2,11+i,std::string(i?"    BG  ":"    FG  ")+(o.rich==True24?hexColor(palette(n,true)):std::to_string(n)),p.background==bool(i));
        s.rect(x+i*w/2+7,y+5,16,16,palette(n,true));s.border(x+i*w/2+7,y+5,16,16,s.edge);
    }
    y+=31;
    if(o.rich==True24){btn(0,1,17,p.background?"Choose background RGB / HEX":"Choose foreground RGB / HEX");y+=30;}
    auto colors=inks(o,p,frame);
    int page=std::min(p.inkPage,std::max(0,(int(colors.size())-1)/32));
    for(int i=0;i<32&&i+page*32<int(colors.size());i++){
        int n=colors[i+page*32],l=x+i%16*w/16,t=y+i/16*22,b=w/16-1;
        s.rect(l,t,b,20,palette(n,true));s.hit(l,t,b,20,n>=rgbTag?5000+i:100+n);
        if(n==mappedInk(p.background?p.ink.bg:p.ink.fg,colorsFor(o.rich,p.background&&!o.ice?8:16))){
            s.border(l,t,b,20,0xffffff);s.border(l+1,t+1,b-2,18,0);
        }
    }
    if(colors.empty())s.text(x,y,w,22,"Add a favorite below",s.muted);
    y+=colors.size()>16?46:24;
    if(colors.size()>32){
        btn(0,3,13,"<");s.text(x+w/3,y,w/3,26,std::to_string(page+1)+" / "+std::to_string((colors.size()+31)/32),s.muted);
        btn(2,3,14,">");y+=30;
    }
    btn(0,2,15,o.ice?"iCE active":p.ink.blink?"Blink on":"Blink off",p.ink.blink&&!o.ice);
    btn(1,2,16,"Advanced",p.details);y+=32;
    if(p.details){
        btn(0,2,65,"Artwork layers");btn(1,2,71,"Keyboard");y+=30;
        btn(0,1,73,"Toggle F-key reference");y+=30;
        const char* titles[]={"Auto","DOS","Cube","Grays","In use","Favorites"};
        for(int i=0;i<6;i++){btn(i%3,3,20+i,titles[i],o.swatches==i);if(i%3==2)y+=30;}
        btn(0,1,26,"Add / remove current favorite");y+=32;
    }
    btn(0,1,70,std::string(tray?"-   ":"+   ")+"CP437   /   "+std::to_string(p.ink.ch));y+=30;
    if(tray){
    for(int i=0;i<32;i++){
        int l=x+i%16*w/16,t=y+i/16*24,b=w/16-1,k=p.bank+i;
        Cell c{uint8_t(k),7,0};
        if(k==p.ink.ch){c.fg=mappedInk(p.ink.fg,colorsFor(o.rich));c.bg=mappedInk(p.ink.bg,colorsFor(o.rich,o.ice?16:8));}
        s.character(l+(b-10)/2,t+2,10,19,c);s.hit(l,t,b,23,400+k);
        if(k==p.ink.ch)s.border(l,t,b,23,s.cyan);
    }
    y+=50;btn(0,3,30,"<");btn(1,3,32,"Blocks");btn(2,3,31,">");y+=33;
    }
    head("Apply Changes");
    const char* flags[]={"Character","Foreground","Background","Blink"};
    for(int i=0;i<4;i++){btn(i%2,2,40+i,flags[i],(p.mask&(1<<i))!=0);if(i%2)y+=30;}
    y+=2;btn(0,2,50,"Copy");btn(1,2,51,p.pasting?"Apply paste":"Paste",p.pasting);y+=30;
    btn(0,2,53,"Standard",!p.transparent);btn(1,2,54,"Transparent",p.transparent);y+=32;
    btn(0,1,55,o.visible?"Touch-ups visible":"Touch-ups hidden",o.visible);y+=34;
    s.text(x,y,w,22,p.pasting?"Arrows move   Enter applies   Esc cancels":
        "Column "+std::to_string(p.cx+1)+"   /   Row "+std::to_string(p.cy+1),s.muted);
    return y+28;
}
}

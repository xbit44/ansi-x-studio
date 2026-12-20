#pragma once
#include "drawing.h"
namespace ax {
// Forms use the same logical pixels, event loop and image renderer on both desktops.
struct Form51 {
    bool closed=false,accepted=false,showOriginal=false,off=false,dirty=true;
    int drag=-1,focus=-1,hover=-1;
    bool selectAll=false;
    std::vector<Surface::Hit> hits;
    std::function<void(const Image&,int,int,int,int)> bitmap;
    std::function<void()> preview,help;
    std::function<void(int)> extra;
    std::function<void(Surface&)> overlay;
    std::string name,note,instruction,ok="Apply";
    Frame frame;
    struct Row {
        std::string label,value,hint;
        std::vector<std::string> list;
        int lo,hi,index;
    };
    std::vector<Row> rows;
    std::vector<std::string> actions;
    explicit Form51(std::string title,std::string tip):name(title),instruction(tip){}
    int field(std::string label,std::string value,std::string hint,int lo=-1,int hi=64){
        rows.push_back({label,value,hint,{},lo,hi,0});return int(rows.size())-1;
    }
    int number(std::string label,int value,int lo,int hi,std::string hint){
        return field(label,std::to_string(value),hint,lo,hi);
    }
    int choice(std::string label,int i,std::vector<std::string> list,std::string hint){
        field(label,"",hint);rows.back().list=std::move(list);
        rows.back().index=i;return int(rows.size())-1;
    }
    int toggle(std::string label,bool b,std::string hint){return choice(label,b,{"Off","On"},hint);}
    int value(int i)const{
        auto& r=rows.at(i);
        if(!r.list.empty())return r.index;
        if(r.value.empty()||r.value.size()>6||r.value.find_first_not_of("0123456789")!=std::string::npos||
           std::stoi(r.value)<r.lo||std::stoi(r.value)>r.hi)
            throw std::runtime_error(r.label+" needs "+std::to_string(r.lo)+" to "+std::to_string(r.hi)+".");
        return std::stoi(r.value);
    }
    void refresh(){
        if(!dirty)return;
        dirty=false;note.clear();
        for(int i=0;i<int(rows.size());i++)if(rows[i].lo>=0)value(i);
        if(preview)preview();
    }
    bool valid=true;
    void check(){
        if(!dirty)return;
        try{refresh();valid=true;}catch(std::exception& e){note=e.what();valid=false;dirty=false;}
    }
    void draw(Surface& s){
        hits.clear();s.hits=&hits;check();
        s.rect(0,0,1100,676,s.bar);s.rect(16,60,638,490,s.base);
        s.text(16,10,638,35,name,s.cyan);s.text(665,10,420,35,"SETTINGS",s.muted);
        if(valid&&frame.w){
            auto& im=frame.display(off);
            double k=std::min(616./im.w,464./im.h);
            int w=std::max(1,int(im.w*k)),h=std::max(1,int(im.h*k));
            bitmap(im,335-w/2,305-h/2,w,h);
            s.text(16,550,638,28,std::to_string(frame.w)+" x "+std::to_string(frame.h)+"     "+usage51(frame,frame.rich),s.muted);
        }
        int y=58;
        for(int i=0;i<int(rows.size());i++,y+=36){
            auto& r=rows[i];bool active=i==focus;
            s.text(658,y,165,30,r.label,active?s.cyan:s.ink);
            if(r.list.empty()){
                s.rect(827,y,252,30,s.base);s.border(827,y,252,30,active?s.cyan:s.edge);
                s.text(830,y,246,30,r.value+(active&&!selectAll&&off?"|":""),active&&selectAll?s.cyan:s.ink);
                s.hit(827,y,252,30,2*i);
            }else{
                s.button(827,y,32,30,2*i,"<");
                s.button(863,y,216,30,2*i+1,r.list.at(r.index)+"   >",active);
            }
        }
        for(int i=0;i<int(actions.size());i++)
            s.button(667+(i%3)*139,y+(i/3)*35,135,29,100+i,actions[i]);
        if(overlay)overlay(s);
        int k=hover>=0&&hover<int(rows.size())*2?hover/2:focus;
        s.text(14,579,1072,28,note.empty()?instruction:note,valid?s.muted:0xffad70);
        s.button(16,620,74,33,200,"Help");
        s.text(95,620,725,33,k<0?"Click a value or use Tab. Arrows change choices. Enter accepts.":rows[k].hint,s.cyan);
        s.button(825,620,115,33,201,"Cancel");s.button(946,620,134,33,202,ok,valid);
    }
    void cycle(int i,int dir){
        auto& r=rows.at(i);int n=int(r.list.size());
        if(n)r.index=(r.index+n+dir)%n;
        else if(r.lo>=0){
            int v=r.lo;try{v=value(i);}catch(...){}
            r.value=std::to_string(std::clamp(v+dir,r.lo,r.hi));selectAll=true;
        }
        dirty=true;
    }
    void action(int id,int,int,bool){
        if(id<0)return;
        if(id==200){if(help)help();return;}
        if(id==201){closed=true;return;}
        if(id==202){dirty=true;check();if(valid)accepted=closed=true;return;}
        if(id>=100){if(extra)extra(id-100);dirty=true;return;}
        focus=id/2;selectAll=true;
        if(!rows[focus].list.empty())cycle(focus,id%2?1:-1);
    }
    void key(int k,bool shift=false){
        if(k==27||k==13||k==-3){action(k==27?201:k==13?202:200,0,0,false);return;}
        if(k==9){hover=-1;int n=int(rows.size());if(n)focus=focus<0?(shift?n-1:0):(focus+n+(shift?-1:1))%n;selectAll=true;return;}
        if(focus<0)return;
        auto& r=rows[focus];
        if(k==-1||k==-2){cycle(focus,k==-1?-1:1);return;}
        if(!r.list.empty()){if(k==32)cycle(focus,1);return;}
        if(k!=8&&(k<32||k>126||(r.lo>=0&&(k<48||k>57))))return;
        if(selectAll)r.value.clear();else if(k==8&&!r.value.empty())r.value.pop_back();
        if(k!=8&&int(r.value.size())<(r.lo<0?r.hi:6))r.value+=char(k);
        selectAll=false;dirty=true;
    }
    void move(int x,int y){hover=Surface::pick(hits,x,y);}
    void wheel(int x,int y,int delta){move(x,y);if(hover>=0&&hover<100)cycle(hover/2,delta);}
};
} // namespace ax

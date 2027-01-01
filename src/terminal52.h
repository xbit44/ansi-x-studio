#pragma once
#include "surface.h"
#include <chrono>
#include <cmath>

namespace ax {
struct Terminal52 {
    using Clock=std::chrono::steady_clock;
    using Str=std::string;
    static Str n(int a){return std::to_string(a);}
    static constexpr int rates[]={0,300,600,1200,2400,4800,9600,14400,19200,28800,38400,57600,115200};
    static constexpr int sizes[]={25,24,43,50};
    Playback52 tape;
    Frame screen;
    bool iceSource,ignored,risky;int rich;bool ice,wrap=true,prompt=false,highlight=false;
    int cols=80,rows=25,font=0,speed=0,back=0,width=1100,height=676;
    bool full=false,closed=false,showOriginal=false,off=false,paused=false;
    int drag=-1,popup=0,focus=0,hover=-1,selected=-1;
    Str edit[2],note;
    std::function<void(const Image&,int,int,int,int)> bitmap;
    void* owner=nullptr;
    std::function<void()> fullscreen,help;
    std::function<bool(const Str&)> save;
    std::vector<Surface::Hit> hits;
    std::vector<Str> warnings;
    Clock::time_point last=Clock::now(),blink=last;
    double sent=0;
    bool blinking=false,dirty=true,mixed=false;
    size_t count=0;
    int extent=0,top=0,edgeRows=0;
    Terminal52(const Image& im,const Options& o,const Delivery& d,bool codes=false):
        tape(playback52(im,o,d)),iceSource(o.ice),ignored(im.ignoredControls),
        risky(codes||im.risky),rich(tape.frame.rich),ice(o.ice){
        mixed=d.mixed&&tape.frame.rich==True24;
        for(auto c:tape.frame.cells)blinking|=c.blink;
        restart();check();
    }
    // The ANSI writer emits CR/LF for widths below 80 and otherwise relies
    // on autowrap. Never pad an over-wide source into a rectangular history.
    int stride()const{return wrap?(tape.frame.w+cols-1)/cols:1;}
    int line(size_t i)const{
        auto w=tape.frame.w;
        if(w<80)return int(i/w)*stride()+(wrap?int(i%w)/cols:0);
        return wrap?int(i)/cols:0;
    }
    int column(size_t i)const{
        int x=int(tape.frame.w<80?i%tape.frame.w:i);
        return wrap?x%cols:std::min(x,cols-1);
    }
    bool done()const{return sent>=tape.bytes;}
    void seek(double bytes){
        sent=std::clamp(bytes,0.,double(tape.bytes));
        count=std::upper_bound(tape.ends.begin(),tape.ends.end(),size_t(sent))-tape.ends.begin();
        back=0;dirty=true;
    }
    void restart(){
        last=Clock::now();paused=false;
        seek(speed?0.:double(tape.bytes));
    }
    bool tick(){
        auto now=Clock::now();bool paint=false;
        if(!paused&&!done()){
            seek(sent+std::chrono::duration<double>(now-last).count()*rates[speed]/10.);
            paint=true;
        }
        last=now;
        if((blinking||iceSource)&&!ice&&now-blink>=std::chrono::milliseconds(blinkPhaseMs)){
            blink=now;off=!off;paint=dirty=true;
        }
        return paint;
    }
    void check(){
        warnings.clear();dirty=true;back=0;
        auto& f=tape.frame;edgeRows=0;
        for(int y=0;y<f.h&&f.w>=80;y++){
            auto c=f.cells[y*f.w+79];
            if(palette(c.bg,f.rich)||(c.ch!=32&&palette(c.fg,f.rich)))++edgeRows;
        }
        if(edgeRows)warnings.push_back("Rows using column 80: "+n(edgeRows)+". Check for wrap on 79-column boards.");
        if(f.w>=80&&f.h>1&&(!wrap||cols!=f.w))
            warnings.push_back("This file relies on wrapping at "+n(f.w)+" columns. Lines may join or overwrite the right edge.");
        else if(f.w>cols)warnings.push_back(wrap?"Wide lines wrap onto the next row.":"Wide lines overwrite the last column.");
        int used=line(f.cells.size()-1)+1+int(prompt);
        if(used>rows)warnings.push_back(n(used)+" rows on a "+n(rows)+"-row screen. Rows scrolled out of view: "+n(used-rows)+".");
        if(mixed)warnings.push_back("Mixed RGB requires a terminal supporting SyncTERM t codes.");
        if(f.rich==True24&&rich!=True24)warnings.push_back("24-Bit artwork needs TrueColor. Showing approximate palette colors.");
        else if(f.rich&&!rich)warnings.push_back("Indexed colors need ANSI-256. Showing approximate ANSI-16 colors.");
        if(iceSource&&!ice)warnings.push_back("This screen uses iCE. Bright backgrounds can blink in classic mode.");
        if(blinking&&ice)warnings.push_back("Blink becomes a bright background with iCE enabled.");
        if(ignored)warnings.push_back("Unsupported controls were ignored on import. Check the original before replacing it.");
        if(risky)warnings.push_back("Possible BBS commands. Check them on your board. This preview does not execute commands.");
    }
    void render(){
        if(!dirty)return;
        auto& f=tape.frame;
        int used=count?line(count-1)+1:0;
        extent=std::max(0,used+int(prompt&&done())-rows);
        back=std::min(back,extent);top=extent-back;
        screen.w=cols;screen.h=rows;screen.rich=rich;
        screen.cells.assign(cols*rows,{32,7,0});
        size_t start=f.w<80?size_t(top/stride())*f.w:size_t(top)*cols;
        for(size_t i=start;i<count;++i){
            int y=line(i)-top;if(y<0)continue;if(y>=rows)break;
            auto c=f.cells[i];
            if(rich<f.rich){c.fg=mappedInk(c.fg,colorsFor(rich));c.bg=mappedInk(c.bg,colorsFor(rich,ice?16:8));}
            if(iceSource&&!ice&&c.bg>=8&&c.bg<16){c.bg-=8;c.blink=true;}
            if(ice&&c.blink){if(c.bg<8)c.bg+=8;c.blink=false;}
            if(off&&c.blink)c.ch=32;
            screen.cells[y*cols+column(i)]=c;
        }
        if(prompt&&done()&&used-top<rows){
            Str text="Command [Q]uit > _";
            for(int x=0;x<std::min(cols,int(text.size()));x++)
                screen.cells[(used-top)*cols+x]={uint8_t(text[x]),11,0};
        }
        paintTerminal52(screen,font);dirty=false;
    }
    Str rate(int i)const{return i?n(rates[i])+" baud":"Instant";}
    Str duration()const{
        int b=rates[speed?speed:12];
        int ms=int(std::ceil(tape.bytes*10000./b));
        return n(ms/1000)+"."+n(1000+ms%1000).substr(1)+" s"+(speed?"":" at 115200");
    }
    void scroll(int dy){
        render();back=std::clamp(back+dy,0,extent);dirty=true;
        if(!done()){paused=true;}
    }
    void move(int x,int y){
        selected=-1;hover=Surface::pick(hits,x,y);
        if(drag==20)seek((x-16)*double(tape.bytes)/(width-32));
    }
    void wheel(int,int,int d){if(!popup)scroll(d*3);}
    void action(int id,int x,int y,bool){
        note.clear();hover=selected=-1;
        if(id>=100&&id<104){cols=80;rows=sizes[id-100];popup=0;check();return;}
        if(id>=110&&id<115){font=id-110;popup=0;dirty=true;return;}
        if(id>=120&&id<133){speed=id-120;popup=0;restart();return;}
        switch(id){
        case 1:case 2:case 3:case 4:case 5:popup=id;break;
        case 6:wrap=!wrap;check();break;
        case 7:prompt=!prompt;check();break;
        case 8:
            if(cols<80)note="Select a screen at least 80 columns wide to see column 80.";
            else highlight=!highlight;
            break;
        case 9:full=!full;popup=0;if(fullscreen)fullscreen();break;
        case 10:if(help)help();break;
        case 11:closed=true;break;
        case 12:restart();break;
        case 13:
            if(done()){if(!speed)speed=6;restart();}
            else {paused=!paused;last=Clock::now();}
            break;
        case 14:render();if(save&&save(capture52(screen)))note="Saved terminal screen as PNG.";break;
        case 15:popup=6;focus=0;edit[0]=edit[1]="";break;
        case 16:case 17:focus=id-16;break;
        case 18:{
            int w=edit[0].empty()?cols:std::stoi(edit[0]),h=edit[1].empty()?rows:std::stoi(edit[1]);
            if(w<1||w>320||h<1||h>200){note="Enter 1-320 columns and 1-200 rows.";return;}
            cols=w;rows=h;popup=0;check();break;}
        case 19:popup=0;break;
        case 20:if(speed){paused=true;drag=20;move(x,y);}break;
        case 21:rich=tape.frame.rich;popup=0;check();break;
        case 22:case 23:case 27:rich=id==27?True24:int(id==23);popup=0;check();break;
        case 24:ice=!ice;off=false;check();break;
        case 25:scroll(rows);break;
        case 26:scroll(-rows);break;
        default:break;
        }
    }
    void key(int k,bool shift=false){
        if(k==27){if(popup){popup=0;note.clear();}else action(full?9:11,0,0,false);return;}
        if(k==-3){action(10,0,0,false);return;}
        if(popup==6){
            auto& v=edit[focus];
            if(k==9)focus^=1;
            if(k>=48&&k<=57&&v.size()<3)v+=char(k);
            if(k==8&&!v.empty())v.pop_back();
            if(k==13)action(18,0,0,false);
            return;
        }
        if(!full&&k==9&&!hits.empty()){
            std::vector<int> tabs;
            for(auto h:hits)if(h.id!=20)tabs.push_back(h.id);
            if(tabs.empty())return;
            auto it=std::find(tabs.begin(),tabs.end(),selected);
            int len=int(tabs.size());
            int i=it==tabs.end()?(shift?len-1:0):(int(it-tabs.begin())+(shift?-1:1)+len)%len;
            selected=hover=tabs[i];note.clear();return;
        }
        if(!full&&k==13&&selected>0){action(selected,0,0,false);return;}
        if(popup){if(k==13)popup=0;return;}
        if(k==-4)action(9,0,0,false);
        if(k==32)action(13,0,0,false);
        if(k==-5||k==-6)scroll(k==-5?rows:-rows);
        if(k==-7||k==-8)scroll(k==-7?200000:-200000);
        if(k==-9||k==-10)scroll(k==-9?1:-1);
        if(k=='r'||k=='R')restart();
        if(k=='p'||k=='P')action(14,0,0,false);
    }
    void draw(Surface& s){
        hits.clear();s.hits=&hits;render();
        int w=width,h=height,bottom=h-97;
        s.rect(0,0,w,h,full?0:s.base);
        int avail=full?h:bottom-56;
        auto& im=screen.bitmap;
        double scale=std::min((w-(full?0:24))/double(im.w),double(avail)/im.h);
        int dx=std::max(1,int(im.w*scale)),dy=std::max(1,int(im.h*scale));
        int left=(w-dx)/2,y=(full?0:48)+(avail-dy)/2;
        bitmap(im,left,y,dx,dy);
        if(full)return;
        s.border(left-1,y-1,dx+2,dy+2,s.edge);
        if(highlight&&cols>=80)s.border(left+79*dx/cols,y,std::max(2,80*dx/cols-79*dx/cols),dy,0xffbf55);
        s.rect(0,0,w,40,s.bar);s.rect(0,bottom,w,97,s.bar);
        int x=12;
        auto btn=[&](int id,int len,Str label,bool on=false){
            s.button(x,6,len,28,id,label,on);
            if(id<=3)for(int i=0;i<4;i++)s.rect(x+len-16+i,18+i,7-2*i,1,s.muted);
            x+=len+6;
        };
        btn(1,100,n(cols)+" x "+n(rows)+"  ");btn(2,132,Str(fontNames[font])+"  ");
        btn(3,122,formatName(rich));btn(24,89,ice?"iCE":"Blink",ice);
        btn(6,77,"Wrap",wrap);btn(7,85,"Prompt",prompt);btn(8,103,"Column 80",highlight&&cols>=80);
        x=w-315;btn(9,144,"Full screen  F11");btn(10,68,"Help");btn(11,78,"Close");
        int by=bottom+37;
        s.text(10,bottom,w-20,24,n(int(tape.fileBytes))+" bytes    /    "+duration()+"     |     Artwork "+n(tape.frame.w)+" x "+n(tape.frame.h)+
            "     |     Rows "+n(top+1)+" - "+n(top+rows)+"     |     "+n(int(100*sent/tape.bytes))+"%",s.muted);
        s.rect(16,bottom+26,w-32,4,s.edge);
        s.rect(16,bottom+26,int((w-32)*sent/tape.bytes),4,s.cyan);
        s.hit(16,bottom+20,w-32,16,20);
        s.button(14,by,136,28,4,rate(speed)+"  ");
        for(int i=0;i<4;i++)s.rect(134+i,by+12+i,7-2*i,1,s.muted);
        s.button(156,by,108,28,13,done()?speed?"Replay":"Play 9600":paused?"Resume":"Pause",true);
        s.button(270,by,96,28,12,"Restart");
        s.button(390,by,86,28,25,"Page up");s.button(482,by,98,28,26,"Page down");
        s.button(w-358,by,196,28,5,warnings.empty()?"Compatibility check":"Check issues ("+n(int(warnings.size()))+")");
        if(!warnings.empty())s.rect(w-354,by+5,3,18,0xffbf55);
        s.button(w-156,by,142,28,14,"Save PNG");
        const char* tips[]={"","Choose a screen size or enter your own columns and rows.","Change how the terminal draws characters.",
            "Follow the artwork or simulate a caller with a different palette.","Choose a line speed to restart playback.",
            "Review columns 79 and 80, scrolling, colors and control codes.","Wrap to the next line or overwrite the right edge.",
            "Add a sample BBS prompt after the artwork.","Outline the 80th column. Use an 80-column screen or wider.",
            "F11 toggles full screen. Esc returns to this window.","Read the offline Terminal Preview guide.","Return to Studio without changing the artwork.",
            "Start over at the selected speed.","Space pauses or resumes. From Instant, play at 9600 baud.","Capture just the visible terminal at its native resolution."};
        Str status=!note.empty()?note:hover>0&&hover<=14?tips[hover]:
            hover==24?"Choose classic blinking text or iCE bright backgrounds.":
            hover==25||hover==26?"Scroll through rows that have already arrived. Scrolling pauses playback.":
            hover==20?"Drag here during timed playback to pause at a specific point.":!warnings.empty()?warnings.front():
            "Space to play or pause    /    Wheel to scroll    /    F11 for full screen    /    Esc to return";
        s.text(10,by+31,w-20,26,status,!warnings.empty()&&status==warnings.front()?0xffbf55:s.muted);
        auto ring=[&]{
            for(auto h:hits)if(h.id==selected)s.border(h.x-2,h.y-2,h.w+4,h.h+4,0xffbf55);
        };
        if(!popup){ring();return;}
        hits.clear();int ww=popup==5?820:562,hh=popup==5?416:popup==4?314:popup==3?244:204;
        int l=(w-ww)/2,t=(h-hh)/2;
        s.rect(l,t,ww,hh,s.bar);s.border(l,t,ww,hh,s.edge);
        const char* titles[]={"","Terminal size","Display font","Caller colors","Playback speed","Compatibility check","Custom terminal size"};
        s.text(l+12,t+10,ww-24,28,titles[popup],s.cyan);
        auto option=[&](int i,int id,Str label,bool on){
            int a=(ww-36)/3;
            s.button(l+20+i%3*a,t+49+i/3*40,a-6,33,id,label,on);
        };
        if(popup==1){
            for(int i=0;i<4;i++)option(i,100+i,"80 x "+n(sizes[i]),cols==80&&rows==sizes[i]);
            option(4,15,"Custom...",false);
        }else if(popup==2){
            for(int i=0;i<5;i++)option(i,110+i,i?fontNames[i]:"IBM VGA 8x16",i==font);
        }else if(popup==3){
            option(0,21,"Use artwork",false);option(1,22,"ANSI-16",!rich);option(2,23,"ANSI-256",rich==1);option(3,27,"24-Bit",rich==True24);
            s.text(l+10,t+136,ww-20,30,"Changes only the caller preview. Use Enhance to recolor art.",s.muted);
        }else if(popup==4){
            for(int i=0;i<13;i++)option(i,120+i,rate(i),i==speed);
        }else if(popup==5){
            auto& f=tape.frame;
            s.text(l+12,t+45,ww-24,26,Str(f.w<=79?"Fits 79 columns":f.w==80?"80 columns / check the right edge":"Wider than 80 columns")+
                "     |     "+n(f.h)+" artwork rows     |     "+n(rows)+" terminal rows",s.ink);
            s.text(l+12,t+74,ww-24,26,"ANSI playback    /    "+n(int(tape.bytes))+" bytes on the line    /    "+n(int(tape.fileBytes))+" bytes on disk",s.muted);
            int yy=t+114;
            for(auto& v:warnings){s.text(l+12,yy,ww-24,28,v,0xffbf55);yy+=30;}
            if(warnings.empty())s.text(l+12,yy,ww-24,28,"No issues detected with these settings.",s.cyan);
            s.text(l+12,t+hh-88,ww-24,28,"Test the final file in your caller's terminal. Board prompts and terminal behavior can vary.",s.muted);
        }else if(popup==6){
            for(int i=0;i<2;i++)s.button(l+24+260*i,t+46,250,34,16+i,Str(i?"Rows    ":"Columns    ")+(edit[i].empty()?n(i?rows:cols):edit[i]),i==focus);
            s.text(l+10,t+87,ww-20,28,note.empty()?"Type 1-320 columns and 1-200 rows. Tab switches fields.":note,s.muted);
            s.button(l+ww/2-153,t+hh-48,144,32,18,"Apply",true);
        }
        s.button(l+ww/2+(popup==6?9:-72),t+hh-48,144,32,19,popup==6?"Cancel":"Back");
        ring();
    }
};
}

#pragma once
#include "surface.h"
#include <type_traits>
namespace ax {
inline constexpr const char* pictureNames52[]={"Source filename","ANSI-X filename","Custom filename"};
struct PictureName52 {
    int mode=0;
    std::string custom;

    void set(int choice,std::string value){
        if(choice==2){
            auto upper=value;
            for(char& c:upper)if(c>='a'&&c<='z')c-=32;
            if(upper.size()>=4&&upper.compare(upper.size()-4,4,".ANS")==0)value.resize(value.size()-4);
            auto device=upper.substr(0,upper.find('.'));
            while(!device.empty()&&device.back()==' ')device.pop_back();
            if(value.empty()||value.size()>160||value.front()==' '||value.back()==' '||value.back()=='.'||
               value.find_first_of("\\/:*?\"<>|")!=std::string::npos||
               std::any_of(value.begin(),value.end(),[](unsigned char c){return c<32;})||
               device=="CON"||device=="AUX"||device=="PRN"||device=="NUL"||
               (device.size()==4&&(device.substr(0,3)=="COM"||device.substr(0,3)=="LPT")&&device[3]>='0'&&device[3]<='9'))
                throw std::runtime_error("Enter a short filename without a folder or special characters, such as my-board.");
            custom=std::move(value);
        }
        mode=choice;
    }
    fs::path suggest(const fs::path& source,const Delivery& d,int rich,bool allFormats,bool artwork=false)const{
        if(artwork&&allFormats&&!source.empty())return fs::u8path(source.stem().u8string()+"-copy.ans");
        if(artwork)return std::string("ansi-x")+(d.format==CurrentANSI&&rich&&!allFormats?(rich==True24?"-24bit":"-256"):"")+extensions[d.format];
        auto stem=mode==2?custom:mode==0?source.stem().u8string():"";
        if(stem.empty()||stem=="."||stem=="..")stem="ansi-x";
        if(d.format==CurrentANSI&&rich&&!allFormats)stem+=rich==True24?"-24bit":d.suffix;
        if(d.format==PicturePNG)stem+="-preview";
        return fs::u8path(stem+extensions[d.format]);
    }
};
struct ExportSettings52 { Delivery output; PictureName52 picture; bool mixed=false; };
struct FilePrefs5 {
    PictureName52 picture;
    bool mixed=false,dos=false,remember=false,autoEdit=true,warn=true;
    std::string suffix="-enhanced",richSuffix="-256";
    fs::path folder;
    int favorites=0;
    std::string bytes(){
        Stream4 s;s.magic("AX-NAMES-5");
        s.flag(dos);s.flag(remember);s.flag(autoEdit);s.flag(warn);
        s.str(suffix,32);s.str(richSuffix,32);s.num(favorites,0,511);
        auto path=folder.u8string();s.str(path,32768);
        s.num(picture.mode,0,2);s.str(picture.custom,160);
        if(mixed)s.flag(mixed);
        return s.data;
    }
    void read(std::string data){
        Stream4 s(std::move(data));s.magic("AX-NAMES-5");
        s.flag(dos);s.flag(remember);s.flag(autoEdit);s.flag(warn);
        s.str(suffix,32);s.str(richSuffix,32);s.num(favorites,0,511);
        std::string path;s.str(path,32768);folder=fs::u8path(path);
        picture={};
        if(s.pos<s.data.size()){
            int mode=0;std::string custom;
            s.num(mode,0,2);s.str(custom,160);
            if(!custom.empty()||mode==2)picture.set(2,custom);
            picture.mode=mode;
        }
        mixed=false;
        if(s.pos<s.data.size())s.flag(mixed);
        s.end();
        Delivery tmp;tmp.suffix=suffix;tmp.validate();tmp.suffix=richSuffix;tmp.validate();
    }
    fs::path suggest(fs::path source,int rich,std::string ext)const{
        auto name=source.stem().u8string();if(name.empty())name="ansi-x";
        bool raw=ext==".axp"||ext==".png";
        auto dir=remember&&fs::is_directory(folder)?folder:source.parent_path();
        if(dos){
            std::string s;for(unsigned char c:name)if(c<128&&std::isalnum(c))s+=char(std::toupper(c));
            name=(s.empty()?"ANSIX":s.substr(0,6))+(raw?"":rich==True24?"24":rich?"FX":"EN");
            for(auto& c:ext)c=char(std::toupper(uint8_t(c)));
        }else if(!raw)name+=rich==True24?"-24bit":rich?richSuffix:suffix;
        auto result=dir/fs::u8path(name+ext);
        if(result==source||(fs::exists(result)&&fs::exists(source)&&fs::equivalent(source,result)))
            result=dir/fs::u8path((dos?name.substr(0,6)+"X2":name+"-copy")+ext);
        return result;
    }
};
// The first path is the user's choice. All siblings stay in its folder.
inline std::vector<fs::path> exportPaths(const fs::path& first,const fs::path& source,
        Delivery d,const FilePrefs5& prefs,bool enhanced,bool allFormats){
    std::vector<fs::path> paths{first};
    if(!allFormats)return paths;
    if(enhanced&&first.filename()==prefs.suggest(source,0,".ans").filename()){
        for(int mode:{1,2})paths.push_back(first.parent_path()/prefs.suggest(source,mode,".ans").filename());
    }else{
        if(enhanced)d.suffix=prefs.richSuffix;
        paths.push_back(pairedPath(first,d));
        d.suffix="-24bit";
        paths.push_back(pairedPath(first,d));
    }
    return paths;
}

template<class Writer,class Confirm>
bool exportArtwork(const Image& image,Options opt,Delivery d,const FilePrefs5& prefs,
        const fs::path& source,const fs::path& first,bool enhanced,bool allFormats,Writer write,Confirm confirm){
    if(allFormats)d.format=CurrentANSI;
    d.mixed=prefs.mixed;
    d.validate();
    const auto paths=exportPaths(first,source,d,prefs,enhanced,allFormats);
    std::string existing;
    std::vector<bool> replace;
    for(size_t i=0;i<paths.size();++i){
        const auto& path=paths[i];
        validateTarget(path,source,d.format);
        for(size_t j=0;j<i;++j)validateTarget(path,source,d.format,paths[j]);
        if(fs::is_symlink(path))throw std::runtime_error("Choose a filename that is not a link.");
        replace.push_back(fs::exists(path));
        if(replace.back()){
            auto backup=path;backup+=".bak";
            if(fs::is_symlink(backup)||(fs::exists(backup)&&(!fs::is_regular_file(backup)||
                 (!source.empty()&&fs::exists(source)&&fs::equivalent(source,backup)))))
                throw std::runtime_error("Cannot safely back up "+path.filename().u8string()+". Choose another name.");
            existing+="\n"+path.u8string();
        }
    }
    if(!existing.empty()&&!confirm("Replace existing artwork?\n"+existing))return false;

    // Finish every conversion before touching the first file.
    std::vector<std::string> bytes;
    for(size_t i=0;i<paths.size();++i){
        if(allFormats)opt.rich=int(i);
        bytes.push_back(deliver(image,opt,d));
    }
    for(size_t i=0;i<paths.size();++i){
        try{
            if(replace[i])writeWithBackup(paths[i],bytes[i],write);
            else write(paths[i],bytes[i],false);
        }catch(const std::exception& e){
            if(!i)throw;
            throw std::runtime_error("Saved "+std::to_string(i)+" of "+std::to_string(paths.size())+
                " files. Could not save "+paths[i].filename().u8string()+". "+e.what());
        }
    }
    return true;
}
inline std::string size5(size_t bytes){
    return bytes<1024?std::to_string(bytes)+" B":std::to_string(bytes/1024)+"."+std::to_string(bytes%1024*10/1024)+" KB";
}
inline std::string title5(int mode){return mode==0?"Original":mode==1?"Edited":mode==2?"Enhanced":"Unoptimized";}
struct Panel5 {
    // Keep the controls at their designed size. The extra area belongs to the artwork.
    int viewW=650,viewH=454;
    int sliderX() const { return viewW+181; }
    const Image& image;
    Options opt;
    Effects fx;
    Library5 lib;
    FilePrefs5 prefs;
    Box selected{};
    int tab=0,idx=0,mask=3,overlay=0,variation=0,compareA=0,compareB=2,drag=-1,field=-1,focus=-1;
    int split=50,splitMode=1,zoom=100,panX=0,panY=0,mx=0,my=0,focusMap=0,tabBefore=0;
    bool dirty=true,showOriginal=false,paused=false,off=false,advanced=false,accepted=false,closed=false,lightPick=false,eye=false,selecting=false;
    bool galleryDirty=true,scope=false,hasSelection=false;
    std::string note,input,name,caption;
    std::vector<Surface::Hit> hits;
    Frame left,right;
    Image thumbs[9],varThumb;
    Marks5 marks;
    int vid=-1,lookCompare=-1,rx=0,ry=0,rw=1,rh=1;
    size_t variationSize=0,before=0,after=0;
    std::function<void(int,Panel5&)> external;
    std::function<void(const Image&,int,int,int,int)> bitmap;
    Panel5(const Image& im,Options o,FilePrefs5 pf,Box b,int start):image(im),opt(o),prefs(pf),selected(b){
        if(o.effects)fx=*o.effects;
        if(o.variations)lib=*o.variations;
        if(fx.stack.empty())fx.stack.emplace_back();
        idx=int(fx.stack.size())-1;
        hasSelection=b.w&&b.h;
        if(hasSelection){
            if(fx.stack.size()<64&&o.effects&&!o.effects->stack.empty()){
                fx.stack.emplace_back();idx++;
            }
            layer().area=b;scope=true;
        }
        tab=start;advanced=start>0;before=0;
        if(tab==5)ensureMap();
    }
    Effect5& layer(){return fx.stack[idx];}
    Grade& grade(){return layer().at(opt.rich);}
    void ensureMap(){
        if(fx.maps.empty()){fx.maps.emplace_back();fx.maps[0].area=scope?selected:Box{};}
        focusMap=std::clamp(focusMap,0,int(fx.maps.size())-1);
    }
    void sync(){
        auto saved=fx;
        if(saved.stack.size()==1&&!saved.stack[0].at(false).look&&!saved.stack[0].at(true).look)saved.stack.clear();
        saved.maps.erase(std::remove_if(saved.maps.begin(),saved.maps.end(),[](const Match5& r){
            return !r.swap&&!r.tolerance&&r.from==r.to;
        }),saved.maps.end());
        opt.effects=std::make_shared<Effects>(saved);
        opt.variations=lib.items.empty()?nullptr:std::make_shared<Library5>(lib);
    }
    Options version(int which){
        auto o=opt;o.variations.reset();
        if(which<2)o.effects.reset();
        if(!which){o.layers.reset();if(image.original)useGrid(o,image);}
        if(which==3){auto e=std::make_shared<Effects>(fx);e->optimization=0;o.effects=e;}
        return o;
    }
    static Image mini5(const Frame& f,Box b={}){
        if(!b.w||!b.h||b.x<0||b.y<0||b.x+b.w>f.w||b.y+b.h>f.h)b={0,0,f.w,f.h};
        Image m;m.w=std::min(224,b.w*8);m.h=std::max(1,int(2.*b.h*m.w/b.w));
        if(m.h>144){m.h=144;m.w=std::max(1,int(.5*b.w*m.h/b.h));}
        m.pixels.reserve(m.w*m.h);
        for(int y=0;y<m.h;y++)for(int x=0;x<m.w;x++){
            int u=int((int64_t(x)*b.w+b.x*m.w)*f.bitmap.w/(m.w*f.w));
            int v=int((int64_t(y)*b.h+b.y*m.h)*f.bitmap.h/(m.h*f.h));
            m.pixels.push_back(f.bitmap.pixels[v*f.bitmap.w+u]);
        }
        return m;
    }
    void refresh(){
        sync();
        auto a=version(compareA),b=version(compareB);
        if(lookCompare>=0){
            auto e=fx;e.stack[idx].at(opt.rich).look=lookCompare;a=opt;a.effects=std::make_shared<Effects>(e);
        }
        if(vid>=0&&vid<int(lib.items.size()))a=lib.items[vid].options;
        left=convert(image,a);right=convert(image,b);
        auto count=[&](const Frame& f)->size_t{try{return encode(f,prefs.mixed).size();}catch(...){return 0;}};
        auto plain=version(1);
        auto clean=convert(image,plain);
        before=count(clean);
        auto cur=version(2);after=compareB==2?count(right):count(convert(image,cur));
        cur.effects=std::make_shared<Effects>(fx);
        enhance5(clean,cur,&marks);
        if(tab==0&&galleryDirty){
            for(int j=0;j<9;j++){
                auto e=fx;e.stack[idx].at(opt.rich).look=j;cur.effects=std::make_shared<Effects>(e);
                thumbs[j]=mini5(convert(image,cur),scope?selected:Box{});
            }
            galleryDirty=false;
        }
        if(tab==7&&!lib.items.empty()){auto v=convert(image,lib.items[variation].options);varThumb=mini5(v);variationSize=count(v);}
        dirty=false;
    }
    void preview(Surface& s,const Frame& fr,int x,int y,int w,int h,int cut,bool overlayOn){
        auto& im=fr.display(!paused&&off);
        double z=std::min(double(w)/im.w,double(h)/im.h)*zoom/100.;
        int dx=std::max(1,int(im.w*z)),dy=std::max(1,int(im.h*z));
        int ox=x+(w-dx)/2+panX,oy=y+(h-dy)/2+panY;
        if(overlayOn){rx=ox;ry=oy;rw=dx;rh=dy;}
        int x1=std::max(ox,x),x2=std::min(x+cut,ox+dx),y1=std::max(oy,y),y2=std::min(y+h,oy+dy);
        if(x2<=x1||y2<=y1)return;
        Image m;m.w=x2-x1;m.h=y2-y1;m.pixels.resize(m.w*m.h);
        for(int j=0;j<m.h;j++)for(int i=0;i<m.w;i++){
            int u=int((int64_t(x1+i-ox)*im.w)/dx),v=int((int64_t(y1+j-oy)*im.h)/dy);
            auto c=im.pixels[v*im.w+u];
            if(overlayOn&&overlay){
                auto n=size_t(v*fr.h/im.h)*fr.w+u*fr.w/im.w;
                if(n<marks.mask.size()&&(overlay==1?marks.mask[n]!=0:overlay==2?bool(marks.change[n]&1):
                    overlay==3?fr.cells[n].blink:overlay==4?bool(marks.change[n]&2):bool(marks.mask[n]&4)))
                    c=((c>>1)&0x7f7f7f)+0x08707c;
            }
            m.pixels[j*m.w+i]=c;
        }
        bitmap(m,x1,y1,m.w,m.h);
    }
    void draw(Surface& s){
        using namespace std;
        if(dirty)refresh();
        const int side=viewW+27, footer=viewH+160, width=side+423;
        hits.clear();s.hits=&hits;s.rect(0,0,width,footer+62,s.base);
        auto btn=[&](int x,int y,int w,int cmd,string t,bool active=false){s.button(x,y,w,26,cmd,t,active);};
        auto txt=[&](int x,int y,int w,string t){s.text(x,y,w,24,t,s.muted);};
        auto thumb=[&](Image& a,int x,int y,int w,int h){
            if(!a.w||!a.h)return;
            double z=min(double(w)/a.w,double(h)/a.h);int dw=max(1,int(a.w*z)),dh=max(1,int(a.h*z));
            bitmap(a,x+(w-dw)/2,y+(h-dh)/2,dw,dh);
        };
        auto& l=layer();auto& g=grade();auto& k=g.k;
        s.rect(0,0,width,48,s.bar);
        s.text(12,11,136,26,"ENHANCE COLORS",s.cyan);
        btn(150,11,71,1,"ANSI-16",!opt.rich);btn(223,11,76,2,"ANSI-256",opt.rich==1);btn(301,11,66,189,"24-Bit",opt.rich==True24);
        btn(372,11,78,3,l.linked?"Linked":"Unlinked",l.linked);
        btn(452,11,97,4,"Copy across");
        btn(555,11,110,5,scope?"Selection":"Whole screen",scope);
        btn(side+4,11,110,6,"Gallery",tab==0);
        btn(side+119,11,118,7,"Replace Colors",tab==5);
        btn(side+242,11,166,8,advanced?"Hide Advanced":"Advanced  +",advanced);
        string first=vid>=0?"Variation":lookCompare>=0?looks5[lookCompare]:title5(compareA);
        btn(14,58,116,9,first);btn(135,58,116,10,title5(compareB));
        btn(260,58,76,11,"Single",!splitMode);btn(339,58,76,12,"Split",splitMode==1);
        btn(418,58,91,13,"Side by side",splitMode==2);
        btn(515,58,45,14,"Fit");btn(565,58,99,15,paused?"Resume blink":"Pause blink",paused);
        s.rect(14,94,viewW,viewH,0x050708);
        if(showOriginal)preview(s,left,14,94,viewW,viewH,viewW,false);
        else if(splitMode==2){
            const int half=(viewW-6)/2;
            preview(s,left,14,94,half,viewH,half,false);
            preview(s,right,14+viewW-half,94,half,viewH,half,true);
            s.rect(13+viewW/2,94,2,viewH,s.edge);
        }else{
            preview(s,right,14,94,viewW,viewH,viewW,true);
            if(splitMode){
                int n=split*viewW/100;
                s.rect(14,94,n,viewH,0x050708);preview(s,left,14,94,viewW,viewH,n,false);
                int grip=94+(viewH-32)/2;
                s.rect(14+n,94,1,viewH,s.cyan);
                s.rect(3+n,grip,22,32,s.cyan);s.text(3+n,grip,22,32,"<>",s.base);
            }
        }
        s.hit(14,94,viewW,viewH,16);
        auto stats=size5(before)+"   >   "+size5(after);
        if(before)stats+="  ("+to_string(int(after*100/before)-100)+"%)";
        stats+="   |   "+to_string((after*10+fx.baud-1)/fx.baud)+" s at "+to_string(fx.baud)+" baud";
        if(fx.target&&after>size_t(fx.target))stats+="   OVER TARGET";
        if(prefs.warn&&before&&after>before*2)stats+="   > 2x";
        txt(14,footer-63,viewW,stats);
        txt(14,footer-38,viewW,lightPick?"Click the artwork to place your light":eye?"Click a color on the artwork": "Wheel to zoom    Drag to pan or move the divider    Hold Space to compare");
        s.rect(side,50,423,footer-50,s.bar);
        int y=60;
        if(advanced){
            const char* tabs[]={"Gallery","Adjust","Lighting","Protect","Layers","Replace","Output","Variations"};
            for(int i=0;i<8;i++)btn(side+12+i%4*100,y+i/4*30,96,20+i,tabs[i],tab==i);
            y+=68;
        }
        auto row=[&](int id,string name1,string name2,bool a=false,bool b=false){
            btn(side+13,y,193,id,name1,a);btn(side+212,y,194,id+1,name2,b);y+=32;
        };
        auto line=[&](string t){txt(side+13,y,393,t);y+=27;};
        auto slider=[&](int j,int n,string t,int low=0,int high=100){
            int x=sliderX(),w=188;
            s.text(side+11,y,136,26,t,focus==j?s.cyan:s.ink);s.hit(side+11,y,136,26,600+j);
            int p=x+(n-low)*w/(high-low);
            s.rect(x,y+11,w,4,s.edge);s.rect(x,y+11,p-x,4,s.cyan);
            s.rect(p-4,y+5,8,16,focus==j?s.cyan:s.ink);
            s.hit(x-4,y,w+8,26,400+j);
            btn(side+355,y,51,500+j,field==j?input:to_string(n),field==j);y+=31;
        };
        if(tab==0){
            for(int j=0;j<9;j++){
                int x=side+13+j%3*133,ty=y+j/3*105;
                s.rect(x,ty,127,99,0x07090b);thumb(thumbs[j],x+2,ty+2,123,69);
                s.button(x,ty+72,127,26,100+j,string(prefs.favorites&(1<<j)?"* ":"")+looks5[j],g.look==j);
                s.border(x,ty,127,99,g.look==j?s.cyan:s.edge);s.hit(x,ty,127,99,100+j);
            }
            y+=322;slider(0,k[0],"Strength");
            row(110,"Favorite","Compare preset",prefs.favorites&(1<<g.look),selecting);
            row(112,"Restore original colors","New effect");
            line(selecting?"Choose the left preset above":"Choose a look. Changes stay here until Apply.");
        }else if(tab==1){
            for(int j=0;j<=11;j++)slider(j,k[j],knobs5[j],j?-100:0,100);
            row(114,"Reset adjustments","Enhanced shading",false,g.shade);
            slider(12,k[12],"Substitution");line("Shading uses graphical blocks in ANSI-16 only.");
        }else if(tab==2){
            row(116,"Custom lighting","Place on artwork",g.light,lightPick);
            row(118,"Directional","Point source",g.directional,!g.directional);
            for(int j=13;j<=20;j++)slider(j,k[j],knobs5[j],0,j==13?7:j>=18?255:100);
            row(120,"Warm","Cool");row(122,"Neutral","Reset lighting");
            line("Direction 0 is up, 2 right, 4 down, 6 left.");
        }else if(tab==3){
            row(124,"Protect text","Preserve black",fx.text,fx.black);
            row(126,"Tint blinking cells","Highlight blink",fx.blink,overlay==3);
            row(128,"Show protected","Show substitutions",overlay==1,overlay==2);
            line("Select an area with Edit > Select before opening.");
            row(130,"Foreground","Background",mask&1,mask&2);
            row(132,"Protect colors","Allow enhancement");
            row(134,"Reset regions","BBS / "+string(profiles5[fx.profile]));
            row(136,"Custom tokens","Show command areas",field==30,overlay==5);
            line(field==30?input:fx.tokens.empty()?"Custom tokens are comma separated":fx.tokens);
            line(image.risky||marks.commands?"Review commands before exporting":"No command markers detected");
            line("Cyan overlay is preview only.");
        }else if(tab==4){
            line("EFFECT "+to_string(idx+1)+" / "+to_string(fx.stack.size())+"     "+looks5[g.look]);
            row(140,"Previous","Next");row(142,"Add effect","Remove");
            row(144,"Move earlier","Move later");
            row(146,"Enabled","Combine",l.on,l.combine);
            row(148,"Use selection","Reset area");
            line(l.area.w?to_string(l.area.w)+" x "+to_string(l.area.h)+" cells":"Whole artwork");
            slider(0,k[0],"Strength");
            line(l.combine?"Combine uses previous effects":"Replace starts with original colors");
            line("Manual edits remain above effects.");
            for(int i=max(0,idx-2);i<min(int(fx.stack.size()),idx+3);i++)
                {btn(side+13,y,392,200+i,to_string(i+1)+"   "+looks5[fx.stack[i].at(opt.rich).look]+(fx.stack[i].on?"":"   (off)"),i==idx);y+=29;}
        }else if(tab==5){
            ensureMap();auto& m=fx.maps[focusMap];
            line("RULE "+to_string(focusMap+1)+" / "+to_string(fx.maps.size())+"     "+to_string(marks.matched)+" cells matched");
            row(150,"Previous","Next");row(152,"Add rule","Remove rule");
            row(154,"Foreground","Background",m.parts&1,m.parts&2);
            row(156,"Pick on artwork","Swap ink and paper",eye,m.swap);
            if(opt.rich==True24||m.from>=rgbTag||m.to>=rgbTag){
                row(190,"From "+hexColor(palette(m.from,true)),"To "+hexColor(palette(m.to,true)));
                line("Click a color value and enter six HEX digits.");
            }else{slider(21,m.from,"From",0,255);slider(22,m.to,"To",0,255);}
            s.rect(side+157,y,80,20,palette(m.from,true));s.rect(side+257,y,80,20,palette(m.to,true));y+=26;
            slider(23,m.tolerance,"Tolerance");
            row(158,"Highlight matches","Clear all rules",overlay==4);
            line(opt.rich==True24?"Zero tolerance matches exact RGB.":"Zero tolerance matches the exact index.");
            line("Use Protect to allow changes to text.");
            line("Save a preset below to reuse the scheme.");
        }else if(tab==6){
            row(160,"Lossless","Balanced",!fx.optimization,fx.optimization==1);
            row(162,"Compact","Compare unoptimized",fx.optimization==2,compareA==3);
            row(164,"Target bytes","Baud",field==31,field==32);
            line("Target  "+to_string(fx.target)+"     /     "+to_string(fx.baud)+" baud");
            row(166,"Warn above 2x","DOS 8.3 names",prefs.warn,prefs.dos);
            row(168,"ANSI-16 suffix","ANSI-256 suffix",field==33,field==34);
            line(prefs.suffix+"     /     "+prefs.richSuffix);
            row(170,"Remember export folder","Reset folder",prefs.remember);
            line("Target is advisory. Lossless keeps colors intact.");
            line("Balanced and Compact merge similar colors.");
            line("Estimates use plain ANSI at ten bits per byte.");
        }else if(tab==7){
            line("VARIATIONS    /    "+to_string(lib.items.size())+" saved");
            row(172,"Name snapshot","Save snapshot",field==35);
            line(name.empty()?"Automatic name":name);
            if(!lib.items.empty()){
                auto& a=lib.items[variation];
                thumb(varThumb,side+15,y,385,100);y+=102;
                line(string(a.favorite?"* ":"")+a.name+"   "+size5(variationSize));
                row(174,"Previous","Next");row(176,"Restore","Compare on left",false,vid==variation);
                row(178,"Duplicate","Favorite",false,a.favorite);
                row(180,"Delete","Export selected");
                row(182,"Export all","Compare to original");
            }
        }

        s.rect(0,footer,width,62,s.section);
        btn(13,footer+17,68,186,"Help");btn(87,footer+17,105,184,"Load preset");btn(196,footer+17,105,185,"Save preset");
        s.text(310,footer+16,width-540,28,field>=30?caption+"   "+input+"_   Enter to accept":note.empty()?
            "Effect "+to_string(idx+1)+"    /    "+looks5[g.look]+(scope?"    /    Selected area":"    /    Whole screen"):note,s.ink);
        btn(width-220,footer+17,90,187,"Cancel");btn(width-125,footer+17,110,188,"Apply",true);
    }
    int low(int j){return j>=1&&j<=11?-100:0;}
    int high(int j){return j==13?7:j>=18&&j<=22?255:100;}
    int& val(int j){
        if(j<21)return grade().k[j];
        ensureMap();auto& m=fx.maps[focusMap];return j==21?m.from:j==22?m.to:m.tolerance;
    }
    void change(int j,int value){
        val(j)=std::clamp(value,low(j),high(j));focus=j;
        if(j<21&&!grade().look)grade().look=8;
        if(j>=13&&j<=20)grade().light=true;
        dirty=galleryDirty=true;
    }
    void begin(int n,std::string label){field=n;input.clear();caption=label;}
    bool finish(){
        if(field<0)return true;
        try{
            if(!input.empty()){
                if(field==30){fx.tokens=input=="-"?"":input;}
                else if(field==35){name=input;}
                else if(field==36||field==37){
                    int color=parseHex(input);if(color<0)throw 0;
                    ensureMap();auto& rule=fx.maps[focusMap];
                    (field==36?rule.from:rule.to)=color;
                }
                else if(field==33||field==34){
                    Delivery test;test.suffix=input;test.validate();
                    (field==33?prefs.suffix:prefs.richSuffix)=input;
                }else{
                    size_t n=0;int v=std::stoi(input,&n);if(n!=input.size())throw 0;
                    if(field==31)fx.target=std::clamp(v,0,100000000);
                    else if(field==32)fx.baud=std::clamp(v,1,10000000);
                    else change(field,v);
                }
            }
            field=-1;dirty=galleryDirty=true;return true;
        }catch(...){field=-1;note="Check the value and try again.";return false;}
    }
    void key(int c,bool shift=false){
        if(c==-3){external(186,*this);return;}
        if(field>=0){
            if(c==27)field=-1;
            else if(c==13)finish();
            else if(c==8&&!input.empty())input.pop_back();
            else if(c>=32&&c<127&&input.size()<(field==30?512u:64u))input+=char(c);
            return;
        }
        if(c==27)closed=true;
        if(c==32)showOriginal=true;
        if(focus>=0&&(c==-1||c==-2))change(focus,val(focus)+(c==-1?-1:1)*(shift?10:1));
    }
    void wheel(int x,int y,int d){
        int id=Surface::pick(hits,x,y);
        if(id>=400&&id<624){int i=id%100;change(i,val(i)+d);}
        if(id==16)zoom=std::clamp(zoom+d*20,100,600);
    }
    void move(int x,int y){
        if(drag>=400){
            int j=drag-400;
            change(j,low(j)+(std::clamp(x-sliderX(),0,188)*(high(j)-low(j))+94)/188);
        }else if(drag==16)split=std::clamp((x-14)*100/viewW,1,99);
        else if(drag==17){
            panX=std::clamp(panX+x-mx,-1600,1600);panY=std::clamp(panY+y-my,-1200,1200);mx=x;my=y;
        }
    }
    void resetActive(){
        idx=std::clamp(idx,0,int(fx.stack.size())-1);scope=layer().area.w!=0;
    }
    void action(int id,int x=0,int y=0,bool twice=false){
        using namespace std;
        note.clear();drag=-1;
        if(id==187){closed=true;return;}
        if(!finish())return;
        if(id<0)return;
        if(id>=400){
            int j=id%100;focus=j;
            if(twice)change(j,j<21?Grade{}.k[j]:j==22?15:0);
            else if(id<500){
                int pos=sliderX()+(val(j)-low(j))*188/(high(j)-low(j));
                drag=id;if(abs(pos-x)>5)move(x,y);
            }else if(id<600)begin(j,"Value");
            return;
        }
        focus=-1;dirty=galleryDirty=true;
        if(id>=20&&id<28){tab=id-20;overlay=0;eye=lightPick=false;if(tab==5)ensureMap();return;}
        auto& l=layer();auto& g=grade();
        if(id>=100&&id<109){
            if(selecting){lookCompare=id-100;vid=-1;selecting=false;splitMode=1;}
            else{g.look=id-100;l.on=true;compareB=2;if(!g.k[0])g.k[0]=50;}
            return;
        }
        if(id>=200){idx=id-200;resetActive();return;}
        if(id>=150&&id<=159)ensureMap();
        if(id>=174&&id<=183&&lib.items.empty())return;
        switch(id){
        case 1:case 2:case 189:opt.rich=id==189?True24:int(id==2);if(opt.rich)opt.ice=false;break;
        case 3:
            if(l.linked){l.grade[2]=l.grade[1]=l.grade[0];l.linked=false;}
            else{l.grade[0]=g;l.linked=true;}break;
        case 4:for(auto& target:l.grade)target=g;note="Settings copied to all formats.";break;
        case 5:
            if(!hasSelection){note="Use Select in Edit to mark a region first.";break;}
            scope=!scope;
            if(tab==5){ensureMap();fx.maps[focusMap].area=scope?selected:Box{};}
            else l.area=scope?selected:Box{};
            break;
        case 6:tab=0;overlay=0;eye=lightPick=false;break;
        case 7:tab=5;ensureMap();break;
        case 8:advanced=!advanced;if(!advanced){tab=overlay=0;eye=lightPick=false;}break;
        case 9:vid=lookCompare=-1;compareA=(compareA+1)%3;break;
        case 10:compareB=(compareB+1)%3;break;
        case 11:case 12:case 13:splitMode=id-11;break;
        case 14:zoom=100;panX=panY=0;break;
        case 15:paused=!paused;break;
        case 16:{
            if(eye||lightPick){
                int u=clamp(x-rx,0,rw-1),v=clamp(y-ry,0,rh-1);
                if(eye){
                    ensureMap();auto& r=fx.maps[focusMap];
                    auto c=right.cells[(v*right.h/rh)*right.w+u*right.w/rw];r.from=r.parts==2?c.bg:c.fg;eye=false;
                }else{g.px=u*100/rw;g.py=v*100/rh;g.light=true;g.directional=lightPick=false;if(!g.look)g.look=8;}
            }else{mx=x;my=y;drag=splitMode==1&&abs(x-14-split*viewW/100)<16?16:17;dirty=false;}
            break;}
        case 110:prefs.favorites^=1<<g.look;break;
        case 111:selecting=!selecting;break;
        case 112:fx.stack.assign(1,Effect5{});fx.maps.clear();fx.optimization=0;idx=0;scope=false;compareB=2;break;
        case 113:case 142:case 149:
            if(fx.stack.size()>=64){note="64 effects already in this project.";break;}
            if(id==149&&!hasSelection){note="Select a region first.";break;}
            fx.stack.emplace_back();idx=int(fx.stack.size())-1;
            if(hasSelection)layer().area=selected;
            resetActive();if(id!=149)tab=0;break;
        case 114:{int n=g.look;g=Grade{};g.look=n;break;}
        case 115:g.shade=!g.shade;break;
        case 116:g.light=!g.light;if(!g.look)g.look=8;break;
        case 117:lightPick=!lightPick;splitMode=0;break;
        case 118:case 119:g.directional=id==118;g.light=true;if(!g.look)g.look=8;break;
        case 120:case 121:case 122:
            g.k[18]=id==121?135:255;g.k[19]=id==122?255:210;g.k[20]=id==120?130:255;
            g.light=true;if(!g.look)g.look=8;break;
        case 123:for(int i=13;i<=20;i++)g.k[i]=Grade{}.k[i];g.light=g.directional=false;g.px=30;g.py=18;break;
        case 124:fx.text=!fx.text;break;
        case 125:fx.black=!fx.black;break;
        case 126:fx.blink=!fx.blink;break;
        case 127:case 128:case 129:case 137:case 158:{
            int n=id==127?3:id==128?1:id==129?2:id==158?4:5;overlay=overlay==n?0:n;splitMode=0;break;}
        case 130:case 131:{int m=mask^(id==130?1:2);if(m)mask=m;break;}
        case 132:case 133:
            if(!hasSelection){note="Use Select in Edit before opening.";break;}
            if(fx.guards.size()<512)fx.guards.push_back({selected,mask,id==132});
            overlay=1;splitMode=0;break;
        case 134:fx.guards.clear();fx.text=true;break;
        case 135:fx.profile=(fx.profile+1)%5;break;
        case 136:begin(30,"Tokens (comma separated, - clears)");break;
        case 140:case 141:idx=(idx+int(fx.stack.size())+(id==140?-1:1))%int(fx.stack.size());resetActive();break;
        case 143:fx.stack.erase(fx.stack.begin()+idx);if(fx.stack.empty())fx.stack.emplace_back();resetActive();break;
        case 144:case 145:{int j=clamp(idx+(id==144?-1:1),0,int(fx.stack.size())-1);swap(fx.stack[idx],fx.stack[j]);idx=j;resetActive();break;}
        case 146:l.on=!l.on;break;
        case 147:l.combine=!l.combine;break;
        case 148:if(hasSelection){l.area=selected;scope=true;}else note="Select a region first.";break;
        case 150:case 151:focusMap=(focusMap+int(fx.maps.size())+(id==150?-1:1))%int(fx.maps.size());break;
        case 152:if(fx.maps.size()<256){fx.maps.emplace_back();focusMap=int(fx.maps.size())-1;if(scope)fx.maps.back().area=selected;}break;
        case 153:fx.maps.erase(fx.maps.begin()+focusMap);if(fx.maps.empty())tab=0;else ensureMap();break;
        case 154:case 155:{int& p=fx.maps[focusMap].parts;int m=p^(id==154?1:2);if(m)p=m;break;}
        case 156:eye=!eye;splitMode=0;break;
        case 157:fx.maps[focusMap].swap=!fx.maps[focusMap].swap;if(fx.maps[focusMap].swap)fx.maps[focusMap].parts=3;break;
        case 159:fx.maps.clear();focusMap=0;tab=0;overlay=0;break;
        case 160:case 161:case 162:fx.optimization=id-160;break;
        case 163:compareA=compareA==3?0:3;splitMode=1;vid=lookCompare=-1;break;
        case 164:case 165:begin(id-133,id==164?"Target in bytes (0 clears)":"Baud");break;
        case 166:prefs.warn=!prefs.warn;break;
        case 167:prefs.dos=!prefs.dos;break;
        case 168:case 169:begin(id-135,"Suffix");break;
        case 170:prefs.remember=!prefs.remember;break;
        case 171:prefs.folder.clear();break;
        case 172:begin(35,"Snapshot name");break;
        case 173:case 178:{
            if(lib.items.size()>=32){note="32 snapshots already saved.";break;}
            sync();auto n=id==178?lib.items[variation].options:opt;n.variations.reset();
            variation=int(lib.items.size());lib.items.push_back({name.empty()?"Variation "+to_string(variation+1):name,n,false});
            name.clear();break;}
        case 174:case 175:variation=(variation+int(lib.items.size())+(id==174?-1:1))%int(lib.items.size());break;
        case 176:
            vid=lookCompare=-1;
            opt=lib.items[variation].options;fx=opt.effects?*opt.effects:Effects{};
            if(fx.stack.empty())fx.stack.emplace_back();
            idx=int(fx.stack.size())-1;resetActive();compareB=2;break;
        case 177:vid=variation;lookCompare=-1;splitMode=1;break;
        case 179:lib.items[variation].favorite=!lib.items[variation].favorite;break;
        case 180:lib.items.erase(lib.items.begin()+variation);vid=-1;variation=0;break;
        case 183:action(176);vid=lookCompare=-1;compareA=0;splitMode=1;break;
        case 181:case 182:case 184:case 185:case 186:sync();external(id,*this);break;
        case 190:case 191:begin(36+id-190,"HEX color (#RRGGBB)");break;
        case 188:sync();accepted=closed=true;break;
        }
    }
};
}

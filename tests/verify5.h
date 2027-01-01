#pragma once
#include "../src/panel5.h"
#include "../src/crop52.h"
#include <thread>
#include "../src/terminal52.h"
namespace ax { namespace verify_batch {
using namespace std;
struct TestDesk{
    static void store4(fs::path dest,const string& data,bool){
        require4(!fs::exists(dest));ofstream out(dest,ios::binary);out<<data;require4(bool(out));
    }
#include "../src/batchdesk.inc"
};
inline void run(fs::path p){
    fs::create_directories(p/"set");fs::create_directories(p/"Enhanced");
    ofstream(p/"set"/"inner.ans")<<"Hello";
    ofstream(p/"top.clr")<<"Menu";
    ofstream(p/"skip.ans")<<"@CLS@";
    ofstream(p/"Enhanced"/"top-256.ans")<<"keep";
    TestDesk::Desk5 d;d.directory=p;d.folder=p/"Enhanced";d.gather();d.plan();
    require4(d.files.size()==2&&d.conflicts>=1&&d.excluded==3);
    d.recursive=true;d.gather();d.plan();require4(d.files.size()==3);
    d.start();d.worker.join();require4(d.processed==9&&read4(p/"top.clr")=="Menu");
    require4(fs::exists(p/"Enhanced"/"set"/"inner-24bit.ans")&&fs::exists(p/"Enhanced"/"set"/"inner-256.ans")&&read4(p/"Enhanced"/"top-256.ans")=="keep");
    d.plan();d.start();d.worker.join();require4(!d.saved&&d.report.size()>32);
}
}}
namespace ax {
inline void verify5(const fs::path& root){
    using namespace std;
    if(!getenv("AX_SAMPLES"))return;
    fs::path src=getenv("AX_SAMPLES"), gallery=root/"gallery",examples=root/"examples";
    auto put=[](fs::path path,const string& data){
        ofstream file(path,ios::binary);file.write(data.data(),data.size());require4(bool(file));
    };
    verify_batch::run(root/"batch-run");
    fs::create_directories(gallery);fs::create_directories(examples);
    auto decode=[](fs::path&,int,bool,int)->Source{throw runtime_error("unexpected link");};
    if(fs::exists(src/"old.axp")){
        auto old=read4(src/"old.axp");auto doc=fromProject(old,decode);require4(doc.legacy);
        auto up=fromProject(projectBytes(doc),decode);
        require4(!up.legacy&&up.image->pixels==doc.image->pixels&&read4(src/"old.axp")==old);
        require4(encode(convert(*up.image,up.opts))==encode(convert(*doc.image,doc.opts)));
        Stream4 s;s.magic("AXPRESET1");s.options(doc.opts,false);
        require4(fromPreset(s.data,Options{}).favorites==doc.opts.favorites);
    }
    for(auto stem:{"welcome","MAIN999.CLR","nightwave","switchboard","skyline","castle","orbital","computer","chrome","dos"}){
        string name=stem;
        auto file=src/(name+".ans");if(!fs::exists(file))continue;
        auto art=readArtwork(file);auto input=make_shared<Image>(importGrid(art,80));Options base;useGrid(base,*input);
        bool example=name!="welcome"&&name!="MAIN999.CLR";
        if(example)put(examples/file.filename(),read4(file));
        for(int rich=0;rich<2;++rich){
            Options init=base;init.rich=rich;
            auto original=convert(*input,init);
            auto mask=masks5(original,Effects{});
            for(int look=0;look<=8;look++){
                auto fx=make_shared<Effects>();fx->stack.emplace_back();
                auto& grade=fx->stack.front().grade[0];grade.look=look;
                if(look==8){grade.light=true;grade.k[1]=70;grade.k[0]=95;}
                Options o=init;o.effects=fx;auto f=convert(*input,o);
                require4(f.w==original.w&&f.h==original.h);
                for(int i=0;i<int(f.cells.size());++i){
                    auto a=f.cells[i],b=original.cells[i];
                    require4(a.ch==b.ch&&a.blink==b.blink&&(rich||(a.bg<8&&a.fg<16)));
                    if(!look||(mask.mask[i]&3)==3||b.blink)require4(a.fg==b.fg&&a.bg==b.bg);
                    if(!b.bg)require4(!a.bg);
                }
                string key=name+"_"+to_string(look)+"_"+(rich?"256":"16");
                auto data=deliver(*input,o,Delivery{});put(gallery/(key+".ans"),data);
                Terminal52 terminal(*input,o,Delivery{});
                terminal.render();
                require4(terminal.tape.bytes==data.size()&&terminal.tape.fileBytes==data.size());
                require4(terminal.cols==80&&terminal.rows==25&&terminal.rich==f.rich&&terminal.done());
                for(int j=0;j<std::min(f.h,25)*80;j++){
                    auto c=terminal.screen.cells[j],ref=f.cells[std::max(0,f.h-25)*80+j];
                    require4(c.ch==ref.ch&&c.fg==ref.fg&&c.bg==ref.bg&&c.blink==ref.blink);
                }
                terminal.seek(terminal.tape.ends.front()-1);require4(!terminal.count);
                terminal.seek(terminal.tape.ends.front());require4(terminal.count==1);
                string raw;
                for(auto c:f.cells){raw+=char(c.ch);raw+=char(c.fg);raw+=char(c.bg);raw+=char(c.blink);}
                put(gallery/(key+".cells"),raw);
                Delivery png;png.format=PicturePNG;
                if(!example)put(gallery/(key+".png"),deliver(*input,o,png));
                if(look==4||look==5){
                    Artwork again;again.data=data;
                    auto reread=importGrid(again,80);
                    Options back;useGrid(back,reread);
                    for(int target=0;target<2;target++){
                        back.rich=target;back.effects=fx;
                        auto flat=convert(reread,back);require4(flat.w==f.w&&flat.h==f.h);
                        for(size_t j=0;j<f.cells.size();j++)require4(flat.cells[j].ch==f.cells[j].ch&&flat.cells[j].blink==f.cells[j].blink);
                    }
                }
                int chosen=(name=="chrome"||name=="orbital"||name=="castle")?4:5;
                if(example&&look==chosen){
                    auto tag=name+(rich?"-256":"-enhanced");
                    put(examples/(tag+".ans"),data);put(examples/(tag+".png"),deliver(*input,o,png));
                    if(rich){
                        Page4 d;d.opts=o;d.image=input;d.path=file.filename();d.edit=true;
                        put(examples/(name+".axp"),projectBytes(d));
                        put(examples/(name+".axpreset"),presetBytes(o));
                        put(examples/(name+".png"),deliver(*input,base,png));
                    }
                }
            }
        }
        Panel5 p(*input,base,{},Box{2,2,12,8},0);
        Surface canvas;canvas.rect=[](int,int,int,int,Pixel){};canvas.text=[](int,int,int,int,const string&,Pixel){};
        p.bitmap=[](const Image& im,int,int,int,int){require4(im.w>0&&im.h>0);};
        p.draw(canvas);p.action(8);
        for(int i=20;i<28;i++){p.action(i);p.draw(canvas);}
        p.action(20);p.action(105);p.action(2);p.action(3);p.action(104);p.change(0,76);p.action(173);p.action(188);
        require4(p.accepted&&p.opt.variations&&p.opt.effects->stack[0].at(false).look==5);
        auto a=convert(*input,p.version(1)),b=convert(*input,p.opt);
        for(int i=0;i<int(a.cells.size());++i)
            if(!covers5(p.selected,i%a.w,i/a.w))require4(a.cells[i].fg==b.cells[i].fg&&a.cells[i].bg==b.cells[i].bg);
        Page4 d;d.opts=p.opt;d.path=file;d.image=input;auto raw=projectBytes(d);
        require4(projectBytes(fromProject(raw,decode))==raw);
        require4(fromPreset(presetBytes(p.opt),base).effects->stack[0].area.w==0);
        require4(read4(file)==(example?read4(examples/file.filename()):read4(file)));
    }
    Artwork art;art.data="\033[31m"+string(78,char(219))+"@";
    auto im=importGrid(art,79);Options o;useGrid(o,im);
    auto fx=make_shared<Effects>();fx->maps.push_back({4,12,1});fx->guards.push_back({{1,0,2,1},1,true});o.effects=fx;
    auto f=convert(im,o);require4(f.w==79&&f.cells[0].fg==12&&f.cells[1].fg==4);
    for(int n=0;n<3;n++){fx->optimization=n;require4(convert(im,o).cells[1].fg==4);}
    art.data="@USER@ %NAME% |12";im=importGrid(art,80);useGrid(o,im);
    require4(im.risky&&masks5(convert(im,o),Effects{}).commands);
    FilePrefs5 prefs;require4(prefs.suggest("MAIN999.CLR",true,".ans")=="MAIN999-256.ans");
    {
        Delivery out;
        auto& names=prefs.picture;
        require4(names.suggest("art/8086.png",out,true,true)=="8086.ans");
        require4(names.suggest("art/my.board.jpg",out,true,false)=="my.board-256.ans");
        require4(names.suggest({},out,false,false)=="ansi-x.ans");
        require4(pairedPath("my choice.ans",out)=="my choice-256.ans");
        auto legacy=prefs.bytes();legacy.resize(legacy.size()-8);
        names.set(1,"");require4(names.suggest("8086.png",out,false,false)=="ansi-x.ans");
        names.set(2,"my board.ANS");out.suffix="_rich";
        FilePrefs5 saved;saved.read(prefs.bytes());
        require4(saved.picture.suggest("8086.png",out,true,false)=="my board_rich.ans");
        saved.read(legacy);require4(saved.picture.mode==0);
        for(auto bad:{"../bad","NUL","D:bad","", "end."}){
            bool refused=false;
            try{names.set(2,bad);}catch(const std::exception&){refused=true;}
            require4(refused);
        }
        using namespace crop52;
        require4(hit(5,5,0,0,10,10,9,true)==Move&&hit(5,0,0,0,10,10,9,true)==Top);
        require4(hit(-6,56,0,0,100,100,9,false)==Left&&hit(10,50,0,0,100,100,9,false)==Draw);
        for(int part:{1,2,4,8,5,6,9,10}){
            auto b=resize({10,20,40,50},part,3,-7,100,100);
            require4(b.x==((part&1)?13:10)&&b.y==((part&4)?13:20));
            require4(b.x+b.w==((part&2)?53:50)&&b.y+b.h==((part&8)?63:70));
        }
        require4(resize({},Left,200,10,100,90).w==1);
        require4(resize({},Bottom,-30,50,100,90).h==90);
    }
    prefs.dos=true;require4(prefs.suggest("MAIN999.CLR",false,".ans")=="MAIN99EN.ANS");
}
}

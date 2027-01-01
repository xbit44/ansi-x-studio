#pragma once
#include "verify5.h"
#include <iostream>
#include "workbench.h"
#include "surface.h"
namespace ax {
inline void editorTests(const fs::path& root){
    workbenchTests(root);verify5(root);
    {
        using namespace std;
        auto test=[](bool valid,const char* what){if(!valid)throw runtime_error(string("TrueColor: ")+what);};
        {
            FilePrefs5 prefs;auto old=prefs.bytes();prefs.mixed=true;
            FilePrefs5 reopened;reopened.read(prefs.bytes());test(reopened.mixed,"mixed preference");
            reopened.read(old);test(!reopened.mixed,"default mixed off");
            Artwork src;
            src.data="\033[1;31mA\033[0;3;9;127tB\033[22;5m\033[1;255;0;32tC"
                     "\033[25;42mD\033[0mE\033[38;2;9;8;7mF\033[1;0;0;0tG";
            auto image=importGrid(src,7);Options o;useGrid(o,image);
            auto f=convert(image,o);
            test(o.rich==True24&&f.cells[0].fg==12&&f.cells[1].fg==12&&f.cells[1].bg==direct(3,9,127)
                &&f.cells[2].blink&&f.cells[2].fg==direct(255,0,32)&&f.cells[2].bg==direct(3,9,127)
                &&!f.cells[3].blink&&f.cells[3].bg==2&&f.cells[4].fg==7&&f.cells[4].bg==0
                &&f.cells[5].fg==direct(9,8,7)&&f.cells[6].fg==direct(0,0,0),"CT24BC channel state");
            Painter pen{};
            for(bool background:{false,true}){
                pen.background=background;
                o.swatches=0;
                auto swatches=inks(o,pen,&f);
                test(swatches.size()==256&&swatches.front()==0&&swatches.back()==255,"bounded RGB swatch list");
                o.swatches=4;
                auto used=inks(o,pen,&f);
                test(find(used.begin(),used.end(),direct(3,9,127))!=used.end(),"used RGB swatch");
            }
            o.swatches=0;
            Delivery d;d.mixed=true;
            auto raw=deliver(image,o,d);
            Artwork exported;exported.data=raw;
            test(!image.risky&&!importGrid(exported,7).risky,"CT24BC colors are static art");
            exported.data+="@NAME@";
            test(importGrid(exported,80).risky,"BBS command after mixed colors");
            test(raw.find("\033[0;3;9;127t")!=string::npos&&raw.find("\033[1;255;0;32t")!=string::npos&&
                 raw.find("38;2;")==string::npos&&raw.find("48;2;")==string::npos&&raw.find("1;31")!=string::npos,"mixed stream");
            test(encode(f).find("38;2;")!=string::npos&&raw==encode(f,true),"standard default");
            ofstream(root/"cterm-mixed.ans",ios::binary)<<raw;
            for(bool optimize:{false,true}){
                d.optimize=optimize;d.sauce=true;
                auto data=deliver(image,o,d);Terminal52 t(image,o,d);
                test(t.tape.fileBytes==data.size()&&t.tape.ends.size()==7&&t.mixed,"mixed terminal byte count");
                auto plain=d;plain.mixed=false;
                for(int mode:{0,1}){auto indexed=o;indexed.rich=mode;
                    test(deliver(image,indexed,d)==deliver(image,indexed,plain),"indexed unchanged");}
                for(int fmt:{int(PicturePNG),int(PlainASCII)}){auto a=d,b=plain;a.format=b.format=fmt;
                    test(deliver(image,o,a)==deliver(image,o,b),"non-ANSI unchanged");}
                Frame many;many.w=40;many.h=20;many.rich=True24;
                int colors[]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,45,252,direct(0,0,0),direct(20,90,255)};
                for(int i=0;i<800;++i)many.cells.push_back({uint8_t('A'+i%26),colors[i%20],colors[(i/20+i*7)%20],bool(i%2)});
                Artwork mix;mix.data=encode(many,true);
                auto in=importGrid(mix,40);Options opt;useGrid(opt,in);
                Artwork re;re.data=deliver(in,opt,d);auto decoded=importGrid(re,40);
                auto cells=decoded.original->cells;test(cells.size()==many.cells.size(),"mixed dimensions");
                for(size_t i=0;i<cells.size();++i){
                    auto a=cells[i],b=many.cells[i];
                    test(a.ch==b.ch&&a.blink==b.blink&&palette(a.fg,true)==palette(b.fg,true)&&
                         palette(a.bg,true)==palette(b.bg,true),"mixed colors round trip");
                }
            }
            for(auto bad:{"\033[1;200;0tX","\033[2;0;0;0tX","\033[1;;0;3tX","\033[1;1;2;256tX","\033[0;0;3;4;5tX","\033[8;25;80tX"}){
                bool refused=false;try{Artwork art;art.data=bad;importGrid(art,1);}catch(exception&){refused=true;}
                test(refused,"invalid CT24BC");
            }
            cout<<"PASS SyncTERM mixed channels, transitions, blink, standard output, terminal bytes and preferences"<<endl;
        }
        Artwork input;
        input.data="\033[38;2;17;34;51;48;2;1;2;3mA\033[38;5;45;5mB\033[0mC";
        auto im=make_shared<Image>(importGrid(input,3));
        Options mode;useGrid(mode,*im);
        auto rgb=convert(*im,mode);
        test(mode.rich==True24&&rgb.cells[0].fg==direct(17,34,51)&&rgb.cells[0].bg==direct(1,2,3)
            &&rgb.cells[1].blink&&rgb.cells[1].fg==45,"mixed RGB, indexed and blink");
        test(parseHex("#112233")==direct(17,34,51)&&parseHex("ee3140")==direct(238,49,64)&&parseHex("#123")==-1,"hex");
        Artwork iso;iso.data="\033[38:2::17:34:51;48:2:1:2:3mA\033[38:5:45;5mB\033[0mC";
        test(importGrid(iso,3).pixels==im->pixels,"colon RGB syntax");
        auto original=encode(rgb);
        test(original.find("38;2;17;34;51;48;2;1;2;3m")!=string::npos,"SGR output");
        Artwork again;again.data=original;
        auto back=importGrid(again,3);
        test(back.pixels==im->pixels,"ANSI round trip");
        comparison(rgb,*im,mode,true);
        test(rgb.bitmap.w==3*24+24&&rgb.hidden.w==rgb.bitmap.w&&encode(rgb)==original,"comparison");
        for(int m:{0,1}){
            mode.rich=m;auto down=convert(*im,mode);
            for(auto c:down.cells)test(c.fg<colorsFor(m)&&c.bg<colorsFor(m,8),"indexed fallback");
            test(encode(down).find("38;2;")==string::npos,"indexed export");
        }
        mode.rich=True24;test(encode(convert(*im,mode))==original,"switch back");
        Terminal52 view(*im,mode,Delivery{});view.render();
        test(view.screen.cells[0].fg==direct(17,34,51)&&view.rich==True24,"terminal RGB");
        view.action(23,0,0,false);view.render();test(view.screen.cells[0].fg<256,"terminal fallback");
        view.action(27,0,0,false);view.render();test(view.screen.cells[0].fg==direct(17,34,51),"terminal restore");
        auto png=capture52(view.screen);test(png.at(25)==2,"RGB PNG");
        ofstream(root/"rgb.png",ios::binary)<<png;
        mode.favorites={direct(0,0,0),direct(13,71,94),255};
        auto preset=fromPreset(presetBytes(mode),Options{});
        test(preset.rich==True24&&preset.favorites==mode.favorites,"preset and favorites");
        auto geo=geometry(*im,mode);Painter edit;
        edit.stroke[0]={{'Z',direct(89,90,91),direct(11,22,33)},15};
        edit.commit(geo,mode,false);
        auto rendered=convert(*im,mode);
        test(rendered.cells[0].fg==direct(89,90,91),"RGB brush");
        Page4 d;d.image=im;d.opts=mode;d.clean();
        auto decode=[](fs::path&,int,bool,int)->Source{throw runtime_error("unexpected link");};
        auto loaded=fromProject(projectBytes(d),decode);
        test(encode(convert(*loaded.image,loaded.opts))==encode(rendered)&&loaded.opts.favorites==mode.favorites,"project and edits");
        auto jobs=planBatch({"welcome.png"},root,4);
        test(jobs.size()==3&&jobs[0].dest.filename()=="welcome.ans"&&jobs[1].dest.filename()=="welcome-256.ans"&&
            jobs[2].dest.filename()=="welcome-24bit.ans"&&jobs[2].mode==True24,"three filenames");
        auto single=planBatch({"welcome.png"},root,3);test(single.size()==1&&single[0].mode==True24,"24-only batch");
        for(auto v:{"\033[38;2;1;2mX","\033[48;2;0;300;10mX"}){
            bool failed=false;try{Artwork bad;bad.data=v;importGrid(bad,1);}catch(exception&){failed=true;}
            test(failed,"invalid RGB");
        }
        auto blank=blank51(80,25,3,0,0);
        test(blank.opts.rich==True24,"new RGB art");
        Image ramp;ramp.w=160;ramp.h=100;
        for(int y=0;y<100;y++)for(int x=0;x<160;x++)ramp.pixels.push_back(0xff000000u|(x<<16)|(y<<8)|73);
        Options o;o.columns=80;o.rows=25;o.rich=True24;
        auto f=convert(ramp,o);
        test(f.used>256&&f.used<=4000&&f.cells.size()==2000,"direct RGB image");
        Delivery del;del.sauce=true;auto path=root/"ramp-24bit.ans";
        ofstream(path,ios::binary)<<deliver(ramp,o,del);
        auto rt=importGrid(readArtwork(path),80);
        Options restored;useGrid(restored,rt);
        test(convert(rt,restored).bitmap.pixels==f.bitmap.pixels,"80-column RGB SAUCE round trip");
        for(int pattern=0;pattern<=Sierra;++pattern){o.pattern=pattern;test(convert(ramp,o).used>256,"dither");}
        auto fx=make_shared<Effects>();fx->stack.emplace_back().grade[0].look=2;
        o.effects=fx;test(convert(ramp,o).used>256,"RGB enhancement");
        if(auto old=getenv("AX_V52")){
            int count=0;
            for(auto& entry:fs::directory_iterator(old)){
                auto path=entry.path();
                if(path.extension()==".axp"){
                    auto bytes=read4(path);auto prior=fromProject(bytes,decode);
                    auto copy=fromProject(projectBytes(prior),decode);
                    test(read4(path)==bytes&&encode(convert(*copy.image,copy.opts))==encode(convert(*prior.image,prior.opts)),"5.2 project upgrade");
                    ++count;
                }else if(path.extension()==".axpreset"){
                    auto bytes=read4(path);auto prior=fromPreset(bytes,Options{});
                    test(fromPreset(presetBytes(prior),Options{}).rich==prior.rich&&read4(path)==bytes,"5.2 preset");
                    ++count;
                }
            }
            test(count>=16,"5.2 examples");
        }
        cout<<"PASS RGB import/export, editing, projects, presets, compare, terminal, fallback, batch, PNG, SAUCE and enhancement"<<endl;
    }
    auto check=[](bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);};
    auto reject=[&](auto fn){bool failed=false;try{fn();}catch(...){failed=true;}check(failed,"Missing validation");};
{
    using namespace std;
    auto dir=root/"three";fs::create_directories(dir);
    Image pic;pic.w=16;pic.h=12;
    for(int n=0;n<192;++n)pic.pixels.push_back(0xff000000u|((n*91357u)&0xffffff));
    Options opt;opt.columns=8;opt.rows=3;
    FilePrefs5 prefs;Delivery d;d.ask=true; // old separate-path preference must not prompt
    auto src=dir/"my.board.png",first=dir/"my.board.ans",rgb=dir/"my.board-24bit.ans";
    check(prefs.picture.suggest(src,d,True24,true)==first.filename(),"first name");
    check(prefs.picture.suggest(first,d,True24,true,true)=="my.board-copy.ans","protect artwork");
    auto paths=exportPaths(first,src,d,prefs,false,true);
    check(paths==vector<fs::path>{first,dir/"my.board-256.ans",rgb},"derived names");
    d.suffix="_hi";
    check(exportPaths(dir/"another name.ans",src,d,prefs,false,true)[1]==dir/"another name_hi.ans","renamed");
    prefs.dos=true;
    auto dos=exportPaths(dir/"MYBOAREN.ANS",src,d,prefs,true,true);
    check(dos[1]==dir/"MYBOARFX.ANS"&&dos[2]==dir/"MYBOAR24.ANS","DOS names");
    prefs.dos=false;d.suffix="-256";
    auto write=[&](fs::path path,const string& str,bool replace){
        check(replace==fs::exists(path),"overwrite authorization");
        ofstream out(path,ios::binary);out<<str;check(bool(out),"output write");
    };
    int prompts=0;
    auto run=[&](bool allow){
        return exportArtwork(pic,opt,d,prefs,src,first,false,true,write,[&](const string& msg){
            ++prompts;check(msg.find(rgb.u8string())!=string::npos,"missing overwrite name");return allow;
        });
    };
    fs::create_directory(rgb);reject([&]{run(true);});fs::remove(rgb);
    d.suffix="-24bit";reject([&]{run(true);});d.suffix="-256";
    write(rgb,"original",false);
    reject([&]{exportArtwork(pic,opt,d,prefs,rgb,first,false,true,write,[](auto){return true;});});
    check(!run(false)&&prompts==1&&!fs::exists(first)&&!fs::exists(paths[1])&&read4(rgb)=="original","cancel all");
    d.format=PicturePNG;d.home=d.clear=d.sauce=true;d.title="Example";opt.rich=True24;
    check(run(true)&&prompts==2&&read4(dir/"my.board-24bit.ans.bak")=="original","one confirmation");
    check(!run(false)&&prompts==3,"decline replace all");
    d.format=CurrentANSI;
    for(int mode=0;mode<=True24;++mode){
        opt.rich=mode;
        check(read4(paths[mode])==deliver(pic,opt,d),"full quality triple export");
        auto verify=[&](Options o){
            auto bytes=presetBytes(o);
            auto restored=fromPreset(bytes,Options{});
            check(presetBytes(restored)==bytes&&convert(pic,o).cells.size()==24,"preset and render");
        };
        for(int i=0;i<=SmallScreen;++i){auto o=opt;applyPreset(o,i);verify(o);}
        for(int style=0;style<=CustomBlock;++style)for(int pattern=0;pattern<=Sierra;++pattern){
            auto o=opt;o.style=style;o.pattern=pattern;o.font=pattern%5;o.custom=pattern%5;
            o.fit=Fit(pattern%4);o.crop={2,2,10,8};o.paper=0x134567;o.swatches=pattern%6;verify(o);
        }
        for(auto& a:adjustments)for(int v:{a.low,0,a.high}){
            auto o=opt;o.*a.member=v;verify(o);
        }
        for(int format=0;format<=SpitfireCLR;++format)for(int profile=0;profile<3;++profile)
        for(int flags=0;flags<16;++flags){
            Delivery out;out.profile=profile;out.format=format;out.author="Studio";out.group="Group";
            out.optimize=flags&1;out.clear=flags&2;out.home=flags&4;out.sauce=flags&8;
            Stream4 saved;saved.delivery(out);Stream4 opened(saved.data);Delivery restored;opened.delivery(restored);opened.end();
            Stream4 again;again.delivery(restored);
            auto data=deliver(pic,opt,restored);
            check(!data.empty()&&saved.data==again.data,"delivery round trip");
            check((data.find("SAUCE00")!=string::npos)==(out.sauce&&format!=PicturePNG),"SAUCE switch");
        }
    }
    cout<<"PASS Export All names, collisions, cancel, backup, full output and settings matrix"<<endl;
}
    Artwork art;art.data="\033[5;31;44mHELLO WORLD";
    auto image=std::make_shared<Image>(importGrid(art,80));Options o;useGrid(o,*image);
    auto geo=geometry(*image,o);auto original=convert(*image,o);
    auto c=original.cells[0];check(c.ch=='H'&&c.blink,"source");
    Painter p;p.mask=2;p.ink.fg=10;
    p.begin(0,0,original);p.move(3,0,80);check(p.commit(geo,o,false),"stroke");
    auto ink=convert(*image,o);
    auto a=ink.cells[0];check(a.ch==c.ch&&a.fg==10&&a.bg==c.bg&&a.blink,"foreground");
    p.mask=8;p.begin(0,0,ink);p.commit(geo,o,false);
    auto b=convert(*image,o).cells[0];
    check(!b.blink&&b.fg==10&&b.bg==c.bg&&b.ch=='H',"blink");
    o.columns=79;check(!activeLayer(o,geometry(*image,o))&&!layerNotice(*image,o).empty(),"park");
    o.columns=80;o.fit=Manual;o.crop={4,0,image->w-4,image->h};
    check(!activeLayer(o,geometry(*image,o)),"crop");
    o.fit=Contain;o.crop={};check(convert(*image,o).cells[0].fg==10,"unpark");
    o.visible=false;check(encode(convert(*image,o))==encode(original),"visibility");o.visible=true;
    p.selection={0,0,4,1};p.clear=true;p.fillSelection(80);p.commit(geo,o,true);
    check(convert(*image,o).cells[0].ch==32,"clear");
    p.clear=false;p.fillSelection(80);p.commit(geo,o,true);check(!o.layers,"restore");
    Clip clip;p.selection={0,0,11,1};p.copy(original,clip);
    p.transparent=true;p.cx=12;p.floatClip(clip,80,1);check(p.stroke.size()==10,"transparent");
    p.transparent=false;p.floatClip(clip,80,1);check(p.stroke.size()==11,"standard");
    p.commit(geo,o,false);check(convert(*image,o).cells[12].blink,"paste");
    o.favorites={1,5,9};o.swatches=5;
    Page4 d;d.opts=o;d.image=image;d.path="sample.clr";d.edit=true;
    d.output.title="Artwork";d.x=11;d.y=9;d.zoom=1.5;
    auto bytes=projectBytes(d);
    auto decode=[](fs::path&,int,bool,int)->Source{throw std::runtime_error("Unexpected link");};
    auto copy=fromProject(bytes,decode);
    check(projectBytes(copy)==bytes&&copy.image->pixels==image->pixels,"project");
    check(!copy.hasSaveTarget(false)&&!copy.hasSaveTarget(true),"recovery requires Save As");
    auto recovered=copy;recovered.path=fs::absolute(root/"saved.clr");
    check(recovered.hasSaveTarget(false)&&!recovered.hasSaveTarget(true),"screen destination");
    recovered.project=fs::absolute(root/"saved.axp");
    check(recovered.hasSaveTarget(true),"project destination");
    check(deliver(*copy.image,copy.opts,copy.output)==encode(convert(*image,o)),"project export");
    reject([&]{fromProject(bytes.substr(0,bytes.size()-1),decode);});
    reject([&]{fromProject(bytes+"?",decode);});
    d.linked=true;auto link=projectBytes(d);check(link.size()<bytes.size(),"linked size");
    check(fromProject(link,[&](fs::path&,int w,bool,int){check(w==80,"width");return image;}).image==image,"linked");
    auto preset=presetBytes(o);auto clean=fromPreset(preset,Options{});
    check(!clean.layers&&clean.favorites==o.favorites&&!clean.crop.w,"preset");
    reject([&]{fromPreset(preset.substr(1),o);});
    auto write=[](fs::path path,const std::string& str,bool){std::ofstream out(path,std::ios::binary);out<<str;require4(bool(out));};
    write(root/"editor.axp",bytes,true);
    auto dest=root/"save.clr";write(dest,"a",true);writeWithBackup(dest,"b",write);writeWithBackup(dest,"c",write);
    check(read4(root/"save.clr.bak")=="b"&&read4(dest)=="c","backup");
    reject([&]{writeWithBackup(dest,"!",[](auto,auto,bool){throw std::runtime_error("simulated backup failure");});});
    check(read4(dest)=="c","backup failure");
    auto batch=planBatch({"a/b.png","c/b.jpg"},root,2);
    check(batch.size()==4&&batch[2].skip&&batch[3].skip,"batch");
}
}

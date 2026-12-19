#pragma once
#include "../src/engine.h"
#include <fstream>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <algorithm>
namespace ax {
inline void formatChecks(const Image& im,const std::filesystem::path& dir,const std::string& stem){
    auto check=[](bool ok,const char* message){if(!ok)throw std::runtime_error(message);};
    auto reject=[&](auto fn){bool caught=false;try{fn();}catch(const std::exception&){caught=true;}check(caught,"expected rejection");};
    std::filesystem::create_directories(dir);
    Options o;o.rows=25;
    for(int i=0;i<6;i++){
        Delivery d;
        d.format=i==5?CurrentANSI:i;
        o.rich=i==5;
        o.ice=i==1||i==3;
        auto reference=convert(im,o);
        auto basic=deliver(im,o,d);
        if(i==0||i==5){
            check(basic==encode(reference),"default differs");
            check(basic.find("\033[2J")==std::string::npos&&basic.find("\033[H")==std::string::npos,"default screen controls");
        }
        d.preset(2);d.optimize=false;d.clear=true;d.home=true;
        auto full=deliver(im,o,d);
        if(i==0||i==1||i==5){
            check(full.size()>=basic.size()&&full.find("\033[2J\033[H")!=std::string::npos,"custom profile");
            Artwork a;a.data=full;
            auto original=importGrid(a,80);Options same;useGrid(same,original);
            check(convert(original,same).bitmap.pixels==reference.bitmap.pixels,"expanded ANSI mismatch");
        }
        d.preset(1);
        d.title="A test";d.group="Studio";d.author="QA";
        auto bytes=deliver(im,o,d);
        auto file=dir/(stem+"-"+std::to_string(i)+extensions[d.format]);
        std::ofstream stream(file,std::ios::binary);stream<<bytes;stream.close();check(bool(stream),"write");
        if(i==4){check(bytes==basic&&bytes.substr(1,3)=="PNG","PNG header");continue;}
        auto a=readArtwork(file);
        check(a.title==d.title&&a.author==d.author&&a.group==d.group&&a.sauce&&a.width==80&&a.data==basic,"metadata");
        check(bytes.size()==basic.size()+129,"metadata length");
        auto original=importGrid(a,a.width);Options same;useGrid(same,original);
        check(same.columns==80&&same.rows==25,"dimensions");
        if(i==2)check(std::all_of(basic.begin(),basic.end(),[](char c){return (c>=32&&c<=126)||c==10||c==13;}),"non ASCII");
        else check(convert(original,same).bitmap.pixels==reference.bitmap.pixels,"round trip pixels");
        if(i==3)check(basic.size()==4000&&deliver(original,same,d)==bytes,"BIN round trip");
        if(i==1||i==0||i==5)check(deliver(original,same,d)==bytes,"ANSI re-export");
    }
    Artwork sample;
    sample.data="\033[5;31;44mA\xdb\033[25mB\033[5;48;5;10mC\033[0mZ";
    auto decoded=importGrid(sample,5);
    Options settings;
    useGrid(settings,decoded);
    auto rendered=convert(decoded,settings);
    check(!settings.ice&&rendered.hidden.w==40&&rendered.cells[3].bg==10,"blink and indexed backgrounds");
    check(rendered.cells[1].blink&&!rendered.cells[2].blink&&rendered.cells[3].blink,"blink boundaries");
    check(rendered.hidden.pixels[8]==palette(1,false),"hidden full block");
    sample.data="\033[5;44mA";
    sample.ice=true;
    check(importGrid(sample,1).original->cells[0].bg==9,"automatic iCE");
    sample.attributes=ClassicBlink;
    check(importGrid(sample,1).original->cells[0].blink,"classic override");
    sample.attributes=BrightPaper;sample.ice=false;
    check(importGrid(sample,1).original->cells[0].bg==9,"bright override");
    sample.attributes=Detect;sample.data="\033[?33h\033[5;42mA\033[?33lB";
    auto mixed=importGrid(sample,2);
    check(mixed.original->cells[0].bg==10&&mixed.original->cells[1].blink,"mixed attributes");
    sample.data="\033[5;31;44m\xdb\033[25mB\033[5mC\033[0mD";
    auto blocks=importGrid(sample,4);useGrid(settings,blocks);
    for(bool optimize:{true,false}){
        Delivery d;d.optimize=optimize;
        sample.data=deliver(blocks,settings,d);
        auto again=importGrid(sample,4);
        check(convert(again,settings).hidden.pixels==convert(blocks,settings).hidden.pixels,"hidden block export");
    }
    static bool once=false;
    if(!once&&std::getenv("AX_SAMPLES")){
        once=true;
        auto base=std::filesystem::path(std::getenv("AX_SAMPLES"));
        auto folder=dir.parent_path()/"legacy";
        std::filesystem::create_directories(folder);
        check(artworkPath("MAIN999.CLR")&&artworkPath("test.cLr"),"CLR names");
        for(auto name:{"welcome.ans","MAIN999.CLR.ans"}){
            auto art=readArtwork(base/name);
            auto im2=importGrid(art,80);Options opts;useGrid(opts,im2);
            auto f=convert(im2,opts);
            int count=0;
            std::ofstream raw(folder/(std::string(name)+".cells"),std::ios::binary);
            for(auto c:f.cells){raw.put(c.ch);raw.put(c.fg);raw.put(c.bg);raw.put(c.blink);count+=c.blink;}
            std::cout<<name<<" rows "<<f.h<<" blinking "<<count<<std::endl;
            if(name[0]=='w'){
                check(count==116&&f.h==22&&f.cells[18*80+5].blink&&f.cells[18*80+5].ch==250,"welcome light");
                for(auto c:f.cells)if(c.ch==254)check(!c.blink,"power button");
            }
            for(int format:{int(CurrentANSI),int(SpitfireCLR),int(PicturePNG)}){
                Delivery d;d.format=format;auto bytes=deliver(im2,opts,d);
                auto file=folder/(std::string(name)+extensions[format]);
                validateTarget(file,base/name,format);
                std::ofstream(file,std::ios::binary)<<bytes;
                if(format==PicturePNG)continue;
                auto restored=importGrid(readArtwork(file),80);
                auto back=convert(restored,opts);
                check(back.bitmap.pixels==f.bitmap.pixels&&back.hidden.pixels==f.hidden.pixels,"legacy round trip phases");
                for(size_t k=0;k<f.cells.size();++k)
                    check(back.cells[k].ch==f.cells[k].ch&&back.cells[k].blink==f.cells[k].blink,"legacy characters");
            }
            comparison(f,im2,opts,true);
            if(count)check(f.hidden.w==f.bitmap.w,"comparison blink");
        }
    }
    Artwork symbols;symbols.data="\x02\x03";
    check(importGrid(symbols,2).original->cells[1].ch==3,"CP437 face and heart");
    Artwork fixture;fixture.data="Abc\033[2;4H\033[1;31mX\033[0m\r\nOK";
    auto g=importGrid(fixture,79).original;
    check(g->w==79&&g->h==3&&g->cells[82].ch=='X'&&g->cells[82].fg==12,"cursor positioning");
    fixture.data="1234\r\n5678";check(importGrid(fixture,4).original->h==2,"wrap plus CRLF");
    fixture.data="12345678";check(importGrid(fixture,4).original->h==2,"continuous wrap");
    fixture.data="\033[999999H";reject([&]{importGrid(fixture,80);});
    fixture.data="\033]52;blocked";reject([&]{importGrid(fixture,80);});
    fixture.data="abc";fixture.bin=true;reject([&]{importGrid(fixture,80);});
    Delivery d;d.format=RawBIN;d.sauce=true;o.columns=79;
    reject([&]{deliver(im,o,d);});
    d.suffix="../bad";reject([&]{d.validate();});
    d.suffix="_hi";d.validate();
    check(pairedPath("demo.ans",d)=="demo_hi.ans","paired suffix");
    reject([&]{validateTarget(dir/"demo.ans",{},CurrentANSI,dir/"demo.ans");});
    reject([&]{validateTarget(dir/(stem+"-0.ans"),dir/(stem+"-0.ans"),CurrentANSI);});
}
}

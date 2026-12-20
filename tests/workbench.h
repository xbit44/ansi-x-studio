#pragma once
#include "../src/form51.h"
#include "../src/terminal52.h"
namespace ax {
inline void workbenchTests(const fs::path& root){
    using namespace std;
    auto test=[](bool v,const char* s){if(!v)throw runtime_error(string("Workbench: ")+s);};
    auto invalid=[&](auto fn){try{fn();}catch(const exception&){return;}throw runtime_error("Expected rejection");};
    {
        Artwork a;a.data="\x1b[4m\x1b[5mA\x1b[0m"+string(78,' ')+ "BC";
        auto im=importGrid(a,80);Options o;useGrid(o,im);
        Delivery d;d.home=d.clear=d.sauce=true;
        Terminal52 view(im,o,d);
        view.hits={{0,0,10,10,1},{10,0,10,10,6}};
        view.key(9);view.key(9);view.key(13);test(!view.wrap,"keyboard toggle");
        view.key(9,true);view.key(13);test(view.wrap,"reverse focus");
        auto tap=[&](int id){view.action(id,0,0,false);};
        view.render();
        test(view.ignored&&view.blinking&&view.edgeRows==1,"ANSI checks");
        test(view.screen.cells[80].ch=='C'&&view.tape.fileBytes==deliver(im,o,d).size(),"wrapping and SAUCE");
        view.off=view.dirty=true;view.render();
        test(view.screen.cells[0].ch==32,"blink off");
        tap(24);view.render();test(view.screen.cells[0].bg==8&&view.screen.cells[0].ch=='A',"iCE interpretation");
        tap(6);view.render();test(view.screen.cells[79].ch==32&&view.screen.cells[80].ch==32,"no autowrap");
        tap(6);tap(15);view.key('0');view.key(13);test(view.popup==6,"invalid custom width");
        view.key(8);view.key('4');view.key('0');view.key(9);view.key('2');view.key(13);
        view.render();test(view.extent==2&&view.screen.cells[0].ch=='C',"scrollback");
        tap(7);view.render();test(view.extent==3&&view.screen.cells[40].ch=='C',"prompt");
        view.key(-7);view.render();test(view.top==0&&view.screen.cells[0].ch=='A',"home");
        view.key(-8);view.render();test(view.top==3,"end");
        for(int i=0;i<5;i++){
            tap(110+i);view.render();test(view.screen.bitmap.w==40*fontWidths[i]&&view.screen.bitmap.h==2*fontHeights[i],"font");
            test(capture52(view.screen).substr(1,3)=="PNG","capture");
        }
        for(int i=1;i<=12;i++){
            tap(120+i);test(view.count==0,"restart");
            view.last-=chrono::seconds(60);view.tick();test(view.done(),"speed");
        }
        tap(121);view.key(32);view.last-=chrono::seconds(10);view.tick();test(!view.count&&view.paused,"pause");
        tap(120);test(view.done(),"instant");
        auto narrow=blank51(79,25,1,0,0);
        Terminal52 t(*narrow.image,narrow.opts,narrow.output);
        t.render();test(!t.extent&&t.line(79)==1&&t.rich,"79 CRLF");
        t.action(22,0,0,false);test(!t.rich&&!t.warnings.empty(),"indexed warning");
        auto bright=blank51(80,25,2,12,0);
        Terminal52 u(*bright.image,bright.opts,bright.output);
        u.action(24,0,0,false);u.render();test(u.screen.cells[0].blink&&u.screen.cells[0].bg==4,"bright to blink");
        cout<<"PASS 5.2 terminal playback, wrapping, scrollback, colors, blink, fonts, metadata and control warnings"<<endl;
    }
    Form51 tab("focus","");tab.field("A","","");tab.field("B","","");
    tab.key(9,true);test(tab.focus==1,"reverse tab");tab.key(9);test(tab.focus==0,"tab");
    invalid([]{blank51(0,25,0,0,0);});
    invalid([]{blank51(320,1000,0,0,0);});
    auto decode=[](fs::path&,int,bool,int)->Source{throw runtime_error("unexpected link");};
    if(auto samples=getenv("AX_SAMPLES")){
        auto path=fs::path(samples)/"p5.axp";
        if(fs::exists(path)){
            auto old=read4(path);auto d=fromProject(old,decode);
            test(d.previous5&&convert(*d.image,d.opts).used==40,"Preview 5 enhanced project");
            auto copy=fromProject(projectBytes(d),decode);
            test(!copy.previous5&&read4(path)==old&&convert(*copy.image,copy.opts).used==40,"upgraded copy");
            auto im=importGrid(readArtwork(path.parent_path()/"MAIN999.CLR.ans"),80);Options o;useGrid(o,im);
            for(bool rich:{false,true}){
                o.rich=rich;auto f=convert(im,o);comparison(f,im,o,true);
                test(f.used==12&&f.alternateUsed==12,"plain Space Needle comparison");
            }
        }
    }
    for(int mode:{0,1,2}){
        auto d=blank51(80,25,mode,0,0);auto& o=d.opts;auto& src=*d.image;
        auto render=[&](){return convert(src,o);};
        auto geo=geometry(src,o);auto key=gridKey(geo);Painter p;Style51 st;
        test(render().used==1&&o.rich==(mode==1)&&o.ice==(mode==2),"blank");
        p.ink={219,14,0,true};box51(render(),p,{0,0,80,10},st);p.commit(geo,o,false);
        auto f=render();
        test(f.cells[0].ch==218&&f.cells[79].ch==191&&column51(f)==10,"border");
        box51(f,p,{4,0,1,12},st);p.commit(geo,o,false);f=render();
        test(f.cells[4].ch==194&&f.cells[724].ch==197,"joins");
        p.cx=5;p.cy=1;type51(f,p,st,"BBS");p.commit(geo,o,false);
        f=render();test(f.cells[85].ch=='B'&&f.cells[85].fg==7,"keep ink");
        p.cx=5;st.insert=true;type51(f,p,st,"A");p.commit(geo,o,false);
        test(render().cells[86].ch=='B',"insert");
        replace51(render(),p,"ABBS","TEST",0);p.commit(geo,o,false);
        p.selection={5,1,4,1};move51(render(),p,1,2);p.commit(geo,o,false);
        test(render().cells[246].ch=='T'&&render().cells[85].ch==32,"move");
        test(flip51(218,true)==191&&flip51(218,false)==192,"flip");
        p.stop();p.cx=1;p.cy=1;st={};p.ink={219,11,0};
        flood51(render(),p,st,o,{});test(p.stroke.size()==24,"contiguous fill");p.commit(geo,o,false);
        p.cx=6;p.cy=3;flood51(render(),p,st,o,{});test(p.stroke.empty(),"protected");
        p.stop();p.cx=14;p.cy=6;p.selection={12,5,4,3};
        flood51(render(),p,st,o,{});test(p.stroke.size()==12,"selection boundary");p.stop();
        for(int i=0;i<=10;i++){
            p.cx=12;p.cy=5;st.pattern=i;flood51(render(),p,st,o,{1,1,{{178,11,0}}});
            test(!p.stroke.empty(),"pattern");p.stroke.clear();
        }
        auto b=bookAt(o,key);b.sheets.push_back(Sheet{});b.index=1;b.current().name="Top";
        setBook(o,key,b);p.stroke[0]={{'X',14,0},15};p.commit(geo,o,false);
        test(render().cells[0].ch=='X',"composite");b=bookAt(o,key);
        b.current().shown=false;setBook(o,key,b);test(render().cells[0].ch==218,"visibility");
        b.current().shown=true;b.current().locked=true;setBook(o,key,b);
        invalid([&]{p.stroke[0]={{'Y',10,0},15};p.commit(geo,o,false);});
        b.current().locked=false;shiftLayer51(b.current(),80,25,1,1);setBook(o,key,b);
        test(render().cells[81].ch=='X',"move layer");
        auto copy=b;merge51(copy,1,o);test(copy.sheets.size()==1&&copy.current().marks->count(81),"merge");
        auto undo=o;test(Canvas51{79,25}.apply(src,o)>0,"clipping");
        o=undo;test(!Canvas51{82,26,1,1}.apply(src,o)&&render().cells[166].ch=='X',"anchor");
        Canvas51{82,27,0,0,1,-1,1}.apply(src,o);test(render().cells[248].ch=='X',"insert row");
        auto bytes=projectBytes(d);
        auto saved=fromProject(bytes,decode);test(projectBytes(saved)==bytes,"layer project");
        test(encode(convert(*saved.image,saved.opts))==encode(render()),"flatten");
        invalid([&]{fromProject(bytes.substr(0,120),decode);});
        ofstream(root/("layers"+to_string(mode)+".axp"),ios::binary)<<bytes;
    }
    Keys51 k;k.profile=2;k.strip=true;Keys51 m;m.load(k.bytes());test(m.strip&&m.profile==2,"profile");
    invalid([&]{k.bindings="PPPPPPPP";k.bytes();});
    Form51 t("test","");t.number("Rows",25,1,1000,"");t.action(0,0,0,false);t.key('0');t.key(13);
    test(!t.valid&&!t.closed,"numeric validation");t.key('8');t.key(13);test(t.accepted,"numeric accept");
    cout<<"PASS 5.1 canvas, layers, formats, profiles, colors, boxes, fills, text and project migration"<<endl;
}
}

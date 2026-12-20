#include "engine.h"
#include "editor.h"
#include "quality.h"
#include <windows.h>
#include "window_placement.h"
#include <objbase.h>
#include <cmath>
#include <iostream>
#include <fstream>
#include <stdexcept>
using namespace std;using namespace ax;namespace fs=std::filesystem;
void check(bool valid){if(!valid)throw runtime_error("Check failed");}
int wmain(int argc,wchar_t** argv){
    if(argc!=3)return 2;
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    try{
        fs::path root=argv[2];fs::create_directories(root);
        MONITORINFOEXW left{};
        wcscpy_s(left.szDevice,L"Left");
        left.rcWork={-1920,-120,0,920};
        studio_window::Position saved{L"Left",150,40,1200,760,true};
        check(studio_window::fit(saved,left) && saved.x==-1770 && saved.y==-80 && saved.maximized);
        saved={L"Other",10,20,1200,760};
        check(!studio_window::fit(saved,left));
        saved={L"Left",1500,-200,1200,1600};
        check(studio_window::fit(saved,left) && saved.x==-1200 && saved.y==-120 && saved.height==1040);
        cout<<"PASS secondary display placement and bounds"<<endl;
        editorTests(root);cout<<"PASS editor tests"<<endl;
        int samples=0,count=0;
        for(auto& entry:fs::directory_iterator(argv[1])){
            auto im=openImage(entry.path());
            string name=entry.path().stem().string();
            cout<<name<<" "<<im->w<<" x "<<im->h<<endl;samples++;
            qualityChecks(*im,root/"quality",name);
            for(auto dims:{pair{79,0},pair{80,0},pair{80,24},pair{80,25},pair{80,50},pair{132,0},pair{160,0},pair{58,36}}){
                for(int v=0;v<4;v++){
                    Options o;o.columns=dims.first;o.rows=dims.second;o.style=(v&1)?SolidEdge:Adaptive;o.rich=(v&2)!=0;
                    Frame out=convert(*im,o);
                    check(out.w==dims.first&&out.h==(o.rows?o.rows:max(1,int(lround(out.w*im->h/(2.*im->w))))));
                    auto prefix=name+(o.rows?"_":"_auto_")+to_string(out.w)+"x"+to_string(out.h)+"_"+(o.style==SolidEdge?"solid":"adaptive")+(o.rich?"256":"16");
                    auto data=encode(out);
                    saveAnsi(root/(prefix+".ans"),data,true);
                    ofstream ref(root/(prefix+".grid"),ios::binary);
                    for(auto c:out.cells){ref.put(char(c.ch));ref.put(char(c.fg));ref.put(char(c.bg));}check(bool(ref));
                    count++;
                }
            }
            Options o;o.rows=25;
            for(auto f:{Contain,Cover,Manual,Stretch}){
                o.fit=f;o.crop={im->w/4,im->h/4,im->w/2,im->h/2};o.brightness=9;o.saturation=30;o.contrast=15;
                auto preview=convert(*im,o,nullptr,0,nullptr,true);
                check(preview.cells.size()==2000&&convert(*im,o).cells.size()==2000);
            }
            atomic<unsigned> cancel=2;
            check(convert(*im,o,&cancel,1).cells.empty());
        }
        check(samples>0);
        cout<<"PASS "<<samples<<" images, "<<count<<" exports, draft/full crop & cancel checks"<<endl;
    }catch(exception& e){cerr<<e.what()<<endl;return 1;}
    CoUninitialize();return 0;
}

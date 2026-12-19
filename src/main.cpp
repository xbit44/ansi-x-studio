#include "engine.h"
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include "adjustments.h"
#include <commdlg.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <objbase.h>
#include <algorithm>
#include <cmath>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <map>
#include <optional>
#include "updates.h"

using namespace std;
using namespace ax;
namespace fs=std::filesystem;
namespace {
constexpr UINT rendered=WM_APP+11;
const wchar_t* title=L"ANSI-X Studio   /   Preview 3.1";
const wchar_t* sizes[]={L"80 × Auto",L"79 × Auto",L"80 × 24",L"80 × 25",L"80 × 50",L"132 × Auto",L"160 × Auto",L"Custom…"};
int widths[]={80,79,80,80,80,132,160};
int rows[]={0,0,24,25,50,0,0};
const wchar_t* fits[]={L"Fit",L"Fill",L"Stretch",L"Manual crop"};
enum Cmd{None,File,Edit,View,Help,Open,Export,Both,Paste,Quit,Undo,Redo,Reset,Original,Split,Ansi,
    Minus,Plus,FitZoom,Actual,CropTool,Hand,Grid,Side,Classic,Rich,Size,FitMode,Blocks,Bright,Sat=Bright+sliderCount-1,
    ValueB,ValueS=ValueB+sliderCount-1,Paper,Smart,Full,About,Keys,Prev,Next,Nav,Format,Web,ResizeBar,MoveImage,Divider,DrawCrop,
    MoveCrop,LabelB,LabelS=LabelB+sliderCount-1,
    Advanced,Look,PatternMenu,Typeface,Family,PairView,ColorsView,CheckUpdates,CustomSize=87,SizeCmd=100,FitCmd=110,BlockCmd=120,LookCmd=140,DitherCmd=150,FontCmd=160,BlockyView=180,SmoothView,OutputMenu=190,FamilyCmd=170};
wstring wide(const char* t){return wstring(t,t+strlen(t));}
struct Result{Frame frame;string bytes;wstring error;unsigned id=0;bool draft=false;};
class Worker {
    struct Job{Source src;Options opts;unsigned id;bool draft;int compare;};
    HWND win{};
    mutex m;condition_variable wake;thread th;
    optional<Job> job;
    bool quit=false;
    unique_ptr<Result> last;
    void loop(){
        for(;;){
            unique_lock<mutex> lock(m);
            wake.wait(lock,[&]{return quit||job.has_value();});
            if(quit)return;
            Job j=move(*job);job.reset();lock.unlock();
            auto r=make_unique<Result>();r->id=j.id;r->draft=j.draft;
            try{
                r->frame=convert(*j.src,j.opts,&ticket,j.id,&progress,j.draft);
                if(j.compare)comparison(r->frame,*j.src,j.opts,j.compare==2,j.draft,&ticket,j.id);
                if(!j.draft&&ticket==j.id)r->bytes=encode(r->frame);
            }catch(exception& e){r->error=wide(e.what());}
            lock.lock();
            if(ticket==j.id&&!quit){last=move(r);PostMessageW(win,rendered,0,0);}
        }
    }
public:
    atomic<unsigned> ticket{0};atomic<int> progress{0};
    void start(HWND w){win=w;th=thread(&Worker::loop,this);}
    void push(Source src,const Options& opts,bool draft,int compare){
        lock_guard<mutex> lk(m);progress=0;
        job=Job{src,opts,++ticket,draft,compare};wake.notify_one();
    }
    unique_ptr<Result> take(){lock_guard<mutex> lk(m);return move(last);}
    ~Worker(){
        {lock_guard<mutex> lk(m);quit=true;++ticket;wake.notify_one();}
        if(th.joinable())th.join();
    }
};
struct Rect{
    int x=0,y=0,w=0,h=0;
    int right()const{return x+w;}int bottom()const{return y+h;}
    bool hit(int a,int b)const{return a>=x&&b>=y&&a<right()&&b<bottom();}
    RECT native()const{return {x,y,right(),bottom()};}
};
struct Action{Rect r;int cmd;};
using Color=unsigned;
constexpr Color base=0x111317,panel=0x202329,bar=0x191c21,line=0x373b42,muted=0xaab2be,
    ink=0xf1f4f7,aqua=0x39e3ee,focus=0x134049,dim=0x747d88;
COLORREF rgb(Color c){return RGB(c>>16,(c>>8)&255,c&255);}
void blit(HDC dc,const Image& m,Rect r,bool smooth){
    if(m.pixels.empty()||r.w<=0||r.h<=0)return;
    BITMAPINFO info{};auto& h=info.bmiHeader;h.biSize=sizeof(h);h.biWidth=m.w;h.biHeight=-m.h;
    h.biPlanes=1;h.biBitCount=32;h.biCompression=BI_RGB;
    SetStretchBltMode(dc,smooth?HALFTONE:COLORONCOLOR);if(smooth)SetBrushOrgEx(dc,0,0,nullptr);
    StretchDIBits(dc,r.x,r.y,r.w,r.h,0,0,m.w,m.h,m.pixels.data(),&info,DIB_RGB_COLORS,SRCCOPY);
}
INT_PTR CALLBACK customDialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_INITDIALOG){
        auto p=(Options*)lp;SetWindowLongPtrW(w,DWLP_USER,lp);
        SetDlgItemInt(w,11,p->columns,FALSE);SetDlgItemInt(w,12,p->rows,FALSE);return TRUE;
    }
    if(msg==WM_COMMAND){
        if(LOWORD(wp)==IDCANCEL){EndDialog(w,0);return TRUE;}
        if(LOWORD(wp)==IDOK){
            auto p=(Options*)GetWindowLongPtrW(w,DWLP_USER);BOOL ok1,ok2;
            UINT a=GetDlgItemInt(w,11,&ok1,FALSE),b=GetDlgItemInt(w,12,&ok2,FALSE);
            if(ok1&&ok2&&a>=1&&a<=320&&b<=1000&&a*b<=100000){p->columns=a;p->rows=b;EndDialog(w,1);}
            else MessageBoxW(w,L"Enter 1–320 columns and 0–1000 rows, up to 100,000 cells.",title,MB_OK);
            return TRUE;
        }
    }return FALSE;
}
#include "dialogs.inc"
struct Studio{
    Delivery output;
    HWND w{};HINSTANCE app{};HDC dc{};HICON icon{};
    fs::path input,ini;Source source;Image composited;
    const Image& original()const{return composited.w?composited:*source;}
    void flatten(){
        composited={};
        if(!source||none_of(source->pixels.begin(),source->pixels.end(),[](Pixel p){return (p>>24)!=255;}))return;
        try{
            composited=*source;
            for(auto& p:composited.pixels){
                const unsigned alpha=p>>24;Pixel color=0;
                for(int shift:{0,8,16}){
                    unsigned val=((p>>shift&255)*alpha+(opt.paper>>shift&255)*(255-alpha)+127)/255;
                    color|=val<<shift;
                }
                p=color;
            }
        }catch(const bad_alloc&){composited={};}
    }
    Worker worker;unique_ptr<Result> result;
    UpdateCheck updates;
    bool advanced=false;
    bool smoothView=false,blinkOff=false;
    Options opt;vector<Options> past,future;
    int page=0,mode=Ansi,tool=Hand,drag=0,active=0,hot=0,mx=0,my=0,bx=0,mouseY=0,startX=0,startY=0;
    bool busy=false,smart=true,side=true,grid=false,space=false,full=false;
    WINDOWPLACEMENT oldPos{sizeof(WINDOWPLACEMENT)};
    double scale=1,zoom=0,split=.5;
    int panX=0,panY=0,width=0,height=0,left=0,top=0,right=0,bottom=0,panelWidth=300,scroll=0,scrollMax=0;
    Rect canvas,art,nav,slider,manualRect;Box firstCrop{};wstring note;
    HWND editor=nullptr;
    int editing=0,wheelId=0,wheelDelta=0;
    bool sliderChanged=false;
    int adjustmentId(int c)const{
        if(c>=Bright&&c<=Sat)return c;
        if(c>=ValueB&&c<=ValueS)return Bright+c-ValueB;
        if(c>=LabelB&&c<=LabelS)return Bright+c-LabelB;
        return 0;
    }
    void adjust(int id,int next){
        active=id;invalidate();
        if(value(id)==next)return;
        record();value(id)=next;request();
    }
    bool finishEdit(bool apply,bool strict=false){
        if(!editing)return true;
        int id=editing,n=0;
        if(apply){
            wchar_t str[16]{};GetWindowTextW(editor,str,16);
            if(!adjustments[id-Bright].parse(wstring_view(str),n)){
                if(strict){
                    status(adjustments[id-Bright].low?L"Enter -100 to +100 or press Esc.":L"Enter 0 to 100 or press Esc.");
                    SendMessageW(editor,EM_SETSEL,0,-1);MessageBeep(MB_ICONWARNING);return false;
                }
                apply=false;
            }
        }
        editing=0;
        if(GetFocus()==editor)SetFocus(w);
        ShowWindow(editor,SW_HIDE);note.clear();
        if(apply)adjust(id,n);
        invalidate();return true;
    }
    static LRESULT CALLBACK editProc(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR,DWORD_PTR ptr){
        Studio& st=*reinterpret_cast<Studio*>(ptr);
        if(msg==WM_KEYDOWN&&(wp==VK_RETURN||wp==VK_ESCAPE||wp==VK_TAB)){
            st.finishEdit(wp!=VK_ESCAPE,true);return 0;
        }
        if(msg==WM_CHAR&&(wp==VK_RETURN||wp==VK_ESCAPE||wp==VK_TAB))return 0;
        if(msg==WM_MOUSEWHEEL)return SendMessageW(st.w,msg,wp,lp);
        if(msg==WM_KILLFOCUS)st.finishEdit(true);
        return DefSubclassProc(h,msg,wp,lp);
    }
    void beginEdit(int id){
        for(auto a:targets)if(a.cmd==ValueB+id-Bright&&a.r.h>=u(18)){
            if(!editor){
                editor=CreateWindowExW(0,L"EDIT",L"",WS_CHILD|ES_CENTER|ES_AUTOHSCROLL,0,0,0,0,w,nullptr,app,nullptr);
                if(!editor)return;
                SetWindowSubclass(editor,editProc,1,reinterpret_cast<DWORD_PTR>(this));
                SendMessageW(editor,EM_SETLIMITTEXT,9,0);
            }
            active=editing=id;
            auto t=Adjustment::format(value(id));
            SetWindowTextW(editor,wide(t.c_str()).c_str());
            SendMessageW(editor,WM_SETFONT,(WPARAM)fonts[313],TRUE);
            SetWindowPos(editor,HWND_TOP,a.r.x+u(2),a.r.y+(a.r.h-u(16))/2,a.r.w-u(4),u(17),SWP_SHOWWINDOW);
            SetFocus(editor);SendMessageW(editor,EM_SETSEL,0,-1);
            status(adjustments[id-Bright].low?L"Type -100 to +100. Enter applies. Esc cancels.":L"Type 0 to 100. Enter applies. Esc cancels.");return;
        }
    }
    vector<Action> targets;map<int,HFONT> fonts;
    int u(double n)const{return int(lround(n*scale));}
    int num(int v){return max(1,u(v));}
    void invalidate(){InvalidateRect(w,nullptr,FALSE);}
    void status(wstring s){note=move(s);invalidate();}
    void alert(wstring s){MessageBoxW(w,s.c_str(),title,MB_OK|MB_ICONWARNING);}
    bool current()const{return (tool!=CropTool||!opt.crop.w)&&source&&result&&result->id==worker.ticket&&!result->draft&&!busy&&!result->frame.cells.empty();}
    void fit(){zoom=0;panX=panY=0;}
    void record(){if(past.size()>=60)past.erase(past.begin());past.push_back(opt);future.clear();}
    void request(bool draft=false){
        if(!source){invalidate();return;}
        note.clear();busy=true;SetTimer(w,2,70,nullptr);
        opt.ice=output.format==IceANSI||output.format==RawBIN;
        if(opt.ice)opt.rich=false;
        worker.push(source,opt,draft&&smart,tool==CropTool?0:mode==PairView?1:mode==ColorsView?2:0);invalidate();
    }
    void finished(){
        auto r=worker.take();if(!r||r->id!=worker.ticket)return;
        if(!r->draft){busy=false;KillTimer(w,2);}
        if(!r->error.empty()){status(r->error);result.reset();}
        else result=move(r);
        blinkOff=false;
        KillTimer(w,8);
        if(result&&result->frame.hidden.w)SetTimer(w,8,blinkPhaseMs,nullptr);
        updateCursor();invalidate();
    }
    void clearFonts(){for(auto& f:fonts)DeleteObject(f.second);fonts.clear();}
    ~Studio(){clearFonts();}
    void fill(Rect r,Color c){
        auto rect=r.native();SetDCBrushColor(dc,rgb(c));FillRect(dc,&rect,(HBRUSH)GetStockObject(DC_BRUSH));
    }
    void border(Rect r,Color c){
        auto rect=r.native();SetDCBrushColor(dc,rgb(c));FrameRect(dc,&rect,(HBRUSH)GetStockObject(DC_BRUSH));
    }
    void label(Rect r,const wstring& s,Color color=ink,int size=14,int align=DT_LEFT,int font=0){
        if(r.w<1||r.h<1)return;
        auto& ft=fonts[font*100+size];
        if(!ft)ft=CreateFontW(-u(size),0,0,0,font==1?600:400,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,
            font==2?L"Segoe MDL2 Assets":font==3?L"Consolas":L"Segoe UI");
        auto rect=r.native();auto old=SelectObject(dc,ft);
        SetTextColor(dc,rgb(color));DrawTextW(dc,s.c_str(),-1,&rect,align|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
        SelectObject(dc,old);
    }
    void add(Rect r,int c){targets.push_back({r,c});}
    Action hit(int x,int y){
        for(auto it=targets.rbegin();it!=targets.rend();++it)if(it->r.hit(x,y))return *it;
        return {};
    }
    void button(Rect r,int c,const wstring& text,bool selected=false,bool outline=false,bool enabled=true,int sym=0){
        if(selected)fill(r,aqua);else if(enabled&&hot==c)fill(r,0x35414b);
        if(outline)border(r,selected?aqua:0x4b525e);
        label(r,text,!enabled?dim:selected?0x06151a:ink,sym?18:14,DT_CENTER,sym?2:1);
        if(enabled)add(r,c);
    }
    void clip(Rect r){IntersectClipRect(dc,r.x,r.y,r.right(),r.bottom());}
    void markLogo(Rect r){DrawIconEx(dc,r.x,r.y,icon,r.w,r.h,0,nullptr,DI_NORMAL);}

    void topBar(){
        fill({0,0,width,u(30)},bar);
        int x=u(10);
        for(auto p:{pair{File,L"File"},pair{Edit,L"Edit"},pair{View,L"View"},pair{Help,L"Help"}}){
            button({x,0,u(55),u(30)},p.first,p.second);x+=u(55);
        }
        label({x,0,width-x-u(14),u(30)},L"PUBLIC PREVIEW   /   03.1",muted,12,DT_RIGHT,1);
        fill({0,u(30),width,u(52)},panel);
        int y=u(39),h=u(33);bool open=bool(source);
        button({u(10),y,u(73),h},Open,L"Open",false,true);
        button({u(91),y,u(34),h},Undo,L"\uE7A7",false,false,!past.empty(),1);
        button({u(126),y,u(34),h},Redo,L"\uE7A6",false,false,!future.empty(),1);
        x=u(177);
        for(auto p:{pair{Original,L"Original"},pair{Split,L"Split"},pair{Ansi,L"ANSI"}}){
            button({x,y,u(76),h},p.first,p.second,mode==p.first,true,open);x+=u(76);
        }
        x+=u(15);
        button({x,y,u(34),h},Minus,L"\uE71F",false,false,open,1);
        button({x+u(34),y,u(66),h},Actual,zoom?to_wstring(lround(100*zoom))+L"%":L"Auto",false,false,open);
        button({x+u(100),y,u(34),h},Plus,L"\uE710",false,false,open,1);
        button({x+u(143),y,u(50),h},FitZoom,L"Fit",zoom==0&&open,true,open);
        if(width>u(1020)){
            button({x+u(208),y,u(106),h},PairView,L"Side by side",mode==PairView,true,open);
            button({x+u(314),y,u(100),h},ColorsView,L"16 vs 256",mode==ColorsView,true,open);
        }
        if(width>u(855)){
            button({width-u(199),y,u(89),h},Classic,L"ANSI-16",!opt.rich,true);
            button({width-u(110),y,u(99),h},Rich,L"ANSI-256",opt.rich,true);
        }else button({width-u(60),y,u(52),h},Side,L"\uE700",false,true,true,1);
        fill({0,u(82),width,1},line);
        fill({0,u(83),left,bottom-u(83)},bar);
        int ty=u(96);
        for(auto p:{pair{Hand,L"\uE7C9"},pair{CropTool,L"\uE7A8"},pair{Grid,L"\uE80A"},pair{FitZoom,L"\uE740"},pair{Side,L"\uE700"}}){
            bool on=(tool==p.first&&open)||(p.first==Grid&&grid);
            Rect rr={u(7),ty,left-u(14),u(38)};
            if(on)fill(rr,focus);
            button(rr,p.first,p.second,false,false,open||p.first==Side,1);
            if(on)fill({0,ty,u(3),u(38)},aqua);
            ty+=u(47);
        }
        if(bottom>ty+u(60))markLogo({u(8),bottom-u(49),u(36),u(36)});
    }
    void inspector(){
        int x=right+u(15),span=width-x-u(15),bh=u(32),by=bottom-u(103);
        fill({right,u(83),width-right,bottom-u(83)},panel);
        fill({right,u(83),1,bottom-u(83)},line);
        add({right-u(3),u(83),u(7),bottom-u(83)},ResizeBar);
        auto first=targets.size();int save=SaveDC(dc);clip({right,u(83),width-right,by-u(83)});
        int y=u(83)-scroll;
        auto section=[&](wstring text){
            fill({right+1,y,width-right-1,u(31)},0x282c33);
            label({x,y,span,u(31)},text,ink,14,DT_LEFT,1);y+=u(39);
        };
        auto field=[&](wstring key,wstring val,int id){
            int xx=x+u(82);Rect r{xx,y,span-u(82),bh};
            label({x,y,u(81),bh},key,muted,13);
            fill(r,hot==id?0x344049:base);border(r,0x464b54);
            label({xx+u(9),y,r.w-u(32),bh},val,ink,14);
            label({r.right()-u(23),y,u(18),bh},L"\uE70D",muted,11,DT_CENTER,2);
            add(r,id);y+=u(38);
        };
        section(tool==CropTool?L"Live crop preview":L"Navigator");
        int nh=clamp((bottom-u(736))/2,bottom<u(700)?u(54):u(66),u(204));
        Rect nr{x,y,span,nh};fill(nr,base);nav={};
        if(source){
            bool live=tool==CropTool&&result&&!result->frame.cells.empty();
            auto& preview=live?result->frame.bitmap:original();
            double k=min(double(span)/preview.w,double(nh)/preview.h);
            int a=max(1,int(preview.w*k)),b=max(1,int(preview.h*k));
            nav={x+(span-a)/2,y+(nh-b)/2,a,b};
            blit(dc,preview,nav,true);
            if(!live){
                if(opt.fit==Manual&&opt.crop.w)border(getCrop(nav),aqua);
                add(nr,Nav);
            }
        }else label(nr,L"Source image",dim,13,DT_CENTER);
        y+=nh+u(9);
        if(source&&source->frames>1){
            button({x,y,u(38),bh},Prev,L"‹",false,true,page>0);
            label({x+u(40),y,span-u(80),bh},L"Frame "+to_wstring(page+1)+L" / "+to_wstring(source->frames),ink,13,DT_CENTER);
            button({x+span-u(38),y,u(38),bh},Next,L"›",false,true,page+1<source->frames);
            y+=u(38);
        }
        section(L"Conversion");
        field(L"Format",opt.rich?L"ANSI-256":L"ANSI-16",Format);
        field(L"Size",to_wstring(opt.columns)+L" × "+(opt.rows?to_wstring(opt.rows):L"Auto"),Size);
        field(L"Framing",fits[opt.fit],FitMode);
        field(L"Preset",wide(presetNames[opt.preset]),Look);
        field(L"Blocks",wide(styleNames[opt.style]),Blocks);
        if(opt.style==CustomBlock)field(L"Use",wide(customNames[opt.custom]),Family);
        y+=u(4);
        section(L"Adjustments");
        for(int pos=0;pos<int(size(adjustments));pos++){
            if(pos==3){
                y+=u(5);
                button({x,y,span,u(30)},Reset,L"Reset adjustments",false,true);y+=u(38);
                field(L"Backdrop",opt.paper==0?L"Black":opt.paper==0xffffff?L"White":L"Gray",Paper);
                button({x,y,span,u(31)},Advanced,advanced?L"−   Advanced":L"+   Advanced",advanced,true);y+=u(39);
                if(!advanced)break;
                field(L"Font",wide(fontNames[opt.font]),Typeface);
                field(L"Dithering",wide(patternNames[opt.pattern]),PatternMenu);
            }
            if(pos==6)section(L"Tone and detail");
            int cmd=Bright+pos,v=value(cmd);
            bool selected=active==cmd;
            Rect caption{x,y,u(80),u(31)};
            label(caption,wide(adjustments[pos].name),selected?aqua:muted,13);
            add(caption,LabelB+pos);
            Rect track{x+u(85),y,span-u(141),u(31)};
            fill({track.x,y+u(15),track.w,u(3)},0x555e67);
            int low=adjustments[pos].low,zero=low?track.w/2:0;
            int k=MulDiv(v-low,track.w,100-low);
            fill({track.x+min(zero,k),y+u(15),abs(k-zero),u(3)},aqua);
            fill({track.x+k-u(3),y+u(9),u(7),u(15)},hot==cmd||selected?aqua:ink);
            add({track.x-u(4),y,track.w+u(8),track.h},cmd);
            Rect box{track.right()+u(9),y+u(3),u(47),u(25)};
            fill(box,base);border(box,selected||hot==ValueB+pos?aqua:0x4b545e);
            label(box,wide(Adjustment::format(v).c_str()),selected?aqua:ink,13,DT_CENTER,3);
            add(box,ValueB+pos);y+=u(32);
        }
        scrollMax=max(0,y+scroll-by+u(6));
        if(scroll>scrollMax){scroll=scrollMax;invalidate();}
        if(scrollMax){
            int area=by-u(83),th=area*area/(area+scrollMax);
            fill({width-u(5),u(83)+scroll*(area-th)/scrollMax,u(4),th},0x69737f);
        }
        RestoreDC(dc,save);
        for(size_t i=first;i<targets.size();i++){
            auto& r=targets[i].r;int end=min(r.bottom(),by);
            r.y=max(r.y,u(83));r.h=max(0,end-r.y);
        }
        fill({right+1,by,width-right-1,bottom-by},panel);
        fill({right,by,width-right,1},line);
        button({x,by+u(10),span,u(40)},Export,output.format==CurrentANSI?(opt.rich?L"Export ANSI-256":L"Export ANSI-16"):wide(exportLabels[output.format]),current(),true,current());
        button({x,by+u(57),span-u(84),u(34)},Both,L"Export Both",false,true,current());
        button({x+span-u(78),by+u(57),u(78),u(34)},OutputMenu,L"Settings");
    }
    Rect getCrop(Rect r)const{
        auto b=opt.crop;if(!b.w)return r;
        return {r.x+MulDiv(b.x,r.w,source->w),r.y+MulDiv(b.y,r.h,source->h),
          max(1,MulDiv(b.w,r.w,source->w)),max(1,MulDiv(b.h,r.h,source->h))};
    }
    void rulers(int a,int b){
        fill({left,u(83),right-left,u(24)},bar);
        fill({left,top,u(34),bottom-top},bar);
        if(!a||!b)return;
        int stride=5;
        while(stride*art.w/a<u(36))stride*=2;
        int save=SaveDC(dc);clip({left+u(34),u(83),right-left-u(34),u(24)});
        for(int i=0;i<=a;i+=stride){
            int x=art.x+MulDiv(i,art.w,a);
            fill({x,top-u(5),1,u(5)},dim);label({x-u(22),u(83),u(44),u(18)},to_wstring(i),muted,11,DT_CENTER,3);
        }RestoreDC(dc,save);
        stride=5;while(stride*art.h/b<u(24))stride*=2;
        save=SaveDC(dc);clip({left,top,u(34),bottom-top});
        for(int i=0;i<=b;i+=stride){
            int y=art.y+MulDiv(i,art.h,b);
            fill({left+u(29),y,u(5),1},dim);label({left,y-u(9),u(27),u(18)},to_wstring(i),muted,11,DT_RIGHT,3);
        }RestoreDC(dc,save);
    }
    void workspace(){
        canvas={left+(full?0:u(34)),top,max(1,right-left-(full?0:u(34))),max(1,bottom-top)};
        fill(canvas,base);
        if(!source){
            if(!full)rulers(0,0);
            int drift=canvas.x+canvas.w/2,cy=canvas.y+canvas.h/2;
            markLogo({drift-u(48),cy-u(127),u(96),u(96)});
            label({canvas.x,cy-u(24),canvas.w,u(40)},L"ANSI-X Studio",ink,28,DT_CENTER,1);
            label({canvas.x,cy+u(21),canvas.w,u(30)},L"Drop an image here, click to open, or press Ctrl+V",muted,15,DT_CENTER);
            button({drift-u(74),cy+u(70),u(148),u(38)},Open,L"Open image",true);
            return;
        }
        bool ready=result&&!result->frame.cells.empty();
        bool selecting=tool==CropTool,raw=mode==Original||selecting||!ready;
        const Image& show=raw?original():result->frame.display(blinkOff);
        int reserve=selecting?u(45):0;
        double k=zoom?zoom:min(double(max(1,canvas.w-u(34)))/show.w,double(max(1,canvas.h-u(34)-reserve))/show.h);
        int a=max(1,int(lround(show.w*k))),b=max(1,int(lround(show.h*k)));
        int dx=(a+canvas.w)/2-min(a,u(36)),dy=(b+canvas.h)/2-min(b,u(36));
        panX=clamp(panX,-dx,dx);panY=clamp(panY,-dy,dy);
        art={canvas.x+(canvas.w-a)/2+panX,canvas.y+(canvas.h-b-reserve)/2+panY,a,b};
        bool paired=!raw&&(mode==PairView||mode==ColorsView);
        if(paired&&!full){
            rulers(0,0);
            label({canvas.x,u(83),canvas.w/2,u(23)},mode==PairView?L"Original":L"ANSI-16",aqua,13,DT_CENTER);
            label({canvas.x+canvas.w/2,u(83),canvas.w/2,u(23)},mode==ColorsView||opt.rich?L"ANSI-256":L"ANSI-16",aqua,13,DT_CENTER);
        }else if(!full)rulers(raw?show.w:result->frame.w,raw?show.h:result->frame.h);
        int saved=SaveDC(dc);clip(canvas);
        fill({art.x+u(4),art.y+u(5),art.w,art.h},0x08090b);
        border({art.x-1,art.y-1,a+2,b+2},line);
        blit(dc,show,art,raw?k<1:smoothView);
        if(!raw&&(space||mode==Split)){
            int middle=art.x+int(split*a);
            int q=SaveDC(dc);clip(art);
            if(!space)clip({art.x,art.y,middle-art.x,art.h});
            try{
                auto g=geometry(*source,opt);
                Rect r{art.x-int(lround(a*g.x/(g.sx*2*g.w))),art.y-int(lround(b*g.y/(g.sy*4*g.h))),
                    max(1,int(lround(a*source->w/(g.sx*2*g.w)))),max(1,int(lround(b*source->h/(g.sy*4*g.h))))};
                fill(art,opt.paper);
                if(opt.fit==Manual)clip(getCrop(r));
                blit(dc,original(),r,true);
            }catch(const exception&){}
            RestoreDC(dc,q);
            if(!space){
                fill({middle-1,art.y,2,b},aqua);
                fill({middle-u(10),canvas.y+canvas.h/2-u(16),u(20),u(32)},aqua);
                label({middle-u(10),canvas.y+canvas.h/2-u(16),u(20),u(32)},L"↔",base,15,DT_CENTER,1);
            }
        }
        if(!raw&&!paired&&grid&&k>=.6){
            for(int i=0;i<=result->frame.w;i++)fill({art.x+int(double(i)*a/result->frame.w),art.y,1,b},0x393e47);
            for(int i=0;i<=result->frame.h;i++)fill({art.x,art.y+int(double(i)*b/result->frame.h),a,1},0x393e47);
        }
        if(selecting){
            auto r=getCrop(art);border(r,0);border({r.x-1,r.y-1,r.w+2,r.h+2},aqua);
            for(int x:{r.x,r.right()})for(int y:{r.y,r.bottom()})fill({x-u(4),y-u(4),u(8),u(8)},aqua);
            int c=canvas.x+canvas.w/2;
            fill({c-u(155),canvas.bottom()-u(48),u(310),u(40)},bar);
            label({c-u(150),canvas.bottom()-u(48),u(197),u(40)},L"Drag to crop   ·   Esc cancels",ink,13,DT_CENTER);
            button({c+u(52),canvas.bottom()-u(43),u(96),u(30)},Ansi,L"Apply",true);
        }
        RestoreDC(dc,saved);
    }
    void draw(HDC dest){
        RECT rc{};GetClientRect(w,&rc);width=rc.right;height=rc.bottom;if(!width||!height)return;
        dc=CreateCompatibleDC(dest);auto bm=CreateCompatibleBitmap(dest,width,height);auto old=SelectObject(dc,bm);
        SetBkMode(dc,TRANSPARENT);targets.clear();
        fill({0,0,width,height},base);
        left=full?0:u(52);right=width-((!full&&side)?min(u(panelWidth),max(u(248),width-u(345))):0);
        top=full?0:u(107);bottom=height-(full?0:u(29));
        if(!full)topBar();
        workspace();
        if(!full){
            if(side)inspector();
            fill({0,bottom,width,height-bottom},bar);
            fill({0,bottom,width,1},line);
            fill({u(13),bottom+u(11),u(8),u(8)},busy?0xffba40:0x4ddb97);
            wstring state=busy?L"Rendering  "+to_wstring(worker.progress)+L"%":note.empty()?L"Ready":note;
            if(tool==CropTool&&!busy)state=opt.crop.w?L"Enter applies the crop. Esc cancels.":L"Drag to crop or export the full picture.";
            else if(!busy&&note.empty()){
                if(hot==CropTool)state=L"Select crop  (C)";
                if(hot==Hand)state=L"Pan the image  (H)";
                if(hot==FitZoom)state=L"Fit to window  (Ctrl+0)";
                if(hot==Grid)state=L"Toggle character grid  (Ctrl+G)";
                if(hot==Side)state=L"Toggle settings panel  (Tab)";
                if(adjustmentId(hot)&&!editing)state=L"Arrows or wheel: 1   Shift+arrows: 10   Click number to type   Double-click slider to reset";
            }
            int tab=source?width-u(452):width-u(20);
            label({u(31),bottom,tab-u(40),height-bottom},state,ink,13);
            if(source){
                wstring summary=L"Source "+to_wstring(source->w)+L" × "+to_wstring(source->h);
                if(result)summary+=L"     |     "+to_wstring(result->frame.w)+L" × "+to_wstring(result->frame.h)+L" cells";
                summary+=opt.rich?L"     |     ANSI-256":L"     |     ANSI-16";
                if(current()&&output.format==CurrentANSI&&output.profile==0)summary+=L"     |     "+to_wstring(result->bytes.size())+L" B";
                label({tab,bottom,width-tab-u(14),height-bottom},summary,muted,13,DT_RIGHT);
            }
        }
        BitBlt(dest,0,0,width,height,dc,0,0,SRCCOPY);SelectObject(dc,old);DeleteObject(bm);DeleteDC(dc);
    }
    void load(fs::path file,int which=0){
        SetCursor(LoadCursor(nullptr,IDC_WAIT));
        try{
            Source newSource;
            if(artworkPath(file)){
                auto drawing=readArtwork(file);
                SetCursor(LoadCursor(nullptr,IDC_ARROW));
                int columns=int(DialogBoxParamW(app,MAKEINTRESOURCE(103),w,readDialog,(LPARAM)&drawing));
                if(columns<=0){updateCursor();return;}
                newSource=make_shared<Image>(importGrid(drawing,columns));
                useGrid(opt,*newSource);
                output.title=drawing.title;output.author=drawing.author;output.group=drawing.group;
                output.format=opt.ice&&!opt.rich?IceANSI:CurrentANSI;
            }else{
                newSource=file.empty()?clipboardImage(w):openImage(file,which);
                opt.ice=output.format==IceANSI||output.format==RawBIN;
                output.title.clear();output.author.clear();output.group.clear();
            }
            source=newSource;flatten();input=file;page=which;
            past.clear();future.clear();fit();mode=Ansi;tool=source->original?Hand:CropTool;
            opt.crop={};if(opt.fit==Manual)opt.fit=Contain;
            beforeCrop=opt;
            result.reset();scroll=0;request();
            SetWindowTextW(w,(L"ANSI-X Studio   —   "+(file.empty()?L"Clipboard":file.filename().wstring())+L"     /     Preview 3.1").c_str());
        }catch(exception& e){alert(wide(e.what()));}
        updateCursor();
    }
    void open(){
        wchar_t path[32768]{};
        OPENFILENAMEW dlg{};dlg.lStructSize=sizeof(dlg);dlg.hwndOwner=w;
        dlg.lpstrFile=path;dlg.nMaxFile=32768;dlg.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
        dlg.lpstrFilter=L"Images and static artwork\0*.ans;*.clr;*.ice;*.asc;*.bin;*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.tif;*.tiff;*.webp;*.pcx;*.tga\0All files\0*.*\0";
        if(GetOpenFileNameW(&dlg))load(path);
    }
    void write(bool both){
        if(!current()){status(L"Finish the crop and wait for a full render before exporting.");return;}
        try{
            auto d=output;
            if(both)d.format=CurrentANSI;
            auto pick=[&](fs::path initial,const wchar_t* caption)->fs::path{
                vector<wchar_t> buf(32768);
                if(initial.native().size()>=buf.size())throw runtime_error("Shorten the output path.");
                copy(initial.native().begin(),initial.native().end(),buf.begin());
                OPENFILENAMEW dlg{};dlg.lStructSize=sizeof(dlg);dlg.hwndOwner=w;
                dlg.lpstrFile=buf.data();dlg.nMaxFile=DWORD(buf.size());
                auto ext=wide(extensions[d.format]+1);
                dlg.lpstrDefExt=ext.c_str();dlg.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
                dlg.lpstrTitle=caption;
                const wchar_t* filters[]={L"ANSI artwork (*.ans, *.clr)\0*.ans;*.clr\0",L"iCE artwork (*.ans, *.ice)\0*.ans;*.ice\0",L"ASCII text (*.asc)\0*.asc\0",L"Binary text (*.bin)\0*.bin\0",L"PNG image (*.png)\0*.png\0",L"Spitfire artwork (*.clr)\0*.clr\0"};
                dlg.lpstrFilter=filters[d.format];
                return GetSaveFileNameW(&dlg)?fs::path(buf.data()):fs::path{};
            };
            auto name=d.format==CurrentANSI?wide(defaultName(opt.rich,both)):L"ansi-x"+wide(extensions[d.format]);
            auto out=pick(name,both?L"Export Both — choose the ANSI-16 filename":L"Export artwork");
            if(out.empty())return;
            validateTarget(out,input,d.format);
            auto other=pairedPath(out,d);
            if(both){
                if(d.ask)other=pick(other,L"Export Both — choose the ANSI-256 filename");
                if(other.empty())return;
                validateTarget(other,input,CurrentANSI,out);
            }
            bool a=fs::exists(out),b=both&&fs::exists(other);
            if(a||b){
                wstring prompt=L"Replace existing artwork?\n";
                if(a)prompt+=L"\n"+out.wstring();
                if(b)prompt+=L"\n"+other.wstring();
                if(MessageBoxW(w,prompt.c_str(),title,MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return;
            }
            SetCursor(LoadCursor(nullptr,IDC_WAIT));
            auto o=opt;
            if(both)o.rich=false;
            auto first=deliver(*source,o,d);
            string second;
            if(both){o.rich=true;second=deliver(*source,o,d);}
            saveAnsi(out,first,a);
            if(both){
                try{saveAnsi(other,second,b);}
                catch(...){throw runtime_error("ANSI-16 saved. Could not save ANSI-256. Check the destination.");}
            }
            status(L"Saved "+out.filename().wstring()+(both?L" and "+other.filename().wstring():L""));
        }catch(exception& e){alert(wide(e.what()));}
        updateCursor();
    }
    void popup(int id){
        auto menu=CreatePopupMenu();
        auto item=[&](int cmd,const wstring& s,bool on=false,bool can=true){
            AppendMenuW(menu,MF_STRING|(on?MF_CHECKED:0)|(can?0:MF_GRAYED),cmd,s.c_str());};
        auto sep=[&]{AppendMenuW(menu,MF_SEPARATOR,0,nullptr);};
        bool open=bool(source);
        switch(id){
        case File:
            item(Open,L"&Open image…\tCtrl+O");item(Paste,L"&Paste image\tCtrl+V");sep();
            item(OutputMenu,L"Export &settings…\tCtrl+Shift+S");item(Export,L"&Export artwork…\tCtrl+E",false,current());
            item(Both,L"Export &Both…\tCtrl+Shift+E",false,current());sep();item(Quit,L"E&xit\tCtrl+Q");break;
        case Edit:
            item(Undo,L"Undo\tCtrl+Z",false,!past.empty());item(Redo,L"Redo\tCtrl+Y",false,!future.empty());sep();
            item(CropTool,L"Crop source\tC",false,open);item(Reset,L"Reset adjustments");item(Smart,L"Smart Preview",smart);break;
        case View:
            item(Original,L"Original",mode==Original,open);item(Split,L"Split",mode==Split,open);item(Ansi,L"ANSI",mode==Ansi,open);
            item(PairView,L"Side by side",mode==PairView,open);item(ColorsView,L"ANSI-16 vs ANSI-256",mode==ColorsView,open);
            sep();item(FitZoom,L"Fit to window\tCtrl+0");item(Actual,L"Actual size\tCtrl+1");
            item(Grid,L"Character grid\tCtrl+G",grid);item(Side,L"Settings panel\tTab",side);item(Full,L"Full screen\tF11");sep();
            item(BlockyView,L"Blocky scaling",!smoothView);item(SmoothView,L"Smooth scaling",smoothView);break;
        case Help:item(Keys,L"Quick guide\tF1");item(CheckUpdates,L"Check for Updates");item(About,L"About ANSI-X Studio");break;
        case Size:
            for(int j=0;j<8;j++)item(SizeCmd+j,sizes[j],j<7&&widths[j]==opt.columns&&rows[j]==opt.rows);
            break;
        case FitMode:for(int j=0;j<4;j++)item(FitCmd+j,fits[j],opt.fit==j,j<3||open);break;
        case Blocks:for(int j=0;j<7;j++)item(BlockCmd+j,wide(styleNames[j]),j==opt.style);break;
        case Look:for(int j=0;j<8;j++)item(LookCmd+j,wide(presetNames[j]),j==opt.preset);break;
        case PatternMenu:for(int j=0;j<8;j++)item(DitherCmd+j,wide(patternNames[j]),j==opt.pattern);break;
        case Typeface:for(int j=0;j<5;j++)item(FontCmd+j,wide(fontNames[j]),j==opt.font);break;
        case Family:for(int j=0;j<5;j++)item(FamilyCmd+j,wide(customNames[j]),j==opt.custom);break;
        case Format:item(Classic,L"ANSI-16",!opt.rich);item(Rich,L"ANSI-256",opt.rich);break;
        case Paper:item(130,L"Black",opt.paper==0);item(131,L"Gray",opt.paper==0x808080);item(132,L"White",opt.paper==0xffffff);break;
        }
        POINT pt{};GetCursorPos(&pt);
        int cmd=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_LEFTALIGN,pt.x,pt.y,0,w,nullptr);
        DestroyMenu(menu);if(cmd)command(cmd);
    }
    int& value(int cmd){return opt.*adjustments[cmd-Bright].member;}
    void zoomBy(double factor,int x=-1,int y=-1){
        if(!source)return;
        double k=zoom?zoom:double(art.w)/max(1,mode==Original||tool==CropTool||!result?source->w:result->frame.bitmap.w);
        zoom=clamp(k*factor,.001,16.);
        int cx=canvas.x+canvas.w/2,cy=canvas.y+canvas.h/2;
        if(x<0){x=cx;y=cy;}
        panX=int(lround((panX+cx-x)*zoom/k+x-cx));panY=int(lround((panY+cy-y)*zoom/k+y-cy));
        invalidate();
    }
    void fullscreen(){
        full=!full;
        if(full){
            GetWindowPlacement(w,&oldPos);MONITORINFO m{sizeof(m)};GetMonitorInfoW(MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST),&m);
            auto r=m.rcMonitor;SetWindowLongPtrW(w,GWL_STYLE,WS_POPUP|WS_VISIBLE);
            SetWindowPos(w,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED);
        }else{
            SetWindowLongPtrW(w,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE);
            SetWindowPlacement(w,&oldPos);
            SetWindowPos(w,nullptr,0,0,0,0,SWP_FRAMECHANGED|SWP_NOZORDER|SWP_NOMOVE|SWP_NOSIZE);
        }
        invalidate();
    }
    Options beforeCrop{};
    void endCrop(bool apply){
        if(tool!=CropTool)return;
        auto selection=opt.crop;if(opt.fit==Manual)opt=beforeCrop;
        if(apply&&selection.w){
            record();opt.crop=selection;opt.fit=Manual;
        }
        tool=Hand;mode=Ansi;fit();request();
    }
    void command(int c){
        if(c==None)return;
        if(c==BlockyView||c==SmoothView){smoothView=c==SmoothView;invalidate();return;}
        if(c==Side||c==CropTool||c==Open||c==FitCmd+3)active=0;
        if(c==Advanced){advanced=!advanced;scroll=advanced?u(355):0;invalidate();return;}
        if(c==OutputMenu){
            auto d=output;
            if(DialogBoxParamW(app,MAKEINTRESOURCE(102),w,outputDialog,(LPARAM)&d)==1){
                output=d;opt.ice=d.format==IceANSI||d.format==RawBIN;
                if(opt.ice)opt.rich=false;
                if(source)request();
                invalidate();
            }
            return;
        }
        if(c==CheckUpdates){
            if(updates.start()){status(L"Checking GitHub for updates...");SetTimer(w,7,150,nullptr);}
            return;
        }
        if(c==Look||c==PatternMenu||c==Typeface||c==Family||c==File||c==Edit||c==View||c==Help||c==Blocks||c==FitMode||c==Size||c==Format||c==Paper){popup(c);return;}
        if(c==Keys){
            MessageBoxW(w,L"Open images or static .ans, .clr, .ice, .asc or .bin artwork. Ctrl+Shift+S opens Export settings. Choose a preset, then fine-tune it under Advanced. View compares the source or color modes. Wait for Ready, then export.\n\n"
                L"Drag to crop or export the whole picture. C reopens Crop. Drag inside to move, or drag the corners.\nEnter   Apply crop     Esc   Cancel crop\nH   Pan     Mouse wheel   Zoom     Space   Original\n"
                L"Ctrl+0   Fit     Ctrl+1   Actual size     Ctrl+G   Grid\nTab   Toggle panel     F11   Full screen\nCtrl+Z / Y   Undo / redo     Ctrl+V   Paste\n"
                L"Ctrl+E   Export     Ctrl+Shift+E   Export Both     Ctrl+Q   Exit\n\nScroll over the settings panel for more controls. Click a number to type. Enter applies, Esc cancels.\nLeft / Right or wheel: 1 step. Shift+arrow: 10. Double-click a slider to reset. Use a matching terminal width for artwork of 80 columns or wider.",title,MB_OK);return;
        }
        if(c==About){MessageBoxW(w,L"ANSI-X Studio   /   Preview 3.1\nPublic Windows build  •  "
#ifdef _WIN64
        L"x64"
#else
        L"x86"
#endif
        L"\n\nDeveloped by xbit with assistance from OpenAI Codex.\nFor the BBS and ANSI art communities.\n\nMIT license   •   See LICENSE.txt for credits.",title,MB_OK);return;}
        if(c==Full){fullscreen();return;}
        if(c==Grid||c==Side||c==Smart){
            bool& f=c==Grid?grid:c==Side?side:smart;f=!f;invalidate();return;
        }
        if(c==Open){open();return;}if(c==Paste){load({});return;}
        if(c==Export||c==Both){write(c==Both);return;}
        if(c==Quit){SendMessageW(w,WM_CLOSE,0,0);return;}
        if(c==FitZoom||c==Actual){fit();if(c==Actual)zoom=1;invalidate();return;}
        if(c==Minus||c==Plus){zoomBy(c==Plus?1.25:.8);return;}
        if(c==Prev||c==Next){load(input,page+(c==Next?1:-1));return;}
        if(c==CropTool||c==FitCmd+3){
            if(!source)return;
            if(tool!=CropTool)beforeCrop=opt;
            opt.fit=Manual;tool=CropTool;fit();invalidate();return;
        }
        if(tool==CropTool)endCrop(c!=Hand&&c!=Original);
        if(c==Hand||c==Nav||c==Original||c==Ansi||c==Split||c==PairView||c==ColorsView){
            int prior=mode;
            if(c!=Hand){mode=c==Nav?Original:c;fit();}
            tool=Hand;
            if(prior!=mode&&(prior==PairView||prior==ColorsView||mode==PairView||mode==ColorsView))request();
            invalidate();return;
        }
        if(c==Undo||c==Redo){
            auto &from=c==Undo?past:future,&to=c==Undo?future:past;
            if(!from.empty()){to.push_back(opt);bool changedPaper=opt.paper!=from.back().paper;opt=from.back();if(changedPaper)flatten();from.pop_back();fit();request();}return;
        }
        Options n=opt;
        if(c>=SizeCmd&&c<SizeCmd+8){
            if(c==SizeCmd+7){
                if(DialogBoxParamW(app,MAKEINTRESOURCE(101),w,customDialog,(LPARAM)&n)!=1)return;
            }else {n.columns=widths[c-SizeCmd];n.rows=rows[c-SizeCmd];}
            fit();
        }else if(c>=FitCmd&&c<FitCmd+3){
            n.fit=Fit(c-FitCmd);n.crop={};fit();
        }else if(c==Classic||c==Rich){
            if(output.format==IceANSI||output.format==RawBIN)output.format=CurrentANSI;
            n.rich=c==Rich;n.ice=false;
        }
        else if(c>=BlockCmd&&c<BlockCmd+7)n.style=c-BlockCmd;
        else if(c>=LookCmd&&c<LookCmd+8)applyPreset(n,c-LookCmd);
        else if(c>=DitherCmd&&c<DitherCmd+8)n.pattern=c-DitherCmd;
        else if(c>=FontCmd&&c<FontCmd+5){n.font=c-FontCmd;fit();}
        else if(c>=FamilyCmd&&c<FamilyCmd+5)n.custom=c-FamilyCmd;
        else if(c>=130&&c<=132)n.paper=c==130?0:c==131?0x808080:0xffffff;
        else if(c==Reset){for(auto& item:adjustments)n.*item.member=item.initial;}
        else if(c>=ValueB&&c<=ValueS){beginEdit(adjustmentId(c));return;}
        else return;
        if(source)record();bool changedPaper=opt.paper!=n.paper;opt=n;if(changedPaper)flatten();if(mode==Original)mode=Ansi;request();invalidate();
    }
    void updateCursor(){
        auto cur=busy?IDC_APPSTARTING:IDC_ARROW;
        if(!busy){
            if(hot==ResizeBar||drag==ResizeBar||drag==Divider)cur=IDC_SIZEWE;
            else if(hot)cur=IDC_HAND;
            else if(canvas.hit(mx,my))cur=!source?IDC_HAND:tool==CropTool?IDC_CROSS:IDC_SIZEALL;
        }
        SetCursor(LoadCursorW(nullptr,cur));
    }
    int imgX(int x){return clamp(MulDiv(x-art.x,source->w,art.w),0,source->w);}
    int imgY(int y){return clamp(MulDiv(y-art.y,source->h,art.h),0,source->h);}
    void motion(int x,int y){
        mx=x;my=y;int prev=hot;hot=hit(x,y).cmd;
        if(drag==MoveImage){panX=startX+x-bx;panY=startY+y-mouseY;}
        if(drag==ResizeBar){panelWidth=clamp(int((width-x)/scale),260,430);scroll=0;}
        if(drag==Divider)split=clamp(double(x-art.x)/art.w,.01,.99);
        if(drag>=Bright&&drag<=Sat){
            int low=adjustments[drag-Bright].low;
            if(!sliderChanged&&x==bx&&abs(x-slider.x-MulDiv(value(drag)-low,slider.w,100-low))<=u(4))return;
            int n=adjustments[drag-Bright].limit(MulDiv(x-slider.x,100-low,max(1,slider.w))+low);
            if(n!=value(drag)&&!sliderChanged){record();sliderChanged=true;}
            if(value(drag)!=n){value(drag)=n;request(true);}
        }
        if(drag==DrawCrop){
            int ix=imgX(x),iy=imgY(y);
            int l=min(startX,ix),t=min(startY,iy);
            opt.crop={min(source->w-1,l),min(source->h-1,t),max(1,abs(ix-startX)),max(1,abs(iy-startY))};
        }
        if(drag==MoveCrop){
            opt.crop.x=clamp(firstCrop.x+imgX(x)-startX,0,source->w-firstCrop.w);
            opt.crop.y=clamp(firstCrop.y+imgY(y)-startY,0,source->h-firstCrop.h);
        }
        if(drag==DrawCrop||drag==MoveCrop)request(true);
        if(drag||prev!=hot)invalidate();updateCursor();
    }
    void down(int x,int y,bool middle=false){
        auto a=hit(x,y);
        finishEdit(true);
        active=middle?0:adjustmentId(a.cmd);invalidate();
        if(!middle&&a.cmd>=LabelB&&a.cmd<=LabelS){if(tool==CropTool)endCrop(true);return;}
        bx=x;mouseY=y;startX=panX;startY=panY;
        if(!middle&&a.cmd){
            if(a.cmd>=Bright&&a.cmd<=Sat){if(tool==CropTool)endCrop(true);slider=a.r;slider.x+=u(4);slider.w-=u(8);sliderChanged=false;drag=a.cmd;}
            else if(a.cmd==ResizeBar)drag=a.cmd;
            else{command(a.cmd);return;}
        }else if(canvas.hit(x,y)){
            if(!source){open();return;}
            drag=MoveImage;
            if(!middle&&tool==CropTool&&art.hit(x,y)){
                if(opt.fit!=Manual){beforeCrop=opt;opt.fit=Manual;}
                startX=imgX(x);startY=imgY(y);firstCrop=opt.crop;
                auto rr=getCrop(art);drag=DrawCrop;
                if(firstCrop.w){
                    if(min(abs(x-rr.x),abs(x-rr.right()))<=u(8)&&min(abs(y-rr.y),abs(y-rr.bottom()))<=u(8)){
                        startX=firstCrop.x+(x<rr.x+rr.w/2?firstCrop.w:0);
                        startY=firstCrop.y+(y<rr.y+rr.h/2?firstCrop.h:0);
                    }else if(rr.hit(x,y))drag=MoveCrop;
                }
            }else if(!middle&&mode==Split&&abs(x-(art.x+split*art.w))<u(16))drag=Divider;
        }
        if(drag){SetCapture(w);motion(x,y);}
    }
    void release(){
        int last=drag;drag=0;
        if(GetCapture()==w)ReleaseCapture();
        if(last>=Bright&&last<=Sat&&sliderChanged)request();
        if(last==DrawCrop||last==MoveCrop){if(opt.crop.w<2||opt.crop.h<2)opt.crop=firstCrop;request();}
    }
    void key(int key){
        if(drag)return;
        if(active&&side&&GetKeyState(VK_CONTROL)>=0){
            if(key==VK_LEFT||key==VK_RIGHT){
                adjust(active,adjustments[active-Bright].step(value(active),key==VK_RIGHT?1:-1,GetKeyState(VK_SHIFT)<0));return;
            }
            if(key==VK_RETURN){beginEdit(active);return;}
            if(key==VK_ESCAPE){active=0;invalidate();return;}
        }
        if(GetKeyState(VK_CONTROL)<0){
            switch(key){
            case 'S':if(GetKeyState(VK_SHIFT)<0)command(OutputMenu);break;
            case 'O':command(Open);break;case 'V':command(Paste);break;
            case 'E':command(GetKeyState(VK_SHIFT)<0?Both:Export);break;
            case 'Z':command(Undo);break;case 'Y':command(Redo);break;
            case '0':command(FitZoom);break;case '1':command(Actual);break;case 'G':command(Grid);break;
            }
        }else switch(key){
            case VK_ESCAPE:if(tool==CropTool)endCrop(false);else if(full)fullscreen();break;
            case VK_RETURN:endCrop(true);break;
            case 'C':command(CropTool);break;case 'H':command(Hand);break;
            case VK_TAB:command(Side);break;case VK_F11:command(Full);break;case VK_F1:command(Keys);break;
            case VK_SPACE:space=true;invalidate();break;
            case VK_ADD:case VK_OEM_PLUS:command(Plus);break;case VK_SUBTRACT:case VK_OEM_MINUS:command(Minus);break;
        }
    }
    LRESULT message(UINT msg,WPARAM wp,LPARAM lp){
        int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);
        switch(msg){
        case WM_CREATE:{
            scale=GetDpiForWindow(w)/96.;
            BOOL yes=TRUE;DwmSetWindowAttribute(w,20,&yes,sizeof yes);
            COLORREF bg=rgb(bar);DwmSetWindowAttribute(w,35,&bg,sizeof bg);
            DragAcceptFiles(w,TRUE);
            worker.start(w);
            opt.rich=GetPrivateProfileIntW(L"Studio",L"Indexed",0,ini.c_str())!=0;
            smart=GetPrivateProfileIntW(L"Studio",L"SmartPreview",1,ini.c_str())!=0;
            panelWidth=clamp(int(GetPrivateProfileIntW(L"Studio",L"PanelWidth",300,ini.c_str())),260,430);
            return 0;}
        case WM_DROPFILES:{
            wchar_t f[32768]{};auto drop=(HDROP)wp;
            auto ok=DragQueryFileW(drop,0,f,32768);DragFinish(drop);if(ok)load(f);return 0;}
        case WM_DPICHANGED:{
            scale=HIWORD(wp)/96.;clearFonts();
            auto r=(RECT*)lp;SetWindowPos(w,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER);return 0;}
        case WM_GETMINMAXINFO:{
            auto mm=(MINMAXINFO*)lp;mm->ptMinTrackSize={min(900,u(730)),min(620,u(560))};return 0;}
        case WM_CTLCOLOREDIT:{
            HDC ed=(HDC)wp;SetTextColor(ed,rgb(aqua));SetBkColor(ed,rgb(base));SetDCBrushColor(ed,rgb(base));
            return (LRESULT)GetStockObject(DC_BRUSH);}
        case WM_SIZE:finishEdit(true);scroll=0;invalidate();return 0;
        case WM_PAINT:{PAINTSTRUCT ps;auto out=BeginPaint(w,&ps);draw(out);EndPaint(w,&ps);return 0;}
        case WM_PRINTCLIENT:draw((HDC)wp);return 0;
        case WM_ERASEBKGND:return 1;
        case WM_LBUTTONDOWN:case WM_MBUTTONDOWN:down(x,y,msg==WM_MBUTTONDOWN);return 0;
        case WM_MOUSEMOVE:motion(x,y);return 0;
        case WM_LBUTTONUP:case WM_MBUTTONUP:case WM_CAPTURECHANGED:release();return 0;
        case WM_LBUTTONDBLCLK:{
            auto a=hit(x,y);if(a.cmd>=Bright&&a.cmd<=Sat)adjust(a.cmd,adjustments[a.cmd-Bright].initial);
            else if(canvas.hit(x,y)&&source){if(tool==CropTool)endCrop(true);else command(zoom?FitZoom:Actual);}
            return 0;}
        case WM_SETCURSOR:if(LOWORD(lp)==HTCLIENT){updateCursor();return TRUE;}break;
        case WM_MOUSEWHEEL:{
            POINT p{x,y};ScreenToClient(w,&p);int n=GET_WHEEL_DELTA_WPARAM(wp);
            if(drag)return 0;
            finishEdit(true);
            int id=adjustmentId(hit(p.x,p.y).cmd);
            if(id){
                if(tool==CropTool)endCrop(true);
                if(wheelId!=id){wheelId=id;wheelDelta=0;}
                wheelDelta+=n;
                adjust(id,adjustments[id-Bright].step(value(id),wheelDelta/WHEEL_DELTA));
                wheelDelta%=WHEEL_DELTA;
            }else if(p.x>=right){scroll=clamp(scroll-u(55)*n/120,0,scrollMax);invalidate();}
            else if(canvas.hit(p.x,p.y))zoomBy(n>0?1.2:1./1.2,p.x,p.y);
            return 0;}
        case WM_KEYDOWN:if(wp==VK_LEFT||wp==VK_RIGHT||!(lp&(1<<30)))key(int(wp));return 0;
        case WM_KEYUP:case WM_KILLFOCUS:if(space&&(wp==VK_SPACE||msg==WM_KILLFOCUS)){space=false;invalidate();}return 0;
        case rendered:finished();return 0;
        case WM_TIMER:
            if(wp==8){
                if(result&&result->frame.hidden.w&&!IsIconic(w)&&tool!=CropTool&&mode!=Original){
                    blinkOff=!blinkOff;
                    auto area=canvas.native();InvalidateRect(w,&area,FALSE);
                }
                return 0;
            }
            if(wp==7&&updates.ready()){
                KillTimer(w,7);status(L"");
                auto msgText=wide(updates.result().c_str())+L"\n\nOpen the GitHub releases page?";
                if(MessageBoxW(w,msgText.c_str(),L"Check for Updates",MB_YESNO|MB_DEFBUTTON2|MB_ICONINFORMATION)==IDYES)
                    ShellExecuteW(w,L"open",wide(releasesPage).c_str(),nullptr,nullptr,SW_SHOWNORMAL);
            }
            if(busy)invalidate();return 0;
        case WM_CLOSE:
            WritePrivateProfileStringW(L"Studio",L"Indexed",opt.rich?L"1":L"0",ini.c_str());
            WritePrivateProfileStringW(L"Studio",L"SmartPreview",smart?L"1":L"0",ini.c_str());
            WritePrivateProfileStringW(L"Studio",L"PanelWidth",to_wstring(panelWidth).c_str(),ini.c_str());
            DestroyWindow(w);return 0;
        case WM_DESTROY:PostQuitMessage(0);return 0;
        }
        return DefWindowProcW(w,msg,wp,lp);
    }
};
LRESULT CALLBACK route(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    Studio* app=(Studio*)GetWindowLongPtrW(w,GWLP_USERDATA);
    if(msg==WM_NCCREATE){
        app=(Studio*)((CREATESTRUCTW*)lp)->lpCreateParams;app->w=w;
        SetWindowLongPtrW(w,GWLP_USERDATA,(LONG_PTR)app);
    }
    if(!app)return DefWindowProcW(w,msg,wp,lp);
    return app->message(msg,wp,lp);
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    int n=0;auto argv=CommandLineToArgvW(GetCommandLineW(),&n);
    if(!argv)return 2;
    Studio s;s.app=instance;s.ini=fs::path(argv[0]).parent_path()/L"ANSI-X.ini";
    s.icon=LoadIconW(instance,MAKEINTRESOURCEW(1));
    WNDCLASSW wc{};wc.style=CS_DBLCLKS;wc.lpfnWndProc=route;wc.hInstance=instance;
    wc.hIcon=s.icon;wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.lpszClassName=L"AnsiXStudioPreview";
    if(!RegisterClassW(&wc))return 2;
    RECT r{};SystemParametersInfoW(SPI_GETWORKAREA,0,&r,0);
    int width=min<int>(r.right-r.left,MulDiv(1480,GetDpiForSystem(),96)),height=min<int>(r.bottom-r.top,MulDiv(940,GetDpiForSystem(),96));
    HWND w=CreateWindowExW(0,wc.lpszClassName,title,WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,(r.left+r.right-width)/2,(r.top+r.bottom-height)/2,width,height,nullptr,nullptr,instance,&s);
    if(!w)return 3;
    ShowWindow(w,show);UpdateWindow(w);
    if(n>1)s.load(argv[1]);LocalFree(argv);
    MSG m{};while(GetMessageW(&m,nullptr,0,0)>0){
        if(m.message==WM_KEYDOWN && m.wParam=='Q' && GetKeyState(VK_CONTROL)<0 && GetKeyState(VK_MENU)>=0){
            SendMessageW(w,WM_CLOSE,0,0);continue;
        }
        TranslateMessage(&m);DispatchMessageW(&m);
    }
    CoUninitialize();return int(m.wParam);
}

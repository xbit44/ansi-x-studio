FilePrefs5 pref5;
bool freeze5=false;
fs::path root5(){return recoveryRoot.parent_path();}
void saveSettings5(){
    try{auto f=root5()/"preferences.ax5";store4(f,pref5.bytes(),fs::exists(f));}
    catch(...){info4("Settings apply to this session only. Check folder permissions.");}
}
void settings5(){
    readKeys51();
    try{pref5.read(read4(root5()/"preferences.ax5",65536));}catch(...){pref5={};}
}
void wiki5(string topic){
    auto path=root5()/"docs"/"wiki"/(topic+".html");
    if(!fs::is_regular_file(path)){error4("Extract the docs folder beside ANSI-X to read the Wiki.");return;}
#ifdef _WIN32
    if((INT_PTR)ShellExecuteW(w,L"open",path.c_str(),nullptr,nullptr,SW_SHOW)<33)error4("Open "+path.u8string()+" in your browser.");
#else
    auto uri=g_filename_to_uri(path.c_str(),nullptr,nullptr);
    if(!uri||!gtk_show_uri_on_window(GTK_WINDOW(win),uri,GDK_CURRENT_TIME,nullptr))error4("Open "+path.u8string()+" in your browser.");
    g_free(uri);
#endif
}
// One logical canvas for drawing and hit testing. Below the original footprint
// shrink uniformly so short windows keep every control and square pixels.
struct ToolSize5 { int w,h; };
template<class P> static ToolSize5 layout5(P& panel,int width,int height){
    if constexpr((std::is_same_v<P,Panel5>||std::is_same_v<P,Terminal52>)){
        double scale=min({1.,max(1,width)/1100.,max(1,height)/676.});
        int w=int(lround(width/scale)),h=int(lround(height/scale));
        if constexpr(std::is_same_v<P,Terminal52>){panel.width=w;panel.height=h;}
        else {panel.viewW=w-450;panel.viewH=h-222;}
        return {w,h};
    }
    return {1100,676};
}
#ifdef _WIN32
template<class P> struct Session5{Studio* st;P* p;};
template<class P> static INT_PTR CALLBACK proc5(HWND h,UINT m,WPARAM k,LPARAM a){
    if(m==WM_INITDIALOG){
        SetWindowLongPtr(h,DWLP_USER,a);
        RECT r{},c{},b{};GetWindowRect(h,&r);GetClientRect(h,&c);
        MONITORINFO mi{sizeof(mi)};
        if(GetMonitorInfoW(MonitorFromWindow(GetParent(h),MONITOR_DEFAULTTONEAREST),&mi))b=mi.rcWork;
        else SystemParametersInfoW(SPI_GETWORKAREA,0,&b,0);
        int u=r.right-r.left-c.right,v=r.bottom-r.top-c.bottom;
        double z=min(1.,min((b.right-b.left-u)/1100.,(b.bottom-b.top-v)/676.));
        int dx=int(1100*z)+u,dy=int(676*z)+v;
        SetWindowPos(h,nullptr,(b.left+b.right-dx)/2,(b.top+b.bottom-dy)/2,dx,dy,SWP_NOZORDER);
        if constexpr(std::is_same_v<P,Terminal52>){
            SetWindowTextW(h,L"Terminal Preview");
            auto& p=*((Session5<P>*)a)->p;
            p.owner=h;
            p.fullscreen=[h,&p,style=LONG_PTR(0),placement=WINDOWPLACEMENT{sizeof(WINDOWPLACEMENT)}]()mutable{
                if(p.full){
                    style=GetWindowLongPtrW(h,GWL_STYLE);
                    GetWindowPlacement(h,&placement);
                    MONITORINFO info{sizeof(info)};
                    GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&info);
                    auto r=info.rcMonitor;
                    if(IsZoomed(h))ShowWindow(h,SW_RESTORE);
                    SetWindowLongPtrW(h,GWL_STYLE,style&~WS_OVERLAPPEDWINDOW);
                    SetWindowPos(h,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED);
                }else{
                    SetWindowLongPtrW(h,GWL_STYLE,style);
                    SetWindowPlacement(h,&placement);
                    SetWindowPos(h,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_FRAMECHANGED);
                }
            };
        }
        SetTimer(h,7,std::is_same_v<P,Terminal52>?33:blinkPhaseMs,nullptr);return TRUE;
    }
    if constexpr((std::is_same_v<P,Panel5>||std::is_same_v<P,Terminal52>)){
        if(m==WM_GETMINMAXINFO){
            auto mm=reinterpret_cast<MINMAXINFO*>(a);
            mm->ptMinTrackSize={780,500};
            return TRUE;
        }
        if(m==WM_SIZE){InvalidateRect(h,nullptr,FALSE);return TRUE;}
    }
    auto ctx=(Session5<P>*)GetWindowLongPtr(h,DWLP_USER);if(!ctx)return FALSE;
    auto& p=*ctx->p;auto st=ctx->st;
    RECT c{};GetClientRect(h,&c);if(!c.right||!c.bottom)return FALSE;
    auto area=layout5(p,c.right,c.bottom);
    int x=short(LOWORD(a))*area.w/c.right,y=short(HIWORD(a))*area.h/c.bottom;
    try{
        switch(m){
        case WM_PAINT:{
            PAINTSTRUCT ps{};auto dest=BeginPaint(h,&ps);
            auto old=st->dc;auto dc=CreateCompatibleDC(dest);auto map=CreateCompatibleBitmap(dest,area.w,area.h);
            auto prev=SelectObject(dc,map);st->dc=dc;SetBkMode(dc,TRANSPARENT);
            auto s=st->surface4();
            p.bitmap=[=](const Image& im,int i,int j,int d,int e){blit(dc,im,{i,j,d,e},false);};
            string reason;
            try{p.draw(s);}catch(exception& ex){reason=ex.what();}
            StretchBlt(dest,0,0,c.right,c.bottom,dc,0,0,area.w,area.h,SRCCOPY);
            st->dc=old;SelectObject(dc,prev);DeleteObject(map);DeleteDC(dc);EndPaint(h,&ps);
            if(!reason.empty()){EndDialog(h,0);st->error4(reason);}
            return TRUE;}
        case WM_TIMER:
            if constexpr(std::is_same_v<P,Terminal52>){if(!p.tick())return TRUE;}
            else p.off=!p.off;
            break;
        case WM_ERASEBKGND:return TRUE;
        case WM_CLOSE:p.closed=true;break;
        case WM_COMMAND:if(LOWORD(k)!=IDCANCEL&&LOWORD(k)!=IDOK)return FALSE;p.key(LOWORD(k)==IDCANCEL?27:13);break;
        case WM_GETDLGCODE:
            SetWindowLongPtrW(h,DWLP_MSGRESULT,DLGC_WANTARROWS|DLGC_WANTCHARS|((std::is_same_v<P,Form51>||std::is_same_v<P,Terminal52>)?DLGC_WANTTAB:0));
            return TRUE;
        case WM_KEYDOWN:
            if constexpr(std::is_same_v<P,Terminal52>){
                int code=k==VK_F11?-4:k==VK_PRIOR?-5:k==VK_NEXT?-6:k==VK_HOME?-7:k==VK_END?-8:
                    k==VK_UP?-9:k==VK_DOWN?-10:k==VK_TAB?9:0;
                if(code){p.key(code);break;}
            }
            if constexpr(std::is_same_v<P,Form51>){if(k==VK_TAB){p.key(9,GetKeyState(VK_SHIFT)<0);break;}}
            if(k==VK_LEFT||k==VK_RIGHT||k==VK_F1)p.key(k==VK_LEFT?-1:k==VK_RIGHT?-2:-3,GetKeyState(VK_SHIFT)<0);
            else return FALSE;break;
        case WM_CHAR:if(k==8||k>=32)p.key(int(k));else return FALSE;break;
        case WM_KEYUP:if(k==VK_SPACE)p.showOriginal=false;else return FALSE;break;
        case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:
            if constexpr(std::is_same_v<P,Terminal52>){if(p.full)return TRUE;}
            p.action(Surface::pick(p.hits,x,y),x,y,m==WM_LBUTTONDBLCLK);if(p.drag>=0)SetCapture(h);break;
        case WM_MOUSEMOVE:if constexpr(std::is_same_v<P,Terminal52>){
                if(p.full||(p.drag<0&&p.hover==Surface::pick(p.hits,x,y)))return FALSE;
            }else if(p.drag<0&&!std::is_same_v<P,Form51>)return FALSE;
            p.move(x,y);break;
        case WM_LBUTTONUP:p.drag=-1;if(GetCapture()==h)ReleaseCapture();break;
        case WM_MOUSEWHEEL:{POINT pos{short(LOWORD(a)),short(HIWORD(a))};ScreenToClient(h,&pos);
            p.wheel(int(pos.x*area.w/c.right),int(pos.y*area.h/c.bottom),short(HIWORD(k))>0?1:-1);break;}
        default:return FALSE;
        }
    }catch(exception& ex){p.note=ex.what();}
    if(p.closed)EndDialog(h,1);else InvalidateRect(h,nullptr,FALSE);
    return TRUE;
}
template<class P> void run5(P& p){
    Session5<P> ctx{this,&p};
    constexpr int resource=(std::is_same_v<P,Panel5>||std::is_same_v<P,Terminal52>)?106:105;
    if(DialogBoxParamW(app,MAKEINTRESOURCEW(resource),w,proc5<P>,(LPARAM)&ctx)==-1)throw runtime_error("Cannot open the Studio tools.");
}
#else
template<class P> void run5(P& p){
    auto dlg=gtk_dialog_new();gtk_window_set_title(GTK_WINDOW(dlg),"ANSI-X Studio tools");
    gtk_window_set_transient_for(GTK_WINDOW(dlg),GTK_WINDOW(win));gtk_window_set_modal(GTK_WINDOW(dlg),true);
    if constexpr(std::is_same_v<P,Terminal52>){
        gtk_window_set_title(GTK_WINDOW(dlg),"Terminal Preview");
        p.owner=dlg;
        p.fullscreen=[dlg,&p]{
            if(p.full)gtk_window_fullscreen(GTK_WINDOW(dlg));
            else gtk_window_unfullscreen(GTK_WINDOW(dlg));
        };
    }
    auto cv=gtk_drawing_area_new();auto screen=gtk_widget_get_display(win);auto mon=gdk_display_get_monitor_at_window(screen,gtk_widget_get_window(win));
    GdkRectangle work{0,0,1280,800};if(mon)gdk_monitor_get_workarea(mon,&work);
    double z=min({1.,(work.width-16)/1100.,(work.height-64)/676.});
    if constexpr((std::is_same_v<P,Panel5>||std::is_same_v<P,Terminal52>)){
        gtk_window_set_default_size(GTK_WINDOW(dlg),int(1100*z),int(676*z));
        gtk_widget_set_size_request(cv,min(760,int(1100*z)),min(462,int(676*z)));
        gtk_window_set_resizable(GTK_WINDOW(dlg),TRUE);
    }else gtk_widget_set_size_request(cv,int(1100*z),int(676*z));
    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(dlg))),cv,TRUE,TRUE,0);
    struct Ctx {GtkWidget* cv;GtkWidget* dlg;P* p;string failure;
        void update(){if(p->closed)gtk_dialog_response(GTK_DIALOG(dlg),GTK_RESPONSE_OK);else gtk_widget_queue_draw(cv);}
    } ctx{cv,dlg,&p,{}};
    gtk_widget_add_events(cv,GDK_BUTTON_PRESS_MASK|GDK_BUTTON_RELEASE_MASK|GDK_POINTER_MOTION_MASK|GDK_SCROLL_MASK);
    g_signal_connect(cv,"draw",((GCallback)+[](GtkWidget* v,cairo_t* cr,gpointer d)->gboolean{
        auto& c=*(Ctx*)d;
        int width=gtk_widget_get_allocated_width(v),height=gtk_widget_get_allocated_height(v);
        auto area=layout5(*c.p,width,height);
        cairo_scale(cr,double(width)/area.w,double(height)/area.h);
        auto s=surface4(cr);
        c.p->bitmap=[=](const Image& im,int x,int y,int a,int b){
            auto surf=cairo_image_surface_create_for_data((unsigned char*)im.pixels.data(),CAIRO_FORMAT_RGB24,im.w,im.h,im.w*4);
            cairo_save(cr);cairo_translate(cr,x,y);cairo_scale(cr,double(a)/im.w,double(b)/im.h);
            cairo_set_source_surface(cr,surf,0,0);cairo_pattern_set_filter(cairo_get_source(cr),CAIRO_FILTER_NEAREST);
            cairo_rectangle(cr,0,0,im.w,im.h);cairo_fill(cr);cairo_restore(cr);cairo_surface_destroy(surf);
        };
        try{c.p->draw(s);}catch(exception& ex){c.failure=ex.what();c.p->closed=true;c.update();}
        return TRUE;
    }),&ctx);
    auto event5=+[](GtkWidget*,GdkEvent* e,gpointer d)->gboolean{
        auto& c=*(Ctx*)d;auto& t=*c.p;double i=0,j=0;gdk_event_get_coords(e,&i,&j);
        int width=gtk_widget_get_allocated_width(c.cv),height=gtk_widget_get_allocated_height(c.cv);
        auto area=layout5(t,width,height);
        int x=int(i*area.w/width),y=int(j*area.h/height);
        try{
            switch(e->type){
            case GDK_BUTTON_PRESS:
                if constexpr(std::is_same_v<P,Terminal52>){if(t.full)return TRUE;}
                t.action(Surface::pick(t.hits,x,y),x,y,false);break;
            // GTK already delivered the second press. Only sliders need the reset gesture.
            case GDK_2BUTTON_PRESS:
                if constexpr((std::is_same_v<P,Panel5>||std::is_same_v<P,Terminal52>)){
                    int id=Surface::pick(t.hits,x,y);
                    if(id>=400)t.action(id,x,y,true);
                }
                break;
            case GDK_BUTTON_RELEASE:t.drag=-1;break;
            case GDK_MOTION_NOTIFY:
                if constexpr(std::is_same_v<P,Terminal52>){
                    if(t.full||(t.drag<0&&t.hover==Surface::pick(t.hits,x,y)))return FALSE;
                }else if(t.drag<0&&!std::is_same_v<P,Form51>)return FALSE;
                t.move(x,y);break;
            case GDK_SCROLL:t.wheel(x,y,e->scroll.direction==GDK_SCROLL_UP?1:-1);break;
            case GDK_KEY_RELEASE:if(e->key.keyval==GDK_KEY_space)t.showOriginal=false;else return FALSE;break;
            case GDK_KEY_PRESS:{auto k=e->key.keyval;
                if constexpr(std::is_same_v<P,Terminal52>){
                    int code=k==GDK_KEY_F11?-4:k==GDK_KEY_Page_Up?-5:k==GDK_KEY_Page_Down?-6:
                        k==GDK_KEY_Home?-7:k==GDK_KEY_End?-8:k==GDK_KEY_Up?-9:k==GDK_KEY_Down?-10:0;
                    if(code){t.key(code);break;}
                }
                t.key(k==GDK_KEY_Tab||k==GDK_KEY_ISO_Left_Tab?9:k==GDK_KEY_Left?-1:k==GDK_KEY_Right?-2:k==GDK_KEY_F1?-3:k==GDK_KEY_Return||k==GDK_KEY_KP_Enter?13:
                    k==GDK_KEY_Escape?27:k==GDK_KEY_BackSpace?8:int(gdk_keyval_to_unicode(k)),e->key.state&GDK_SHIFT_MASK);break;}
            default:return FALSE;}
        }catch(exception& ex){t.note=ex.what();}
        c.update();return TRUE;
    };
    g_signal_connect(cv,"event",(GCallback)event5,&ctx);
    for(auto name:{"key-press-event","key-release-event"})g_signal_connect(dlg,name,(GCallback)event5,&ctx);
    auto tick=g_timeout_add(std::is_same_v<P,Terminal52>?33:blinkPhaseMs,+[](gpointer d)->gboolean{
        auto& c=*(Ctx*)d;
        if constexpr(std::is_same_v<P,Terminal52>){if(!c.p->tick())return TRUE;}
        else c.p->off=!c.p->off;
        gtk_widget_queue_draw(c.cv);return TRUE;
    },&ctx);
    gtk_widget_show_all(dlg);gtk_dialog_run(GTK_DIALOG(dlg));g_source_remove(tick);gtk_widget_destroy(dlg);
    if(!ctx.failure.empty())throw runtime_error(ctx.failure);
}
#endif

void terminal52(){
    Terminal52 p(image4(),opt,output,pages[current4].risky);
    p.help=[&]{wiki5("terminal");};
    p.save=[&](const string& png){
        auto path=pick4("Save terminal capture","png",true,{},p.owner);
        if(path.empty())return false;
        auto ext=path.extension().u8string();
        for(auto& c:ext)c=char(tolower((unsigned char)c));
        if(ext!=".png")throw runtime_error("Choose a .png filename for the terminal capture.");
        writeWithBackup(path,png,store4);return true;
    };
    run5(p);
}
void tools5(int start){
    Panel5 p(image4(),opt,pref5,brush.selection,start);
    p.external=[&](int cmd,Panel5& a){
        if(cmd==186){wiki5("enhance");return;}
        if(cmd==184||cmd==185){
            auto path=pick4(cmd==184?"Open preset":"Save preset","axpreset",cmd==185);
            if(path.empty())return;
            if(cmd==185){writeWithBackup(path,presetBytes(a.opt),store4);a.note="Saved preset.";return;}
            auto o=fromPreset(read4(path,65536),a.opt);
            a.fx=o.effects?*o.effects:Effects{};if(a.fx.stack.empty())a.fx.stack.emplace_back();
            a.idx=int(a.fx.stack.size())-1;a.resetActive();a.tab=0;a.dirty=a.galleryDirty=true;return;
        }
        auto f=pick4("Export variation as ANSI","ans",true);
        if(f.empty())return;
        Delivery prefs;
        int n=0;
        for(int i=0;i<int(a.lib.items.size());++i){
            if(cmd==181&&i!=a.variation)continue;
            auto dest=cmd==181?f:f.parent_path()/(f.stem().u8string()+"-"+to_string(i+1)+".ans");
            validateTarget(dest,pages[current4].path,CurrentANSI);
            if(cmd==182&&fs::exists(dest))continue;
            writeWithBackup(dest,deliver(image4(),a.lib.items[i].options,prefs),store4);++n;
        }
        a.note="Exported "+to_string(n)+" variation(s).";
    };
    run5(p);
    if(!p.accepted)return;
    history4();opt=p.opt;pref5=p.prefs;saveSettings5();
    if(opt.rich){opt.ice=false;output.format=CurrentANSI;}
    flatten();refresh4();info4("Colors applied. Undo returns to the previous version.");
}
bool risk5(int format){
    if(current4<0)return false;
    if((pages[current4].risky||(opt.effects&&!opt.effects->tokens.empty()&&masks5(convert(image4(),opt),*opt.effects).commands))&&!ask4("This screen contains control codes. Static export may lose commands. Save a separate display copy anyway?"))return true;
    auto im=image4().original;
    if(format!=CurrentANSI&&format!=SpitfireCLR&&((im&&any_of(im->cells.begin(),im->cells.end(),[](Cell c){return c.blink;}))||convert(image4(),opt).hidden.w)&&
        !ask4("This format may lose blinking. Continue?"))return true;
    return false;
}
void example5(){
    auto f=pick4("Open Example","",false,root5()/"examples");if(f.empty())return;
#ifdef _WIN32
    load(f);
#else
    openFile(f);
#endif
}
void remember5(const fs::path& f){if(pref5.remember){pref5.folder=f.parent_path();saveSettings5();}}
fs::path second5(fs::path dest,Delivery d,fs::path source){
    if(!enhanced5(opt))return pairedPath(dest,d);
    auto first=pref5.suggest(source,false,".ans");
    if(dest.filename()==first.filename())return dest.parent_path()/pref5.suggest(source,true,".ans").filename();
    d.suffix=pref5.richSuffix;return pairedPath(dest,d);
}

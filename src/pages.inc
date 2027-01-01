// Shared document lifecycle. Only the active tab owns a live renderer.
enum Extra4 {Convert4=300,Edit4,Save4,SaveAs4,Project4,Link4,LoadPreset4,SavePreset4,Close4,Batch4,Copy4,Paste4,Erase4,Recovery4,Enhance5,Replace5,Examples5,Properties5,Wiki5,AutoEdit5,Pause5,New51,Reset51,Profile51,CanvasMenu51,Find51,PasteText51,TerminalCommand,Guide52};
vector<Page4> pages;
int current4=-1,tabDown=-1;
bool editing4=false,recover4=true;
Painter brush;
Clip clipboard4;
Options photo;
Delivery photoOut;
bool havePhoto=false;
fs::path recoveryRoot;
unsigned serial4=0;
#ifdef _WIN32
const Image& image4()const{return *source;}
Frame* frame4(){return result&&result->frame.w?&result->frame:nullptr;}
void refresh4(){request();invalidate();}
void paint4(){invalidate();}
void info4(const string& s){status(fs::u8path(s).wstring());}
void error4(const string& s){alert(fs::u8path(s).wstring());}
void history4(){record();}
static void store4(const fs::path& p,const string& data,bool replace){saveAnsi(p,data,replace);}
int pid4(){return int(GetCurrentProcessId());}
bool live4(int pid){
    HANDLE h=OpenProcess(SYNCHRONIZE,FALSE,DWORD(pid));
    if(!h)return GetLastError()!=ERROR_INVALID_PARAMETER;
    bool live=WaitForSingleObject(h,0)!=WAIT_OBJECT_0;CloseHandle(h);return live;
}
bool ask4(const string& s){
    return MessageBoxW(w,fs::u8path(s).c_str(),title,MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)==IDYES;
}
fs::path pick4(const char* caption,const char* suffix,bool save,fs::path initial={},void* owner=nullptr){
    vector<wchar_t> buf(32768);auto cap=wide(caption),ext=wide(suffix);
    if(save&&!initial.empty())wcscpy_s(buf.data(),buf.size(),initial.c_str());else if(save)wcscpy_s(buf.data(),buf.size(),(L"ansi-x."+ext).c_str());
    OPENFILENAMEW dlg{};dlg.lStructSize=sizeof(dlg);dlg.hwndOwner=owner?static_cast<HWND>(owner):w;dlg.lpstrTitle=cap.c_str();
    if(!save&&!initial.empty())dlg.lpstrInitialDir=initial.c_str();
    dlg.lpstrFile=buf.data();dlg.nMaxFile=DWORD(buf.size());dlg.lpstrDefExt=ext.empty()?nullptr:ext.c_str();
    dlg.lpstrFilter=L"All files\0*.*\0";dlg.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(save?GetSaveFileNameW(&dlg):GetOpenFileNameW(&dlg))return buf.data();
    return {};
}
#else
W edPanel{},normal4{},tabs4{},convertButton{},editButton{};
const Image& image4()const{return src;}
Frame* frame4(){return frame.w?&frame:nullptr;}
void history4(){remember();}
void refresh4(){sync();render();}
void paint4(){repaint();showStatus51();gtk_widget_queue_draw(rail51);gtk_widget_queue_draw(palette51);gtk_widget_queue_draw(edPanel);gtk_widget_queue_draw(tabs4);}
void info4(const string& s){message(s);}
static void store4(const fs::path& p,const string& data,bool replace){storeFile(p,data,replace);}
int pid4(){return getpid();}
bool live4(int pid){return kill(pid,0)==0||errno==EPERM;}
bool ask4(const string& s,bool error=false){
    auto dlg=gtk_message_dialog_new(GTK_WINDOW(win),GTK_DIALOG_MODAL,error?GTK_MESSAGE_WARNING:GTK_MESSAGE_QUESTION,
        error?GTK_BUTTONS_OK:GTK_BUTTONS_YES_NO,"%s",s.c_str());
    if(!error)gtk_dialog_set_default_response(GTK_DIALOG(dlg),GTK_RESPONSE_NO);
    int r=gtk_dialog_run(GTK_DIALOG(dlg));gtk_widget_destroy(dlg);return r==GTK_RESPONSE_YES;
}
void error4(const string& s){ask4(s,true);}
fs::path pick4(const char* caption,const char* suffix,bool save,fs::path initial={},void* owner=nullptr){
    auto dlg=gtk_file_chooser_dialog_new(caption,GTK_WINDOW(owner?owner:win),save?GTK_FILE_CHOOSER_ACTION_SAVE:GTK_FILE_CHOOSER_ACTION_OPEN,
        "Cancel",GTK_RESPONSE_CANCEL,save?"Save":"Open",GTK_RESPONSE_ACCEPT,nullptr);
    auto fc=GTK_FILE_CHOOSER(dlg);
    if(!initial.empty())gtk_file_chooser_set_current_folder(fc,(save?initial.parent_path():initial).c_str());
    if(save){gtk_file_chooser_set_current_name(fc,(initial.empty()?string("ansi-x.")+suffix:initial.filename().string()).c_str());gtk_file_chooser_set_do_overwrite_confirmation(fc,TRUE);}
    char* f=gtk_dialog_run(GTK_DIALOG(dlg))==GTK_RESPONSE_ACCEPT?gtk_file_chooser_get_filename(fc):nullptr;
    gtk_widget_destroy(dlg);if(!f)return {};
    fs::path p(f);g_free(f);if(save&&!p.has_extension())p+=string(".")+suffix;
    return p;
}
#endif
static Source decode4(const fs::path& p,int columns=0,bool ice=false,int index=0){
    if(columns){
        auto art=readArtwork(p);art.attributes=ice?BrightPaper:ClassicBlink;
        return make_shared<Image>(importGrid(art,columns));
    }
#ifdef _WIN32
    return openImage(p,index);
#else
    (void)index;return make_shared<Image>(readPicture(p.string()));
#endif
}
void capture4(){
    if(current4<0)return;
    auto& d=pages[current4];
    d.opts=opt;d.output=output;d.edit=editing4;d.grid=grid;d.smooth=smoothView;d.advanced=advanced;
    d.zoom=zoom;d.split=split;
    d.mode=mode==Original?1:mode==Split?2:mode==PairView?3:mode==ColorsView?4:0;
#ifdef _WIN32
    d.x=panX;d.y=panY;d.cropMode=tool==CropTool;d.before=beforeCrop;
    if(d.cropMode&&opt.fit==Manual){d.pendingCrop=opt.crop;d.opts=beforeCrop;}
#else
    d.x=panx;d.y=pany;d.cropMode=cropping;d.pendingCrop=crop;
#endif
}
string lastCaption4;
void caption4(){
    if(current4<0){lastCaption4.clear();return;}
    capture4();
    string caption="ANSI-X Studio    /    "+pages[current4].name()+"    /    v1.0";
    if(caption==lastCaption4)return;
    lastCaption4=caption;
#ifdef _WIN32
    SetWindowTextW(w,fs::u8path(caption).c_str());
#else
    gtk_window_set_title(GTK_WINDOW(win),caption.c_str());
#endif
}
void stash4(){
    capture4();if(current4<0)return;
    auto& d=pages[current4];d.past=move(past);d.future=move(future);d.paint=move(brush);
#ifndef _WIN32
    d.image=make_shared<Image>(move(src));
#endif
    if(!d.image->original&&d.project.empty()){
        photo=d.opts;photo.effects.reset();photo.variations.reset();photo.layers.reset();photo.visible=true;photo.crop={};
        if(photo.fit==Manual)photo.fit=Contain;
        photoOut=d.output;photoOut.title.clear();photoOut.author.clear();photoOut.group.clear();havePhoto=true;
    }
}
void activate4(int index){
    current4=index;
    if(index<0){
        lastCaption4.clear();opt=havePhoto?photo:Options{};output=havePhoto?photoOut:Delivery{};past.clear();future.clear();editing4=false;
#ifdef _WIN32
        ++worker.ticket;source.reset();result.reset();composited={};busy=false;tool=Hand;SetWindowTextW(w,title);invalidate();
#else
        src={};frame={};flat={};cropping=false;gtk_label_set_text(GTK_LABEL(details),"");
        gtk_window_set_title(GTK_WINDOW(win),"ANSI-X Studio   /   v1.0");sync();state();paint4();
#endif
        info4("Open a picture or artwork.");return;
    }
    hint51.clear();
    auto& d=pages[index];past=move(d.past);future=move(d.future);brush=move(d.paint);
    opt=d.opts;output=d.output;editing4=d.edit;
#ifdef _WIN32
    side=!editing4||!keys51.hidden;
#endif
    grid=d.grid;smoothView=d.smooth;advanced=d.advanced;
    zoom=d.zoom;split=d.split;mode=d.mode==1?Original:d.mode==2?Split:d.mode==3?PairView:d.mode==4?ColorsView:Ansi;
    if(editing4)mode=Ansi;
    string caption="ANSI-X Studio    /    "+d.name()+"    /    v1.0";
#ifdef _WIN32
    input=d.path;source=d.image;page=d.page;panX=int(d.x);panY=int(d.y);active=0;scroll=0;
    tool=d.cropMode?CropTool:Hand;beforeCrop=d.before;
    if(d.cropMode&&d.pendingCrop.w){opt.crop=d.pendingCrop;opt.fit=Manual;}
    result.reset();SetWindowTextW(w,fs::u8path(caption).c_str());
#else
    file=d.path;src=move(*const_pointer_cast<Image>(d.image));d.image.reset();
    panx=d.x;pany=d.y;cropping=d.cropMode;crop=d.pendingCrop;explicitCrop=dragging=false;
    gtk_window_set_title(GTK_WINDOW(win),caption.c_str());gtk_widget_grab_focus(canvas);
#endif
    flatten();refresh4();
}
void add4(Page4 d,bool fresh=true){
    if(pages.size()>=32)throw runtime_error("Close a tab first. Studio can open 32 at a time.");
    if(fresh&&d.image->original){
        d.edit=pref5.autoEdit;d.risky=d.image->risky||masks5(convert(*d.image,d.opts),Effects{}).commands;
        if(d.risky&&!ask4("Possible BBS control codes detected. Open a static view? Commands are never executed. Export can lose commands."))return;
    }
    stash4();
    if(fresh){
        if(!d.image->original){
            d.opts=havePhoto?photo:Options{};d.output=havePhoto?photoOut:Delivery{};
            if(!havePhoto&&current4<0)d.opts.rich=opt.rich;
            if(current4>=0&&pages[current4].image->original&&!havePhoto){d.opts={};d.output={};}
            d.opts.layers.reset();d.opts.visible=true;d.opts.crop={};if(d.opts.fit==Manual)d.opts.fit=Contain;
            d.cropMode=true;d.before=d.opts;
#ifdef _WIN32
            d.mode=0;
#endif
        }
        d.clean();
    }
    d.recovery=recoveryRoot/("tab-"+to_string(pid4())+"-"+to_string(++serial4)+".axp");
    pages.push_back(move(d));activate4(int(pages.size())-1);
}
void select4(int i){
    if(i==current4||i<0||i>=int(pages.size()))return;
    stash4();activate4(i);
}
void dropRecovery4(Page4& d){
    if(d.recovery.empty()||recoveryRoot.empty())return;
    error_code ec;fs::remove(d.recovery,ec);
}
bool discard4(int index){
    auto& d=pages[index];
    return !d.changed()||ask4("Discard unsaved changes to "+d.name()+"?\nChoose No to return and save.");
}
void close4(int index){
    if(index<0)return;
    capture4();if(!discard4(index))return;
    dropRecovery4(pages[index]);stash4();pages.erase(pages.begin()+index);
    activate4(min(current4-(index<current4?1:0),int(pages.size())-1));
}
bool exit4(){
    capture4();
    for(int i=0;i<int(pages.size());i++)if(!discard4(i))return false;
    for(auto& d:pages)dropRecovery4(d);
    return true;
}
Page4 snapshot4(int i){
    auto d=pages[i];
    if(i==current4&&!d.image)d.image=Source(&image4(),[](const Image*){});
    return d;
}
void recoverNow4(){
    if(!recover4||recoveryRoot.empty())return;
    capture4();
    try{
        for(int i=0;i<int(pages.size());i++){
            auto& d=pages[i];if(!d.changed()){dropRecovery4(d);continue;}
            fs::create_directories(recoveryRoot);
            auto copy=snapshot4(i);copy.linked=false;
            store4(d.recovery,projectBytes(move(copy)),true);
        }
    }catch(exception& e){info4(string("Recovery save failed. ")+e.what());}
}
void reopen4(){
    if(recoveryRoot.empty())return;
    error_code ec;
    for(auto& entry:fs::directory_iterator(recoveryRoot,ec)){
        auto name=entry.path().filename().string();
        int pid=0,seq=0;
        char dash=0;istringstream fields4(name.size()>4?name.substr(4):string{});
        if(!(fields4>>pid>>dash>>seq)||pid<1||name!="tab-"+to_string(pid)+"-"+to_string(seq)+".axp"||live4(pid))continue;
        try{
            auto d=fromProject(read4(entry.path()),[](fs::path&,int,bool,int)->Source{throw runtime_error("Recovery must be embedded.");});
            if(ask4("Recover unsaved work on "+d.name()+"?")){
                d.saved.clear();add4(move(d),false);
                store4(pages[current4].recovery,read4(entry.path()),false);
            }else if(!ask4("Delete this recovery copy? Choose No to keep it for later."))continue;
            fs::remove(entry.path(),ec);
        }catch(exception& e){info4(e.what());}
    }
}

void openProject4(const fs::path& path){
    auto d=fromProject(read4(path),[&](fs::path& link,int cols,bool ice,int index){
        if(!link.is_absolute()||link.u8string().rfind("//",0)==0||link.u8string().rfind("\\\\",0)==0||!fs::is_regular_file(link)){
            auto next=pick4("Locate Missing File","",false);
            if(next.empty())throw runtime_error("Linked project left unopened.");
            link=next;
        }
        return decode4(link,cols,ice,index);
    });
    d.project=path;add4(move(d),false);
}
void preset4(bool save){
    auto path=pick4(save?"Save conversion preset":"Open conversion preset","axpreset",save);
    if(path.empty())return;
    if(ext4(path)!=".axpreset")throw runtime_error("Use .axpreset for a preset.");
    if(save){
        if(fs::exists(path)&&read4(path,65536).substr(0,9)!="AXPRESET3")
            throw runtime_error("Choose a new preset filename. Earlier versions cannot read the v1.0 copy.");
        store4(path,presetBytes(opt),fs::exists(path));info4("Preset saved.");}
    else{
        auto next=fromPreset(read4(path,65536),opt);geometry(image4(),next);
        history4();opt=next;
        if(opt.ice)output.format=IceANSI;
        else if(output.format==IceANSI||output.format==RawBIN)output.format=CurrentANSI;
        flatten();refresh4();
    }
}
void save4(int action){
    capture4();auto& d=pages[current4];auto snapshot=snapshot4(current4);
    bool project=action==Project4||action==Link4||!d.project.empty();
    bool enhanced=enhanced5(opt)||(image4().original&&image4().original->rich==True24&&opt.rich!=True24);
    bool layered=opt.layers&&!opt.layers->books.empty();
    if(action==Save4&&!project&&(layered||opt.variations||(opt.effects&&opt.effects->stack.size()>1))&&
        ask4("Save an editable project to retain layers, effects and variations? No saves only the visible artwork."))project=true;
    bool linked=action==Link4||(action==Save4&&d.linked);
    bool inplace=action==Save4&&(project||image4().original)&&d.hasSaveTarget(project);
    if(linked&&(d.path.empty()||!d.path.is_absolute()||!fs::is_regular_file(d.path)))
        throw runtime_error("A linked project needs its original source on disk. Save an embedded project instead.");
    auto target=project?d.project:d.path;
    fs::path initial;
    if(project&&(d.legacy||d.previous5||d.previous52)){
        if(!ask4("Save a separate v1.0 project? Earlier versions cannot open the upgraded copy. Your original stays unchanged."))return;
        inplace=false;initial=d.project.parent_path()/(d.project.stem().u8string()+"-v1.0.axp");
    }else if(project)initial=pref5.suggest(d.path,false,".axp");
    else if(enhanced||!d.enhancedCopy.empty()){
        target=d.enhancedCopy;inplace=action==Save4&&!target.empty();
        initial=pref5.suggest(d.path,opt.rich,".ans");
    }
    if(target.parent_path()==root5()/"examples")inplace=false;
    auto path=inplace?target:pick4(project?"Save project":"Save artwork as (.ans, .clr, .ice, .bin, .asc or .axp)",project?"axp":"ans",true,initial);
    if(path.empty())return;
    auto ext=ext4(path);
    auto same=[&](const fs::path& f){return !f.empty()&&fs::exists(f)&&fs::exists(path)&&fs::equivalent(f,path);};
    if(!inplace&&same(d.path)&&enhanced&&!project&&image4().original){
        if(!ask4("Replace the original screen? Save As with a new filename to keep it separate."))return;
    }else if(!inplace&&(same(d.path)||same(d.project)))
        throw runtime_error("Choose a new filename for Save As.");
    if(ext==".axp"){
        snapshot.linked=linked;
        auto bytes=projectBytes(move(snapshot));
        writeWithBackup(path,bytes,store4);d.legacy=d.previous5=d.previous52=false;d.project=path;d.linked=linked;
    }else{
        if(project||!artworkPath(path))throw runtime_error("Choose .axp for projects or a supported artwork extension.");
        auto prefs=output;prefs.mixed=pref5.mixed;
        prefs.format=ext==".bin"?RawBIN:ext==".asc"?PlainASCII:ext==".ice"||opt.ice?IceANSI:ext==".clr"?SpitfireCLR:CurrentANSI;
        if(inplace&&readArtwork(path).sauce)prefs.sauce=true;
        if(opt.layers&&(!opt.visible||!activeLayer(opt,geometry(image4(),opt))))
            throw runtime_error("Some touch-ups are hidden. Restore their size and visibility or save an embedded project.");
        if(risk5(prefs.format))return;
        auto data=deliver(image4(),opt,prefs);
        writeWithBackup(path,data,store4);
        if(enhanced||!d.enhancedCopy.empty()){d.enhancedCopy=path;remember5(path);}
        else if(image4().original){
            d.path=path;
#ifdef _WIN32
            input=path;
#else
            file=path;
#endif
        }
    }
    if(ext==".axp"||!opt.layers||(!layered&&opt.layers->grids.size()==1)){
        d.clean();dropRecovery4(d);
    }
    caption4();paint4();info4("Saved "+path.filename().u8string()+(d.changed()?"  |  Save an .axp to retain layers and other crops.":""));
}
void switch4(bool on){
    if(current4<0)return;
#ifdef _WIN32
    if(on&&tool==CropTool)endCrop(true);
    active=0;scroll=0;side=!on||!keys51.hidden;
#else
    if(on&&cropping)applyCrop(true);
    gtk_widget_show(sidebar);gtk_widget_grab_focus(canvas);
#endif
    editing4=on;if(on)mode=Ansi;
    brush.stop();refresh4();
}
void extra4(int c){
    try{
        if(c==New51){new51();return;}
        if(c==Reset51){reset51();return;}
        if(c==Profile51){keyboard51Dialog();return;}
        if(c==Examples5){example5();return;}
        if(c==Guide52){wiki5("controls");return;}
        if(c==Wiki5){wiki5("index");return;}
        if(c==AutoEdit5){pref5.autoEdit=!pref5.autoEdit;saveSettings5();info4(pref5.autoEdit?"Artwork opens in Edit.":"Artwork opens in Convert.");return;}
        if(c==Batch4){batch4();return;}
        if(c==Recovery4){recover4=!recover4;info4(recover4?"Recovery enabled every five minutes.":"Recovery paused for this session.");return;}
        if(current4<0){info4("Open a picture or artwork first.");return;}
        if(c==TerminalCommand){terminal52();return;}
        if(c==Properties5){
            auto& d=pages[current4];
            auto msg=d.name()+string("\n")+((d.legacy||d.previous5||d.previous52)?"Older project. Save creates a v1.0 copy.":"AXP6.00. Requires Studio v1.0 or later.")+
                "\n"+(opt.ice?"iCE backgrounds":formatName(opt.rich))+(enhanced5(opt)?" with enhancement":"")+
                (d.risky?"\nCheck command codes before export.":"")+(d.enhancedCopy.empty()?"":"\nSaved copy  "+d.enhancedCopy.u8string());
#ifdef _WIN32
            MessageBoxW(w,wide(msg.c_str()).c_str(),L"Properties",MB_OK);
#else
            auto dialog=gtk_message_dialog_new(GTK_WINDOW(win),GTK_DIALOG_MODAL,GTK_MESSAGE_INFO,GTK_BUTTONS_OK,"%s",msg.c_str());
            gtk_dialog_run(GTK_DIALOG(dialog));gtk_widget_destroy(dialog);
#endif
            return;
        }
        if(c==Pause5){freeze5=!freeze5;blinkOff=false;refresh4();info4(freeze5?"Blink paused.":"Blink running.");return;}
        if(c==Enhance5||c==Replace5){tools5(c==Replace5?5:0);return;}
        if(c==Close4){close4(current4);return;}
        if(c==Convert4||c==Edit4){switch4(c==Edit4);return;}
        if(c==SavePreset4||c==LoadPreset4){preset4(c==SavePreset4);return;}
        if(c>=Save4&&c<=Link4){
#ifdef _WIN32
            if(tool==CropTool&&opt.crop.w){info4("Apply or cancel the crop before saving.");return;}
#else
            if(cropping&&crop.w){info4("Apply or cancel the crop before saving.");return;}
#endif
            save4(c);return;
        }
        if(!editing4)switch4(true);
        if(!frame4()){info4("Please wait for the preview, then try again.");return;}
        if(c==CanvasMenu51||c==Find51||c==PasteText51){runAction51(c==CanvasMenu51?60:c==Find51?66:67);return;}
        if(c==Copy4)editorAction4(50);
        if(c==Paste4)editorAction4(51);
        if(c==Erase4)editorAction4(52);
    }catch(exception& e){error4(e.what());}
}

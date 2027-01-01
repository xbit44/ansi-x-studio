struct Batch4Job {
    vector<fs::path> inputs;
    fs::path folder;
    vector<BatchItem> jobs;
    Options options;
    Delivery delivery;
    int colors=4;
    atomic<int> done{0},skipped{0},failed{0};
    atomic<bool> cancel{false},running{false};
    thread worker;
    string summary(){
        return to_string(done.load())+" saved    "+to_string(skipped.load())+" skipped    "+to_string(failed.load())+" failed"+
            (running?"    Working...":cancel?"    Stopped":"    Finished");
    }
    string preview(){
        jobs.clear();
        if(inputs.empty())return "Choose pictures to convert. Existing files will be skipped.";
        try{jobs=planBatch(inputs,folder,colors);}
        catch(...){return "Cannot check these filenames. Choose a different folder.";}
        string r="Destination   "+folder.u8string()+"\r\n";
        for(auto& item:jobs)r+=string(item.skip?"Skip   ":"Write   ")+item.input.filename().u8string()+"   ->   "+item.dest.filename().u8string()+"\r\n";
        return r;
    }
    void start(){
        if(jobs.empty()||running)return;
        if(worker.joinable())worker.join();
        cancel=false;running=true;done=0;skipped=0;failed=0;
        worker=thread([this]{
#ifdef _WIN32
            auto hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
#endif
            for(auto& job:jobs){
                if(cancel)break;
                try{
                    if(job.skip||fs::exists(job.dest)){++skipped;continue;}
                    auto im=decode4(job.input);
                    auto opts=options;
                    opts.rich=job.mode;
                    opts.ice=false;
                    auto bytes=deliver(*im,opts,delivery);
                    if(cancel)break;
                    store4(job.dest,bytes,false);++done;
                }catch(...){++failed;}
            }
#ifdef _WIN32
            if(SUCCEEDED(hr))CoUninitialize();
#endif
            running=false;
        });
    }
    ~Batch4Job(){cancel=true;if(worker.joinable())worker.join();}
};
#ifdef _WIN32
static INT_PTR CALLBACK batchProc4(HWND h,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_HELP)return dialogHelp52(h,Batch52);
    auto job=reinterpret_cast<Batch4Job*>(GetWindowLongPtrW(h,DWLP_USER));
    auto list=[&](int id,initializer_list<const wchar_t*> items,int pick){
        for(auto text:items)SendDlgItemMessageW(h,id,CB_ADDSTRING,0,(LPARAM)text);
        SendDlgItemMessageW(h,id,CB_SETCURSEL,pick,0);
    };
    if(msg==WM_INITDIALOG){
        SetWindowLongPtrW(h,DWLP_USER,lp);
        list(14,{L"ANSI-16",L"ANSI-256",L"16 + 256",L"24-Bit",L"Export All"},4);
        list(15,{L"80 x Auto",L"79 x Auto",L"80 x 24",L"80 x 25",L"80 x 50",L"132 x Auto",L"160 x Auto"},0);
        list(16,{L"Auto",L"Photograph",L"Logo",L"Cartoon",L"Pixel Art",L"Classic ANSI",L"High Detail",L"Small Screen"},0);
        SetDlgItemTextW(h,20,L"Choose pictures. Existing files will be skipped.");return TRUE;
    }
    if(!job)return FALSE;
    auto enable=[&](BOOL yes){for(int id:{10,11,14,15,16,IDOK})EnableWindow(GetDlgItem(h,id),yes);};
    if(msg==WM_TIMER){
        bool ended=!job->running;
        SetDlgItemTextW(h,21,wide(job->summary().c_str()).c_str());
        if(ended){KillTimer(h,1);enable(TRUE);SetDlgItemTextW(h,IDCANCEL,L"Close");}
        return TRUE;
    }
    if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(wp)==IDCANCEL)){
        if(job->running)job->cancel=true;else EndDialog(h,0);return TRUE;
    }
    if(msg!=WM_COMMAND||job->running)return FALSE;
    int id=LOWORD(wp);
    if(id==17){EndDialog(h,17);return TRUE;}
    if(id==10){
        vector<wchar_t> buffer(65536);OPENFILENAMEW dlg{};dlg.lStructSize=sizeof(dlg);dlg.hwndOwner=h;
        dlg.lpstrFile=buffer.data();dlg.nMaxFile=DWORD(buffer.size());
        dlg.lpstrFilter=L"Pictures\0*.jpg;*.jpeg;*.png;*.gif;*.webp;*.tif;*.tiff;*.bmp;*.tga;*.pcx\0";
        dlg.Flags=OFN_ALLOWMULTISELECT|OFN_EXPLORER|OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
        if(GetOpenFileNameW(&dlg)){
            auto first=buffer.data(),p=first+wcslen(first)+1;
            job->inputs.clear();
            if(!*p)job->inputs.push_back(first);
            else while(*p){job->inputs.push_back(fs::path(first)/p);p+=wcslen(p)+1;}
            if(job->folder.empty())job->folder=job->inputs[0].parent_path();
        }
    }
    if(id==11){
        IFileDialog* dlg=nullptr;
        if(SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dlg)))){
            dlg->SetOptions(FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM);
            IShellItem* folder=nullptr;
            if(SUCCEEDED(dlg->Show(h))&&SUCCEEDED(dlg->GetResult(&folder))){
                PWSTR p=nullptr;
                if(SUCCEEDED(folder->GetDisplayName(SIGDN_FILESYSPATH,&p))){job->folder=p;CoTaskMemFree(p);}
                folder->Release();
            }
            dlg->Release();
        }
    }
    if(id==IDOK){
        if(job->jobs.empty())return TRUE;
        job->start();enable(FALSE);SetDlgItemTextW(h,IDCANCEL,L"Cancel");SetTimer(h,1,120,nullptr);return TRUE;
    }
    if(id>=14&&id<=16&&HIWORD(wp)!=CBN_SELCHANGE)return FALSE;
    auto selected=[&](int n){return int(SendDlgItemMessageW(h,n,CB_GETCURSEL,0,0));};
    int size=clamp(selected(15),0,6);job->colors=selected(14);
    job->options.columns=widths[size];job->options.rows=rows[size];
    applyPreset(job->options,selected(16));
    SetDlgItemTextW(h,20,fs::u8path(job->preview()).c_str());return TRUE;
}
bool pictureBatch4(){Batch4Job job;job.delivery.mixed=pref5.mixed;return DialogBoxParamW(app,MAKEINTRESOURCE(104),w,batchProc4,(LPARAM)&job)==17;}
#else
bool pictureBatch4(){
    bool more=false;
    Batch4Job job;job.delivery.mixed=pref5.mixed;
    auto dialog=gtk_dialog_new_with_buttons("Batch conversion",GTK_WINDOW(win),GTK_DIALOG_MODAL,
        "Close",GTK_RESPONSE_CANCEL,"Convert",GTK_RESPONSE_OK,nullptr);
    dialogHelp52(dialog,"batch");
    cls(dialog,"ax");gtk_window_set_default_size(GTK_WINDOW(dialog),680,420);
    W holder=gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    W row4=pack(holder,box());
    gtk_dialog_add_button(GTK_DIALOG(dialog),"ANSI Enhancement",17);
    gtk_dialog_add_button(GTK_DIALOG(dialog),"Pictures...",10);gtk_dialog_add_button(GTK_DIALOG(dialog),"Destination...",11);
    auto menu=[&](initializer_list<const char*> titles,int value){
        auto c=pack(row4,gtk_combo_box_text_new(),true);
        for(auto t:titles)gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(c),t);
        gtk_combo_box_set_active(GTK_COMBO_BOX(c),value);return c;
    };
    auto colors=menu({"ANSI-16","ANSI-256","16 + 256","24-Bit","Export All"},4);
    auto size4=menu({"80 x Auto","79 x Auto","80 x 24","80 x 25","80 x 50","132 x Auto","160 x Auto"},0);
    auto preset=menu({"Auto","Photograph","Logo","Cartoon","Pixel Art","Classic ANSI","High Detail","Small Screen"},0);
    auto sc=pack(holder,gtk_scrolled_window_new(nullptr,nullptr),true);
    auto list=gtk_label_new("");gtk_label_set_xalign(GTK_LABEL(list),0);gtk_label_set_yalign(GTK_LABEL(list),0);
    gtk_container_add(GTK_CONTAINER(sc),list);auto counts=pack(holder,gtk_label_new("Existing files will be skipped."));
    function<void()> update=[&]{
        int i=gtk_combo_box_get_active(GTK_COMBO_BOX(size4));
        job.options.columns=widths[i];job.options.rows=heights[i];job.colors=gtk_combo_box_get_active(GTK_COMBO_BOX(colors));
        applyPreset(job.options,gtk_combo_box_get_active(GTK_COMBO_BOX(preset)));
        gtk_label_set_text(GTK_LABEL(list),job.preview().c_str());
    };
    for(auto c:{colors,size4,preset})connectSignal(c,"changed",G_CALLBACK(+[](W,function<void()>* fn){(*fn)();}),&update);
    gtk_widget_show_all(dialog);update();
    for(;;){
        int r=gtk_dialog_run(GTK_DIALOG(dialog));
        if(r==17){more=true;break;}
        if(r==10||r==11){
            auto chooser=gtk_file_chooser_dialog_new(r==10?"Select pictures":"Destination",GTK_WINDOW(dialog),
                r==10?GTK_FILE_CHOOSER_ACTION_OPEN:GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,"Cancel",GTK_RESPONSE_CANCEL,"Choose",GTK_RESPONSE_ACCEPT,nullptr);
            auto fc=GTK_FILE_CHOOSER(chooser);
            gtk_file_chooser_set_select_multiple(fc,r==10);
            if(gtk_dialog_run(GTK_DIALOG(chooser))==GTK_RESPONSE_ACCEPT){
                auto names=gtk_file_chooser_get_filenames(fc);
                if(r==10)job.inputs.clear();
                for(auto it=names;it;it=it->next){
                    fs::path f(static_cast<char*>(it->data));
                    if(r==11)job.folder=f;
                    else {job.inputs.push_back(f);if(job.folder.empty())job.folder=f.parent_path();}
                }
                g_slist_free_full(names,g_free);
            }
            gtk_widget_destroy(chooser);update();
        }else if(r==GTK_RESPONSE_OK&&!job.jobs.empty()){
            job.start();
            auto cancel=gtk_dialog_get_widget_for_response(GTK_DIALOG(dialog),GTK_RESPONSE_CANCEL);
            gtk_button_set_label(GTK_BUTTON(cancel),"Cancel");
            auto enable=[&](bool flag){
                gtk_widget_set_sensitive(row4,flag);
                for(int id:{10,11,17,int(GTK_RESPONSE_OK)})gtk_dialog_set_response_sensitive(GTK_DIALOG(dialog),id,flag);
            };
            enable(false);
            function<bool()> tick=[&]{
                gtk_label_set_text(GTK_LABEL(counts),job.summary().c_str());
                if(job.running)return true;
                gtk_dialog_response(GTK_DIALOG(dialog),20);return false;
            };
            auto timer=g_timeout_add(100,[](gpointer p)->gboolean{return (*static_cast<function<bool()>*>(p))();},&tick);
            if(gtk_dialog_run(GTK_DIALOG(dialog))!=20){g_source_remove(timer);job.cancel=true;}
            if(job.worker.joinable())job.worker.join();
            gtk_label_set_text(GTK_LABEL(counts),job.summary().c_str());
            enable(true);gtk_button_set_label(GTK_BUTTON(cancel),"Close");update();
        }else if(r!=GTK_RESPONSE_OK)break;
    }
    gtk_widget_destroy(dialog);return more;
}
#endif

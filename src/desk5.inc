#include "batchdesk.inc"
bool enhanceBatch5(){
    Desk5 t;t.names=pref5;t.plan();
    t.pick=[&](int id){
        if(id==99){wiki5("batch");return;}
        if(id==11||id==13){
            if(id==11&&t.report.empty()){t.note="Run a batch before saving a report.";return;}
            auto path=pick4(id==11?"Save new report":"Save new enhancement preset",id==11?"txt":"axpreset",true);
            if(!path.empty()){
                Options o;o.effects=make_shared<Effects>(t.fx);
                store4(path,id==11?t.report:presetBytes(o),false);t.note="Saved "+path.filename().u8string();
            }
            return;
        }
        if(id==12){
            auto f=pick4("Choose enhancement preset","axpreset",false);
            if(f.empty())return;
            auto o=fromPreset(read4(f,65536),Options{});
            if(!o.effects)throw runtime_error("Choose an enhancement preset.");
            t.fx=*o.effects;t.fx.text=true;t.fx.blink=false;t.look=-1;return;
        }
        vector<fs::path> paths;
#ifdef _WIN32
        if(id==2){
            vector<wchar_t> buffer(65536);OPENFILENAMEW dlg{};dlg.lStructSize=sizeof(dlg);dlg.hwndOwner=GetActiveWindow();
            dlg.lpstrFile=buffer.data();dlg.nMaxFile=DWORD(buffer.size());
            dlg.lpstrFilter=L"Static screens\0*.ans;*.clr;*.asc;*.ice;*.bin\0";
            dlg.Flags=OFN_ALLOWMULTISELECT|OFN_EXPLORER|OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
            if(GetOpenFileNameW(&dlg)){
                auto first=buffer.data(),p=first+wcslen(first)+1;
                if(!*p)paths.push_back(first);
                else while(*p){paths.push_back(fs::path(first)/p);p+=wcslen(p)+1;}
            }
        }else{
            IFileDialog* dlg=nullptr;
            if(SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dlg)))){
                dlg->SetOptions(FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM);IShellItem* dir=nullptr;
                if(SUCCEEDED(dlg->Show(GetActiveWindow()))&&SUCCEEDED(dlg->GetResult(&dir))){
                    PWSTR p=nullptr;if(SUCCEEDED(dir->GetDisplayName(SIGDN_FILESYSPATH,&p))){paths.emplace_back(p);CoTaskMemFree(p);}
                    dir->Release();
                }
                dlg->Release();
            }
        }
#else
        auto dlg=gtk_file_chooser_dialog_new(id==2?"Select screens":id==3?"Source folder":"Destination",GTK_WINDOW(win),
            id==2?GTK_FILE_CHOOSER_ACTION_OPEN:GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,"Cancel",GTK_RESPONSE_CANCEL,"Choose",GTK_RESPONSE_ACCEPT,nullptr);
        auto fc=GTK_FILE_CHOOSER(dlg);gtk_file_chooser_set_select_multiple(fc,id==2);
        if(gtk_dialog_run(GTK_DIALOG(dlg))==GTK_RESPONSE_ACCEPT){
            auto list=gtk_file_chooser_get_filenames(fc);for(auto e=list;e;e=e->next)paths.emplace_back((char*)e->data);
            g_slist_free_full(list,g_free);
        }
        gtk_widget_destroy(dlg);
#endif
        if(paths.empty())return;
        if(id==4){t.folder=paths[0];return;}
        t.directory.clear();t.files.clear();
        if(id==2){t.folder=paths[0].parent_path()/"Enhanced";t.files=move(paths);}
        else{t.directory=paths[0];t.folder=t.directory/"Enhanced";t.gather();}
    };
    run5(t);return t.pictures;
}
void batch4(){while(pictureBatch4()&&enhanceBatch5()){}}

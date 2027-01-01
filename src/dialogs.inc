INT_PTR CALLBACK readDialog(HWND dlg,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_HELP)return dialogHelp52(dlg,Artwork52);
    if(msg==WM_INITDIALOG){
        auto& a=*reinterpret_cast<Artwork*>(lp);
        SetDlgItemInt(dlg,11,a.width,FALSE);
        SetWindowLongPtrW(dlg,DWLP_USER,lp);
        for(auto label:attributeNames)SendDlgItemMessageW(dlg,13,CB_ADDSTRING,0,(LPARAM)wide(label).c_str());
        SendDlgItemMessageW(dlg,13,CB_SETCURSEL,Detect,0);
        SetDlgItemTextW(dlg,12,a.sauce?L"SAUCE detected. Check the column count before opening.":L"No SAUCE width found. Studio suggests 80 columns. Change this for narrower or wider artwork.");
        return TRUE;
    }
    if(msg==WM_COMMAND){
        if(LOWORD(wp)==IDCANCEL){EndDialog(dlg,0);return TRUE;}
        if(LOWORD(wp)==IDOK){
            BOOL ok;auto width=GetDlgItemInt(dlg,11,&ok,FALSE);
            if(ok&&width&&width<=320){
                auto a=reinterpret_cast<Artwork*>(GetWindowLongPtrW(dlg,DWLP_USER));
                a->attributes=int(SendDlgItemMessageW(dlg,13,CB_GETCURSEL,0,0));
                EndDialog(dlg,width);
            }
            else MessageBoxW(dlg,L"Enter 1 to 320 columns.",title,MB_OK);
            return TRUE;
        }
    }
    return FALSE;
}
INT_PTR CALLBACK outputDialog(HWND dlg,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_HELP)return dialogHelp52(dlg,Export52);
    if(msg==WM_INITDIALOG)SetWindowLongPtrW(dlg,DWLP_USER,lp);
    if(msg!=WM_INITDIALOG&&msg!=WM_COMMAND)return FALSE;
    auto& settings=*reinterpret_cast<ExportSettings52*>(GetWindowLongPtrW(dlg,DWLP_USER));
    auto& d=settings.output;
    auto select=[&](int id,int n){SendDlgItemMessageW(dlg,id,CB_SETCURSEL,n,0);};
    auto index=[&](int id){return int(SendDlgItemMessageW(dlg,id,CB_GETCURSEL,0,0));};
    auto checks=[&]{
        CheckDlgButton(dlg,23,d.optimize);CheckDlgButton(dlg,24,d.clear);
        CheckDlgButton(dlg,25,d.home);CheckDlgButton(dlg,26,d.sauce);
    };
    if(msg==WM_INITDIALOG){
        for(auto s:outputTitles)SendDlgItemMessageW(dlg,21,CB_ADDSTRING,0,(LPARAM)wide(s).c_str());
        for(auto s:profileTitles)SendDlgItemMessageW(dlg,22,CB_ADDSTRING,0,(LPARAM)wide(s).c_str());
        for(auto s:pictureNames52)SendDlgItemMessageW(dlg,32,CB_ADDSTRING,0,(LPARAM)wide(s).c_str());
        select(32,settings.picture.mode);
        SendDlgItemMessageW(dlg,33,EM_SETLIMITTEXT,80,0);
        SetDlgItemTextW(dlg,33,wide(settings.picture.custom.c_str()).c_str());
        EnableWindow(GetDlgItem(dlg,33),index(32)==2);
        select(21,d.format);select(22,d.profile);checks();
        CheckDlgButton(dlg,34,settings.mixed);
        auto tip=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP,
            CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,dlg,nullptr,GetModuleHandleW(nullptr),nullptr);
        if(tip){
            static const wstring help=wide(mixedHint);
            TOOLINFOW tool{};tool.cbSize=sizeof(tool);tool.uFlags=TTF_IDISHWND|TTF_SUBCLASS;
            tool.hwnd=dlg;tool.uId=(UINT_PTR)GetDlgItem(dlg,34);tool.lpszText=const_cast<wchar_t*>(help.c_str());
            SendMessageW(tip,TTM_SETMAXTIPWIDTH,0,370);
            SendMessageW(tip,TTM_ADDTOOLW,0,(LPARAM)&tool);
        }
        int i=27;
        for(auto s:{d.title,d.author,d.group,d.suffix}){
            SendDlgItemMessageW(dlg,i,EM_SETLIMITTEXT,i==27?35:i==30?32:20,0);
            SetDlgItemTextW(dlg,i++,wide(s.c_str()).c_str());
        }
        return TRUE;
    }
    int id=LOWORD(wp);
    if(id==32&&HIWORD(wp)==CBN_SELCHANGE){EnableWindow(GetDlgItem(dlg,33),index(32)==2);return TRUE;}
    if(id==22&&HIWORD(wp)==CBN_SELCHANGE){d.preset(index(22));checks();return TRUE;}
    if(id>=23&&id<=26&&HIWORD(wp)==BN_CLICKED){select(22,2);return TRUE;}
    if(id==IDCANCEL){EndDialog(dlg,0);return TRUE;}
    if(id!=IDOK)return FALSE;
    try{
        auto fieldText=[&](int n){
            wchar_t buffer[64]{};GetDlgItemTextW(dlg,n,buffer,64);
            string value;
            for(auto c:buffer){
                if(!c)break;
                if(c>126||c<32)throw runtime_error("Use plain ASCII for SAUCE and the filename suffix.");
                value+=char(c);
            }
            return value;
        };
        d.format=index(21);d.profile=index(22);
        d.optimize=IsDlgButtonChecked(dlg,23)!=0;d.clear=IsDlgButtonChecked(dlg,24)!=0;
        d.home=IsDlgButtonChecked(dlg,25)!=0;d.sauce=IsDlgButtonChecked(dlg,26)!=0;
        d.title=fieldText(27);d.author=fieldText(28);d.group=fieldText(29);
        d.suffix=fieldText(30);
        settings.mixed=IsDlgButtonChecked(dlg,34)==BST_CHECKED;
        d.validate();
        wchar_t name[81]{};GetDlgItemTextW(dlg,33,name,81);
        settings.picture.set(index(32),fs::path(name).u8string());
        EndDialog(dlg,1);
    }catch(exception& e){MessageBoxW(dlg,wide(e.what()).c_str(),title,MB_OK);}
    return TRUE;
}

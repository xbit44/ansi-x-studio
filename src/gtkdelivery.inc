    void configure(){
        W dlg=gtk_dialog_new_with_buttons("Export settings",GTK_WINDOW(win),GTK_DIALOG_MODAL,
                    "Cancel",GTK_RESPONSE_CANCEL,"Apply",GTK_RESPONSE_ACCEPT,nullptr);
        auto area=gtk_dialog_get_content_area(GTK_DIALOG(dlg));
        gtk_container_set_border_width(GTK_CONTAINER(area),16);
        auto layout=pack(area,gtk_grid_new());
        auto g=GTK_GRID(layout);
        gtk_grid_set_row_spacing(g,8);gtk_grid_set_column_spacing(g,14);
        int row=0;
        auto add=[&](const char* name,W value){
            if(name){
                W text=gtk_label_new(name);gtk_widget_set_halign(text,GTK_ALIGN_START);
                gtk_grid_attach(g,text,0,row,1,1);
            }
            gtk_grid_attach(g,value,name?1:0,row++,name?1:2,1);
            return value;
        };
        auto list=[&](const char* label,auto& items,int choice){
            W w=add(label,gtk_combo_box_text_new());
            for(auto s:items)gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(w),s);
            gtk_combo_box_set_active(GTK_COMBO_BOX(w),choice);return w;
        };
        auto field=[&](const char* label,const string& value,int limit){
            W w=add(label,gtk_entry_new());gtk_entry_set_max_length(GTK_ENTRY(w),limit);
            gtk_entry_set_text(GTK_ENTRY(w),value.c_str());return w;
        };
        auto check=[&](const char* name,bool value){
            W w=add(nullptr,gtk_check_button_new_with_label(name));
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(w),value);return w;
        };
        W type=list("Output",outputTitles,output.format);
        W profile=list("Profile",profileTitles,output.profile);
        W flags[]={check("Optimize ANSI colors",output.optimize),check("Clear screen",output.clear),
                   check("Move cursor home",output.home),check("Add SAUCE (except PNG)",output.sauce)};
        connectSignal(profile,"changed",G_CALLBACK(+[](W w,W* flags){
            int n=gtk_combo_box_get_active(GTK_COMBO_BOX(w));
            if(n==2)return;
            for(int i=0;i<4;i++)gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(flags[i]),!i||(i==3&&n==1));
        }),flags);
        for(auto flag:flags)connectSignal(flag,"toggled",G_CALLBACK(+[](W w,W p){
            if(gtk_widget_has_focus(w))gtk_combo_box_set_active(GTK_COMBO_BOX(p),2);
        }),profile);
        W name=field("Title",output.title,35),author=field("Author",output.author,20),group=field("Group",output.group,20);
        add(nullptr,gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
        add(nullptr,gtk_label_new("Export Both always writes ANSI-16 and ANSI-256."));
        W suffix=field("256 suffix",output.suffix,32);
        W prompt=check("Choose a separate path for the ANSI-256 file",output.ask);
        gtk_dialog_set_default_response(GTK_DIALOG(dlg),GTK_RESPONSE_ACCEPT);
        gtk_widget_show_all(dlg);
        while(gtk_dialog_run(GTK_DIALOG(dlg))==GTK_RESPONSE_ACCEPT){
            Delivery d;
            d.format=gtk_combo_box_get_active(GTK_COMBO_BOX(type));d.profile=gtk_combo_box_get_active(GTK_COMBO_BOX(profile));
            auto on=[](W w){return gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(w));};
            d.optimize=on(flags[0]);d.clear=on(flags[1]);d.home=on(flags[2]);d.sauce=on(flags[3]);d.ask=on(prompt);
            if(!d.optimize||d.clear||d.home||d.sauce!=(d.profile==1))d.profile=2;
            d.title=gtk_entry_get_text(GTK_ENTRY(name));d.author=gtk_entry_get_text(GTK_ENTRY(author));
            d.group=gtk_entry_get_text(GTK_ENTRY(group));d.suffix=gtk_entry_get_text(GTK_ENTRY(suffix));
            try{d.validate();}
            catch(exception& e){
                W err=gtk_message_dialog_new(GTK_WINDOW(dlg),GTK_DIALOG_MODAL,GTK_MESSAGE_ERROR,GTK_BUTTONS_CLOSE,"%s",e.what());
                gtk_dialog_run(GTK_DIALOG(err));gtk_widget_destroy(err);continue;
            }
            output=d;opt.ice=d.format==IceANSI||d.format==RawBIN;
            if(opt.ice)opt.rich=false;
            sync();render();break;
        }
        gtk_widget_destroy(dlg);
    }
    void openFile(const fs::path& path){
        try{
            if(!artworkPath(path)){load(readPicture(path.string()),path);return;}
            auto art=readArtwork(path);
            W dlg=gtk_dialog_new_with_buttons("Open static artwork",GTK_WINDOW(win),GTK_DIALOG_MODAL,
                        "Cancel",GTK_RESPONSE_CANCEL,"Open",GTK_RESPONSE_ACCEPT,nullptr);
            W area=gtk_dialog_get_content_area(GTK_DIALOG(dlg));
            gtk_container_set_border_width(GTK_CONTAINER(area),16);
            pack(area,gtk_label_new(art.sauce?"SAUCE detected. Check the column count.":"No SAUCE width found. Studio suggests 80 columns."));
            W row=pack(area,box(false));
            pack(row,gtk_label_new("Columns (1–320)"),true);
            W columns=pack(row,gtk_spin_button_new_with_range(1,320,1));
            gtk_spin_button_set_value(GTK_SPIN_BUTTON(columns),art.width);
            W attributes=pack(area,box(false));
            pack(attributes,gtk_label_new("Attributes"),true);
            W style=pack(attributes,gtk_combo_box_text_new());
            for(auto label:attributeNames)gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(style),label);
            gtk_combo_box_set_active(GTK_COMBO_BOX(style),Detect);
            gtk_dialog_set_default_response(GTK_DIALOG(dlg),GTK_RESPONSE_ACCEPT);
            gtk_entry_set_activates_default(GTK_ENTRY(columns),TRUE);
            gtk_widget_show_all(dlg);gtk_widget_grab_focus(columns);
            int width=gtk_dialog_run(GTK_DIALOG(dlg))==GTK_RESPONSE_ACCEPT?gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(columns)):0;
            art.attributes=gtk_combo_box_get_active(GTK_COMBO_BOX(style));
            gtk_widget_destroy(dlg);
            if(!width)return;
            auto im=importGrid(art,width);
            useGrid(opt,im);
            output.format=opt.ice&&!opt.rich?IceANSI:CurrentANSI;
            output.title=art.title;output.author=art.author;output.group=art.group;
            load(std::move(im),path);
        }catch(exception& e){message(e.what());}
    }
    void choose(bool save,bool both=false){
        if(save&&(!src.w||(cropping&&crop.w)||!frame.w||pending)){message("Open artwork and finish the crop before exporting.");return;}
        auto d=output;
        if(both)d.format=CurrentANSI;
        auto pick=[&](string suggested,fs::path folder,bool second)->fs::path{
            W dialog=gtk_file_chooser_dialog_new(second?"Export ANSI-256":save?"Export artwork":"Open image",GTK_WINDOW(win),
                save?GTK_FILE_CHOOSER_ACTION_SAVE:GTK_FILE_CHOOSER_ACTION_OPEN,
                "Cancel",GTK_RESPONSE_CANCEL,save?"Save":"Open",GTK_RESPONSE_ACCEPT,nullptr);
            auto chooser=GTK_FILE_CHOOSER(dialog);
            gtk_window_set_modal(GTK_WINDOW(dialog),TRUE);
            gtk_dialog_set_default_response(GTK_DIALOG(dialog),GTK_RESPONSE_ACCEPT);
            if(!save){
                auto images=gtk_file_filter_new();gtk_file_filter_set_name(images,"Images and static artwork");
                gtk_file_filter_add_pixbuf_formats(images);
                for(auto pattern:{"*.[Aa][Nn][Ss]","*.[Cc][Ll][Rr]","*.[Aa][Ss][Cc]","*.[Bb][Ii][Nn]","*.[Ii][Cc][Ee]"})gtk_file_filter_add_pattern(images,pattern);
                gtk_file_chooser_add_filter(chooser,images);
                auto all=gtk_file_filter_new();gtk_file_filter_set_name(all,"All files");
                gtk_file_filter_add_pattern(all,"*");gtk_file_chooser_add_filter(chooser,all);
            }
            if(!folder.empty())gtk_file_chooser_set_current_folder(chooser,folder.c_str());
            if(save)gtk_file_chooser_set_current_name(chooser,suggested.c_str());
            char* name=gtk_dialog_run(GTK_DIALOG(dialog))==GTK_RESPONSE_ACCEPT?gtk_file_chooser_get_filename(chooser):nullptr;
            gtk_widget_destroy(dialog);
            if(!name)return {};
            fs::path path(name);g_free(name);
            if(save&&!path.has_extension())path+=extensions[d.format];
            return path;
        };
        try{
            string initial=d.format==CurrentANSI?defaultName(opt.rich,both):string("ansi-x")+extensions[d.format];
            auto path=pick(initial,file.parent_path(),false);
            if(path.empty())return;
            if(!save){openFile(path);return;}
            validateTarget(path,file,d.format);
            auto second=pairedPath(path,d);
            if(both){
                if(d.ask)second=pick(second.filename().string(),second.parent_path(),true);
                if(second.empty())return;
                validateTarget(second,file,CurrentANSI,path);
            }
            bool a=fs::exists(path),b=both&&fs::exists(second);
            if(a||b){
                auto msg=gtk_message_dialog_new(GTK_WINDOW(win),GTK_DIALOG_MODAL,GTK_MESSAGE_QUESTION,GTK_BUTTONS_YES_NO,
                    "Replace existing output?\n%s", (path.string()+(both?"\n"+second.string():"")).c_str());
                gtk_dialog_set_default_response(GTK_DIALOG(msg),GTK_RESPONSE_NO);
                auto answer=gtk_dialog_run(GTK_DIALOG(msg));gtk_widget_destroy(msg);
                if(answer!=GTK_RESPONSE_YES)return;
            }
            auto o=opt;if(both)o.rich=false;
            auto first=deliver(src,o,d);string extra;
            if(both){o.rich=true;extra=deliver(src,o,d);}
            storeFile(path,first,a);
            if(both){
                try{storeFile(second,extra,b);}
                catch(...){throw runtime_error("ANSI-16 saved. Could not save ANSI-256. Check the destination.");}
            }
            message("Saved "+path.string()+(both?" and "+second.filename().string():""));
        }catch(exception& e){message(e.what());}
    }

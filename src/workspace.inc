    // GTK desktop widgets stay outside our editor theme, including the file chooser.
    void theme(){
        cls(win,"ax");
        auto css=gtk_css_provider_new();
        gtk_css_provider_load_from_data(css,R"css(
        .ax,.ax .strip,.ax menubar,.axmenu {background:#191c21;color:#f2f6fa;}
        .ax *,.axmenu * {font-family:Sans;font-size:13px;text-shadow:none;box-shadow:none;}
        .ax label,.axmenu label {color:#e9eff7;}
        .ax menubar menuitem,.axmenu menuitem {padding:6px 11px;}
        .ax menubar menuitem:hover,.axmenu menuitem:hover {background:#185563;}
        .ax menubar label,.ax .heading,.ax .bar label,.ax .actions label {font-weight:bold;}
        .ax .panel,.ax .bar,.ax .actions {background:#202328;}
        .ax .bar {padding:9px 10px;border-bottom:1px solid #383e46;}
        .ax .heading {background:#272b31;padding:7px 14px;color:white;}
        .ax .badge {padding-right:14px;font-size:11px;color:#adbed4;font-weight:bold;}
        .ax button,.ax entry,.ax spinbutton {background:#202328;color:white;border:1px solid #495361;border-radius:0;
            min-height:30px;min-width:0;padding:0 8px;transition:none;}
        .ax .icon {padding:0;min-width:34px;border-color:transparent;background:transparent;}
        .ax .strip .icon {min-width:42px;min-height:38px;}
        .ax .panel button,.ax entry,.ax spinbutton {background:#111419;padding:0 5px;}
        .ax entry {min-height:24px;font-family:monospace;}
        .ax button:hover,.ax .icon:hover {background:#303e48;}
        .ax button:focus,.ax entry:focus {border-color:#39e3ee;}
        .ax .panel button.selected,.ax .panel button.selected:hover,.ax .selected,.ax .selected:hover,.ax .primary,.ax .primary:hover {background:#38e0ed;border-color:#38e0ed;}
        .ax .selected label,.ax .primary label {color:#061217;font-weight:bold;}
        .ax .strip .selected {background:#143e48;border-color:transparent;border-left:3px solid #38e0ed;}
        .ax button:disabled {opacity:.46;}
        .ax .panel scale {padding:7px 5px;}
        .ax scale trough,.ax scale highlight {background:#555f69;min-height:3px;border:none;}
        .ax scale slider {background:#f0f4f6;min-width:7px;min-height:15px;margin:-6px -3px;
            border:none;border-radius:0;box-shadow:none;}
        .ax scale:focus slider,.ax .adjusting slider {background:#39e3ee;}
        .ax .adjusting label,.ax .adjusting entry {color:#39e3ee;}
        .ax .adjusting entry {border-color:#39e3ee;}
        .ax .status {padding:5px 12px;color:#c1ccd7;font-size:12px;}
        .ax .actions {padding:10px 14px;border-top:1px solid #383e46;}
        .ax .grip {background:#343a43;}
        .ax .grip:hover {background:#38e0ed;}
        .ax .indicator {color:#49d698;padding-left:12px;}
        )css",-1,nullptr);
        gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(win),GTK_STYLE_PROVIDER(css),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
        g_object_unref(css);
    }
    static gboolean iconDraw(W w,cairo_t* cr,Studio*){
        int id=index(w);
        if(id==About){
            static const Pix mark=studioIcon(36);
            drawStudioIcon(cr,mark.get(),gtk_widget_get_allocated_width(w)/2,gtk_widget_get_allocated_height(w)/2);
            return TRUE;
        }
        cairo_translate(cr,gtk_widget_get_allocated_width(w)*.5,gtk_widget_get_allocated_height(w)*.5);
        cairo_set_line_width(cr,1.25);cairo_set_line_join(cr,CAIRO_LINE_JOIN_ROUND);
        cairo_set_source_rgb(cr,.93,.97,1);
        auto line=[&](int x,int y,int a,int b){cairo_move_to(cr,x,y);cairo_line_to(cr,a,b);};
        if(id==Crop){
            line(-5,-10,-5,5);line(-5,5,10,5);line(-10,-5,5,-5);line(5,-5,5,10);line(-8,8,8,-8);
        }else if(id==Hand){
            cairo_move_to(cr,-5,6);cairo_line_to(cr,-10,-1);cairo_line_to(cr,-8,-3);cairo_line_to(cr,-4,0);
            for(int i=0;i<4;++i){int x=-4+3*i,y=i==0?-9:-6+i;
                cairo_line_to(cr,x,y);cairo_curve_to(cr,x,y-2,x+3,y-2,x+3,y);cairo_line_to(cr,x+3,0);}
            cairo_curve_to(cr,8,10,0,11,-5,6);
        }else if(id==Grid){
            cairo_rectangle(cr,-9,-6,18,12);line(-3,-6,-3,6);line(3,-6,3,6);line(-9,0,9,0);
        }else if(id==Full){
            line(-7,7,7,-7);line(-7,7,-7,2);line(-7,7,-2,7);line(7,-7,7,-2);line(7,-7,2,-7);
        }else if(id==Side){for(int y:{-4,0,4})line(-8,y,8,y);}
        else if(id==Minus){cairo_arc(cr,-3,-3,5.5,0,6.284);line(1,1,8,8);line(-6,-3,0,-3);}
        else if(id==Plus){line(-9,0,9,0);line(0,-9,0,9);}
        else if(id==Undo||id==Redo){
            if(id==Redo)cairo_scale(cr,-1,1);
            line(-6,-9,-6,-4);line(-6,-4,-1,-4);cairo_move_to(cr,-6,-4);
            cairo_curve_to(cr,1,-13,12,-6,4,2);cairo_line_to(cr,-3,9);
        }
        cairo_stroke(cr);return TRUE;
    }
    void icon(W parent,int id,const char* tip){
        auto w=button(parent,"",id);
        auto surface=gtk_drawing_area_new();tag(surface,id);gtk_widget_set_size_request(surface,id==About?36:28,id==About?36:26);
        gtk_button_set_image(GTK_BUTTON(w),surface);gtk_button_set_always_show_image(GTK_BUTTON(w),TRUE);
        cls(w,"icon");gtk_widget_set_tooltip_text(w,tip);
        connectSignal(surface,"draw",G_CALLBACK(iconDraw),this);
    }
    void menus(W root){
        auto header=pack(root,box()),bar=pack(header,gtk_menu_bar_new());
        auto menu=[&](const char* name,initializer_list<pair<int,const char*>> items){
            auto title=gtk_menu_item_new_with_mnemonic(name),list=gtk_menu_new();cls(list,"axmenu");
            gtk_menu_shell_append(GTK_MENU_SHELL(bar),title);gtk_menu_item_set_submenu(GTK_MENU_ITEM(title),list);
            for(auto [id,caption]:items){
                W item=(id==BlockyView||id==SmoothView)?nullptr:id==Smart?gtk_check_menu_item_new_with_label(caption):gtk_menu_item_new_with_label(caption);
                if(id==Smart){smartItem=item;gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(item),smart);}
                if(id==BlockyView||id==SmoothView){
                    item=gtk_radio_menu_item_new_with_label_from_widget(
                        id==BlockyView?nullptr:GTK_RADIO_MENU_ITEM(controls[BlockyView]),caption);
                    controls[id]=item;
                }
                tag(item,id);gtk_menu_shell_append(GTK_MENU_SHELL(list),item);
                connectSignal(item,"activate",G_CALLBACK(+[](W w,Studio* st){st->command(index(w));}),this);
            }
        };
        menu("_File",{{New51,"New ANSI Artwork...   Ctrl+N"},{Open,"Open image…      Ctrl+O"},{Examples5,"Open Example..."},{Properties5,"Properties"},{AutoEdit5,"Toggle opening artwork in Edit"},{Save4,"Save     Ctrl+S"},{SaveAs4,"Save As..."},{Project4,"Save embedded project..."},{Link4,"Save linked project..."},
                      {LoadPreset4,"Load preset..."},{SavePreset4,"Save preset..."},{Batch4,"Batch conversion..."},{Recovery4,"Toggle five-minute recovery"},{Close4,"Close tab   Ctrl+W"},{Paste,"Paste image        Ctrl+V"},{OutputMenu,"Export settings…  Ctrl+Shift+S"},{Export,"Export artwork…  Ctrl+E"},
                      {ExportAll,"Export All…      Ctrl+Shift+E"},{Quit,"Exit                      Ctrl+Q"}});
        menu("_Edit",{{CanvasMenu51,"Canvas..."},{Find51,"Find and replace text... Ctrl+F"},{PasteText51,"Paste text    Ctrl+Shift+V"},{Profile51,"Keyboard profiles..."},{Enhance5,"Enhance Colors..."},{Replace5,"Replace Colors...    Ctrl+H"},{Pause5,"Pause or resume blink"},{Edit4,"Edit cells"},{Copy4,"Copy cells   Ctrl+C"},{Paste4,"Paste cells   Ctrl+V"},{Erase4,"Erase selection   Delete"},{Undo,"Undo     Ctrl+Z"},{Redo,"Redo     Ctrl+Y"},{Crop,"Crop source     C"},{Reset,"Reset adjustments"},{Smart,"Smart Preview"}});
        menu("_View",{{TerminalCommand,"Terminal Preview    Ctrl+T"},{Reset51,"Reset Workspace"},{Original,"Original"},{Split,"Split"},{Ansi,"ANSI"},{PairView,"Side by side"},{ColorsView,"Compare Formats"},{FitView,"Fit to window    Ctrl+0"},{Actual,"Actual size       Ctrl+1"},
                      {Grid,"Character grid    Ctrl+G"},{Side,"Settings panel    Tab"},{Full,"Full screen    F11"},{BlockyView,"Blocky scaling"},{SmoothView,"Smooth scaling"}});
        menu("_Help",{{Wiki5,"ANSI-X Studio Wiki"},{Guide52,"Control guide"},{Help,"Keyboard shortcuts"},{CheckUpdates,"Check for Updates"},{About,"About ANSI-X Studio"}});
        auto action=[&](const char* label,int id){
            auto w=pack(header,gtk_button_new_with_label(label));tag(w,id);tip51(w,hintFor51(id));gtk_widget_set_focus_on_click(w,FALSE);
            connectSignal(w,"clicked",G_CALLBACK(+[](W b,Studio* st){st->command(index(b));}),this);return w;
        };
        convertButton=action("Convert",Convert4);action("Enhance",Enhance5);editButton=action("Edit",Edit4);action("Terminal Preview",TerminalCommand);action("New",New51);action("Save",Save4);action("Batch",Batch4);
        pack(header,gtk_label_new(""),true);cls(pack(header,gtk_label_new("v1.0")),"badge");
        auto bar2=pack(root,box(false,0));cls(bar2,"bar");
        button(bar2,"Open",Open);icon(bar2,Undo,"Undo (Ctrl+Z)");icon(bar2,Redo,"Redo (Ctrl+Y)");
        auto views=pack(bar2,box(false,0));margin(views,12);
        button(views,"Original",Original);button(views,"Split",Split);button(views,"ANSI",Ansi);
        icon(bar2,Minus,"Zoom out");cls(button(bar2,"Auto",Actual),"icon");icon(bar2,Plus,"Zoom in");
        margin(button(bar2,"Fit",FitView),10);
        button(bar2,"Side by side",PairView);button(bar2,"Compare Formats",ColorsView);
        pack(bar2,gtk_label_new(""),true);
        pack(bar2,gtk_label_new("Output Format  "));button(bar2,"ANSI-16",Small);button(bar2,"ANSI-256",Rich);button(bar2,"24-Bit",RGB24);
        cropBar=pack(root,box());cls(cropBar,"bar");
        cropInfo=pack(cropBar,gtk_label_new(""),true);
        cls(button(cropBar,"Apply crop",Apply),"primary");button(cropBar,"Cancel",Cancel);
    }
    void tools(W area){
        auto strip=strip51=pack(area,box(true,8));cls(strip,"strip");gtk_widget_set_margin_top(strip,10);
        icon(strip,Hand,"Pan (H)");icon(strip,Crop,"Crop source (C)");icon(strip,Grid,"Character grid (Ctrl+G)");
        icon(strip,Full,"Full screen (F11)");icon(strip,Side,"Settings panel (Tab)");
        pack(strip,gtk_label_new(""),true);icon(strip,About,"About ANSI-X Studio");
    }
    void resizeGrip(){
        auto grip=pack(sidebar,gtk_event_box_new());cls(grip,"grip");gtk_widget_set_size_request(grip,4,-1);
        gtk_widget_add_events(grip,GDK_BUTTON_PRESS_MASK|GDK_BUTTON_RELEASE_MASK|GDK_POINTER_MOTION_MASK);
        connectSignal(grip,"realize",G_CALLBACK(+[](W w,Studio*){cursor(w,"col-resize");}),this);
        connectSignal(grip,"button-press-event",G_CALLBACK(+[](W,GdkEventButton* e,Studio* s)->gboolean{
            s->startX=e->x_root;s->startWidth=s->panelWidth;s->resize=true;return TRUE;
        }),this);
        connectSignal(grip,"motion-notify-event",G_CALLBACK(+[](W,GdkEventMotion* e,Studio* s)->gboolean{
            if(!s->resize)return FALSE;
            s->panelWidth=clamp(int(s->startWidth+s->startX-e->x_root),280,430);
            gtk_widget_set_size_request(s->sidebar,s->panelWidth,-1);return TRUE;
        }),this);
        connectSignal(grip,"button-release-event",G_CALLBACK(+[](W,GdkEventButton*,Studio* s)->gboolean{s->resize=false;return TRUE;}),this);
    }

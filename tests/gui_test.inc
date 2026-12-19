static int testStudio(Studio& s,int argc,char** argv){
    auto check=[](bool ok,const char* what){if(!ok){cerr<<"Failed: "<<what<<"\n";exit(2);}};
    auto pump=[](){for(int i=0;i<12;i++){while(gtk_events_pending())gtk_main_iteration();g_usleep(4000);}};
    auto key=[](W w,guint code,guint state=0){
        GdkEventKey ev{};ev.type=GDK_KEY_PRESS;ev.keyval=code;ev.state=state;
        gboolean used=false;g_signal_emit_by_name(w,"key-press-event",&ev,&used);
    };
    pump();
    for(int i=2;i<argc;i++){
        auto path=fs::absolute(argv[i]);s.openFile(path);
        check(s.file==path&&s.frame.w==80&&s.frame.h>0,"load");
        check(s.cropping&&!s.crop.w&&gtk_widget_get_sensitive(s.controls[Export]),"crop ready for full export");
        gtk_menu_item_activate(GTK_MENU_ITEM(s.controls[SmoothView]));pump();
        check(s.smoothView,"smooth scaling");
        gtk_menu_item_activate(GTK_MENU_ITEM(s.controls[BlockyView]));pump();
        check(!s.smoothView,"blocky scaling");
        s.command(Hand);pump();
        check(!s.cropping,"hand exits");
        auto stem=path.stem().string();
        qualityChecks(s.src,"quality",stem);
        savePair(stem+".ans",s.src,s.opt,true);
        s.command(Split);pump();s.command(Ansi);
        cout<<"PASS "<<stem<<" "<<s.frame.w<<"x"<<s.frame.h<<endl;
    }
    auto ref=encode(s.frame);
    s.command(Advanced);pump();
    for(int i=0;i<sliderCount;i++){
        int low=adjustments[i].low,initial=adjustments[i].initial;
        W entry=s.fields[i],slider=s.sliders[i];
        auto type=[&](const char* t,guint k=GDK_KEY_Return){
            gtk_widget_grab_focus(entry);
            gtk_entry_set_text(GTK_ENTRY(entry),t);key(entry,k);
        };
        type("-3");check(s.value(i)==(low?-3:initial),"negative");
        type("+3",GDK_KEY_Escape);check(s.value(i)==(low?-3:initial),"escape");
        type("101");check(s.value(i)==(low?-3:initial),"bounds");
        type("+3");check(s.value(i)==3,"positive");
        key(slider,GDK_KEY_Left);check(s.value(i)==2,"left");
        key(slider,GDK_KEY_Right,GDK_SHIFT_MASK);check(s.value(i)==12,"shift-right");
        key(slider,GDK_KEY_Left,GDK_SHIFT_MASK);check(s.value(i)==2,"shift-left");
        GdkEventScroll sc{};sc.type=GDK_SCROLL;sc.direction=GDK_SCROLL_UP;
        gboolean handled=FALSE;g_signal_emit_by_name(slider,"scroll-event",&sc,&handled);
        check(handled&&s.value(i)==3,"wheel");
        type("+100");key(slider,GDK_KEY_Right);check(s.value(i)==100,"upper");
        type(low?"-100":"0");key(slider,GDK_KEY_Left);check(s.value(i)==low,"lower");
        pump();if(low)check(encode(s.frame)!=ref,"render changed");
        GdkEventButton ev{};ev.type=GDK_2BUTTON_PRESS;
        g_signal_emit_by_name(slider,"button-press-event",&ev,&handled);
        check(s.value(i)==initial,"double-click");s.command(Undo);check(s.value(i)==low,"undo");
        s.command(Redo);check(s.value(i)==initial,"redo");pump();
        check(encode(s.frame)==ref,"render reset");
    }
    auto select=[&](W w,int n){gtk_combo_box_set_active(GTK_COMBO_BOX(w),n);s.render();};
    for(int i=0;i<8;i++){select(s.look,i);check(s.opt.preset==i,"preset");}
    for(int i=0;i<7;i++){select(s.blocks,i);check(s.opt.style==i,"block style");}
    for(int i=0;i<5;i++){select(s.family,i);check(s.opt.custom==i,"custom");}
    for(int i=0;i<8;i++){select(s.pattern,i);check(s.opt.pattern==i,"dither");}
    for(int i=0;i<5;i++){select(s.typeface,i);check(s.frame.bitmap.h==s.frame.h*fontHeights[i],"font");}
    select(s.look,Auto);select(s.typeface,0);
    for(int c:{PairView,ColorsView}){
        s.command(c);pump();
        check(encode(s.frame)==ref&&s.frame.bitmap.w==1292,"comparison");
    }
    s.command(Ansi);s.command(Advanced);
    cout<<"PASS 11 sliders, 8 presets, 7 styles, 5 custom sets, 8 dither choices, 5 terminal grids and both comparisons"<<endl;
    s.setValue(0,-3);s.setValue(1,3);gtk_combo_box_set_active(GTK_COMBO_BOX(s.format),1);pump();
    check(s.frame.rich,"color");
    auto surface=cairo_image_surface_create(CAIRO_FORMAT_RGB24,gtk_widget_get_allocated_width(s.win),gtk_widget_get_allocated_height(s.win));
    auto cr=cairo_create(surface);gtk_widget_draw(s.win,cr);cairo_destroy(cr);
    check(cairo_surface_write_to_png(surface,"preview.png")==CAIRO_STATUS_SUCCESS,"PNG");cairo_surface_destroy(surface);
    s.command(Split);pump();
    auto splitX=s.left+s.frame.bitmap.w*s.scale/2;
    s.begin(splitX+12,350);s.motion(splitX-55,350);s.dragging=false;
    check(s.split<.5&&s.panx==0,"split grab area");
    s.command(Ansi);s.command(Crop);pump();
    auto manual=[&](){return gtk_combo_box_get_active(GTK_COMBO_BOX(s.framing))==Manual;};
    check(manual()&&s.cropping&&gtk_widget_get_visible(s.cropBar),"toolbar crop");
    auto drag=[&](int x,int y,int a,int b){
        s.begin(s.left+x*s.scale,s.top+y*s.scale);s.motion(s.left+a*s.scale,s.top+b*s.scale);
        s.dragging=false;s.render();pump();
    };
    drag(60,80,400,700);check(s.crop.w==340&&s.crop.h==620,"drag crop");
    drag(120,260,150,280);check(s.crop.x==90&&s.crop.y==100,"move crop");
    drag(430,720,470,730);check(s.crop.w==380&&s.crop.h==630,"corner resize");
    auto live=encode(s.frame);s.command(Apply);pump();
    check(s.opt.fit==Manual&&manual()&&live==encode(s.frame),"apply live crop");
    s.command(Undo);pump();check(s.opt.fit==Contain,"undo crop");
    s.command(Redo);pump();check(manual(),"redo crop");
    gtk_combo_box_set_active(GTK_COMBO_BOX(s.framing),Contain);pump();
    check(!s.opt.crop.w&&!s.cropping,"fit clears crop");
    gtk_combo_box_set_active(GTK_COMBO_BOX(s.framing),Manual);pump();
    check(s.cropping&&manual(),"manual dropdown");
    drag(60,80,400,700);key(s.win,GDK_KEY_Escape);pump();
    check(!s.cropping&&!manual()&&s.opt.fit==Contain,"escape cancel");
    s.command(Small);pump();check(!s.opt.rich&&!s.frame.rich,"toolbar 16");
    s.command(Rich);pump();check(s.opt.rich&&s.frame.rich,"toolbar 256");
    s.command(Side);check(!gtk_widget_get_visible(s.sidebar),"hide sidebar");s.command(Side);
    s.command(Grid);check(s.grid,"grid");
    cout<<"PASS split grip, toolbar and dropdown crop, move, resize, live apply, undo, redo, Fit, Escape, colors, panel, grid"<<endl;
    check(string(defaultName(true,false))=="ansi-x-256.ans"&&string(defaultName(true,true))=="ansi-x.ans","filename");
    cout<<"PASS precision, undo, preview, crop, names, paired export"<<endl;
    gtk_widget_destroy(s.win);return 0;
}

#include "editor.h"
static int testStudio(Studio& s,int argc,char** argv){
    auto check=[](bool ok,const char* what){if(!ok){cerr<<"Failed: "<<what<<"\n";exit(2);}};
    auto pump=[](){for(int i=0;i<12;i++){while(gtk_events_pending())gtk_main_iteration();g_usleep(4000);}};
    auto key=[](W w,guint code,guint state=0){
        GdkEventKey ev{};ev.type=GDK_KEY_PRESS;ev.keyval=code;ev.state=state;
        gboolean used=false;g_signal_emit_by_name(w,"key-press-event",&ev,&used);
    };
    pump();editorTests(".");cout<<"PASS editor tests"<<endl;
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
        check(exportArtwork(s.src,s.opt,Delivery{},FilePrefs5{},path,stem+".ans",false,true,storeFile,
            [](const string&){return false;}),"Export All");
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
        check(encode(s.frame)==ref&&s.frame.bitmap.w==(c==ColorsView?1944:1292),"comparison");
    }
    select(s.format,True24);pump();
    check(s.frame.rich==True24&&s.frame.bitmap.w==1944&&s.frame.used>256,"dropdown truecolor");
    auto shot=cairo_image_surface_create(CAIRO_FORMAT_RGB24,gtk_widget_get_allocated_width(s.win),gtk_widget_get_allocated_height(s.win));
    auto brush=cairo_create(shot);gtk_widget_draw(s.win,brush);cairo_destroy(brush);
    check(cairo_surface_write_to_png(shot,"compare-rgb.png")==CAIRO_STATUS_SUCCESS,"RGB compare PNG");cairo_surface_destroy(shot);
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
    drag(90,300,115,400);check(s.crop.x==115&&s.crop.w==355&&s.crop.y==100&&s.crop.h==630,"left edge");
    drag(470,300,455,400);check(s.crop.w==340&&s.crop.y==100&&s.crop.h==630,"right edge");
    drag(320,100,260,115);check(s.crop.y==115&&s.crop.h==615&&s.crop.x==115&&s.crop.w==340,"top edge");
    drag(290,730,260,710);check(s.crop.h==595&&s.crop.x==115&&s.crop.w==340,"bottom edge");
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
    s.command(RGB24);pump();check(s.opt.rich==True24&&s.frame.rich==True24,"toolbar 24-Bit");
    s.command(Rich);pump();check(s.opt.rich==1&&s.frame.rich==1,"toolbar 256");
    s.command(Side);check(!gtk_widget_get_visible(s.sidebar),"hide sidebar");s.command(Side);
    s.command(Grid);check(s.grid,"grid");
    cout<<"PASS split grip, toolbar and dropdown crop, move, resize, live apply, undo, redo, Fit, Escape, colors, panel, grid"<<endl;
    check(PictureName52{}.suggest("8086.png",{},true,false)=="8086-256.ans"&&PictureName52{}.suggest("8086.png",{},true,true)=="8086.ans","filename");
    cout<<"PASS precision, undo, preview, crop, names, Export All"<<endl;
    s.opt.columns=79;s.opt.rows=0;s.opt.contrast=3;s.opt.rich=true;s.sync();s.render();pump();
    auto previous=s.current4;
    Artwork legacy;
    if(auto samples=std::getenv("AX_SAMPLES"))legacy=readArtwork(fs::path(samples)/"welcome.ans");
    else legacy.data="Welcome\033[22;1HReady";
    s.load(importGrid(legacy,80),"welcome.ans");pump();check(s.opt.rows==22,"legacy height");
    s.openFile(fs::absolute(argv[2]));pump();check(s.opt.rows==0&&s.opt.columns==79&&s.opt.rich&&s.opt.contrast==3,"photo separation");
    s.select4(previous);pump();check(s.opt.columns==79&&s.opt.contrast==3,"restore tab");
    s.openProject4("editor.axp");pump();
    check(s.editing4&&s.frame.cells[12].blink&&gtk_widget_get_visible(s.edPanel),"open project");
    s.editorAction4(3);s.editorKey4('Z');pump();
    check(s.frame.cells[0].ch=='Z',"type cell");
    s.command(Undo);pump();check(s.frame.cells[0].ch=='H',"undo text");
    s.command(Redo);pump();check(s.frame.cells[0].ch=='Z',"redo text");
    s.editorAction4(5);s.brush.selection={0,0,2,1};s.editorAction4(50);
    int last=s.current4;
    s.select4(0);pump();s.command(Studio::Edit4);pump();s.editorAction4(51);
    s.editorKey4(-2);s.editorKey4(13);pump();
    check(s.frame.cells[1].ch=='Z',"cross-tab paste");
    s.select4(last);pump();check(s.frame.cells[0].ch=='Z',"tab isolation");
    s.recoveryRoot="test-recovery";s.recoverNow4();
    check(fs::exists(s.pages[last].recovery),"recovery");
    s.capture4();auto snap=s.snapshot4(last);
    storeFile("edited.axp",projectBytes(snap),true);
    s.tabEvent4(last,true);s.tabEvent4(1,false);check(s.current4==1,"reorder");
    s.extra4(Studio::Convert4);pump();check(!gtk_widget_get_visible(s.edPanel),"convert");
    Studio::Batch4Job job;job.folder="batch";fs::create_directories(job.folder);job.inputs={argv[2]};
    job.jobs=planBatch(job.inputs,job.folder,2);job.start();job.worker.join();
    check(job.done==2,"batch both");job.start();job.worker.join();check(job.skipped==2,"batch skip");
    job.jobs=planBatch(job.inputs,job.folder,4);job.start();job.worker.join();
    check(job.done==1&&job.skipped==2&&read4(job.jobs.back().dest).find("38;2;")!=string::npos,"batch all three");
    cout<<"PASS project, text, undo, redo, paste, tabs, recovery, batch"<<endl;
    if(auto root=std::getenv("AX_TEST_HELP")){
        // Exercise the shipped local help through the real desktop handler.
        // A failed launch normally opens a modal error. Fail CI instead of hanging.
        auto guard=g_timeout_add(150,[](gpointer)->gboolean{
            auto windows=gtk_window_list_toplevels();
            for(auto w=windows;w;w=w->next){
                if(GTK_IS_MESSAGE_DIALOG(w->data)&&gtk_widget_get_visible(GTK_WIDGET(w->data))){
                    gchar* text=nullptr;
                    g_object_get(w->data,"text",&text,nullptr);
                    cerr<<"Help failed: "<<(text?text:"dialog")<<endl;
                    exit(2);
                }
            }
            g_list_free(windows);return G_SOURCE_CONTINUE;
        },nullptr);
        s.recoveryRoot=fs::path(root)/"recovery";
        s.command(Studio::Wiki5);pump();
        s.command(Studio::Edit4);pump();
        check(s.editing4,"help from Edit");
        for(int profile:{0,1,2}){
            s.keys51.profile=profile;
            auto cell=s.frame.cells[0].ch;
            gtk_widget_grab_focus(s.canvas);
            key(s.win,GDK_KEY_F1,profile?GDK_CONTROL_MASK:0);pump();
            check(s.frame.cells[0].ch==cell,"help shortcut changed artwork");
        }
        g_source_remove(guard);
        cout<<"PASS Help menu, Studio F1, Classic and Custom Ctrl+F1"<<endl;
    }
    gtk_widget_destroy(s.win);return 0;
}

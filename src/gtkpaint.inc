static Surface surface4(cairo_t* cr){
    Surface s;
    auto set=[=](Pixel c){cairo_set_source_rgb(cr,((c>>16)&255)/255.,((c>>8)&255)/255.,(c&255)/255.);};
    s.rect=[=](int x,int y,int a,int b,Pixel c){set(c);cairo_rectangle(cr,x,y,a,b);cairo_fill(cr);};
    s.text=[=](int x,int y,int a,int b,const string& str,Pixel c){
        cairo_save(cr);set(c);cairo_rectangle(cr,x,y,a,b);cairo_clip(cr);
        auto l=pango_cairo_create_layout(cr);auto desc=pango_font_description_from_string("Sans Bold 9");
        pango_layout_set_font_description(l,desc);pango_font_description_free(desc);
        pango_layout_set_width(l,max(1,a-4)*PANGO_SCALE);pango_layout_set_ellipsize(l,PANGO_ELLIPSIZE_END);
        pango_layout_set_alignment(l,PANGO_ALIGN_CENTER);pango_layout_set_text(l,str.c_str(),-1);
        int ht=0;pango_layout_get_pixel_size(l,nullptr,&ht);
        cairo_move_to(cr,x+2,y+(b-ht)/2);pango_cairo_show_layout(cr,l);g_object_unref(l);cairo_restore(cr);
    };
    return s;
}
void widgets4(W root){
    tabs4=pack(root,gtk_drawing_area_new());gtk_widget_set_size_request(tabs4,-1,31);
    gtk_widget_add_events(tabs4,GDK_BUTTON_PRESS_MASK|GDK_BUTTON_RELEASE_MASK);
    connectSignal(tabs4,"draw",G_CALLBACK(+[](W w,cairo_t* cr,Studio* st)->gboolean{
        auto s=surface4(cr);st->tabsDraw4(s,gtk_widget_get_allocated_width(w));return TRUE;
    }),this);
    auto tab=+[](W,GdkEventButton* e,Studio* st)->gboolean{
        st->tabEvent4(Surface::pick(st->tabHits,int(e->x),int(e->y)),e->type==GDK_BUTTON_PRESS,e->button==2);
        return TRUE;
    };
    for(auto event:{"button-press-event","button-release-event"})connectSignal(tabs4,event,G_CALLBACK(tab),this);
}
void editorWidget4(W holder){
    edPanel=pack(holder,gtk_drawing_area_new());
    gtk_widget_set_size_request(edPanel,220,670);hoverEdit51(edPanel);
    gtk_widget_add_events(edPanel,GDK_BUTTON_PRESS_MASK);
    connectSignal(edPanel,"draw",G_CALLBACK(+[](W w,cairo_t* cr,Studio* st)->gboolean{
        auto s=surface4(cr);st->editorHits.clear();s.hits=&st->editorHits;
        int h=inspector4(s,gtk_widget_get_allocated_width(w),st->brush,st->opt,st->frame4(),st->keys51.tray,st->typeStyle.insert);
        int old=0;gtk_widget_get_size_request(w,nullptr,&old);
        if(old!=h)gtk_widget_set_size_request(w,220,h);
        return TRUE;
    }),this);
    connectSignal(edPanel,"button-press-event",G_CALLBACK(+[](W,GdkEventButton* e,Studio* st)->gboolean{
        if(e->type!=GDK_BUTTON_PRESS)return TRUE;
        gtk_widget_grab_focus(st->canvas);
        st->editorAction4(Surface::pick(st->editorHits,int(e->x),int(e->y)));return TRUE;
    }),this);
}

string normalStatus;
void dialogHelp52(W dialog,const char* topic){
    g_object_set_data(G_OBJECT(dialog),"guide52",const_cast<char*>(topic));
    connectSignal(dialog,"key-press-event",G_CALLBACK(+[](W w,GdkEventKey* e,Studio* st)->gboolean{
        if(e->keyval!=GDK_KEY_F1)return FALSE;
        st->wiki5(static_cast<const char*>(g_object_get_data(G_OBJECT(w),"guide52")));return TRUE;
    }),this);
}
void tip51(W item,const string& tip){
    if(tip.empty())return;
    gtk_widget_set_tooltip_text(item,tip.c_str());
    auto handler=+[](W w,GdkEvent* event,Studio* st)->gboolean{
        if(!st->status)return FALSE;
        if(event->type==GDK_ENTER_NOTIFY||(event->type==GDK_FOCUS_CHANGE&&event->focus_change.in)){
            auto tip=gtk_widget_get_tooltip_text(w);st->hint51=tip?tip:"";g_free(tip);
        }else st->hint51.clear();
        st->showStatus51();return FALSE;
    };
    gtk_widget_add_events(item,GDK_ENTER_NOTIFY_MASK|GDK_LEAVE_NOTIFY_MASK|GDK_FOCUS_CHANGE_MASK);
    for(auto name:{"enter-notify-event","leave-notify-event","focus-in-event","focus-out-event"})connectSignal(item,name,G_CALLBACK(handler),this);
}
void showStatus51(){
    if(!status)return;
    auto text=normalStatus;
    if(text=="Ready"||text=="Open a picture or artwork."||text.empty()){
        if(!hint51.empty())text=hint51;
        else if(editing4)text=cellInfo51(frame4(),brush);
    }
    gtk_label_set_text(GTK_LABEL(status),text.c_str());
}
int pick51(W w,double x,double y){
    return Surface::pick(w==edPanel?editorHits:w==rail51?railHits:paletteHits,int(x),int(y));
}
void hoverEdit51(W item){
    gtk_widget_add_events(item,GDK_POINTER_MOTION_MASK|GDK_LEAVE_NOTIFY_MASK);
    connectSignal(item,"motion-notify-event",G_CALLBACK(+[](W w,GdkEventMotion* e,Studio* st)->gboolean{
        auto text=editTip51(st->pick51(w,e->x,e->y));
        if(text!=st->hint51){st->hint51=text;gtk_widget_set_tooltip_text(w,text.empty()?nullptr:text.c_str());st->showStatus51();}
        return FALSE;
    }),this);
    connectSignal(item,"leave-notify-event",G_CALLBACK(+[](W,GdkEventCrossing*,Studio* st)->gboolean{
        st->hint51.clear();st->showStatus51();return FALSE;
    }),this);
}
W stripWidget51(W parent,bool rail){
    auto item=pack(parent,gtk_drawing_area_new());
    gtk_widget_set_size_request(item,rail?80:-1,rail?300:34);hoverEdit51(item);
    gtk_widget_add_events(item,GDK_BUTTON_PRESS_MASK);
    connectSignal(item,"button-press-event",G_CALLBACK(+[](W w,GdkEventButton* e,Studio* st)->gboolean{
        if(e->type!=GDK_BUTTON_PRESS)return TRUE;
        gtk_widget_grab_focus(st->canvas);st->editorAction4(st->pick51(w,e->x,e->y));return TRUE;
    }),this);
    connectSignal(item,"draw",G_CALLBACK(+[](W w,cairo_t* cr,Studio* st)->gboolean{
        auto surface=surface4(cr);
        if(w==st->rail51)st->railDraw51(surface,gtk_widget_get_allocated_height(w));
        else st->quick51(surface,gtk_widget_get_allocated_width(w));
        return TRUE;
    }),this);
    return item;
}

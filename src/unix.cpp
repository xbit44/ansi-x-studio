#include "adjustments.h"
#include "logo.h"
#include "crop52.h"
#include "updates.h"
#include "panel5.h"
#include "form51.h"
#include "terminal52.h"
#include <signal.h>
#include <gtk/gtk.h>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <unistd.h>
#include <fcntl.h>

using namespace ax;
using namespace std;
namespace fs=std::filesystem;
namespace {
using W=GtkWidget*;
struct PixFree { void operator()(GdkPixbuf* p)const{g_object_unref(p);} };
using Pix=unique_ptr<GdkPixbuf,PixFree>;
Pix studioIcon(int size){
    Pix icon(gdk_pixbuf_new(GDK_COLORSPACE_RGB,TRUE,8,size,size));
    auto pixels=gdk_pixbuf_get_pixels(icon.get());
    for(int y=0;y<size;++y){
        auto row=pixels+y*gdk_pixbuf_get_rowstride(icon.get());
        for(int x=0;x<size;++x){
            auto c=studioLogo[y*16/size][x*16/size];
            row[4*x]=guchar(c>>16);row[4*x+1]=guchar(c>>8);
            row[4*x+2]=guchar(c);row[4*x+3]=guchar(c>>24);
        }
    }
    return icon;
}
void installStudioIcons(){
    GList* icons=nullptr;
    for(int size:{16,20,24,32,40,48,64,96,128,256})
        icons=g_list_append(icons,studioIcon(size).release());
    gtk_window_set_default_icon_list(icons);
    g_list_free_full(icons,g_object_unref);
}
void drawStudioIcon(cairo_t* cr,GdkPixbuf* icon,int cx,int cy){
    int half=gdk_pixbuf_get_width(icon)/2;
    cairo_save(cr);
    gdk_cairo_set_source_pixbuf(cr,icon,cx-half,cy-half);
    cairo_pattern_set_filter(cairo_get_source(cr),CAIRO_FILTER_NEAREST);
    cairo_paint(cr);cairo_restore(cr);
}
Image fromPixbuf(GdkPixbuf* p);
Image readPicture(const string& path) {
    int w=0,h=0;
    if(!gdk_pixbuf_get_file_info(path.c_str(),&w,&h)||w<1||h<1||int64_t(w)*h>48000000)
        throw runtime_error("Choose a supported image up to 48 megapixels.");
    Pix file(gdk_pixbuf_new_from_file(path.c_str(),nullptr));
    if(!file)throw runtime_error("Could not decode that image.");
    Pix pic(gdk_pixbuf_apply_embedded_orientation(file.get()));
    return fromPixbuf(pic.get());
}
Image fromPixbuf(GdkPixbuf* p) {
    if(!p)throw runtime_error("No image available.");
    Image im;im.w=gdk_pixbuf_get_width(p);im.h=gdk_pixbuf_get_height(p);
    if(im.w<=0||im.h<=0||int64_t(im.w)*im.h>48000000)throw runtime_error("Image is too large.");
    int n=gdk_pixbuf_get_n_channels(p);
    im.pixels.resize(im.w*im.h);
    for(int y=0;y<im.h;y++){
        auto a=gdk_pixbuf_get_pixels(p)+y*gdk_pixbuf_get_rowstride(p);
        for(int x=0;x<im.w;x++,a+=n)
            im.pixels[y*im.w+x]=(Pixel(n==4?a[3]:255)<<24)|(a[0]<<16)|(a[1]<<8)|a[2];
    }
    return im;
}
void storeFile(const fs::path& path,const string& data,bool replace){
    string temp=path.string()+".XXXXXX";
    int fd=mkstemp(temp.data());
    if(fd<0)throw runtime_error("Cannot write to this directory.");
    size_t pos=0;
    while(pos<data.size()){
        ssize_t n=write(fd,data.data()+pos,data.size()-pos);
        if(n<0&&errno==EINTR)continue;
        if(n<=0)break;
        pos+=n;
    }
    bool ok=(close(fd)==0&&pos==data.size());
    if(ok)ok=replace?rename(temp.c_str(),path.c_str())==0:link(temp.c_str(),path.c_str())==0;
    if(!ok||!replace)unlink(temp.c_str());
    if(!ok)throw runtime_error("Save failed. Check permissions, filename and free space.");
}
[[maybe_unused]] void savePair(fs::path path,const Image& image,Options o,bool both,bool replace=false){
    if(both)o.rich=false;
    string first=encode(convert(image,o)),second;
    if(both){o.rich=true;second=encode(convert(image,o));}
    storeFile(path,first,replace);
    if(both)storeFile(path.parent_path()/(path.stem().string()+"-256.ans"),second,replace);
}
W box(bool vertical=false,int gap=6){return gtk_box_new(vertical?GTK_ORIENTATION_VERTICAL:GTK_ORIENTATION_HORIZONTAL,gap);}
W pack(W row,W item,bool expand=false){
    gtk_box_pack_start(GTK_BOX(row),item,expand,TRUE,0);return item;
}
void connectSignal(W widget,const char* name,GCallback cb,void* data=nullptr){
    g_signal_connect_data(widget,name,cb,data,nullptr,GConnectFlags(0));
}
void cls(W w,const char* name){gtk_style_context_add_class(gtk_widget_get_style_context(w),name);}
enum Command {Open=1,Undo,Redo,Original,Split,Ansi,PairView,ColorsView,Minus,Plus,FitView,Crop,Grid,Reset,Export,Both,
    Hand,Full,Side,Actual,Small,Rich,Paste,Quit,Help,About,Apply,Cancel,Smart,Advanced,CheckUpdates,OutputMenu,BlockyView,SmoothView,Count};
void active(W w,bool on){
    if(on)cls(w,"selected");
    else gtk_style_context_remove_class(gtk_widget_get_style_context(w),"selected");
}
void margin(W w,int n=14){
    gtk_widget_set_margin_start(w,n);gtk_widget_set_margin_end(w,n);
}
struct Studio {
    W win{},canvas{},status{},panel{},format{},sizeMenu{},framing{},blocks{},paper{},cw{},rh{},custom{},nav{};
    W sliders[sliderCount]{},fields[sliderCount]{},rows[sliderCount]{};
    W look{},pattern{},typeface{},family{},advancedPanel{};
    UpdateCheck updates;
    bool advanced=false,reveal=false;
    W controls[Count]{},sidebar{},cropBar{},cropInfo{},details{},navTitle{},smartItem{};
    fs::path prefs;
    bool full=false,space=false,smart=true,resize=false;
    int panelWidth=300,startWidth=0,handle=0,hoverPart=0;
    double startX=0;
    Box prior{};
    Image src;
    Frame frame;
    Options opt;
    Delivery output;
    vector<Options> past,future;
    fs::path file;
    guint blinkTimer=0;
    bool explicitCrop=false,blinkOff=false,smoothView=false;
    bool richHint51=false;
    bool syncing=false,grid=false,dragging=false,cropping=false,moving=false;
    int mode=Ansi,grab=-1;
    double zoom=0,panx=0,pany=0,left=0,top=0,scale=1,split=.5,sx=0,sy=0;
    double wheels[sliderCount]{};
    Box crop{};
    guint pending=0;
    int& value(int i){return opt.*adjustments[i].member;}
    void message(const string& text){normalStatus=text;showStatus51();}
    void cropLabel(){
        if(!cropping)return;
        string label=crop.w?to_string(crop.w)+" × "+to_string(crop.h)+" px    Drag inside to move. Resize from any edge or corner.":
            "Drag to crop, resize an edge or export the full picture.";
        gtk_label_set_text(GTK_LABEL(cropInfo),label.c_str());
    }
    void repaint(){gtk_widget_queue_draw(canvas);gtk_widget_queue_draw(nav);}
    void remember(){if(past.size()>=60)past.erase(past.begin());past.push_back(opt);future.clear();}
    Options selection() const {
        auto o=opt;
        o.ice=output.format==IceANSI||output.format==RawBIN;
        if(o.ice)o.rich=false;
        if(cropping&&crop.w&&crop.h){o.fit=Manual;o.crop=crop;}
        return o;
    }
    void state(){
        gtk_widget_queue_draw(rail51);gtk_widget_queue_draw(palette51);
        gtk_widget_set_visible(strip51,!editing4);
        gtk_widget_set_visible(rail51,editing4&&!keys51.hidden);
        gtk_widget_set_visible(palette51,editing4&&!keys51.hidden);
        gtk_widget_set_size_request(palette51,-1,keys51.strip?62:34);
        if(editing4)gtk_widget_set_visible(sidebar,!keys51.hidden);
        caption4();gtk_widget_set_visible(tabs4,pages.size()>1);
        gtk_widget_set_visible(normal4,!editing4);gtk_widget_set_visible(edPanel,editing4);
        active(editButton,editing4);active(convertButton,!editing4);
        gtk_widget_queue_draw(tabs4);gtk_widget_queue_draw(edPanel);
        for(int c=Original;c<=ColorsView;++c)active(controls[c],mode==c&&!cropping);
        active(controls[Small],!opt.rich);active(controls[Rich],opt.rich);
        active(controls[Grid],grid);active(controls[Full],full);
        active(controls[Crop],cropping);active(controls[Hand],!cropping);
        active(controls[FitView],!zoom);
        gtk_widget_set_visible(cropBar,cropping);cropLabel();
        gtk_label_set_text(GTK_LABEL(navTitle),cropping?"Live crop preview":"Navigator");
        gtk_button_set_label(GTK_BUTTON(controls[Export]),output.format==CurrentANSI?(opt.rich?"Export ANSI-256":"Export ANSI-16"):exportLabels[output.format]);
        for(int c:{Export,Both})gtk_widget_set_sensitive(controls[c],frame.w&&(!cropping||!crop.w)&&!pending);
        gtk_widget_set_sensitive(controls[Undo],cropping||!past.empty());
        gtk_widget_set_sensitive(controls[Redo],!future.empty());
    }
    void render(bool draft=false){
        if(pending){g_source_remove(pending);pending=0;}
        if(!src.w){state();return;}
        try{
            frame=convert(src,selection(),nullptr,0,nullptr,draft);
            if(!cropping&&(mode==PairView||mode==ColorsView))
                comparison(frame,src,opt,mode==ColorsView,draft);
            auto info="Source "+to_string(src.w)+" × "+to_string(src.h)+"     |     "+
                to_string(frame.w)+" × "+to_string(frame.h)+" cells     |     "+
                usage51(frame,opt.rich)+(frame.hidden.w?(freeze5?"  |  Blink paused":"  |  Blink"):"")+"     |     "+(draft?"Draft":output.format==CurrentANSI&&output.profile==0?to_string(encode(frame).size())+" B":string(profileTitles[output.profile]));
            gtk_label_set_text(GTK_LABEL(details),info.c_str());
            if(opt.layers&&!draft&&!cropping&&!layerNotice(src,opt).empty())message(layerNotice(src,opt));else if(richHint51&&!draft){message(richTip);richHint51=false;}else message(cropping?"Drag to select, move inside or resize an edge or corner. Enter applies. Esc cancels.":draft?"Preview":"Ready");
        }catch(exception& e){frame={};gtk_label_set_text(GTK_LABEL(details),"");message(e.what());}
        if(blinkTimer){g_source_remove(blinkTimer);blinkTimer=0;}
        blinkOff=false;
        if(frame.hidden.w)blinkTimer=g_timeout_add(blinkPhaseMs,[](gpointer data)->gboolean{
            auto& app=*static_cast<Studio*>(data);
            if(!app.cropping&&app.mode!=Original){
                app.blinkOff=!app.freeze5&&!app.blinkOff;gtk_widget_queue_draw(app.canvas);
            }
            return G_SOURCE_CONTINUE;
        },this);
        state();repaint();
    }
    void refresh(){
        if(!pending)pending=g_timeout_add(24,[](gpointer data)->gboolean{
            auto& app=*static_cast<Studio*>(data);app.pending=0;
            app.render(app.smart&&(app.grab>=0||(app.cropping&&app.dragging)));
            return G_SOURCE_REMOVE;
        },this);
        state();
    }
    void syncSlider(int i){
        syncing=true;
        gtk_range_set_value(GTK_RANGE(sliders[i]),value(i));
        gtk_entry_set_text(GTK_ENTRY(fields[i]),Adjustment::format(value(i)).c_str());
        syncing=false;
    }
    void setValue(int i,int n){
        if(n!=value(i)){
            if(grab!=i)remember();
            value(i)=n;refresh();
        }
        syncSlider(i);
    }
    void sync(){
        for(int i=0;i<sliderCount;i++)syncSlider(i);
        syncing=true;
        int idx=7;
        for(int i=0;i<7;i++)if(widths[i]==opt.columns&&heights[i]==opt.rows)idx=i;
        gtk_combo_box_set_active(GTK_COMBO_BOX(sizeMenu),idx);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(cw),opt.columns);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(rh),opt.rows);
        gtk_widget_set_visible(custom,idx==7);
        gtk_combo_box_set_active(GTK_COMBO_BOX(format),opt.rich);
        gtk_combo_box_set_active(GTK_COMBO_BOX(framing),cropping&&(crop.w||src.original||explicitCrop)?Manual:opt.fit);
        gtk_combo_box_set_active(GTK_COMBO_BOX(blocks),opt.style);
        gtk_combo_box_set_active(GTK_COMBO_BOX(look),opt.preset);
        gtk_combo_box_set_active(GTK_COMBO_BOX(typeface),opt.font);
        gtk_combo_box_set_active(GTK_COMBO_BOX(pattern),opt.pattern);
        gtk_combo_box_set_active(GTK_COMBO_BOX(family),opt.custom);
        gtk_widget_set_visible(gtk_widget_get_parent(family),opt.style==CustomBlock);
        gtk_widget_set_visible(advancedPanel,advanced);
        gtk_button_set_label(GTK_BUTTON(controls[Advanced]),advanced?"−   Advanced":"+   Advanced");
        active(controls[Advanced],advanced);
        gtk_combo_box_set_active(GTK_COMBO_BOX(paper),opt.paper==0?0:opt.paper==0xffffff?2:1);
        syncing=false;
    }
    #include "pages.inc"
    #include "workbench.inc"
    #include "control51.inc"
    #include "editor.inc"
    #include "batch.inc"
    #include "native5.inc"
    #include "desk5.inc"
    #include "gtkpaint.inc"
    void load(Image image,const fs::path& path){
        Page4 d;d.path=path;d.image=make_shared<Image>(move(image));
        if(d.image->original)useGrid(d.opts,*d.image);
        add4(move(d));
    }
    #include "gtkdelivery.inc"
    static constexpr int widths[]={80,79,80,80,80,132,160}, heights[]={0,0,24,25,50,0,0};
    static int index(W w){return GPOINTER_TO_INT(g_object_get_data(G_OBJECT(w),"index"));}
    static void tag(W w,int n){g_object_set_data(G_OBJECT(w),"index",GINT_TO_POINTER(n));}
    void command(int c){
        if(c==Side&&editing4){
            keys51.hidden=!keys51.hidden;saveKeys51();
#ifdef _WIN32
            side=!keys51.hidden;
#endif
            refresh4();paint4();return;
        }
        if(c>=300){extra4(c);return;}
        if(editing4&&(c==Crop||c==Original||c==Split||c==PairView||c==ColorsView||c==Hand))gtk_widget_show(sidebar);
        if(editing4&&(c==Crop||c==Original||c==Split||c==PairView||c==ColorsView||c==Hand))switch4(false);
        if(c==Undo||c==Redo)brush.stop();
        if(c==BlockyView||c==SmoothView){
            if(gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(controls[c]))){
                smoothView=c==SmoothView;repaint();
            }
            return;
        }
        if(c==OutputMenu){configure();return;}
        if(c==Quit){gtk_window_close(GTK_WINDOW(win));return;}
        if(c==Advanced){
            advanced=!advanced;reveal=advanced;
            gtk_widget_set_visible(advancedPanel,advanced);
            gtk_button_set_label(GTK_BUTTON(controls[Advanced]),advanced?"−   Advanced":"+   Advanced");
            active(controls[Advanced],advanced);
            gtk_widget_grab_focus(canvas);
            return;
        }
        if(c==CheckUpdates){
            if(!updates.start())return;
            message("Checking GitHub for updates...");
            g_timeout_add(150,[](gpointer data)->gboolean{
                auto& st=*static_cast<Studio*>(data);
                if(!st.updates.ready())return G_SOURCE_CONTINUE;
                st.message("");
                auto dlg=gtk_message_dialog_new(GTK_WINDOW(st.win),GTK_DIALOG_MODAL,GTK_MESSAGE_INFO,GTK_BUTTONS_NONE,
                                                "%s","Check for Updates");
                gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dlg),"%s",st.updates.result().c_str());
                gtk_dialog_add_buttons(GTK_DIALOG(dlg),"Close",GTK_RESPONSE_CLOSE,"Open releases",GTK_RESPONSE_ACCEPT,nullptr);
                if(gtk_dialog_run(GTK_DIALOG(dlg))==GTK_RESPONSE_ACCEPT)
                    gtk_show_uri_on_window(GTK_WINDOW(st.win),releasesPage,GDK_CURRENT_TIME,nullptr);
                gtk_widget_destroy(dlg);
                return G_SOURCE_REMOVE;
            },this);
            return;
        }
        if(c==Help||c==About){
            auto dlg=gtk_message_dialog_new(GTK_WINDOW(win),GTK_DIALOG_MODAL,GTK_MESSAGE_INFO,GTK_BUTTONS_CLOSE,
                "%s",c==Help?"Keyboard shortcuts":"ANSI-X Studio   /   Preview 5.2");
            gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dlg),"%s",c==Help?
                "F1   Help here     Help > Control guide   Conversion settings\nCtrl+N   New artwork     Ctrl+F   Find text     Ctrl+Shift+V   Paste text\nCtrl+D   Compare Formats     Ctrl+M   Enhance     Ctrl+T   Terminal Preview\nCtrl+J   Keyboard profiles     Ctrl+F1   Edit help     Ctrl+K   Next F-key set\nCtrl+S   Save     Ctrl+Tab   Next tab     Ctrl+W   Close tab\nEdit cells: Ctrl+C copies, Ctrl+V previews paste.\nArrows move, Enter applies and Esc cancels.\n"
                "Choose a preset, then fine-tune it under Advanced.\nView compares the source or color modes.\nCtrl+O   Open     Ctrl+V   Paste     Ctrl+Q   Exit\n"
                "C   Crop     Enter   Apply     Esc   Cancel     H   Hand\n"
                "Space   Hold for original     Ctrl+G   Grid\n"
                "Ctrl+0   Fit     Ctrl+1   Actual size     + / −   Zoom\n"
                "Tab   Settings panel     F11   Full screen\n"
                "Arrow keys   Adjust     Shift + arrow   Adjust by 10\n"
                "Ctrl+Z / Y   Undo / Redo     Ctrl+E   Export\nCtrl+Shift+E   Export Both\nCtrl+Shift+S   Export settings":
                "Public desktop preview\nDeveloped by xbit with assistance from OpenAI Codex.\nMIT license   •   See LICENSE.txt for credits.");
            gtk_dialog_run(GTK_DIALOG(dlg));gtk_widget_destroy(dlg);return;
        }
        if(c==Open){choose(false);return;}
        if(c==Paste){
            Pix pic(gtk_clipboard_wait_for_image(gtk_clipboard_get(GDK_SELECTION_CLIPBOARD)));
            try{load(fromPixbuf(pic.get()),{});}catch(exception& e){message(e.what());}
            return;
        }
        if(c==Export||c==Both){choose(true,c==Both);return;}
        if(c==Apply||c==Cancel){applyCrop(c==Apply);return;}
        if(c==Crop){
            if(!src.w){message("Open a picture before cropping.");sync();return;}
            explicitCrop=true;
            if(!cropping){
                crop=opt.fit==Manual?opt.crop:Box{};
                cropping=true;zoom=panx=pany=0;sync();
            }
            sync();gtk_widget_grab_focus(canvas);render();return;
        }
        if(c==Hand)gtk_widget_grab_focus(canvas);
        if(c==Hand&&cropping){applyCrop(false);return;}
        if(c==Full){
            full=!full;
            if(full)gtk_window_fullscreen(GTK_WINDOW(win));else gtk_window_unfullscreen(GTK_WINDOW(win));
        }
        if(c==Side)gtk_widget_set_visible(sidebar,!gtk_widget_get_visible(sidebar));
        if(c==Smart)smart=gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(smartItem));
        if(c==Undo||c==Redo){
            if(cropping){applyCrop(false);return;}
            auto &from=c==Undo?past:future,&to=c==Undo?future:past;
            if(!from.empty()){to.push_back(opt);opt=from.back();
                if(opt.ice&&output.format!=RawBIN)output.format=IceANSI;
                if(!opt.ice&&(output.format==IceANSI||output.format==RawBIN))output.format=CurrentANSI;
                flatten();from.pop_back();sync();refresh();}
        }
        if(c==Small||c==Rich){
            gtk_combo_box_set_active(GTK_COMBO_BOX(format),c==Rich);
            if(c==Rich&&src.original&&!enhanced5(opt))message(richTip);
        }
        if(c>=Original&&c<=ColorsView){
            if(cropping)applyCrop(c!=Original&&crop.w>0&&crop.h>0);
            int prior=mode;mode=c;zoom=panx=pany=0;
            if(prior!=mode&&(prior>=PairView||mode>=PairView))render();
        }
        if(c==FitView||c==Actual){zoom=c==Actual?1:0;panx=pany=0;}
        if(c==Minus||c==Plus)zoom=clamp(scale*(c==Minus?.8:1.25),.025,20.);
        if(c==Grid)grid=!grid;
        if(c==Reset){remember();for(int i=0;i<sliderCount;i++){value(i)=adjustments[i].initial;syncSlider(i);}refresh();}
        state();repaint();
    }
    W button(W parent,const char* title,int id){
        auto w=controls[id]=pack(parent,gtk_button_new_with_label(title));tag(w,id);tip51(w,hintFor51(id));
        gtk_widget_set_focus_on_click(w,FALSE);
        connectSignal(w,"clicked",G_CALLBACK(+[](W w,Studio* st){
            gtk_widget_grab_focus(st->canvas);st->command(index(w));
        }),this);return w;
    }
    static gboolean keySlider(W w,GdkEventKey* ev,Studio* st){
        int i=index(w),key=ev->keyval;
        if(key==GDK_KEY_Left||key==GDK_KEY_Right){
            st->setValue(i,adjustments[i].step(st->value(i),key==GDK_KEY_Right?1:-1,ev->state&GDK_SHIFT_MASK));return TRUE;
        }
        if(key==GDK_KEY_Return){gtk_widget_grab_focus(st->fields[i]);return TRUE;}
        return FALSE;
    }
    static gboolean wheelSlider(W w,GdkEventScroll* e,Studio* st){
        int i=index(w);
        gtk_widget_grab_focus(st->sliders[i]);
        auto& accum=st->wheels[i];
        accum+=e->direction==GDK_SCROLL_UP?1:e->direction==GDK_SCROLL_DOWN?-1:-e->delta_y;
        int step=int(accum);accum-=step;
        if(step)st->setValue(i,adjustments[i].step(st->value(i),step));
        return TRUE;
    }
    static gboolean pressSlider(W w,GdkEventButton* ev,Studio* st){
        int i=index(w);
        gtk_widget_grab_focus(st->sliders[i]);
        if(ev->type==GDK_2BUTTON_PRESS){
            st->grab=-1;st->setValue(i,adjustments[i].initial);return TRUE;
        }
        return !GTK_IS_RANGE(w);
    }
    bool commit(int i,bool strict){
        int n;
        if(!adjustments[i].parse(string_view(gtk_entry_get_text(GTK_ENTRY(fields[i]))),n)){
            if(strict){message(adjustments[i].low?"Enter -100 to +100 or press Esc.":"Enter 0 to 100 or press Esc.");return false;}
            syncSlider(i);
        }else setValue(i,n);
        return true;
    }
    static gboolean keyEdit(W w,GdkEventKey* ev,Studio* st){
        int i=index(w);
        if(ev->keyval==GDK_KEY_Escape)st->syncSlider(i);
        else if(ev->keyval==GDK_KEY_Return||ev->keyval==GDK_KEY_KP_Enter){
            if(!st->commit(i,true))return TRUE;
        }else return FALSE;
        gtk_widget_grab_focus(st->sliders[i]);st->refresh();return TRUE;
    }
    void addSlider(W parent,int i){
        W row=rows[i]=pack(parent,box());margin(row);
        W name=pack(row,gtk_event_box_new());
        W label=gtk_label_new(adjustments[i].name);
        gtk_label_set_xalign(GTK_LABEL(label),0);
        gtk_container_add(GTK_CONTAINER(name),label);gtk_widget_set_size_request(name,77,-1);
        W slider=sliders[i]=pack(row,gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL,adjustments[i].low,adjustments[i].high,1),true);
        gtk_scale_set_draw_value(GTK_SCALE(slider),FALSE);gtk_widget_set_size_request(slider,88,-1);
        W number=fields[i]=pack(row,gtk_entry_new());
        gtk_entry_set_width_chars(GTK_ENTRY(number),5);gtk_entry_set_max_width_chars(GTK_ENTRY(number),5);gtk_entry_set_max_length(GTK_ENTRY(number),9);
        gtk_entry_set_alignment(GTK_ENTRY(number),.5);
        for(W item:{name,number,slider}){
            tag(item,i);gtk_widget_add_events(item,GDK_SCROLL_MASK|GDK_SMOOTH_SCROLL_MASK);
            tip51(item,sliderHint(i));
            connectSignal(item,"scroll-event",G_CALLBACK(wheelSlider),this);
        }
        for(W item:{slider,name})connectSignal(item,"button-press-event",G_CALLBACK(pressSlider),this);
        connectSignal(slider,"key-press-event",G_CALLBACK(keySlider),this);
        connectSignal(slider,"value-changed",G_CALLBACK(+[](W w,Studio* st){
            if(st->syncing)return;
            int i=index(w);bool drag=gtk_widget_has_grab(w);
            if(drag&&st->grab!=i){st->remember();st->grab=i;}
            st->setValue(i,lround(gtk_range_get_value(GTK_RANGE(w))));
        }),this);
        connectSignal(slider,"button-release-event",G_CALLBACK(+[](W,GdkEventButton*,Studio* st)->gboolean{
            st->grab=-1;st->refresh();return FALSE;
        }),this);
        connectSignal(number,"key-press-event",G_CALLBACK(keyEdit),this);
        connectSignal(number,"focus-out-event",G_CALLBACK(+[](W w,GdkEventFocus*,Studio* st)->gboolean{
            st->commit(index(w),false);return FALSE;
        }),this);
    }
    static void change(W w,Studio* st){
        if(st->syncing)return;
        int sel=GTK_IS_COMBO_BOX(w)?gtk_combo_box_get_active(GTK_COMBO_BOX(w)):0;
        if(sel<0)return;
        if(w==st->framing&&sel==Manual){
            st->command(Crop);return;
        }
        if(w==st->sizeMenu){
            gtk_widget_set_visible(st->custom,sel==7);
            if(sel==7)return;
        }
        st->remember();auto& o=st->opt;
        if(w==st->format){
            if(st->output.format==IceANSI||st->output.format==RawBIN)st->output.format=CurrentANSI;
            o.rich=sel;o.ice=false;st->richHint51=sel&&st->src.original&&!enhanced5(o);
        }
        if(w==st->framing){o.fit=Fit(sel);o.crop={};st->cropping=false;}
        if(w==st->blocks){o.style=sel;gtk_widget_set_visible(gtk_widget_get_parent(st->family),sel==CustomBlock);}
        if(w==st->family)o.custom=sel;
        if(w==st->look){applyPreset(o,sel);st->sync();}
        if(w==st->pattern)o.pattern=sel;
        if(w==st->typeface){o.font=sel;st->zoom=st->panx=st->pany=0;}
        if(w==st->paper){o.paper=sel==0?0:sel==1?0x808080:0xffffff;st->flatten();}
        if(w==st->sizeMenu||w==st->framing)st->zoom=st->panx=st->pany=0;
        if(w==st->sizeMenu){
            o.columns=widths[sel];o.rows=heights[sel];st->sync();
        }
        if(w==st->cw)o.columns=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(w));
        if(w==st->rh)o.rows=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(w));
        st->refresh();st->repaint();
    }
    template<size_t N> W choices(W parent,const char* title,const char* const (&labels)[N]){
        auto cb=combo(parent,title,{});
        for(auto name:labels)gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(cb),name);
        return cb;
    }
    // GTK themes may deliver crossing and focus events to the combo's
    // own button. Give it the same hint as the outer widget.
    static void comboTip52(W child,gpointer user){
        auto st=static_cast<Studio*>(user);
        if(GTK_IS_BUTTON(child)){
            auto combo=gtk_widget_get_ancestor(child,GTK_TYPE_COMBO_BOX);
            if(!combo)return;
            auto text=gtk_widget_get_tooltip_text(combo);
            if(text)st->tip51(child,text);
            g_free(text);
        }else if(GTK_IS_CONTAINER(child)){
            gtk_container_forall(GTK_CONTAINER(child),comboTip52,user);
        }
    }
    W combo(W parent,const char* title,initializer_list<const char*> labels){
        auto row=pack(parent,box());margin(row);
        auto label=pack(row,gtk_label_new(title));gtk_widget_set_size_request(label,77,-1);
        gtk_label_set_xalign(GTK_LABEL(label),0);
        auto cb=pack(row,gtk_combo_box_text_new(),true);
        tip51(cb,conversionHint(title));tip51(label,conversionHint(title));
        gtk_container_forall(GTK_CONTAINER(cb),comboTip52,this);
        for(auto name:labels)gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(cb),name);
        // Wheel travel in the inspector belongs to the panel unless a
        // precision slider is under the pointer. Never cycle a closed list.
        connectSignal(cb,"scroll-event",G_CALLBACK(+[](W w,GdkEventScroll* e,Studio*)->gboolean{
            auto panel=gtk_widget_get_ancestor(w,GTK_TYPE_SCROLLED_WINDOW);
            if(panel)gtk_widget_event(panel,reinterpret_cast<GdkEvent*>(e));
            return TRUE;
        }),this);
        connectSignal(cb,"changed",G_CALLBACK(change),this);return cb;
    }
    void picture(cairo_t* cr,Image& m,double x,double y,double width,double height,bool source){
        if(!m.w)return;
        cairo_save(cr);
        cairo_translate(cr,x,y);cairo_scale(cr,width/m.w,height/m.h);
        auto surf=cairo_image_surface_create_for_data(reinterpret_cast<unsigned char*>(m.pixels.data()),
            source?CAIRO_FORMAT_ARGB32:CAIRO_FORMAT_RGB24,m.w,m.h,4*m.w);
        cairo_set_source_surface(cr,surf,0,0);
        cairo_pattern_set_filter(cairo_get_source(cr),(source||smoothView)?CAIRO_FILTER_GOOD:CAIRO_FILTER_NEAREST);
        cairo_rectangle(cr,0,0,m.w,m.h);cairo_fill(cr);cairo_restore(cr);cairo_surface_destroy(surf);
    }
    Image flat;
    void flatten(){
        if(!src.w)return;
        flat=src;
        for(auto& v:flat.pixels){
            int a=v>>24,base=(opt.paper&255)*(255-a);
            auto ch=[&](int s){return ((((v>>s)&255)*a+base+127)/255)<<s;};
            v=0xff000000|ch(16)|ch(8)|ch(0);
        }
    }
    static constexpr int gutter=40, ruler=24;
    static void cyan(cairo_t* cr){cairo_set_source_rgb(cr,.22,.88,.93);}
    static void rect(cairo_t* cr,double x,double y,double w,double h){
        cairo_rectangle(cr,x,y,w,h);cairo_fill(cr);
    }
    static void text(cairo_t* cr,double x,double y,const string& label){
        cairo_text_extents_t ext;cairo_text_extents(cr,label.c_str(),&ext);
        cairo_move_to(cr,round(x-ext.width/2),round(y-ext.height/2-ext.y_bearing));cairo_show_text(cr,label.c_str());
    }
    void rulers(cairo_t* cr,int width,int height,double x,double y,double dx,double dy){
        cairo_set_source_rgb(cr,.1,.11,.13);
        rect(cr,0,0,width,ruler);rect(cr,0,0,gutter,height);
        if(!frame.w||!frame.h)return;
        cairo_select_font_face(cr,"monospace",CAIRO_FONT_SLANT_NORMAL,CAIRO_FONT_WEIGHT_NORMAL);
        if(!cropping&&(mode==PairView||mode==ColorsView)){
            cyan(cr);cairo_set_font_size(cr,13);
            double part=(width-gutter)*.25;
            text(cr,gutter+part,16,mode==PairView?"Original":usage51(frame,false));
            text(cr,gutter+3*part,16,usage51(frame,mode==ColorsView||opt.rich));
            return;
        }
        cairo_set_font_size(cr,10);
        for(int axis:{0,1}){
            int n=axis?frame.h:frame.w;
            double step=(axis?dy:dx)/n;
            int gap=5*max(1,int(ceil(29/(5*step))));
            for(int t=0;t<=n;t+=gap){
                double a=round((axis?y:x)+step*t);
                if(a<(axis?ruler:gutter)||a>(axis?height:width))continue;
                cairo_set_source_rgb(cr,.27,.31,.37);
                if(axis)rect(cr,gutter-5,a,5,1);else rect(cr,a,ruler-5,1,5);
                cairo_set_source_rgb(cr,.66,.73,.81);
                if(axis)text(cr,18,a,to_string(t));else text(cr,a,9,to_string(t));
            }
        }
    }
    void draw(W w,cairo_t* cr){
        int width=gtk_widget_get_allocated_width(w),height=gtk_widget_get_allocated_height(w);
        const bool small=w==nav;
        cairo_set_source_rgb(cr,.066,.075,.09);cairo_paint(cr);
        if(!src.w){
            if(!small&&height>=264){
                static const Pix splash=studioIcon(96);
                drawStudioIcon(cr,splash.get(),width/2,height/2-79);
            }
            if(small)cairo_set_source_rgb(cr,.34,.4,.46);
            else cairo_set_source_rgb(cr,.945,.957,.969);
            cairo_set_font_size(cr,small?13:30);
            text(cr,width*.5,height*.5,"ANSI-X Studio");
            if(!small){cairo_set_font_size(cr,14);text(cr,width*.5,height*.5+36,"Drop an image here, click to open, or press Ctrl+V");}
            return;
        }
        bool orig=small?(!cropping||!frame.w):(cropping||mode==Original||!frame.w);
        Image& target=orig?flat:blinkOff&&frame.hidden.w?frame.hidden:frame.bitmap;
        int gx=small?0:gutter,gy=small?0:ruler,pad=small?0:16;
        double fit=min((width-gx-2.*pad)/target.w,(height-gy-2.*pad)/target.h);
        double ratio=small||!zoom?fit:zoom;
        if(ratio<=0)return;
        double dx=target.w*ratio,dy=target.h*ratio;
        double x=(width+gx-dx)/2+(small?0:panx),y=(height+gy-dy)/2+(small?0:pany);
        if(!small){scale=ratio;left=x;top=y;}
        cairo_save(cr);
        cairo_rectangle(cr,gx,gy,width-gx,height-gy);cairo_clip(cr);
        cairo_set_source_rgb(cr,.23,.25,.29);rect(cr,x-1,y-1,dx+2,dy+2);
        picture(cr,target,x,y,dx,dy,orig);
        if(orig&&(cropping||opt.fit==Manual)){
            auto b=cropping?crop:opt.crop;
            if(cropping&&!b.w)b={0,0,src.w,src.h};
            if(b.w&&b.h){
                double l=x+b.x*ratio,t=y+b.y*ratio,r=l+b.w*ratio,bottom=t+b.h*ratio;
                cairo_set_source_rgba(cr,0,0,0,.58);
                rect(cr,x,y,dx,t-y);rect(cr,x,bottom,dx,y+dy-bottom);
                rect(cr,x,t,l-x,bottom-t);rect(cr,r,t,x+dx-r,bottom-t);
                cyan(cr);cairo_set_line_width(cr,small?1:2);
                cairo_rectangle(cr,l,t,r-l,bottom-t);cairo_stroke(cr);
                if(cropping&&!small)crop52::handles(l,t,r,bottom,[&](int part,double u,double v){
                    bool active=(dragging?handle:hoverPart)==part;
                    int h=active?7:5;
                    cairo_set_source_rgb(cr,0,0,0);rect(cr,u-h-1,v-h-1,h*2+2,h*2+2);
                    if(active)cairo_set_source_rgb(cr,1,1,1);else cyan(cr);
                    rect(cr,u-h,v-h,h*2,h*2);
                });
            }
        }
        if(!orig&&!small&&(mode==Split||space)&&!pending){
            auto g=geometry(src,opt);
            cairo_save(cr);cairo_rectangle(cr,x,y,dx*(space?1.:split),dy);cairo_clip(cr);
            double kx=dx/(2*g.w*g.sx),ky=dy/(4*g.h*g.sy);
            cairo_set_source_rgb(cr,(opt.paper&255)/255.,(opt.paper&255)/255.,(opt.paper&255)/255.);cairo_paint(cr);
            cairo_rectangle(cr,x+(g.area.x-g.x)*kx,y+(g.area.y-g.y)*ky,g.area.w*kx,g.area.h*ky);cairo_clip(cr);
            picture(cr,flat,x-g.x*kx,y-g.y*ky,src.w*kx,src.h*ky,true);
            cairo_restore(cr);
            if(!space){
                double a=round(x+dx*split),h=round((max(double(gy),y)+min(double(height),y+dy))*.5);
                cyan(cr);rect(cr,a-1,y,2,dy);rect(cr,a-11,h-16,22,32);
                cairo_set_source_rgb(cr,.04,.1,.12);cairo_set_line_width(cr,1.6);
                cairo_move_to(cr,a-6,h);cairo_line_to(cr,a+6,h);
                for(int sign:{-1,1}){
                    cairo_move_to(cr,a+3*sign,h-3);cairo_line_to(cr,a+6*sign,h);cairo_line_to(cr,a+3*sign,h+3);
                }
                cairo_stroke(cr);
            }
        }
        if(!small&&!orig&&mode<PairView&&grid&&scale>.45){
            cairo_set_source_rgba(cr,1,1,1,.18);cairo_set_line_width(cr,1);
            for(int i=0;i<=frame.w;i++){cairo_move_to(cr,x+dx*i/frame.w,y);cairo_line_to(cr,x+dx*i/frame.w,y+dy);}
            for(int i=0;i<=frame.h;i++){cairo_move_to(cr,x,y+dy*i/frame.h);cairo_line_to(cr,x+dx,y+dy*i/frame.h);}
            cairo_stroke(cr);
        }
        cairo_restore(cr);
        if(!small&&!orig&&editing4){auto s=surface4(cr);drawOverlay4(s,x,y,dx,dy);}
        if(!small)rulers(cr,width,height,x,y,dx,dy);
    }
    void applyCrop(bool yes){
        if(!cropping)return;
        if(yes){
            if(!crop.w||!crop.h){applyCrop(false);return;}
            remember();opt.crop=crop;opt.fit=Manual;mode=Ansi;
        }
        cropping=dragging=false;zoom=panx=pany=0;sync();render();gtk_widget_grab_focus(canvas);
    }
    static gboolean key(W,GdkEventKey* e,Studio* st){
        auto focus=gtk_window_get_focus(GTK_WINDOW(st->win));
        auto k=gdk_keyval_to_lower(e->keyval);
        bool ctrl=e->state&GDK_CONTROL_MASK;
        if(ctrl&&k==GDK_KEY_q){st->command(Quit);return TRUE;}
        if(focus&&GTK_IS_ENTRY(focus)){
            if(k==GDK_KEY_F1){st->wiki5("controls");return TRUE;}
            return FALSE;
        }
        if(k==GDK_KEY_F6&&(!st->editing4||!st->keys51.profile||ctrl)){
            gtk_widget_child_focus(st->win,GTK_DIR_TAB_FORWARD);return TRUE;
        }
        if(k>=GDK_KEY_F1&&k<=GDK_KEY_F10&&st->fn51(k-GDK_KEY_F1+1,ctrl))return TRUE;
        if((e->state&GDK_MOD1_MASK)&&st->alt51(gdk_keyval_to_upper(k)))return TRUE;
        if(ctrl&&k==GDK_KEY_v&&(e->state&GDK_SHIFT_MASK)){st->extra4(PasteText51);return TRUE;}
        if(st->editing4&&k==GDK_KEY_Insert){st->typeStyle.insert=!st->typeStyle.insert;st->paint4();return TRUE;}
        if(st->editing4&&ctrl&&(k==GDK_KEY_Left||k==GDK_KEY_Right)){
            bool bg=e->state&GDK_SHIFT_MASK;auto& ink=bg?st->brush.ink.bg:st->brush.ink.fg;
            int limit=st->opt.rich?256:bg&&!st->opt.ice?8:16;
            ink=uint8_t((ink+limit+(k==GDK_KEY_Left?-1:1))%limit);st->paint4();return TRUE;
        }
        if(ctrl&&!(k==GDK_KEY_s&&(e->state&GDK_SHIFT_MASK))&&st->control4(k==GDK_KEY_Tab?9:gdk_keyval_to_upper(k)))return TRUE;
        if(!ctrl&&st->editing4&&focus&&GTK_IS_BUTTON(focus)&&(k==GDK_KEY_Return||k==GDK_KEY_space)){
            gtk_button_clicked(GTK_BUTTON(focus));return TRUE;
        }
        if(!ctrl&&st->editing4){
            int a=k==GDK_KEY_Left?-1:k==GDK_KEY_Right?-2:k==GDK_KEY_Up?-3:k==GDK_KEY_Down?-4:
                  k==GDK_KEY_Delete?-5:k==GDK_KEY_Return?13:k==GDK_KEY_BackSpace?8:k==GDK_KEY_Escape?27:int(gdk_keyval_to_unicode(e->keyval));
            if(a&&st->editorKey4(a,(e->state&GDK_SHIFT_MASK)!=0))return TRUE;
        }
        if(ctrl){
            switch(k){
                case GDK_KEY_s:if(e->state&GDK_SHIFT_MASK){st->command(OutputMenu);return TRUE;}break;
                case GDK_KEY_e:st->command(e->state&GDK_SHIFT_MASK?Both:Export);return TRUE;
                case GDK_KEY_z:st->command(Undo);return TRUE;
                case GDK_KEY_y:st->command(Redo);return TRUE;
                case GDK_KEY_o:st->command(Open);return TRUE;
                case GDK_KEY_v:st->command(Paste);return TRUE;
                case GDK_KEY_0:st->command(FitView);return TRUE;
                case GDK_KEY_1:st->command(Actual);return TRUE;
                case GDK_KEY_g:st->command(Grid);return TRUE;
            }
        }else if(st->cropping&&(k==GDK_KEY_Return||k==GDK_KEY_KP_Enter||k==GDK_KEY_Escape)){
            st->applyCrop(k!=GDK_KEY_Escape);return TRUE;
        }else switch(k){
            case GDK_KEY_space:st->space=true;st->repaint();return TRUE;
            case GDK_KEY_c:st->command(Crop);return TRUE;
            case GDK_KEY_h:st->command(Hand);return TRUE;
            case GDK_KEY_Tab:st->command(Side);return TRUE;
            case GDK_KEY_Escape:if(st->full)st->command(Full);return TRUE;
            case GDK_KEY_F1:st->command(Help);return TRUE;
            case GDK_KEY_F11:st->command(Full);return TRUE;
            case GDK_KEY_plus:case GDK_KEY_equal:case GDK_KEY_KP_Add:st->command(Plus);return TRUE;
            case GDK_KEY_minus:case GDK_KEY_KP_Subtract:st->command(Minus);return TRUE;
        }
        return FALSE;
    }
    #include "workspace.inc"
    void setup(){
        win=gtk_window_new(GTK_WINDOW_TOPLEVEL);
        gtk_window_set_title(GTK_WINDOW(win),"ANSI-X Studio    /    Public Preview 5.2");
        gtk_window_set_default_size(GTK_WINDOW(win),1240,810);gtk_window_set_decorated(GTK_WINDOW(win),TRUE);
        theme();
        auto root=box(true,0);gtk_container_add(GTK_CONTAINER(win),root);
        menus(root);widgets4(root);
        auto area=pack(root,box(false,0),true);tools(area);
        rail51=stripWidget51(area,true);
        auto center=pack(area,box(true,0),true);
        canvas=pack(center,gtk_drawing_area_new(),true);
        palette51=stripWidget51(center,false);
        gtk_widget_set_size_request(canvas,240,240);gtk_widget_set_can_focus(canvas,TRUE);
        sidebar=pack(area,box(false,0));gtk_widget_set_size_request(sidebar,panelWidth,-1);
        resizeGrip();
        auto right=pack(sidebar,box(true,0),true);
        auto scroll=pack(right,gtk_scrolled_window_new(nullptr,nullptr),true);
        gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),GTK_POLICY_NEVER,GTK_POLICY_AUTOMATIC);
        auto holder=box(true,0);gtk_container_add(GTK_CONTAINER(scroll),holder);cls(holder,"panel");
        panel=normal4=pack(holder,box(true,6));cls(panel,"panel");editorWidget4(holder);
        auto heading=[&](const char* t){auto v=pack(panel,gtk_label_new(t));cls(v,"heading");gtk_label_set_xalign(GTK_LABEL(v),0);return v;};
        navTitle=heading("Navigator");
        nav=pack(panel,gtk_drawing_area_new());margin(nav);gtk_widget_set_size_request(nav,-1,112);
        heading("Conversion");
        format=combo(panel,"Format",{"ANSI-16","ANSI-256"});
        sizeMenu=combo(panel,"Size",{"80 × Auto","79 × Auto","80 × 24","80 × 25","80 × 50","132 × Auto","160 × Auto","Custom"});
        custom=pack(panel,box());margin(custom);cw=pack(custom,gtk_spin_button_new_with_range(1,320,1),true);
        rh=pack(custom,gtk_spin_button_new_with_range(0,1000,1),true);
        tip51(cw,"Width in characters, from 1 to 320.");
        tip51(rh,"Rows from 1 to 1000. Use 0 for Auto. Limit 100,000 cells.");
        for(auto w:{cw,rh})connectSignal(w,"value-changed",G_CALLBACK(change),this);
        framing=combo(panel,"Framing",{"Fit","Fill","Stretch","Manual crop"});
        look=choices(panel,"Preset",presetNames);
        blocks=choices(panel,"Blocks",styleNames);
        family=choices(panel,"Use",customNames);
        heading("Adjustments");
        for(int i=0;i<3;i++)addSlider(panel,i);
        margin(button(panel,"Reset adjustments",Reset));
        paper=combo(panel,"Backdrop",{"Black","Gray","White"});
        margin(button(panel,"+   Advanced",Advanced));
        advancedPanel=pack(panel,box(true,6));
        connectSignal(advancedPanel,"size-allocate",G_CALLBACK(+[](W widget,GtkAllocation*,Studio* st){
            if(!st->reveal)return;
            st->reveal=false;
            auto parent=gtk_widget_get_ancestor(widget,GTK_TYPE_SCROLLED_WINDOW);
            auto scroll=gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(parent));
            gtk_adjustment_set_value(scroll,gtk_adjustment_get_upper(scroll));
        }),this);
        typeface=choices(advancedPanel,"Font",fontNames);
        pattern=choices(advancedPanel,"Dithering",patternNames);
        for(int i=3;i<sliderCount;i++){
            if(i==6)cls(pack(advancedPanel,gtk_label_new("Tone and detail")),"heading");
            addSlider(advancedPanel,i);
        }
        pack(panel,gtk_label_new(""),true);
        auto actions=pack(right,box(true,8));cls(actions,"actions");
        cls(button(actions,"Export ANSI-16",Export),"primary");auto lower=pack(actions,box(false,6));
        auto bothBtn=button(lower,"Export Both",Both);
        gtk_box_set_child_packing(GTK_BOX(lower),bothBtn,TRUE,TRUE,0,GTK_PACK_START);
        button(lower,"Settings",OutputMenu);
        auto footer=pack(root,box(false,0));
        cls(pack(footer,gtk_label_new("■")),"indicator");
        status=pack(footer,gtk_label_new("Open a picture to start."),true);cls(status,"status");
        gtk_label_set_ellipsize(GTK_LABEL(status),PANGO_ELLIPSIZE_END);gtk_label_set_xalign(GTK_LABEL(status),0);
        details=pack(footer,gtk_label_new(""));cls(details,"status");
        gtk_widget_add_events(nav,GDK_BUTTON_PRESS_MASK);
        connectSignal(nav,"button-press-event",G_CALLBACK(+[](W,GdkEventButton*,Studio* st)->gboolean{
            st->command(Original);return TRUE;
        }),this);
        connectSignal(win,"delete-event",G_CALLBACK(+[](W,GdkEvent*,Studio* st)->gboolean{return !st->exit4();}),this);
        connectSignal(win,"destroy",G_CALLBACK(+[](W,Studio* st){
            if(!st->prefs.empty()){
                try{storeFile(st->prefs,to_string(st->panelWidth)+" "+to_string(st->src.original?st->photo.rich:st->opt.rich)+" "+to_string(st->smart)+"\n",true);}
                catch(exception&){cerr<<"Could not save studio preferences.\n";}
            }
            if(st->blinkTimer)g_source_remove(st->blinkTimer);
            if(st->pending)g_source_remove(st->pending);
            st->pending=0;if(gtk_main_level())gtk_main_quit();
        }),this);
        connectSignal(win,"set-focus",G_CALLBACK(+[](GtkWindow*,W focus,Studio* st){
            for(int i=0;i<sliderCount;i++){
                auto context=gtk_widget_get_style_context(st->rows[i]);
                if(focus==st->sliders[i]||focus==st->fields[i])gtk_style_context_add_class(context,"adjusting");
                else gtk_style_context_remove_class(context,"adjusting");
            }
        }),this);
        connectSignal(win,"key-press-event",G_CALLBACK(key),this);
        connectSignal(win,"key-release-event",G_CALLBACK(+[](W,GdkEventKey* e,Studio* st)->gboolean{
            if(e->keyval==GDK_KEY_space){st->space=false;st->repaint();}
            return FALSE;
        }),this);
        connectSignal(win,"focus-out-event",G_CALLBACK(+[](W,GdkEventFocus*,Studio* st)->gboolean{
            st->space=false;st->repaint();return FALSE;
        }),this);
        gtk_drag_dest_set(canvas,GTK_DEST_DEFAULT_ALL,nullptr,0,GDK_ACTION_COPY);
        gtk_drag_dest_add_uri_targets(canvas);
        connectSignal(canvas,"drag-data-received",G_CALLBACK(+[](W,GdkDragContext*,gint,gint,GtkSelectionData* data,guint,guint,Studio* s){
            auto uris=gtk_selection_data_get_uris(data);
            for(int n=0;uris&&uris[n]&&s->pages.size()<32;n++){
                auto f=g_filename_from_uri(uris[n],nullptr,nullptr);
                if(f){s->openFile(f);g_free(f);}
            }
            g_strfreev(uris);
        }),this);
        for(auto w:{nav,canvas})connectSignal(w,"draw",G_CALLBACK(+[](W w,cairo_t* cr,Studio* st)->gboolean{
            st->draw(w,cr);return TRUE;
        }),this);
        gtk_widget_add_events(canvas,GDK_SCROLL_MASK|GDK_BUTTON_PRESS_MASK|GDK_BUTTON_RELEASE_MASK|GDK_POINTER_MOTION_MASK);
        connectSignal(canvas,"scroll-event",G_CALLBACK(+[](W,GdkEventScroll* e,Studio* st)->gboolean{
            st->command(e->direction==GDK_SCROLL_UP?Plus:Minus);return TRUE;
        }),this);
        connectSignal(canvas,"button-press-event",G_CALLBACK(+[](W w,GdkEventButton* e,Studio* st)->gboolean{
            gtk_widget_grab_focus(w);
            if(!st->src.w){st->choose(false);return TRUE;}
            if(e->button!=1&&e->button!=2)return FALSE;
            if(e->button==1&&st->pointer4(e->x,e->y,true))return TRUE;
            st->begin(e->x,e->y,e->button==2);return TRUE;
        }),this);
        connectSignal(canvas,"button-release-event",G_CALLBACK(+[](W,GdkEventButton* e,Studio* st)->gboolean{
            if(st->up4())return TRUE;
            if(st->dragging)st->motion(e->x,e->y);
            st->dragging=false;
            if(st->cropping)st->render();
            return TRUE;
        }),this);
        connectSignal(canvas,"motion-notify-event",G_CALLBACK(+[](W,GdkEventMotion* e,Studio* st)->gboolean{
            return st->motion(e->x,e->y);
        }),this);
        gtk_widget_show_all(win);sync();state();gtk_widget_grab_focus(canvas);
    }
    static void cursor(W w,const char* name){
        auto c=gdk_cursor_new_from_name(gtk_widget_get_display(w),name);
        gdk_window_set_cursor(gtk_widget_get_window(w),c);if(c)g_object_unref(c);
    }
    bool divider(double x,double y)const{
        return !cropping&&mode==Split&&frame.w&&abs(x-left-split*frame.bitmap.w*scale)<=16&&
               y>=top-12&&y<=top+frame.bitmap.h*scale+12;
    }
    int hit(double x,double y)const{
        if(!cropping||!src.w)return 0;
        auto box=crop.w?crop:Box{0,0,src.w,src.h};
        double l=left+box.x*scale,t=top+box.y*scale;
        return crop52::hit(x,y,l,t,l+box.w*scale,t+box.h*scale,9,crop.w!=0);
    }
    void begin(double x,double y,bool middle=false){
        sx=x;sy=y;dragging=true;prior=crop;
        handle=middle?-1:hit(x,y);
        moving=middle||!divider(x,y);
    }
    bool motion(double x,double y){
        if(pointer4(x,y,false))return true;
        if(!dragging){
            if(editing4){cursor(canvas,"crosshair");return false;}
            int edge=hit(x,y);
            if(hoverPart!=edge){hoverPart=edge;repaint();}
            cursor(canvas,!src.w?"pointer":cropping?(edge==16?"move":!edge?"crosshair":edge<=2?"ew-resize":edge==4||edge==8?"ns-resize":edge==5||edge==10?"nwse-resize":"nesw-resize"):
                divider(x,y)?"col-resize":"grab");
            return false;
        }
        if(cropping&&handle>=0){
            auto tx=[&](double a){return clamp(int(round((a-left)/scale)),0,src.w);};
            auto ty=[&](double a){return clamp(int(round((a-top)/scale)),0,src.h);};
            if(handle==16){
                crop.x=clamp(prior.x+int(round((x-sx)/scale)),0,src.w-prior.w);
                crop.y=clamp(prior.y+int(round((y-sy)/scale)),0,src.h-prior.h);
            }else if(handle){
                crop=crop52::resize(prior,handle,int(round((x-sx)/scale)),int(round((y-sy)/scale)),src.w,src.h);
            }else{
                int a=tx(sx),b=ty(sy);
                if(a!=tx(x)&&b!=ty(y))crop={min(a,tx(x)),min(b,ty(y)),abs(tx(x)-a),abs(ty(y)-b)};
            }
            cropLabel();
            if(crop.w&&!explicitCrop){explicitCrop=true;sync();}
            refresh();
        }else if(!moving&&frame.w)split=clamp((x-left)/(scale*frame.bitmap.w),.01,.99);
        else{panx+=x-sx;pany+=y-sy;sx=x;sy=y;}
        repaint();return true;
    }
};
}
#ifdef AX_GUI_TEST
#include "../tests/quality.h"
#include "gui_test.inc"
#endif
int main(int argc,char** argv){
    g_set_application_name("ANSI-X Studio");
    if(!gtk_init_check(&argc,&argv)){cerr<<"ANSI-X Studio requires a graphical session.\n";return 1;}
    installStudioIcons();
    Studio studio;
#ifndef AX_GUI_TEST
    if(auto path=g_find_program_in_path(argv[0])){
        studio.prefs=fs::absolute(path).parent_path()/"ansi-x.ini";g_free(path);
        int width=0;bool rich=false,smart=true;
        if(ifstream(studio.prefs)>>width>>rich>>smart){
            studio.panelWidth=clamp(width,280,430);studio.opt.rich=rich;studio.smart=smart;
        }
    }
#endif
    studio.setup();
#ifdef AX_GUI_TEST
    if(argc>=3&&!strcmp(argv[1],"--test"))return testStudio(studio,argc,argv);
#endif
    studio.recoveryRoot=studio.prefs.parent_path()/"recovery";studio.settings5();
    studio.reopen4();
    g_timeout_add(300000,[](gpointer p)->gboolean{static_cast<Studio*>(p)->recoverNow4();return G_SOURCE_CONTINUE;},&studio);
    for(int i=1;i<argc;i++)studio.openFile(fs::absolute(argv[i]));
    gtk_main();return 0;
}

static constexpr const char* toolNames51[8]={"Pencil","Eraser","Text","Picker","Select","Line","Box","Fill"};
static constexpr int custom51[8]={1,3,6,7,2,4,5,8};
void railDraw51(Surface& s,int h){
    railHits.clear();s.hits=&railHits;
    int step=clamp((h-48)/9,25,42);
    for(int i=0;i<8;i++)s.button(5,8+i*step,69,step-3,i+1,toolNames51[i],brush.tool==i&&!brush.pasting);
    s.button(5,8+8*step,69,step-3,60,"Canvas");
    s.button(5,8+9*step,69,step-3,61,"79 / 80",mark80);
}
void quick51(Surface& s,int span){
    paletteHits.clear();s.hits=&paletteHits;
    s.rect(0,0,span,70,s.bar);
    s.button(4,4,46,24,11,"FG",!brush.background);
    s.button(53,4,46,24,12,"BG",brush.background);
    int n=opt.rich?16:brush.background&&!opt.ice?8:16;
    int k=(brush.background?brush.ink.bg:brush.ink.fg);
    int size=min(40,(span-110)/n);
    for(int i=0;i<n;i++){
        int x=104+size*i,v=i+(opt.rich&&k<256?k/16*16:0);
        s.rect(x,4,size-2,24,palette(v,true));s.hit(x,4,size-2,24,100+v);
        s.border(x,4,size-2,24,k==v?s.cyan:s.edge);
    }
    if(keys51.strip){
        for(int i=0;i<10;i++){
            int x=span*i/10;
            s.button(x,33,span/10-1,25,700+i,"F"+to_string(i+1)+"    ");
            s.character(x+span/10-18,37,9,17,{uint8_t(keys51.codes[keys51.set][i]),11,0});
        }
    }
}
void runAction51(int id){
    try{
        auto f=frame4();if(!f)return;brush.clampTo(f->w,f->h);
        if(id==60)canvas51();
        if(id==61){
            mark80=!mark80;info4(mark80?"Column 80 highlighted. "+to_string(column51(*f))+" occupied rows. Canvas offers 79 columns.":"Column check off.");
        }
        if(id>=62&&id<=64)style51(id-62);
        if(id==65)layers51();
        if(id==66)find51();
        if(id==67)pasteText51();
        if(id==68||id==69){
            if(!brush.selection.w)info4("Drag a selection before flipping.");
            else{move51(*f,brush,0,0,id-67);commit4();}
        }
        if(id==70){keys51.tray=!keys51.tray;saveKeys51();}
        if(id==71)keyboard51Dialog();
        if(id==72){brush.fillSelection(f->w);commit4();}
        if(id==73){keys51.strip=!keys51.strip;saveKeys51();refresh4();}
        if(id>=700&&id<710){
            auto c=brush.ink;c.ch=uint8_t(keys51.codes[keys51.set][id-700]);brush.ink.ch=c.ch;
            brush.stroke[brush.cy*f->w+brush.cx]={c,brush.mask};brush.cx=min(f->w-1,brush.cx+1);commit4();
        }
    }catch(exception& e){error4(e.what());}
    paint4();
}
bool fn51(int n,bool ctrl){
    if(n==1&&(ctrl||!editing4||!keys51.profile)){
        if(current4<0)wiki5("index");
        else if(editing4)wiki5("workbench");
        else wiki5(inspectorHelp52()?"controls":"convert");
        return true;
    }
    if(editing4&&keys51.profile&&n<=10){runAction51(699+n);return true;}
    return false;
}
bool alt51(int ch){
    if(!editing4||keys51.profile!=2)return false;
    auto i=keys51.bindings.find(char(ch));if(i==string::npos)return false;
    editorAction4(custom51[i]);return true;
}
void reset51(){
    keys51.hidden=false;keys51.tray=true;keys51.strip=keys51.profile!=0;
    brush.details=false;advanced=false;mark80=false;panelWidth=300;saveKeys51();
#ifdef _WIN32
    side=true;scroll=0;
#else
    gtk_widget_set_size_request(sidebar,300,-1);gtk_widget_show(sidebar);
#endif
    zoom=0;refresh4();paint4();
}
bool inspectorHelp52(){
#ifdef _WIN32
    int id=keyboard51>=0&&keyboard51<int(targets.size())?targets[keyboard51].cmd:hot;
    return adjustmentId(id)||id==Format||id==Size||id==FitMode||id==Look||id==Blocks||
        id==Family||id==Paper||id==Typeface||id==PatternMenu||id==Advanced||id==Reset;
#else
    auto f=gtk_window_get_focus(GTK_WINDOW(win));
    for(auto item:{format,sizeMenu,framing,look,blocks,family,paper,typeface,pattern,cw,rh})
        if(f&&item&&(f==item||gtk_widget_is_ancestor(f,item)))return true;
    for(int i=0;i<sliderCount;++i)if(f&&(f==sliders[i]||f==fields[i]))return true;
    // A combo's inner button receives the pointer crossing events on some
    // themes. Check the visible inspector viewport when help is requested.
    auto viewport=gtk_widget_get_ancestor(panel,GTK_TYPE_SCROLLED_WINDOW);
    auto seat=gdk_display_get_default_seat(gtk_widget_get_display(win));
    auto device=seat?gdk_seat_get_pointer(seat):nullptr;
    if(!viewport||!gtk_widget_get_mapped(viewport)||!device)return false;
    int x,y,localX,localY;
    gdk_window_get_device_position(gtk_widget_get_window(win),device,&x,&y,nullptr);
    return gtk_widget_translate_coordinates(win,viewport,x,y,&localX,&localY)&&
           localX>=0&&localY>=0&&localX<gtk_widget_get_allocated_width(viewport)&&
           localY<gtk_widget_get_allocated_height(viewport);
#endif
}
string hintFor51(int id){
#ifdef _WIN32
    if(int sliderId=adjustmentId(id))return sliderHint(sliderId-Bright);
#endif
    switch(id){
    case TerminalCommand:return "Preview the caller screen. Check wrapping, speed and colors (Ctrl+T).";
    case New51:return "Start a blank ANSI screen (Ctrl+N).";
    case Profile51:return "Choose a keyboard profile (Ctrl+J).";
    case Full:return "Toggle full screen (F11).";
    case About:return "See the installed Studio version.";
    case Convert4:return "Convert a picture to ANSI. Adjust the crop, size and colors.";
    case Edit4:return "Draw or change individual characters, colors and layers.";
    case Enhance5:return "Preview new colors and shading (Ctrl+M). Apply keeps the changes and Cancel leaves the artwork alone.";
    case ColorsView:return "Compare ANSI-16, ANSI-256 and 24-Bit (Ctrl+D) without changing the output format.";
    case RGB24:return "Choose 24-Bit RGB colors. Callers need a TrueColor terminal.";
    case Rich:return "Choose ANSI-256 output. Use Enhance to add new shades to existing art.";
    case Open:return "Open a picture, ANSI screen or project (Ctrl+O).";
    case Ansi:return "View the output alone.";
    case Original:return "Inspect the original source.";
    case Split:return "Drag the divider to compare the source and the output.";
    case PairView:return "Show the source next to the output.";
    case Grid:return "Show or hide the character grid (Ctrl+G).";
    case OutputMenu:return "Set the format, picture filename, suffix and SAUCE (Ctrl+Shift+S).";
    case ExportAll:return "Export all three ANSI formats using the original image name. (Ctrl+Shift+E)";
    case Export:return "Write the selected output to a file (Ctrl+E).";
    case Batch4:return "Convert pictures or enhance a folder of ANSI screens.";
    case Save4:return "Save this document (Ctrl+S). Save an AXP project to keep layers.";
    case Undo:return "Undo the last change (Ctrl+Z).";
    case Redo:return "Redo the last undone change (Ctrl+Y).";
    case Actual:return "View at actual size (Ctrl+1).";
    case Plus:return "Zoom in on the artwork.";
    case Minus:return "Zoom out to see more.";
    case Hand:return "Pan the picture (H).";
    case Side:return "Show or hide panels (Tab).";
    case Advanced:return "Show or hide font, dithering, tone and detail controls.";
    case Reset:return "Reset all 11 sliders. Keep the size, crop, backdrop and output format.";
#ifdef _WIN32
    case Classic:case Format:
#else
    case Small:
#endif
        return conversionHint("Format");
#ifdef _WIN32
    case Size:return conversionHint("Size");
    case Blocks:return conversionHint("Blocks");
    case Family:return conversionHint("Use");
    case Paper:return conversionHint("Backdrop");
    case FitMode:return conversionHint("Framing");
    case Look:return conversionHint("Preset");
    case Typeface:return conversionHint("Font");
    case PatternMenu:return conversionHint("Dithering");
    case CropTool:
#else
    case Crop:
#endif
        return "Crop (C). Drag a side for width, top or bottom for height, or a corner for both.";
#ifdef _WIN32
    case FitZoom:
#else
    case FitView:
#endif
        return "Fit the artwork to the window (Ctrl+0).";
    default:return {};
    }
}
static string editTip51(int id){
    static const char* tip[]={"","Drag to draw with the current ink.","Restore a previous cell or clear it.","Click a cell and type. Insert toggles insert mode.","Pick a character and its colors from the screen.","Drag or use Shift + arrows to select. Arrows move the selection.","Drag to draw a line or draw with arrow keys.","Drag to draw a border or divider.","Click to fill a connected region."};
    if(id>=1&&id<=8)return tip[id];
    if(id>=100&&id<356)return "Choose color "+to_string(id-100)+" for the current ink or background.";
    if(id>=400&&id<656)return "Select CP437 character "+to_string(id-400)+".";
    if(id>=700)return "Insert this F-key character at the cursor.";
    switch(id){
    case 9:return "Remove edits to reveal the layer below.";
    case 10:return "Replace cells with spaces in the current background.";
    case 13:case 14:return "Browse available colors.";
    case 26:return "Add or remove this color from Favorites.";
    case 30:case 31:return "Browse the next or previous 32 characters.";
    case 32:return "Jump to the CP437 block characters.";
    case 52:return "Erase selected cells (Delete).";
    case 53:return "Paste all cells including spaces.";
    case 54:return "Skip spaces when pasting.";
    case 60:return "Resize, trim or align without resampling characters.";
    case 61:return "Highlight column 80 and check for possible wrapping.";
    case 62:return "Place text, change typing options or load a style.";
    case 63:return "Set line weight, title, fill and shadows.";
    case 64:return "Set a fill pattern and preview protected areas.";
    case 65:return "Manage named artwork layers and their effects.";
    case 66:return "Replace text or change case in the selection or screen.";
    case 67:return "Paste plain text from the system clipboard.";
    case 68:case 69:return "Flip the selected cells and mirror supported CP437 characters.";
    case 70:return "Show or hide the character tray.";
    case 71:return "Choose keys, customize character sets or import a profile.";
    case 73:return "Show or hide the F-key strip.";
    case 11:case 12:return "Choose whether swatches change foreground or background.";
    case 15:return "Set blinking for the current ink.";
    case 16:return "Show layers, palette options and keyboard profiles.";
    case 50:return "Copy selected cells (Ctrl+C).";
    case 51:return "Paste selected cells (Ctrl+V). Enter places them.";
    case 55:return "Toggle visibility of manual edits for display and export.";
    default:if(id>=20&&id<=25)return "Filter the available ink colors.";return id>=40&&id<=43?"Toggle this attribute when drawing.":"";
    }
}

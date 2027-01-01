Keys51 keys51;
Style51 typeStyle,boxStyle,fillStyle;
bool mark80=false;
Sheet copied51;
bool hasSheet=false;
string hint51;
#ifndef _WIN32
W strip51{},rail51{},palette51{};
#else
int keyboard51=-1;
#endif
vector<Surface::Hit> railHits,paletteHits;
static constexpr const char* richTip="Using the closest ANSI-256 colors. Choose Enhance to try new shades.";
void changed51(Options next){
    history4();opt=move(next);brush.stop();refresh4();
}
void form51(Form51& t,string topic="workbench"){
    t.help=[&]{wiki5(topic);};run5(t);
}
void pickRGB(int& ink){
    Form51 t(brush.background?"BACKGROUND COLOR":"FOREGROUND COLOR",
             "Pick a swatch or enter RGB or HEX. Apply chooses the color. Esc cancels.");
    int color=rgbTag|int(palette(ink,true));
    auto channel=[&](int shift){return (color>>shift)&255;};
    string last=hexColor(color);
    t.field("HEX",last,"Enter six hexadecimal digits, for example #34C7A4.",-1,7);
    for(int i=0;i<3;++i)t.number(i==0?"Red":i==1?"Green":"Blue",channel(16-i*8),0,255,"Enter a channel from 0 to 255.");
    t.preview=[&]{
        auto& hex=t.rows[0].value;
        if(hex!=last){
            int next=parseHex(hex);
            if(next<0)throw runtime_error("Enter a six-digit color, for example #34C7A4.");
            color=next;
            for(int i=0;i<3;i++)t.rows[i+1].value=to_string(channel(16-i*8));
        }else{
            color=direct(t.value(1),t.value(2),t.value(3));hex=hexColor(color);
        }
        last=hex;
    };
    t.overlay=[&](Surface& s){
        s.rect(30,80,294,140,palette(ink,true));s.rect(340,80,294,140,palette(color,true));
        s.text(30,228,294,28,"Current   "+hexColor(palette(ink,true)),s.ink);
        s.text(340,228,294,28,"New   "+hexColor(color),s.ink);
        for(int i=0;i<96;i++){
            int x=30+i%16*38,y=274+i/16*42;
            int v=i<80?16+int(i*215/79):232+(i-80)*23/15;
            s.rect(x,y,36,40,palette(v,true));s.hit(x,y,36,40,100+i);
        }
    };
    t.extra=[&](int i){
        for(int j=0;j<3;++j)t.rows[j+1].value=to_string(channel(16-j*8));
        t.rows[0].value=hexColor(palette(i<80?16+i*215/79:232+(i-80)*23/15,true));last.clear();
    };
    form51(t);
    if(t.accepted)ink=color;
}
void new51(){
    Form51 t("NEW ANSI ARTWORK","Start with an empty screen. You can change the canvas size later.");
    t.ok="Create";
    t.choice("Size",0,{"80 x 25","80 x 24","80 x 43","80 x 50","79 x 25","132 x 43","Custom"},"Choose Custom to use the column and row fields.");
    t.number("Custom columns",80,1,320,"Width in character cells");
    t.number("Custom rows",25,1,1000,"Maximum of 100,000 cells");
    t.choice("Format",0,{"ANSI-16","ANSI-256","iCE","24-Bit"},"iCE uses bright backgrounds instead of blinking.");
    t.number("Background",0,0,255,"Enter a palette index. The preview uses the closest available background.");
    t.choice("Font",0,{fontNames,fontNames+5},"Preview font. ANSI files store characters and colors.");
    Page4 freshPage;
    t.preview=[&]{
        int w[]={80,80,80,80,79,132,t.value(1)},h[]={25,24,43,50,25,43,t.value(2)},n=t.value(0);
        freshPage=blank51(w[n],h[n],t.value(3),t.value(4),t.value(5));
        t.frame=convert(*freshPage.image,freshPage.opts);
    };
    form51(t);
    if(t.accepted)add4(move(freshPage),false);
}
void canvas51(){
    auto activeFrame=frame4();if(!activeFrame)return;
    // Keep the cell grid stable if a background render finishes during the modal preview.
    Frame snapshot;snapshot.w=activeFrame->w;snapshot.h=activeFrame->h;
    snapshot.rich=activeFrame->rich;snapshot.cells=activeFrame->cells;
    auto f=&snapshot;
    auto box=bounds51(*f);
    Form51 t("CANVAS   /   KEEP CHARACTER GRID","Arrows change the setting. Occupied cells outside the preview need confirmation.");
    t.choice("Action",0,{"Resize","Insert row","Delete row","Insert column","Delete column","Trim edges","Align artwork","Add margins","79 columns","80 columns","80 x 24","80 x 25","80 x 50"},"Row and column commands use the cursor position.");
    t.number("Columns",f->w,1,320,"New width for Resize");
    t.number("Rows",f->h,1,1000,"New height for Resize");
    t.choice("Anchor",0,{"Top left","Top","Top right","Left","Center","Right","Bottom left","Bottom","Bottom right"},"Choose which part of the grid stays in place.");
    for(auto k:{"Left","Right","Top","Bottom"})t.number(string(k)+" margin",0,0,320,"Used with Add margins");
    Options next;int lost=0;
    t.preview=[&]{
        int n=t.value(0),a=t.value(3);
        Canvas51 c{f->w,f->h};
        if(!n||n>=8){
            c.w=!n?t.value(1):n==8?79:80;
            c.h=!n?t.value(2):n<10?f->h:n==10?24:n==11?25:50;
            c.dx=(c.w-f->w)*(a%3)/2;c.dy=(c.h-f->h)*(a/3)/2;
        }else if(n<=4){
            c.delta=n%2?1:-1;
            if(n<=2){c.row=brush.cy;c.h+=c.delta;}else{c.col=brush.cx;c.w+=c.delta;}
        }else if(n==5)c={box.w,box.h,-box.x,-box.y};
        else if(n==6){c.dx=(c.w-box.w)*(a%3)/2-box.x;c.dy=(c.h-box.h)*(a/3)/2-box.y;}
        else c={f->w+t.value(4)+t.value(5),f->h+t.value(6)+t.value(7),t.value(4),t.value(6)};
        next=opt;lost=c.apply(image4(),next);
        t.frame=convert(image4(),next);
        t.note=lost?"Warning! This cuts "+to_string(lost)+" source cells or layer marks.":"Occupied cells in column 80    "+to_string(column51(t.frame));
    };
    form51(t);
    if(t.accepted&&t.value(0)==0&&t.value(1)==f->w&&t.value(2)==f->h)return;
    if(t.accepted&&(!lost||ask4("Cut occupied cells or layer marks outside the new canvas? No keeps the current size."))){
        zoom=0;changed51(move(next));
    }
}
void layers51(){
    auto activeFrame=frame4();if(!activeFrame)return;
    // Keep the cell grid stable if a background render finishes during the modal preview.
    Frame snapshot;snapshot.w=activeFrame->w;snapshot.h=activeFrame->h;
    snapshot.rich=activeFrame->rich;snapshot.cells=activeFrame->cells;
    auto f=&snapshot;
    auto key=gridKey(geometry(image4(),opt));auto originalBook=bookAt(opt,key);
    Form51 t("ADVANCED   /   ARTWORK LAYERS","Layer 1 is at the bottom. Blank positions on a new layer are transparent.");
    vector<string> labels;
    for(auto& s:originalBook.sheets)labels.push_back(to_string(labels.size()+1)+"   "+s.name+(s.shown?"":"  [off]")+(s.locked?"  [lock]":""));
    t.choice("Layer",originalBook.index,labels,"Choose a layer and Apply to edit it.");
    t.choice("Action",0,{"Select","New above","Rename","Show / hide","Lock / unlock","Move up","Move down","Duplicate","Delete","Merge down","Flatten visible","Move cells","Copy layer","Paste layer","Set effect"},"Actions are previewed. Apply commits one undoable change.");
    t.field("Name","","Used for New above or Rename");
    t.choice("Direction",0,{"Right","Left","Up","Down"},"Use with Move cells");
    t.number("Distance",1,1,1000,"Move a whole layer by this number of cells");
    t.choice("Layer effect",0,{looks5,looks5+8},"Choose Set effect. Original clears the effect.");
    t.toggle("Isolate preview",false,"Preview this layer over the source without other layers.");
    t.toggle("Layer thumbnails",false,"Show up to six layers. Click a thumbnail to select it.");
    t.overlay=[&](Surface& s){
        if(!t.value(7))return;
        int n=int(originalBook.sheets.size()),first=clamp(t.value(0)-2,0,max(0,n-6));
        for(int j=first;j<min(first+6,n);j++){
            int x=673+((j-first)%3)*135,y=356+(j-first)/3*97;
            auto& sheet=originalBook.sheets[j];s.rect(x,y,130,92,s.base);
            for(auto& [pos,patch]:*sheet.marks){
                auto c=patch.cell;int a=(pos%f->w)*126/f->w,b=(pos/f->w)*66/f->h;
                s.rect(x+2+a,y+2+b,max(1,126/f->w),max(1,66/f->h),palette(c.ch==32?c.bg:c.fg,true));
            }
            s.text(x,y+68,130,22,sheet.name,s.ink);s.border(x,y,130,92,t.value(0)==j?s.cyan:s.edge);
            s.hit(x,y,130,92,100+j);
        }
    };
    t.extra=[&](int j){t.rows[0].index=j;t.rows[1].index=0;};
    Options next;int action=0;
    t.preview=[&]{
        auto b=originalBook;next=opt;
        int i=b.index=t.value(0);action=t.value(1);
        auto& sh=b.current();auto name=t.rows[2].value;
        if(action==1||action==7||action==13){
            Sheet fresh;
            if(action==7){fresh=sh;fresh.name+=" copy";fresh.name.resize(min(size_t(64),fresh.name.size()));}
            else if(action==13){
                if(!hasSheet)throw runtime_error("Copy a layer first.");
                fresh=copied51;
                if(copyW!=f->w||copyH!=f->h)throw runtime_error("Paste into a canvas of the same dimensions.");
            }else fresh.name=name.empty()?"Layer "+to_string(b.sheets.size()+1):name;
            b.sheets.insert(b.sheets.begin()+i+1,fresh);b.index++;
        }
        if(action==2){if(name.empty())throw runtime_error("Enter a name.");sh.name=name;}
        if(action==3)sh.shown=!sh.shown;
        if(action==4)sh.locked=!sh.locked;
        if(action==5||action==6){
            int j=i+(action==5?1:-1);
            if(j<0||j>=int(b.sheets.size()))throw runtime_error("Layer already at the edge.");
            swap(b.sheets[i],b.sheets[j]);b.index=j;
        }
        if(action==8){
            editable(sh);
            if(b.sheets.size()==1)throw runtime_error("Keep one editable layer.");
            b.sheets.erase(b.sheets.begin()+i);b.index=max(0,i-1);
        }
        if(action==9)merge51(b,i,opt);
        if(action==10){
            auto g=make_shared<ArtworkGrid>();g->w=f->w;g->h=f->h;g->cells=f->cells;g->rich=opt.rich;g->ice=opt.ice;
            b=Book{};b.base=g;next.effects.reset();
        }
        if(action==11){
            int d=t.value(3),v=t.value(4)*(d%2?-1:1);
            shiftLayer51(sh,f->w,f->h,d<2?v:0,d>=2?v:0);
        }
        if(action==14){editable(sh);sh.effect=t.value(5);}
        setBook(next,key,b);
        auto preview=next;
        if(t.value(6)){for(int j=0;j<int(b.sheets.size());j++)b.sheets[j].shown=j==b.index;setBook(preview,key,b);}
        t.frame=convert(image4(),preview);
        t.note="Selected   "+b.current().name+"     |     "+to_string(b.current().marks->size())+" marks     |     "+looks5[b.current().effect]+
            (b.current().shown?"     Visible":"     Hidden")+(b.current().locked?"     Locked":"");
    };
    form51(t);
    if(!t.accepted)return;
    if(action==12){copied51=originalBook.sheets[t.value(0)];copyW=f->w;copyH=f->h;hasSheet=true;info4("Layer copied. Choose Paste layer in a matching document.");return;}
    if(action==10&&!ask4("Flatten visible artwork? Hidden layers and editable effects will be removed from this canvas."))return;
    changed51(move(next));
}
int copyW=0,copyH=0;
void keyboard51Dialog(){
    Form51 t("KEYBOARD PROFILES","Classic and Custom use F1-F10 for drawing. Press Ctrl+F1 for help.");
    auto keys=keys51;
    t.choice("Profile",keys.profile,{"Studio","Classic ANSI","Custom"},"Studio uses F1 for help. Classic turns the reference strip on.");
    t.choice("F-key set",keys.set,{"Single lines","Double lines","Shades","Mixed lines"},"Press Ctrl+K to cycle the active set while editing.");
    t.toggle("Reference strip",keys.strip,"Show the F-key reference below the canvas.");
    t.field("Tool letters",keys.bindings,"Custom order    Pencil, Text, Line, Box, Eraser, Picker, Select, Fill. Use Alt + letter.",-1,8);
    for(int i=0;i<10;i++)t.number("F"+to_string(i+1),keys.codes[keys.set][i],32,255,"CP437 character number, 32 through 255");
    t.actions={"Import","Export","Reset"};
    auto show=[&]{
        t.rows[0].index=keys.profile;t.rows[1].index=keys.set;t.rows[2].index=keys.strip;t.rows[3].value=keys.bindings;
        for(int i=0;i<10;i++)t.rows[4+i].value=to_string(keys.codes[keys.set][i]);
    };
    t.preview=[&]{
        if(t.value(0)!=keys.profile){keys.profile=t.value(0);t.rows[2].index=keys.profile!=0;}
        keys.strip=t.value(2)!=0;keys.bindings=t.rows[3].value;
        for(auto& c:keys.bindings)c=char(toupper(uint8_t(c)));
        for(int i=0;i<10;i++)keys.codes[keys.set][i]=t.value(4+i);
        if(keys.set!=t.value(1)){keys.set=t.value(1);show();}
        keys.bytes();
        auto d=blank51(20,2,0,0,0);Painter p;
        for(int i=0;i<10;i++){
            p.stroke[i*2]={{uint8_t('0'+(i+1)%10),8,0},15};
            p.stroke[20+i*2]={{uint8_t(keys.codes[keys.set][i]),11,0},15};
        }
        p.commit(geometry(*d.image,d.opts),d.opts,false);t.frame=convert(*d.image,d.opts);
    };
    t.extra=[&](int id){
        if(id==2){keys={};show();return;}
        if(id==0){auto path=pick4("Import keyboard profile","axkeys",false);if(!path.empty()){keys.load(read4(path,4096));show();}}
        else {t.preview();auto path=pick4("Export keyboard profile","axkeys",true);if(!path.empty())writeWithBackup(path,keys.bytes(),store4);}
    };
    form51(t,"keys");
    if(t.accepted){keys51=keys;saveKeys51();refresh4();}
}
void saveKeys51(){
    try{auto path=root5()/"workspace.axkeys";store4(path,keys51.bytes(),fs::exists(path));}
    catch(...){info4("Workspace settings could not be saved in this folder.");}
}
void readKeys51(){
    try{keys51.load(read4(root5()/"workspace.axkeys",4096));}catch(...){keys51={};}
}
void style51(int which){
    auto activeFrame=frame4();if(!activeFrame)return;
    // Keep the cell grid stable if a background render finishes during the modal preview.
    Frame snapshot;snapshot.w=activeFrame->w;snapshot.h=activeFrame->h;
    snapshot.rich=activeFrame->rich;snapshot.cells=activeFrame->cells;
    auto f=&snapshot;
    bool txt=which==0,box=which==1;
    auto& target=txt?typeStyle:box?boxStyle:fillStyle;
    auto initial=target;
    Form51 t(txt?"TEXT   /   PLACE OR TYPE":box?"BORDERS   /   DRAW A BOX":"FILL   /   PATTERNS AND GRADIENTS",
        "Preview on this selection or at the cursor. Use the last setting to apply to the canvas now.");
    vector<string> patterns={"Solid","Horizontal","Vertical","Diagonal","Radial","Alternating","Light shade","Medium shade","Dark shade","Starfield","Copied pattern","Repeating text"};
    if(txt||box)patterns.resize(6);
    t.choice("Style",initial.pattern,patterns,"Gradients blend the foreground toward the second color.");
    t.number("Second color",initial.second,0,255,"Palette index for the other end of a gradient, alternating color or box interior");
    if(txt){
        t.field("Text","","Place a label here or type directly on the canvas.",-1,240);
        t.toggle("Insert",initial.insert,"Shift characters right when typing. Insert toggles this on the canvas.");
        t.toggle("Keep colors",initial.keep,"Preserve existing colors when typing plain text.");
        t.toggle("Wrap",initial.wrap,"Wrap at the right edge of the selection or screen.");
        t.toggle("Vertical",initial.vertical,"Place letters from top to bottom.");
        t.toggle("Block letters",initial.large,"Draw each letter with CP437 blocks, 8 columns by 16 rows.");
        t.number("Spacing",initial.spacing,0,8,"Extra cells between letters");
        t.number("Hotkey ink",initial.accent,0,255,"Color immediately after an opening bracket. Zero turns this off.");
    }else if(box){
        t.choice("Lines",initial.weight,{"Single","Double","Double across","Double down","Ink character"},"Use Ink character for a solid block or CP437 pattern.");
        t.toggle("Intersections",initial.join,"Connect at existing line crossings.");
        t.toggle("Fill interior",initial.solid,"Use the current character and the second color inside the box.");
        t.field("Title",initial.title,"Place a title along the upper border.");
        t.toggle("Bevel",initial.bevel,"Use the second color on the right and bottom edges.");
    }else{
        t.choice("Change",initial.parts,{"Full cell","Foreground","Background","Character"},"Choose which attributes to match and change.");
        t.toggle("Contiguous",initial.connected,"Fill the connected area only. Turn off to match across the selection.");
        t.toggle("Protect",initial.protect,"Skip protected text, commands, blink and marked regions.");
        t.number("Tolerance",initial.tolerance,0,100,"Zero matches the exact color.");
        t.number("Star density",initial.density,0,100,"Percentage of matched cells to scatter stars over.");
        t.field("Pattern text",initial.title,"For Repeating text, enter a pattern such as .:+");
    }
    int align=-1,shadow=-1;
    if(txt||box){
        align=t.choice("Alignment",initial.align,{"Left","Center","Right"},"Align placed text or the box title.");
        shadow=t.toggle("Shadow",initial.shadow,"Add a shaded offset below and to the right.");
    }
    int now=t.toggle("Apply now",txt||brush.selection.w,"Off saves tool settings only. On draws the preview.");
    t.actions={"Load style","Save style","Reset"};
    auto style=initial;Painter draft;
    t.preview=[&]{
        style.pattern=t.value(0);style.second=t.value(1);
        if(txt||box){style.align=t.value(align);style.shadow=t.value(shadow)!=0;}
        draft=brush;draft.stop();draft.selection=brush.selection;
        if(txt){
            style.insert=t.value(3)!=0;style.keep=t.value(4)!=0;style.wrap=t.value(5)!=0;style.vertical=t.value(6)!=0;
            style.large=t.value(7)!=0;style.spacing=t.value(8);style.accent=t.value(9);
            type51(*f,draft,style,t.rows[2].value,true);
        }else if(box){
            style.weight=t.value(2);style.join=t.value(3)!=0;style.solid=t.value(4)!=0;style.title=t.rows[5].value;style.bevel=t.value(6)!=0;
            box51(*f,draft,brush.selection.w?brush.selection:Box{brush.cx,brush.cy,min(20,f->w-brush.cx),min(6,f->h-brush.cy)},style);
        }else{
            style.parts=t.value(2);style.connected=t.value(3)!=0;style.protect=t.value(4)!=0;
            style.tolerance=t.value(5);style.density=t.value(6);style.title=t.rows[7].value;flood51(*f,draft,style,opt,clipboard4);
        }
        auto preview=opt;auto p=draft;p.commit(geometry(image4(),opt),preview,false);t.frame=convert(image4(),preview);
        t.note=to_string(draft.stroke.size())+" cells in preview. "+(t.value(now)?"Apply draws these cells.":"Apply saves tool settings only.");
    };
    t.extra=[&](int id){
        if(id==1){
            t.preview();Stream4 s;s.magic("AXSTYLE"+to_string(which));style.stream(s);
            auto path=pick4("Save favorite style","axstyle",true);if(!path.empty())writeWithBackup(path,s.data,store4);
        }else{
            Style51 other;
            if(!id){
                auto path=pick4("Load favorite style","axstyle",false);if(path.empty())return;
                Stream4 s(read4(path,4096));s.magic("AXSTYLE"+to_string(which));other.stream(s);s.end();
                require4(which==2||other.pattern<=5);
            }
            auto put=[&](int i,int v){if(t.rows[i].list.empty())t.rows[i].value=to_string(v);else t.rows[i].index=v;};
            put(0,other.pattern);put(1,other.second);
            if(txt||box){put(align,other.align);put(shadow,other.shadow);}
            if(txt){put(3,other.insert);put(4,other.keep);put(5,other.wrap);put(6,other.vertical);put(7,other.large);put(8,other.spacing);put(9,other.accent);}
            else if(box){put(2,other.weight);put(3,other.join);put(4,other.solid);t.rows[5].value=other.title;put(6,other.bevel);}
            else{put(2,other.parts);put(3,other.connected);put(4,other.protect);put(5,other.tolerance);put(6,other.density);t.rows[7].value=other.title;}
        }
    };
    form51(t);
    if(!t.accepted)return;
    target=style;
    if(t.value(now)){brush=move(draft);commit4();}
    brush.tool=txt?Type:box?DrawBox:Flood;paint4();
}
void find51(){
    auto activeFrame=frame4();if(!activeFrame)return;
    // Keep the cell grid stable if a background render finishes during the modal preview.
    Frame snapshot;snapshot.w=activeFrame->w;snapshot.h=activeFrame->h;
    snapshot.rich=activeFrame->rich;snapshot.cells=activeFrame->cells;
    auto f=&snapshot;
    Form51 t("FIND AND REPLACE TEXT","Search the selection or the entire screen. Colors and blink stay in place.");
    t.choice("Operation",0,{"Replace all","Uppercase","Lowercase"},"Replacement is case sensitive and stays within each row.");
    t.field("Find","","Enter text to match",-1,320);t.field("Replace with","","Leave blank to remove the text",-1,320);
    t.focus=1;Painter p;
    t.preview=[&]{
        p=brush;p.stroke.clear();replace51(*f,p,t.rows[1].value,t.rows[2].value,t.value(0));
        auto preview=opt;auto q=p;q.commit(geometry(image4(),opt),preview,false);
        t.frame=convert(image4(),preview);t.note=to_string(p.stroke.size())+" changed characters";
    };
    form51(t);
    if(t.accepted){brush.stroke=move(p.stroke);commit4();}
}
void pasteText51(){
    string data;
#ifdef _WIN32
    if(OpenClipboard(w)){
        auto h=GetClipboardData(CF_UNICODETEXT);
        if(h)if(auto ptr=(LPCWSTR)GlobalLock(h)){
            int n=WideCharToMultiByte(437,0,ptr,-1,nullptr,0,nullptr,nullptr);
            if(n>0&&n<=100001){data.resize(n);WideCharToMultiByte(437,0,ptr,-1,data.data(),n,nullptr,nullptr);data.pop_back();}
            GlobalUnlock(h);
        }
        CloseClipboard();
    }
#else
    auto text=gtk_clipboard_wait_for_text(gtk_clipboard_get(GDK_SELECTION_CLIPBOARD));
    if(text){
        auto bytes=g_convert_with_fallback(text,-1,"CP437","UTF-8","?",nullptr,nullptr,nullptr);
        if(bytes){data=bytes;g_free(bytes);}g_free(text);
    }
#endif
    if(data.empty()||data.size()>100000)throw runtime_error("Copy plain text first, up to 100,000 bytes.");
    type51(*frame4(),brush,typeStyle,data,true);commit4();
}

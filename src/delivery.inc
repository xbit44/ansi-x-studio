void Delivery::validate() const {
    if(format<0||format>SpitfireCLR||profile<0||profile>2)throw runtime_error("Choose a format and profile.");
    if(suffix.empty()||suffix.size()>32||suffix.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=string::npos)
        throw runtime_error("Use 1 to 32 letters, numbers, hyphens or underscores for the ANSI-256 suffix.");
    auto valid=[](const string& s,size_t limit){
        return s.size()<=limit&&all_of(s.begin(),s.end(),[](char c){return c>=32&&c<=126;});
    };
    if(!valid(title,35)||!valid(author,20)||!valid(group,20))
        throw runtime_error("Use plain ASCII for SAUCE. Title allows 35 characters, author and group allow 20 each.");
}
filesystem::path pairedPath(const filesystem::path& path,const Delivery& d){
    auto name=path.stem();name+=d.suffix;name+=".ans";return path.parent_path()/name;
}
void validateTarget(const filesystem::path& p,const filesystem::path& src,int format,const filesystem::path& first){
    namespace fs=filesystem;
    if(extensionOf(p)!=extensions[format]&&!(format==CurrentANSI&&extensionOf(p)==".clr")&&!(format==IceANSI&&extensionOf(p)==".ice"))
        throw runtime_error(string("Choose a filename ending in ")+extensions[format]+".");
    if(!fs::is_directory(fs::absolute(p).parent_path()))throw runtime_error("Choose an existing output directory.");
    if(fs::exists(p)&&(!fs::is_regular_file(p)||(!src.empty()&&fs::exists(src)&&fs::equivalent(p,src))))
        throw runtime_error("Choose a different file. The original is protected.");
    if(!first.empty()){
        auto a=fs::weakly_canonical(fs::absolute(first)),b=fs::weakly_canonical(fs::absolute(p));
#ifdef _WIN32
        bool same=_wcsicmp(a.c_str(),b.c_str())==0;
#else
        bool same=a==b;
#endif
        if(same||(fs::exists(p)&&fs::exists(first)&&fs::equivalent(p,first)))
            throw runtime_error("Choose different filenames for the two color versions.");
    }
}
namespace {
string ansiBytes(const Frame& frame,const Delivery& d,vector<size_t>* ends=nullptr){
    string raw="\033[0m";
    bool ice=d.format==IceANSI;
    if(ice)raw+="\033[?33h";
    if(d.clear)raw+="\033[2J";
    if(d.home)raw+="\033[H";
    int fg=frame.rich==True24?-1:7,bg=frame.rich==True24?-1:0;bool blinking=false;
    raw.reserve(frame.cells.size()*4);
    for(int y=0;y<frame.h;y++){
        if(y&&frame.w<80)raw+="\r\n";
        for(int x=0;x<frame.w;x++){
            auto [ch,f,b,blink]=frame.cells[y*frame.w+x];
            if(ch<32&&ch!=2&&ch!=3)throw runtime_error("BIN contains control characters. Save as BIN or PNG to preserve those cells.");
            bool ink=ch!=32||blink,paper=ch!=219||blink;
            string seq;
            auto code=[&](int v){if(!seq.empty())seq+=';';seq+=to_string(v);};
            if(frame.rich==True24&&d.mixed){
                // Keep indexed ANSI attributes distinct from literal RGB, including
                // RGB values which happen to equal a classic palette color.
                const bool changeFg=!d.optimize||fg!=f,changeBg=!d.optimize||bg!=b;
                auto bright=[](int v){return v>=8&&v<16;};
                if(changeFg){
                    if(bright(fg)!=bright(f))code(bright(f)?1:22);
                    if(f<16)code(30+ansiOrder[f&7]);
                }
                if(changeBg&&b<16)code((b<8?40:100)+ansiOrder[b&7]);
                if(blink!=blinking)code(blink?5:25);
                if(!seq.empty()){raw+="\033["+seq+'m';seq.clear();}
                auto ct=[&](int plane,int value){
                    auto p=palette(value,true);
                    raw+="\033["+to_string(plane)+";"+to_string(p>>16)+";"+
                         to_string((p>>8)&255)+";"+to_string(p&255)+"t";
                };
                if(changeFg&&f>=16)ct(1,f);
                if(changeBg&&b>=16)ct(0,b);
                fg=f;bg=b;blinking=blink;
            }else if(frame.rich==True24){
                auto rgb=[&](int key,int value){
                    auto p=palette(value,true);code(key);code(2);code(p>>16);code((p>>8)&255);code(p&255);
                };
                if(!d.optimize||fg!=f){rgb(38,f);fg=f;}
                if(!d.optimize||bg!=b){rgb(48,b);bg=b;}
            }else if(frame.rich){
                if(!d.optimize||(ink&&fg!=f)){code(38);code(5);code(f);fg=f;}
                if(!d.optimize||(paper&&bg!=b)){code(48);code(5);code(b);bg=b;}
            }else{
                if(!d.optimize||(ink&&fg>=8&&f<8)||(paper&&bg>=8&&b<8)||(blinking&&!blink)){code(0);fg=7;bg=0;blinking=false;}
                if(!d.optimize||ink){
                    if(f>=8&&fg<8)code(1);
                    if(!d.optimize||((fg^f)&7))code(30+ansiOrder[f&7]);
                    fg=f;
                }
                if(!d.optimize||paper){
                    if(ice&&b>=8&&bg<8)code(5);
                    if(!d.optimize||((bg^b)&7)||(!ice&&bg!=b))code((!ice&&b>=8?100:40)+ansiOrder[b&7]);
                    bg=b;
                }
            }
            if(!ice&&blink!=blinking){code(blink?5:25);blinking=blink;}
            if(!seq.empty())raw+="\033["+seq+'m';
            bool guard=frame.w>=80&&frame.h>=25&&y+1==frame.h&&x+1==frame.w;
            if(guard)raw+="\033[?7l";
            raw+=char(ch);
            if(ends)ends->push_back(raw.size());
            if(guard)raw+="\033[?7h";
        }
    }
    raw+="\033[0m";
    if(ice)raw+="\033[?33l";
    return raw;
}
void addMetadata(string& data,const Frame& f,const Delivery& d){
    if(d.format==RawBIN&&f.w%2)throw runtime_error("BIN with SAUCE needs an even width. Choose 80 columns or turn off SAUCE.");
    string s(128,'\0');
    auto text=[&](int pos,size_t size,string fieldText){fieldText.resize(size,' ');s.replace(pos,size,fieldText);};
    auto word=[&](int pos,size_t v){s[pos]=char(v);s[pos+1]=char(v>>8);};
    text(0,7,"SAUCE00");text(7,35,d.title);text(42,20,d.author);text(62,20,d.group);
    time_t now=time(nullptr);tm date{};
#ifdef _WIN32
    localtime_s(&date,&now);
#else
    localtime_r(&now,&date);
#endif
    char day[16]{};strftime(day,sizeof day,"%Y%m%d",&date);text(82,8,day);
    word(90,data.size());word(92,data.size()>>16);
    s[94]=d.format==RawBIN?5:1;
    s[95]=d.format==RawBIN?char(f.w/2):char(d.format!=PlainASCII);
    if(d.format!=RawBIN){word(96,f.w);word(98,f.h);}
    s[105]=char(d.format==IceANSI||d.format==RawBIN);
    s.replace(106,7,"IBM VGA");
    data+='\x1a';data+=s;
}
// Lossless indexed PNG. Store DEFLATE blocks without an external compressor.
void big(string& data,uint32_t n){for(int k=24;k>=0;k-=8)data+=char(n>>k);}
void chunk(string& file,const char* type,const string& data){
    big(file,uint32_t(data.size()));size_t pos=file.size();
    file+=type;file+=data;
    static const auto table=[]{
        array<uint32_t,256> t{};
        for(uint32_t i=0;i<256;i++){
            uint32_t v=i;
            for(int j=0;j<8;j++)v=(v>>1)^((v&1)?0xedb88320u:0u);
            t[i]=v;
        }
        return t;
    }();
    uint32_t crc=~0u;
    while(pos<file.size())crc=(crc>>8)^table[(crc^uint8_t(file[pos++]))&255];
    big(file,~crc);
}
string pngBytes(const Frame& f){
    string png="\x89PNG\r\n\x1a\n",header,colors,z="\x78\x01";
    auto& im=f.bitmap;
    big(header,im.w);big(header,im.h);header.append(f.rich==True24?"\x08\x02\0\0\0":"\x08\x03\0\0\0",5);
    chunk(png,"IHDR",header);
    for(int i=0;i<(f.rich?256:16);i++){
        auto p=palette(i,f.rich);colors+=char(p>>16);colors+=char(p>>8);colors+=char(p);
    }
    if(f.rich!=True24)chunk(png,"PLTE",colors);
    const int cw=im.w/f.w,ch=im.h/f.h;
    unsigned a=1,b=0;
    string part;
    auto emit=[&](uint8_t v){
        a=(a+v)%65521;b=(b+a)%65521;
        part+=char(v);
        if(part.size()==65535){
            z.append("\0\xff\xff\0\0",5);z+=part;part.clear();
        }
    };
    for(int y=0;y<im.h;y++){
        emit(0);
        for(int x=0;x<im.w;x++){
            auto c=f.cells[(y/ch)*f.w+x/cw];
            int color=mark(c.ch,x%cw,y%ch,cw,ch)?c.fg:c.bg;
            if(f.rich==True24){auto p=palette(color,true);emit(uint8_t(p>>16));emit(uint8_t(p>>8));emit(uint8_t(p));}
            else emit(uint8_t(color));
        }
    }
    size_t n=part.size();z+='\1';z+=char(n);z+=char(n>>8);z+=char(~n);z+=char((~n)>>8);z+=part;
    big(z,(b<<16)|a);chunk(png,"IDAT",z);chunk(png,"IEND",{});
    return png;
}
}
// Record the byte at which each glyph reaches the caller, including SGR
// and line breaks. SAUCE contributes to disk size only.
Playback52 playback52(const Image& src,Options o,Delivery d){
    d.format=o.ice?IceANSI:d.format==SpitfireCLR?SpitfireCLR:CurrentANSI;
    d.validate();
    Playback52 result;
    auto& f=result.frame;
    f=convert(src,o);
    auto data=ansiBytes(f,d,&result.ends);
    result.bytes=data.size();
    if(d.sauce)addMetadata(data,f,d);
    result.fileBytes=data.size();
    f.bitmap={};f.hidden={};
    return result;
}
void paintTerminal52(Frame& f,int font){
    const int cw=fontWidths[font],ch=fontHeights[font];
    auto& b=f.bitmap;
    b.w=cw*f.w;b.h=ch*f.h;b.pixels.resize(b.w*b.h);
    for(int i=0;i<f.w*f.h;i++){
        auto c=f.cells[i];
        for(int y=0;y<ch;y++)for(int x=0;x<cw;x++)
            b.pixels[(i/f.w*ch+y)*b.w+i%f.w*cw+x]=palette(mark(c.ch,x,y,cw,ch)?c.fg:c.bg,f.rich);
    }
}
string capture52(const Frame& f){return pngBytes(f);}
string encode(const Frame& frame,bool mixed){Delivery d;d.mixed=mixed;return ansiBytes(frame,d);}
string deliver(const Image& src,Options o,const Delivery& d){
    d.validate();
    o.ice=d.format==IceANSI||d.format==RawBIN||((d.format==PicturePNG||d.format==PlainASCII)&&o.ice);
    if(o.ice)o.rich=false;
    auto f=convert(src,o);
    if(d.format==PicturePNG)return pngBytes(f);
    string data;
    if(d.format==RawBIN){
        for(auto c:f.cells){data+=char(c.ch);data+=char(c.fg|(c.bg<<4));}
    }else if(d.format==PlainASCII){
        constexpr char ramp[]=" .:-=+*#%@";
        for(int y=0;y<f.h;y++){
            if(y)data+="\r\n";
            for(int x=0;x<f.w;x++){
                auto c=f.cells[y*f.w+x];
                if(c.ch>=32&&c.ch<127&&c.ch!=32){data+=char(c.ch);continue;}
                int area=0;
                for(int j=0;j<16;j++)for(int i=0;i<8;i++)area+=mark(c.ch,i,j,8,16);
                int value=area*unpack(palette(c.fg,f.rich)).lum()+(128-area)*unpack(palette(c.bg,f.rich)).lum();
                data+=ramp[(value*9+16320)/32640];
            }
        }
    }else data=ansiBytes(f,d);
    if(d.sauce)addMetadata(data,f,d);
    return data;
}

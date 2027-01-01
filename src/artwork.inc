// Static CP437 artwork. Interpret a small set of display operations in memory.
// Input escape sequences are never forwarded to a console or copied into exports.
namespace {
constexpr int ansiOrder[]={0,4,2,6,1,5,3,7};
string extensionOf(const filesystem::path& path){
    auto s=path.extension().u8string();
    for(auto& c:s)if(c>='A'&&c<='Z')c+=32;
    return s;
}
string field(const string& raw,size_t pos,size_t n){
    auto text=raw.substr(pos,n);
    for(char& c:text)if(c<32||c>126)c=' ';
    while(!text.empty()&&text.back()==' ')text.pop_back();
    return text;
}
}
bool artworkPath(const filesystem::path& p){
    auto e=extensionOf(p);
    return e==".bin"||e==".ans"||e==".clr"||e==".asc"||e==".ice";
}
Artwork readArtwork(const filesystem::path& p){
    Artwork art;
    art.bin=extensionOf(p)==".bin";art.ice=extensionOf(p)==".ice"||art.bin;
    ifstream in(p,ios::binary|ios::ate);
    auto n=in.tellg();
    if(n<=0||n>16*1024*1024)throw runtime_error("Choose a nonempty artwork file up to 16 MB.");
    in.seekg(0);
    auto& data=art.data;
    data.resize(size_t(n));
    if(!in.read(data.data(),streamsize(n)))throw runtime_error("Could not read the artwork.");
    if(data.size()>=128&&data.compare(data.size()-128,7,"SAUCE00")==0){
        size_t record=data.size()-128,end=record;
        auto b=[&](int i){return int(uint8_t(data[record+i]));};
        auto word=[&](int i){return b(i)+256*b(i+1);};
        if(b(104)){
            size_t length=5+64*b(104);
            if(end<length||data.compare(end-length,5,"COMNT"))throw runtime_error("Invalid SAUCE comment block.");
            end-=length;
        }
        art.sauce=true;
        art.title=field(data,record+7,35);art.author=field(data,record+42,20);art.group=field(data,record+62,20);
        int type=b(94),kind=b(95);
        if(type==5)art.bin=true;
        else if(type==1&&(kind==0||kind==1||kind==2))art.bin=false;
        else if(type)throw runtime_error("SAUCE identifies an unsupported format. Open static ANSI, ASCII or BIN.");
        art.ice=bool(b(105)&1)||extensionOf(p)==".ice";
        int width=type==5?kind*2:word(96);
        if(width>=1&&width<=320)art.width=width;
        if(type==1&&word(98)<=1000)art.height=word(98);
        if(end&&data[end-1]=='\x1a'&&(!art.bin||end%2))--end;
        data.resize(end);
    }
    if(!art.bin&&!data.empty()&&data.back()=='\x1a')data.pop_back();
    return art;
}
Image importGrid(const Artwork& art,int width){
    if(width<1||width>320)throw runtime_error("Enter a width from 1 to 320 columns.");
    auto grid=make_shared<ArtworkGrid>();
    grid->w=width;grid->ice=art.attributes==Detect?art.ice:art.attributes==BrightPaper;
    bool ice=grid->ice,ignored=false;
    const int rows=min(1000,100000/width);
    auto& cells=grid->cells;
    auto grow=[&](int y){
        if(y<0||y>=rows)throw runtime_error("Artwork exceeds 1,000 rows or 100,000 cells. Check the width.");
        if(y>=grid->h){grid->h=y+1;cells.resize(grid->h*width,Cell{32,7,0});}
    };
    auto& data=art.data;
    if(data.empty())throw runtime_error("There are no artwork cells in this file.");
    if(art.bin){
        if(data.size()%(2*width))throw runtime_error("BIN needs complete rows of character and color pairs. Check the column count.");
        grow(int(data.size()/(width*2))-1);
        for(size_t i=0;i<cells.size();i++){
            auto attr=uint8_t(data[2*i+1]);
            cells[i]={uint8_t(data[2*i]),uint8_t(attr&15),uint8_t((attr>>4)&(ice?15:7)),!ice&&bool(attr&128)};
        }
    }else{
        int x=0,y=0,sx=0,sy=0,fg=7,bg=0;
        bool bold=false,attribute=false,reverse=false,wrap=true;
        uint8_t prev=32;
        int work=0;
        auto budget=[&](int cost){if((work+=cost)>8000000)throw runtime_error("Too many cursor or erase operations for static artwork.");};
        auto cell=[&](uint8_t c){
            int f=bold&&fg<8?fg+8:fg,b=ice&&attribute&&bg<8?bg+8:bg;
            if(reverse)swap(f,b);
            return Cell{c,f,b,!ice&&attribute};
        };
        auto put=[&](uint8_t ch){
            if(x==width){if(wrap){x=0;++y;}else --x;}
            grow(y);cells[y*width+x]=cell(ch);prev=ch;
            if(x+1<width||wrap)++x;
        };
        auto sgr=[&](const vector<int>& a){
            for(size_t i=0;i<a.size();++i){
                int v=a[i];
                if(v==0){bold=attribute=reverse=false;fg=7;bg=0;}
                else if(v==1)bold=true;
                else if(v==22)bold=false;
                else if(v==5)attribute=true;
                else if(v==25)attribute=false;
                else if(v==7||v==27)reverse=v==7;
                else if(v==39)fg=7;
                else if(v==49)bg=0;
                else if(v>=30&&v<=37)fg=ansiOrder[v-30];
                else if(v>=40&&v<=47)bg=ansiOrder[v-40];
                else if(v>=90&&v<=97)fg=ansiOrder[v-90]+8;
                else if(v>=100&&v<=107)bg=ansiOrder[v-100]+8;
                else if(v==38||v==48){
                    int value;
                    if(i+4<a.size()&&a[i+1]==2&&a[i+2]<=255&&a[i+3]<=255&&a[i+4]<=255){
                        value=direct(a[i+2],a[i+3],a[i+4]);grid->rich=True24;i+=4;
                    }else if(i+2<a.size()&&a[i+1]==5&&a[i+2]<=255){
                        value=a[i+2];if(!grid->rich)grid->rich=1;i+=2;
                    }else throw runtime_error("Invalid ANSI color. Use 0 to 255 for each channel.");
                    if(v==38){fg=value;bold=false;}else bg=value;
                }else ignored=true;
            }
        };
        for(size_t pos=0;pos<data.size();){
            unsigned char ch=data[pos++];
            if(ch==13){x=0;continue;}
            if(ch==10){x=0;++y;continue;}
            if(ch==9){x=min(width,(x/8+1)*8);continue;}
            if(ch==8){x=max(0,x-1);continue;}
            if(ch==26)break;
            if(ch!=27){if(ch>=32||ch==2||ch==3)put(ch);else ignored=true;continue;}
            if(pos>=data.size()||data[pos++]!='[')
                throw runtime_error("Unsupported escape sequence. Open static CP437 artwork only.");
            bool priv=pos<data.size()&&data[pos]=='?';
            if(priv)++pos;
            vector<int> a(1);
            // SGR also permits colon subparameters, with an optional RGB color-space field.
            bool colon=false;
            size_t params=pos;
            size_t start=0;
            auto finishGroup=[&]{
                if(!colon)return;
                size_t n=a.size()-start;
                if((a[start]!=38&&a[start]!=48)||
                   !((n==3&&a[start+1]==5) ||
                     ((n==5||(n==6&&a[start+2]==0))&&a[start+1]==2)))
                    throw runtime_error("Unsupported ANSI color group.");
                if(n==6)a.erase(a.begin()+start+2);
                colon=false;
            };
            while(pos<data.size()){
                char c=data[pos];
                if(c==';'){finishGroup();start=a.size();a.push_back(0);}
                else if(c==':'){colon=true;a.push_back(0);}
                else if(c>='0'&&c<='9')a.back()=10*a.back()+c-'0';
                else break;
                if(a.back()>100000||a.size()>64)throw runtime_error("Invalid ANSI parameter.");
                ++pos;
            }
            if(pos==data.size())throw runtime_error("Incomplete ANSI control sequence.");
            finishGroup();
            char op=data[pos++];
            int d=max(1,a[0]);
            if(priv){
                if(a.size()!=1||(a[0]!=7&&a[0]!=33))ignored=true;
                if(a[0]==7&&(op=='h'||op=='l'))wrap=op=='h';
                if(a[0]==33&&art.attributes==Detect){
                    ice=op=='h';
                    if(ice)grid->ice=true;
                }
                if(op!='h'&&op!='l')throw runtime_error("Unsupported private control sequence.");
                continue;
            }
            if(op=='t'){
                // CT24BC only. Other CSI t commands can be window operations.
                auto fields=data.substr(params,pos-params-1);
                if(a.size()!=4||a[0]>1||a[1]>255||a[2]>255||a[3]>255||
                   fields.empty()||fields.front()==';'||fields.back()==';'||
                   fields.find(";;")!=string::npos||fields.find(':')!=string::npos)
                    throw runtime_error("Invalid SyncTERM color. Use 0 or 1 and three RGB values from 0 to 255.");
                (a[0]?fg:bg)=direct(a[1],a[2],a[3]);
                grid->rich=True24;
                continue;
            }
            if(op=='m'){sgr(a);continue;}
            if(op=='b'){budget(d);while(d--)put(prev);continue;}
            x=min(x,width-1);
            switch(op){
            case 'H':case 'f':y=d-1;x=a.size()>1?clamp(a[1]-1,0,width-1):0;break;
            case 'A':y=max(0,y-d);break;
            case 'B':y+=d;break;
            case 'C':x=min(width-1,x+d);break;
            case 'D':x=max(0,x-d);break;
            case 'E':x=0;y+=d;break;
            case 'F':x=0;y=max(0,y-d);break;
            case 'G':x=min(width-1,d-1);break;
            case 'd':y=d-1;break;
            case 's':sx=x;sy=y;break;
            case 'u':x=sx;y=sy;break;
            case 'J':case 'K':case 'X':{
                grow(y);
                int at=y*width+x,begin=op=='J'?0:y*width,end=op=='J'?int(cells.size()):begin+width;
                if(op=='X'){begin=at;end=min(end,at+d);}
                else if(a[0]==0)begin=at;
                else if(a[0]==1)end=at+1;
                budget(end-begin);
                fill(cells.begin()+begin,cells.begin()+end,cell(32));
                break;
            }
            default:throw runtime_error("Unsupported ANSI command. Choose a static CP437 display.");
            }
            if(y>=rows)throw runtime_error("Cursor is outside the supported artwork area.");
        }
        if(art.height>grid->h&&width==art.width)grow(art.height-1);
    }
    // A stream may change modes. Preserve any actual blinking cells.
    if(grid->rich==True24)grid->ice=false;
    if(any_of(cells.begin(),cells.end(),[](Cell c){return c.blink;}))grid->ice=false;
    if(!grid->h)throw runtime_error("No visible artwork found.");
    Image im;
    im.ignoredControls=ignored;im.risky=!art.bin&&rules5(art.data);im.original=grid;im.w=width*8;im.h=grid->h*16;
    im.pixels.resize(size_t(im.w)*im.h);
    for(int y=0;y<im.h;y++)for(int x=0;x<im.w;x++){
        auto c=cells[(y/16)*width+x/8];
        im.pixels[y*im.w+x]=0xff000000u|palette(mark(c.ch,x%8,y%16,8,16)?c.fg:c.bg,grid->rich);
    }
    return im;
}
void useGrid(Options& o,const Image& src){
    auto& g=*src.original;
    o=Options{};o.columns=g.w;o.rows=g.h;o.rich=g.rich;o.ice=g.ice;
}

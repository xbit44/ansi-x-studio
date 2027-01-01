vector<Surface::Hit> editorHits,tabHits;
double ex=0,ey=0,ew=0,eh=0;
int tabStart=0;
void tabsDraw4(Surface& s,int span){
    tabHits.clear();if(pages.size()<2)return;
    capture4();
    int count=int(pages.size()),shown=min(count,max(1,span/138)),tw=min(225,(span-4)/shown);
    tabStart=clamp(tabStart,max(0,current4-shown+1),min(current4,count-shown));
    s.hits=&tabHits;s.rect(0,0,span,31,s.bar);
    for(int j=0;j<shown;j++){
        int i=j+tabStart,l=j*tw+2;
        auto name=pages[i].name();
        bool on=current4==i;
        s.rect(l,1,tw-2,30,on?s.section:s.base);
        s.text(l+3,1,tw-28,28,name,on?s.ink:s.muted);
        s.text(l+tw-25,1,22,28,"x",s.muted);
        if(on)s.rect(l,29,tw-2,2,s.cyan);
        s.hit(l,0,tw-25,31,i);s.hit(l+tw-25,0,24,31,100+i);
    }
}
void tabEvent4(int hitId,bool down,bool middle=false){
    if(down){
        tabDown=-1;if(hitId<0)return;
        if(hitId>=100||middle)close4(hitId%100);
        else {select4(hitId);tabDown=hitId;}
    }else{
        int from=tabDown;tabDown=-1;
        if(from<0||hitId<0||from==hitId%100)return;
        int to=hitId%100;
        if(max(from,to)>=int(pages.size()))return;
        if(from<to)rotate(pages.begin()+from,pages.begin()+from+1,pages.begin()+to+1);
        else rotate(pages.begin()+to,pages.begin()+from,pages.begin()+from+1);
        current4=to;paint4();
    }
}
void drawOverlay4(Surface& s,double x,double y,double width4,double height4){
    auto f=frame4();if(!editing4||!f)return;
    ex=x;ey=y;ew=width4/f->w;eh=height4/f->h;
    brush.clampTo(f->w,f->h);
    if(brush.pasting)brush.floatClip(clipboard4,f->w,f->h);
    if(mark80&&f->w>=80){
        s.border(int(x+79*ew),int(y),max(2,int(ew)),int(height4),0xffbd45);
        for(int row=0;row<f->h;row++)if(occupied51(f->cells[row*f->w+79]))
            s.border(int(x+79*ew),int(y+row*eh),max(2,int(ew)),max(2,int(eh)),0xff6840);
    }
    for(auto& item:brush.stroke){
        int i=item.first;
        if(i<0||i>=int(f->cells.size()))continue;
        int l=int(x+i%f->w*ew),t=int(y+i/f->w*eh);
        if(l+ew<0||t+eh<0)continue;
        auto c=f->cells[i];applyPatch(c,item.second,opt);
        if(brush.tool==Erase&&!brush.pasting){
            if(!brush.clear){s.border(l,t,int(ew)+1,int(eh)+1,0xffb05a);continue;}
            c={32,7,mappedInk(brush.ink.bg,colorsFor(opt.rich,opt.ice?16:8))};
        }
        s.character(l,t,int(ceil(ew)),int(ceil(eh)),c);
    }
    auto r=brush.selection;
    if(brush.pasting)r={brush.cx,brush.cy,min(clipboard4.w,f->w-brush.cx),min(clipboard4.h,f->h-brush.cy)};
    if(!r.w)r={brush.cx,brush.cy,1,1};
    int l=int(x+r.x*ew),t=int(y+r.y*eh),a=max(2,int(r.w*ew)),b=max(2,int(r.h*eh));
    s.border(l-1,t-1,a+2,b+2,0);s.border(l,t,a,b,s.cyan);
}
void commit4(bool erase=false){
    try{
        auto next=opt;
        auto geo=geometry(image4(),opt);
        if(brush.commit(geo,next,erase)){
            history4();opt=move(next);refresh4();
        }
    }catch(exception& e){brush.stop();error4(e.what());}
    paint4();
}
bool pointer4(double x,double y,bool down){
    auto f=frame4();if(!editing4||!f||ew<=0||eh<=0)return false;
    if(!down&&!brush.drag)return false;
    brush.clampTo(f->w,f->h);
    int a=int(floor((x-ex)/ew)),b=int(floor((y-ey)/eh));
    if(down&&(a<0||b<0||a>=f->w||b>=f->h))return false;
    if(down&&brush.tool==Flood&&!brush.pasting){
        brush.cx=a;brush.cy=b;
        if(!covers5(brush.selection,a,b))brush.selection={};
        try{flood51(*f,brush,fillStyle,opt,clipboard4);commit4();}catch(exception& e){error4(e.what());}
        return true;
    }
    if(down)brush.begin(a,b,*f);
    else brush.move(clamp(a,0,f->w-1),clamp(b,0,f->h-1),f->w);
    if(brush.tool==DrawBox&&!brush.pasting)
        box51(*f,brush,Painter::region(brush.startX,brush.startY,brush.cx,brush.cy),boxStyle);
    paint4();return true;
}
bool up4(){
    if(!brush.drag)return false;
    brush.drag=false;
    if(!brush.pasting)commit4(brush.tool==Erase);
    return true;
}
void editorAction4(int id){
    auto f=frame4();if(!editing4||!f||id<0)return;
    auto& p=brush;p.clampTo(f->w,f->h);
    if(id==17&&opt.rich==True24){
        pickRGB(p.background?p.ink.bg:p.ink.fg);
    }else if(id>=5000&&id<5032){
        auto list=inks(opt,p,f);
        int page=std::min(p.inkPage,std::max(0,(int(list.size())-1)/32));
        if(page*32+id-5000<int(list.size()))(p.background?p.ink.bg:p.ink.fg)=list[page*32+id-5000];
        id=0;
    }
    if((id>=60&&id<=73)||id>=700){runAction51(id);return;}
    if(id>=1&&id<=8){
        auto r=p.selection;p.stop();p.tool=Brush(id-1);
        if(p.tool==Erase||p.tool==Type||p.tool==Flood||p.tool==DrawBox){
            p.selection=r;
            if(r.w){p.cx=r.x;p.cy=r.y;}
        }
    }
    if(id==9||id==10)p.clear=id==10;
    if(id==11||id==12){p.background=id==12;p.inkPage=0;}
    if(id==13||id==14)p.inkPage=clamp(p.inkPage+(id==14?1:-1),0,max(0,(int(inks(opt,p,f).size())-1)/32));
    if(id==15&&!opt.ice)p.ink.blink=!p.ink.blink;
    if(id==16)p.details=!p.details;
    if(id>=20&&id<=25){history4();opt.swatches=id-20;p.inkPage=0;}
    if(id==26){
        history4();auto& list=opt.favorites;auto n=p.background?p.ink.bg:p.ink.fg;
        auto it=find(list.begin(),list.end(),n);
        if(it==list.end()){if(list.size()>=256){info4("Remove a favorite to add another.");return;}list.push_back(n);}else list.erase(it);
    }
    if(id==30||id==31)p.bank=(p.bank+(id==30?224:32))%256;
    if(id==32)p.bank=192;
    if(id>=40&&id<44)p.mask^=1<<(id-40);
    if(id>=100&&id<356)(p.background?p.ink.bg:p.ink.fg)=uint8_t(id-100);
    if(id>=400){
        int n=id-400;
        if(n<32&&n!=2&&n!=3){info4("That control byte cannot be saved as ANSI.");return;}
        p.ink.ch=uint8_t(n);
    }
    if(id==50){if(p.pasting)p.stop();p.copy(*f,clipboard4);info4("Copied cells. Paste here or switch tabs.");}
    if(id==51){
        if(clipboard4.data.empty()){info4("Select cells and copy them first.");return;}
        if(p.pasting){p.floatClip(clipboard4,f->w,f->h);commit4();return;}
        p.stop();p.pasting=true;
    }
    if(id==52){p.stroke.clear();p.fillSelection(f->w);commit4(true);return;}
    if(id==53||id==54)p.transparent=id==54;
    if(id==55){history4();opt.visible=!opt.visible;refresh4();}
    caption4();
    paint4();
}
bool editorKey4(int key,bool extend=false){
    auto f=frame4();if(!editing4||!f)return false;
    auto& p=brush;
    p.clampTo(f->w,f->h);
    if(key>=-4&&key<=-1&&!p.pasting){
        int dx=(key==-2)-(key==-1),dy=(key==-4)-(key==-3);
        if(extend){
            if(p.tool!=SelectBox||!p.selection.w){p.startX=p.cx;p.startY=p.cy;}
            p.tool=SelectBox;
            p.cx=clamp(p.cx+dx,0,f->w-1);p.cy=clamp(p.cy+dy,0,f->h-1);
            p.selection=Painter::region(p.startX,p.startY,p.cx,p.cy);paint4();return true;
        }
        if(p.tool==Type&&p.selection.w){
            auto b=p.selection;p.cx=clamp(p.cx+dx,b.x,b.x+b.w-1);p.cy=clamp(p.cy+dy,b.y,b.y+b.h-1);
            paint4();return true;
        }
        if(p.tool==SelectBox&&p.selection.w){move51(*f,p,dx,dy);commit4();return true;}
        if(p.tool==DrawLine||p.tool==DrawBox){
            int x=clamp(p.cx+dx,0,f->w-1),y=clamp(p.cy+dy,0,f->h-1);
            if(p.tool==DrawBox)box51(*f,p,Painter::region(p.cx,p.cy,x,y),boxStyle);
            else p.line(p.cx,p.cy,x,y,f->w);
            p.cx=x;p.cy=y;commit4();return true;
        }
    }
    if(p.tool==Type&&!p.pasting&&(key==8||key==-5)){
        int end=p.selection.w?p.selection.x+p.selection.w:f->w;
        if(key==8)p.cx=max(p.selection.w?p.selection.x:0,p.cx-1);
        int i=p.cy*f->w+p.cx;
        if(typeStyle.insert)for(;i<p.cy*f->w+end-1;i++)p.stroke[i]={f->cells[i+1],15};
        p.stroke[i]={{32,7,0},1};commit4();return true;
    }
    switch(key){
    case 27:p.stop();break;
    case 13:if(p.pasting){editorAction4(51);return true;}p.cx=p.selection.w?p.selection.x:0;p.cy=min(p.cy+1,p.selection.w?p.selection.y+p.selection.h-1:f->h-1);break;
    case -1:p.cx--;break;
    case -2:p.cx++;break;
    case -3:p.cy--;break;
    case -4:p.cy++;break;
    case -5:editorAction4(52);return true;
    case 8:p.cx=max(0,p.cx-1);editorAction4(52);return true;
    default:
        if(p.tool!=Type||p.pasting||key<32||key>126)return false;
        type51(*f,p,typeStyle,string(1,char(key)));commit4();return true;
    }
    p.clampTo(f->w,f->h);paint4();return true;
}
bool control4(int k){
    if(k=='T'){extra4(TerminalCommand);return true;}
    if(k=='J'){extra4(Profile51);return true;}
    if(k=='D'){command(ColorsView);return true;}
    if(k=='M'){extra4(Enhance5);return true;}
    if(k=='N'){extra4(New51);return true;}
    if(k=='F'){extra4(Find51);return true;}
    if(k=='K'&&editing4){keys51.set=(keys51.set+1)%4;saveKeys51();paint4();return true;}
    if(k=='H'){extra4(Replace5);return true;}
    if(k==9){if(!pages.empty())select4((current4+1)%int(pages.size()));return true;}
    if(k=='W'){close4(current4);return true;}
    if(k=='S'){extra4(Save4);return true;}
    if(editing4&&(k=='C'||k=='V')){editorAction4(k=='C'?50:51);return true;}
    return false;
}

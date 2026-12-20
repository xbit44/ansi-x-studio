// Combine only the display bitmaps. The selected export keeps its original grid.
void comparison(Frame& frame,const Image& src,const Options& o,bool colors,bool draft,
                const atomic<unsigned>* ticket,unsigned id){
    if(!frame.w)return;
    auto& image=frame.bitmap;
    Image alternate,alternateOff;
    auto cancelled=[&]{return ticket&&ticket->load()!=id;};
    if(colors){
        Options other=o;other.rich=!o.rich;
        auto second=convert(src,other,ticket,id,nullptr,draft);
        frame.alternateUsed=second.used;alternate=std::move(second.bitmap);alternateOff=std::move(second.hidden);
        if(!alternate.w||cancelled())return;
    }
    const int w=image.w,h=image.h,gutter=12;
    Image pair;
    pair.w=w*2+gutter;pair.h=h;
    pair.pixels.resize(size_t(pair.w)*h,0x191c21);
    auto g=geometry(src,o);
    for(int y=0;y<h;y++){
        if(cancelled())return;
        Pixel* row=&pair.pixels[y*pair.w];
        auto here=&image.pixels[y*w];
        if(colors){
            auto other=&alternate.pixels[y*w];
            copy_n(o.rich?other:here,w,row);
            copy_n(o.rich?here:other,w,row+w+gutter);
        }else{
            int v=int(floor(g.y+(y+.5)*4*g.h*g.sy/h));
            for(int x=0;x<w;x++){
                int u=int(floor(g.x+(x+.5)*2*g.w*g.sx/w));
                if(u<g.area.x||v<g.area.y||u>=g.area.x+g.area.w||v>=g.area.y+g.area.h){row[x]=o.paper;continue;}
                Pixel pixel=src.pixels[v*src.w+u];
                int alpha=pixel>>24;
                RGB rgb=(unpack(pixel)*alpha+unpack(o.paper)*(255-alpha))/255;
                row[x]=(rgb.r<<16)|(rgb.g<<8)|rgb.b;
            }
            copy_n(here,w,row+w+gutter);
        }
    }
    if(frame.hidden.w||alternateOff.w){
        Image off=pair;
        auto copyHalf=[&](const Image& phase,int offset){
            if(phase.w)for(int y=0;y<h;++y)
                copy_n(&phase.pixels[y*w],w,&off.pixels[y*off.w+offset]);
        };
        copyHalf(frame.hidden,colors&&!o.rich?0:w+gutter);
        copyHalf(alternateOff,o.rich?0:w+gutter);
        frame.hidden=std::move(off);
    }
    image=std::move(pair);
}

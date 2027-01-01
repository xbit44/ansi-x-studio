// Combine only the display bitmaps. The selected export keeps its original grid.
void comparison(Frame& frame,const Image& src,const Options& o,bool colors,bool draft,
                const atomic<unsigned>* ticket,unsigned id){
    if(!frame.w)return;
    auto& image=frame.bitmap;
    auto cancelled=[&]{return ticket&&ticket->load()!=id;};
    const int w=image.w,h=image.h,gutter=12;
    if(colors){
        // Render one alternative at a time to limit peak bitmap memory.
        Image all,hidden;
        all.w=3*w+2*gutter;all.h=h;
        all.pixels.resize(size_t(all.w)*h,0x191c21);
        for(int m=0;m<3;++m){
            if(cancelled())return;
            Frame other;
            if(m!=o.rich){
                Options alt=o;alt.rich=m;if(m)alt.ice=false;
                other=convert(src,alt,ticket,id,nullptr,draft);
            }
            const Frame& view=m==o.rich?frame:other;
            if(cancelled()||!view.bitmap.w)return;
            frame.counts[m]=view.used;
            if(view.hidden.w&&!hidden.w)hidden=all;
            for(int y=0;y<h;++y){
                auto pos=y*all.w+m*(w+gutter);
                copy_n(&view.bitmap.pixels[y*w],w,&all.pixels[pos]);
                if(hidden.w)copy_n(&view.display(true).pixels[y*w],w,&hidden.pixels[pos]);
            }
        }
        frame.alternateUsed=frame.counts[!o.rich];
        image=std::move(all);frame.hidden=std::move(hidden);return;
    }
    Image pair;
    pair.w=w*2+gutter;pair.h=h;
    pair.pixels.resize(size_t(pair.w)*h,0x191c21);
    auto g=geometry(src,o);
    for(int y=0;y<h;y++){
        if(cancelled())return;
        Pixel* row=&pair.pixels[y*pair.w];
        auto here=&image.pixels[y*w];
        {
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
    if(frame.hidden.w){
        Image off=pair;
        auto copyHalf=[&](const Image& phase,int offset){
            if(phase.w)for(int y=0;y<h;++y)
                copy_n(&phase.pixels[y*w],w,&off.pixels[y*off.w+offset]);
        };
        copyHalf(frame.hidden,w+gutter);
        frame.hidden=std::move(off);
    }
    image=std::move(pair);
}

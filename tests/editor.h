#pragma once
#include "verify5.h"
#include <iostream>
#include "workbench.h"
namespace ax {
inline void editorTests(const fs::path& root){
    workbenchTests(root);verify5(root);
    auto check=[](bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);};
    auto reject=[&](auto fn){bool failed=false;try{fn();}catch(...){failed=true;}check(failed,"Missing validation");};
    Artwork art;art.data="\033[5;31;44mHELLO WORLD";
    auto image=std::make_shared<Image>(importGrid(art,80));Options o;useGrid(o,*image);
    auto geo=geometry(*image,o);auto original=convert(*image,o);
    auto c=original.cells[0];check(c.ch=='H'&&c.blink,"source");
    Painter p;p.mask=2;p.ink.fg=10;
    p.begin(0,0,original);p.move(3,0,80);check(p.commit(geo,o,false),"stroke");
    auto ink=convert(*image,o);
    auto a=ink.cells[0];check(a.ch==c.ch&&a.fg==10&&a.bg==c.bg&&a.blink,"foreground");
    p.mask=8;p.begin(0,0,ink);p.commit(geo,o,false);
    auto b=convert(*image,o).cells[0];
    check(!b.blink&&b.fg==10&&b.bg==c.bg&&b.ch=='H',"blink");
    o.columns=79;check(!activeLayer(o,geometry(*image,o))&&!layerNotice(*image,o).empty(),"park");
    o.columns=80;o.fit=Manual;o.crop={4,0,image->w-4,image->h};
    check(!activeLayer(o,geometry(*image,o)),"crop");
    o.fit=Contain;o.crop={};check(convert(*image,o).cells[0].fg==10,"unpark");
    o.visible=false;check(encode(convert(*image,o))==encode(original),"visibility");o.visible=true;
    p.selection={0,0,4,1};p.clear=true;p.fillSelection(80);p.commit(geo,o,true);
    check(convert(*image,o).cells[0].ch==32,"clear");
    p.clear=false;p.fillSelection(80);p.commit(geo,o,true);check(!o.layers,"restore");
    Clip clip;p.selection={0,0,11,1};p.copy(original,clip);
    p.transparent=true;p.cx=12;p.floatClip(clip,80,1);check(p.stroke.size()==10,"transparent");
    p.transparent=false;p.floatClip(clip,80,1);check(p.stroke.size()==11,"standard");
    p.commit(geo,o,false);check(convert(*image,o).cells[12].blink,"paste");
    o.favorites={1,5,9};o.swatches=5;
    Page4 d;d.opts=o;d.image=image;d.path="sample.clr";d.edit=true;
    d.output.title="Artwork";d.x=11;d.y=9;d.zoom=1.5;
    auto bytes=projectBytes(d);
    auto decode=[](fs::path&,int,bool,int)->Source{throw std::runtime_error("Unexpected link");};
    auto copy=fromProject(bytes,decode);
    check(projectBytes(copy)==bytes&&copy.image->pixels==image->pixels,"project");
    check(!copy.hasSaveTarget(false)&&!copy.hasSaveTarget(true),"recovery requires Save As");
    auto recovered=copy;recovered.path=fs::absolute(root/"saved.clr");
    check(recovered.hasSaveTarget(false)&&!recovered.hasSaveTarget(true),"screen destination");
    recovered.project=fs::absolute(root/"saved.axp");
    check(recovered.hasSaveTarget(true),"project destination");
    check(deliver(*copy.image,copy.opts,copy.output)==encode(convert(*image,o)),"project export");
    reject([&]{fromProject(bytes.substr(0,bytes.size()-1),decode);});
    reject([&]{fromProject(bytes+"?",decode);});
    d.linked=true;auto link=projectBytes(d);check(link.size()<bytes.size(),"linked size");
    check(fromProject(link,[&](fs::path&,int w,bool,int){check(w==80,"width");return image;}).image==image,"linked");
    auto preset=presetBytes(o);auto clean=fromPreset(preset,Options{});
    check(!clean.layers&&clean.favorites==o.favorites&&!clean.crop.w,"preset");
    reject([&]{fromPreset(preset.substr(1),o);});
    auto write=[](fs::path path,const std::string& str,bool){std::ofstream out(path,std::ios::binary);out<<str;require4(bool(out));};
    write(root/"editor.axp",bytes,true);
    auto dest=root/"save.clr";write(dest,"a",true);writeWithBackup(dest,"b",write);writeWithBackup(dest,"c",write);
    check(read4(root/"save.clr.bak")=="b"&&read4(dest)=="c","backup");
    reject([&]{writeWithBackup(dest,"!",[](auto,auto,bool){throw std::runtime_error("simulated backup failure");});});
    check(read4(dest)=="c","backup failure");
    auto batch=planBatch({"a/b.png","c/b.jpg"},root,2);
    check(batch.size()==4&&batch[2].skip&&batch[3].skip,"batch");
}
}

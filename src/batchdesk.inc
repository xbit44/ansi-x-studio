// Shared static-artwork batch tool. All destinations are create-only.
struct Desk5 {
    FilePrefs5 names;
    Effects fx;
    int look=1,colors=4,selected=0,drag=-1,conflicts=0,excluded=0;
    bool recursive=false,off=false,showOriginal=false,closed=false,pictures=false;
    fs::path directory,folder;
    vector<fs::path> files;
    struct Job{fs::path source,out;int rich;string skip;};
    vector<Job> jobs;
    vector<Surface::Hit> hits;
    Image left,right;
    string note,report;
    function<void(const Image&,int,int,int,int)> bitmap;
    function<void(int)> pick;
    thread worker;
    atomic<bool> running{false},cancel{false};
    atomic<int> processed{0},saved{0};
    ~Desk5(){cancel=true;if(worker.joinable())worker.join();}
    void gather(){
        if(directory.empty())return;
        files.clear();
        auto add=[&](auto& e){
            if(files.size()>=4096)throw runtime_error("Choose a folder with at most 4096 screens.");
            if(!e.is_symlink()&&e.is_regular_file()&&artworkPath(e.path()))files.push_back(e.path());
        };
        if(recursive){
            for(fs::recursive_directory_iterator it(directory),end;it!=end;++it){
                if(it->is_directory()&&(it->path()==folder||it->path().filename()=="Enhanced")){it.disable_recursion_pending();continue;}
                add(*it);
            }
        }else for(auto& e:fs::directory_iterator(directory))add(e);
        sort(files.begin(),files.end());
    }
    pair<Image,Options> read(const fs::path& file,int rich){
        if(!artworkPath(file))throw runtime_error("Choose static ANSI artwork.");
        auto art=readArtwork(file);
        if(art.bin&&!art.sauce)throw runtime_error("Unknown BIN width");
        auto im=importGrid(art,art.width);
        Options o;useGrid(o,im);
        auto f=convert(im,o);
        if(im.risky||masks5(f,fx).commands)throw runtime_error("Check BBS codes manually");
        if(o.ice&&!rich)throw runtime_error("Check iCE background manually");
        o.rich=rich;o.ice=false;o.effects=make_shared<Effects>(fx);
        return {std::move(im),o};
    }
    void preview(){
        left={};right={};if(jobs.empty())return;
        auto& item=jobs[selected];
        try{
            auto [im,o]=read(item.source,item.rich);
            Options init;useGrid(init,im);
            left=Panel5::mini5(convert(im,init));right=Panel5::mini5(convert(im,o));
        }catch(exception& ex){note=ex.what();}
    }
    void plan(){
        jobs.clear();conflicts=excluded=selected=0;note.clear();processed=saved=0;report.clear();
        if(look>=0){fx={};fx.stack.emplace_back();fx.stack.back().grade[0].look=look;}
        vector<fs::path> seen;
        auto naming=names;naming.remember=false;
        for(auto& file:files){
            string reason;
            try{read(file,colors==3?True24:int(colors==1));}catch(exception& ex){reason=ex.what();}
            for(int rich=0;rich<3;rich++){
                if(!batchIncludes(colors,rich))continue;
                auto dir=folder;
                if(!directory.empty()){
                    auto rel=file.parent_path().lexically_relative(directory);
                    if(rel.empty()||*rel.begin()=="..")throw runtime_error("Check source folder.");
                    if(rel!=".")dir/=rel;
                }
                auto dest=dir/naming.suggest(file,rich,".ans").filename();
                Job j{file,dest,rich,reason};
                if(!reason.empty())++excluded;
                else if(fs::exists(dest)||find(seen.begin(),seen.end(),dest)!=seen.end()){j.skip="Filename conflict";++conflicts;}
                seen.push_back(dest);jobs.push_back(j);
            }
        }
        preview();
    }
    void start(){
        if(running||jobs.empty())return;
        if(worker.joinable())worker.join();
        cancel=false;running=true;processed=saved=0;report.clear();
        try{worker=thread([this]{
            string log;
            for(auto& j:jobs){
                if(cancel)break;
                string result=j.skip;
                try{
                    if(result.empty()){
                        auto [im,o]=read(j.source,j.rich);
                        Delivery d;d.mixed=names.mixed;
                    auto data=deliver(im,o,d);
                        if(cancel)break;
                        fs::create_directories(j.out.parent_path());
                        if(fs::exists(j.out))result="Already exists";
                        else{store4(j.out,data,false);++saved;result="Saved";}
                    }
                }catch(exception& ex){result=ex.what();}
                log+=result+"    "+j.source.u8string()+"    "+j.out.u8string()+"\r\n";++processed;
            }
            report=(cancel?"Cancelled\r\n":"Complete\r\n")+log;running=false;
        });}catch(...){running=false;throw;}
    }
    void key(int c,bool=false){
        if(c==27){if(running)cancel=true;else closed=true;}
        if(c==-3)pick(99);
        if(c==-1||c==-2)action(c==-1?7:8,0,0,false);
    }
    void move(int,int){}
    void wheel(int,int,int d){action(d>0?7:8,0,0,false);}
    void action(int id,int,int,bool){
        if(id==10){key(27);return;}
        if(running)return;
        if(worker.joinable())worker.join();
        if(id==1){pictures=closed=true;return;}
        if(id>=2&&id<=4){pick(id);plan();}
        if(id==5){recursive=!recursive;gather();plan();}
        if(id==6){colors=(colors+1)%5;plan();}
        if((id==7||id==8)&&!jobs.empty()){selected=(selected+int(jobs.size())+(id==7?-1:1))%int(jobs.size());preview();}
        if(id==9)start();
        if(id==11||id==99||id==13)pick(id);
        if(id==12){pick(id);plan();}
        if(id>=20&&id<29){look=id-20;plan();}
    }
    void draw(Surface& s){
        hits.clear();s.hits=&hits;s.rect(0,0,1100,676,s.base);
        auto btn=[&](int x,int y,int w,int id,string t,bool active=false){s.button(x,y,w,30,id,t,active);};
        auto label=[&](int y,string t){s.text(12,y,1076,24,t,s.ink);};
        btn(12,12,168,1,"Image Conversion");btn(180,12,168,0,"ANSI Enhancement",true);
        btn(360,12,106,2,"Files...");btn(470,12,106,3,"Folder...");btn(580,12,135,4,"Destination...");
        btn(722,12,196,5,"Include subfolders",recursive);btn(925,12,160,6,colors==4?"Export All":colors==3?"24-Bit":colors==2?"16 + 256":formatName(colors));
        label(48,folder.empty()?"Choose screens or a folder. Originals stay untouched.":"Output    "+folder.u8string());
        for(int i=0;i<9;i++)btn(12+120*i,80,118,20+i,looks5[i],look==i);
        btn(12,118,160,12,look<0?"Custom preset":"Load preset...",look<0);btn(175,118,134,13,"Save preset...");
        s.text(325,119,750,28,to_string(jobs.size())+" outputs    /    "+to_string(conflicts)+" conflicts    /    "+to_string(excluded)+" excluded",s.cyan);
        int x=14;
        for(auto im:{&left,&right}){
            s.rect(x,156,524,324,0);
            if(im->w){double z=min(524./im->w,324./im->h);int w=int(im->w*z),h=int(im->h*z);bitmap(*im,x+(524-w)/2,156+(324-h)/2,w,h);}
            s.text(x,485,524,24,x==14?"Before":"After",s.muted);x+=546;
        }
        btn(12,516,96,7,"Previous");btn(990,516,96,8,"Next");
        if(!jobs.empty()){
            auto& j=jobs[selected];
            s.text(109,516,880,28,to_string(selected+1)+"   "+j.source.filename().u8string()+"   >   "+j.out.filename().u8string()+
                (j.skip.empty()?"":"    Skip   "+j.skip),s.ink);
        }
        label(555,note.empty()?"Existing files and uncertain BBS codes are skipped. Unknown widths default to 80.":note);
        label(587,string(running?"Working":cancel?"Cancelled":processed?"Finished":"Ready")+"    "+to_string(processed.load())+" checked    "+to_string(saved.load())+" saved");
        btn(12,628,120,99,"Help");btn(592,628,150,11,"Save report...");btn(753,628,150,9,"Enhance",true);btn(914,628,170,10,running?"Cancel":"Close");
    }
};

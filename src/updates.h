#pragma once
#include <algorithm>
#include <array>
#include <future>
#include <chrono>
#include <string>
#include <cstdio>
#ifdef _WIN32
#include <winhttp.h>
#endif

namespace ax {
inline constexpr char releasesPage[]="https://github.com/xbit44/ansi-x-studio/releases";
inline constexpr char updateError[]="Could not check GitHub. Check your connection or open the releases page.";
using Version=std::array<int,5>;
// Stable versions rank above previews with the same major and minor numbers.
inline bool releaseVersion(const std::string& tag,Version& version){
    size_t i=0;
    auto number=[&](int& dst){
        auto first=i;
        dst=0;
        while(i<tag.size()&&tag[i]>='0'&&tag[i]<='9'){
            if(i-first>=5)return false;
            dst=10*dst+tag[i++]-'0';
        }
        return i!=first;
    };
    auto dot=[&]{return i<tag.size()&&tag[i++]=='.';};
    version={};
    if(tag.empty()||tag[i++]!='v'||!number(version[0])||!dot()||!number(version[1]))return false;
    if(tag.compare(i,9,"-preview.")==0){
        i+=9;
        if(!number(version[3])||!dot()||!number(version[4]))return false;
    }else{
        version[2]=1;
        if(i<tag.size()&&(!dot()||!number(version[3])))return false;
    }
    return i==tag.size();
}
inline std::string releaseStatus(const std::string& data){
    auto first=data.find_first_not_of(" \t\r\n"),last=data.find_last_not_of(" \t\r\n");
    if(first==std::string::npos||data[first]!='['||data[last]!=']')return updateError;
    Version newest{},current{0,1,0,3,1};
    std::string name;
    for(size_t pos=0;(pos=data.find("\"tag_name\"",pos))!=std::string::npos;){
        pos+=10;
        auto start=data.find_first_not_of(": \t\n\r",pos);
        if(start==std::string::npos||data[start]!='"')continue;
        auto end=data.find('"',++start);
        if(end==std::string::npos||end-start>48)continue;
        auto tag=data.substr(start,end-start);
        Version v;
        if(releaseVersion(tag,v)&&(name.empty()||v>newest)){newest=v;name=tag;}
    }
    if(name.empty())return updateError;
    return std::string(newest>current?"A newer release is available.":"No newer release is available.")+
        "\n\nInstalled: Preview 3.1\nLatest on GitHub: "+name;
}
inline std::string checkRelease(){
    std::string data;
    char buffer[8192];
#ifdef _WIN32
    struct Handle{HINTERNET h;~Handle(){if(h)WinHttpCloseHandle(h);}};
    Handle client{WinHttpOpen(L"ANSI-X-Studio/0.1",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0)};
    if(!client.h||!WinHttpSetTimeouts(client.h,4000,5000,5000,8000))return updateError;
    Handle host{WinHttpConnect(client.h,L"api.github.com",INTERNET_DEFAULT_HTTPS_PORT,0)};
    if(!host.h)return updateError;
    Handle req{WinHttpOpenRequest(host.h,L"GET",L"/repos/xbit44/ansi-x-studio/releases?per_page=12",
                                 nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE)};
    if(!req.h||!WinHttpSendRequest(req.h,nullptr,0,nullptr,0,0,0)||!WinHttpReceiveResponse(req.h,nullptr))return updateError;
    DWORD code=0,len=sizeof code;
    if(!WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&code,&len,nullptr)||code!=200)return updateError;
    for(;;){
        DWORD n=0;
        if(!WinHttpReadData(req.h,buffer,sizeof buffer,&n))return updateError;
        if(!n)break;
        data.append(buffer,n);
        if(data.size()>2097152)return updateError;
    }
#else
    // Fixed command and URL only. Do not read user curl configuration.
#ifdef __FreeBSD__
    constexpr auto curl="/usr/local/bin/curl";
#else
    constexpr auto curl="/usr/bin/curl";
#endif
    std::string cmd=std::string(curl)+" -q -fsS --max-time 12 --max-filesize 2097152 -A ANSI-X-Studio/0.1 "
        "'https://api.github.com/repos/xbit44/ansi-x-studio/releases?per_page=12' 2>/dev/null";
    auto stream=popen(cmd.c_str(),"r");
    if(!stream)return updateError;
    while(auto n=fread(buffer,1,sizeof buffer,stream)){
        data.append(buffer,n);
        if(data.size()>2097152)break;
    }
    if(pclose(stream)!=0||data.size()>2097152)return updateError;
#endif
    return releaseStatus(data);
}
class UpdateCheck {
    std::future<std::string> pending;
public:
    bool start(){
        if(pending.valid())return false;
        pending=std::async(std::launch::async,checkRelease);
        return true;
    }
    bool ready(){return pending.valid()&&pending.wait_for(std::chrono::seconds(0))==std::future_status::ready;}
    std::string result(){return pending.get();}
};
}

#pragma once
#include "engine.h"
#include <algorithm>
#include <cmath>

namespace ax {
namespace crop52 {
enum Part { Draw=0, Left=1, Right=2, Top=4, Bottom=8, Move=16 };

inline int hit(double x,double y,double left,double top,double right,double bottom,double radius,bool selected){
    if(x<left-radius||x>right+radius||y<top-radius||y>bottom+radius)return Draw;
    // Reserve the center for moving even when the handles are close together.
    auto onEdge=[](double p,double a,double b,double tolerance){
        return p<a||p>b||std::min(p-a,b-p)<=std::min(tolerance,(b-a)/4);
    };
    int part=Draw;
    if(onEdge(x,left,right,radius))part|=x<(left+right)/2?Left:Right;
    if(onEdge(y,top,bottom,radius))part|=y<(top+bottom)/2?Top:Bottom;
    return part?part:selected?Move:Draw;
}

template<class Paint>
void handles(double l,double t,double r,double b,Paint paint){
    for(int p:{Left|Top,Right|Top,Left|Bottom,Right|Bottom,int(Left),int(Right),int(Top),int(Bottom)}){
        if((!(p&3)&&r-l<18)||(!(p&12)&&b-t<18))continue;
        paint(p,p&Left?l:p&Right?r:(l+r)/2,p&Top?t:p&Bottom?b:(t+b)/2);
    }
}

// Measure from mouse-down so a grab anywhere in the hit area starts without a jump.
inline Box resize(Box box,int part,int dx,int dy,int width,int height){
    if(!box.w)box={0,0,width,height};
    int l=box.x,t=box.y,r=l+box.w,b=t+box.h;
    if(part&Left)l=std::clamp(l+dx,0,r-1);
    if(part&Right)r=std::clamp(r+dx,l+1,width);
    if(part&Top)t=std::clamp(t+dy,0,b-1);
    if(part&Bottom)b=std::clamp(b+dy,t+1,height);
    return {l,t,r-l,b-t};
}
}
}

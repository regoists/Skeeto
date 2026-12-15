#pragma once
#include "navigation/skeeto_navigation/nav.h"
#include "navigation/skeeto_navigation/guidance.h"
#include "navigation/skeeto_navigation/items.h"
namespace minimap {
constexpr int Pixels=320;
constexpr int DetailedPixels=480;
constexpr bool WantsDetailedRaster(int drawSize){return drawSize>Pixels;}
struct Point {float x,y;};
inline void SinCos(float degrees,float& s,float& c){
    // Bounded polynomial; avoids an external CRT dependency.
    float x=degrees*0.0174532925199433f;
    while(x>3.141592654f)x-=6.283185307f;while(x< -3.141592654f)x+=6.283185307f;
    float x2=x*x;
    s=x*(1+x2*(-1.f/6+x2*(1.f/120+x2*(-1.f/5040+x2*(1.f/362880+x2*(-1.f/39916800))))));
    c=1+x2*(-1.f/2+x2*(1.f/24+x2*(-1.f/720+x2*(1.f/40320+x2*(-1.f/3628800+x2/479001600)))));
}
struct View {
    Vec player{};float yaw=0,range=1200,ground=0,band=96;int layer=0,style=0,shape=0;bool rotate=true,layering=true;
    float s=0,c=1,scale=1,markerScale=1;
    unsigned groundArea=nav::Invalid;
    void Prepare(){SinCos(yaw,s,c);scale=(Pixels-16)/(2*range);}
    Point Project(float x,float y)const{float dx=x-player.x,dy=y-player.y;
        return rotate?Point{Pixels*.5f+(dx*s-dy*c)*scale,Pixels*.5f-(dx*c+dy*s)*scale}:Point{Pixels*.5f+dx*scale,Pixels*.5f-dy*scale};}
    Vec World(float x,float y)const{float dx=(x-Pixels*.5f)/scale,dy=-(y-Pixels*.5f)/scale;
        return rotate?Vec{player.x+dx*s+dy*c,player.y-dx*c+dy*s,0}:Vec{player.x+dx,player.y+dy,0};}
    float LayerZ()const{return ground+layer*192.f;}
};
inline unsigned Color(unsigned r,unsigned g,unsigned b,unsigned a=255){return r|(g<<8)|(b<<16)|(a<<24);}
struct Scene {
    View view;Vec teammates[64]{};int count=0;unsigned meshSerial=0,overlaySerial=0,routeSerial=0;
    static bool Moved(Vec a,Vec b,float tolerance){return nav::Abs(a.x-b.x)>tolerance||nav::Abs(a.y-b.y)>tolerance||nav::Abs(a.z-b.z)>2;}
    bool TerrainMatches(const Scene& other)const {
        const auto& a=view;const auto& b=other.view;
        float delta=nav::Abs(a.yaw-b.yaw);if(delta>180)delta=nav::Abs(delta-360);
        return meshSerial==other.meshSerial&&a.style==b.style&&a.shape==b.shape&&a.rotate==b.rotate&&(!a.rotate||delta<=.25f)&&
            a.markerScale==b.markerScale&&a.range==b.range&&a.groundArea==b.groundArea&&a.band==b.band&&a.layer==b.layer&&a.layering==b.layering&&
            nav::Abs(a.ground-b.ground)<=2&&!Moved(a.player,b.player,.35f/a.scale);
    }
    bool Matches(const Scene& other)const {
        const auto& a=view;const auto& b=other.view;
        float delta=nav::Abs(a.yaw-b.yaw);if(delta>180)delta=nav::Abs(delta-360);
        if(meshSerial!=other.meshSerial||overlaySerial!=other.overlaySerial||routeSerial!=other.routeSerial||count!=other.count||a.style!=b.style||a.shape!=b.shape||delta>.25f||
           a.markerScale!=b.markerScale||a.range!=b.range||a.groundArea!=b.groundArea||a.band!=b.band||a.layer!=b.layer||a.rotate!=b.rotate||a.layering!=b.layering||
           nav::Abs(a.ground-b.ground)>2||Moved(a.player,b.player,.35f/a.scale))return false;
        for(int i=0;i<count;++i)if(Moved(teammates[i],other.teammates[i],.35f/a.scale))return false;
        return true;
    }
};
// The panel is the map disc only; no text rows sit above or below it.
struct Layout {
    int x,y,size,font,margin;
    static Layout Make(int width,int height,int requested,int posX,int posY){
        Layout l{};l.font=Limit(height*14/1080,12,26);l.margin=Limit(20*height/1080,12,64);
        int maximum=int(nav::Min(float(width-2*l.margin),float(height-2*l.margin)));
        l.size=Limit(requested*height/1080,160,Limit(maximum,160,16000));
        int travelX=width-2*l.margin-l.size,travelY=height-2*l.margin-l.size;
        if(travelX<0)travelX=0;if(travelY<0)travelY=0;
        l.x=l.margin+(Limit(posX,0,10000)*travelX+5000)/10000;
        l.y=l.margin+(Limit(posY,0,10000)*travelY+5000)/10000;return l;
    }
};
// Disc geometry in texture pixels around the texture centre.
constexpr float Center=Pixels*.5f,Rim=Pixels*.5f-1.5f,RingInner=Rim-5,TickOuter=RingInner-1;
constexpr float TargetRadius=TickOuter-22,TeamRadius=TickOuter-16;
inline float Root(float x){
    if(x<=0)return 0;union{float f;unsigned u;}bits{x};bits.u=(bits.u>>1)+0x1fbd1df5u;float r=bits.f;
    for(int i=0;i<3;++i)r=.5f*(r+x/r);return r;
}
// Shape 0 is the disc, shape 1 a rounded square with the same outer extent.
constexpr float SquareCorner=22;
// Clamp a texture point into the shape; `limit` is the disc radius or square half extent.
inline Point ClampShape(Point p,int shape,float limit,bool* clamped=nullptr){
    float dx=p.x-Center,dy=p.y-Center;
    if(!shape){float d=Root(dx*dx+dy*dy);bool outside=d>limit;
        if(clamped)*clamped=outside;return outside?Point{Center+dx*limit/d,Center+dy*limit/d}:p;}
    bool outside=false;
    if(dx>limit){dx=limit;outside=true;}else if(dx<-limit){dx=-limit;outside=true;}
    if(dy>limit){dy=limit;outside=true;}else if(dy<-limit){dy=-limit;outside=true;}
    const float corner=nav::Max(SquareCorner-(Rim-limit),6.f),inner=limit-corner;
    float ax=nav::Abs(dx)-inner,ay=nav::Abs(dy)-inner;
    if(ax>0&&ay>0){float d=Root(ax*ax+ay*ay);if(d>corner){float k=corner/d;ax*=k;ay*=k;dx=(dx<0?-1.f:1.f)*(inner+ax);dy=(dy<0?-1.f:1.f)*(inner+ay);outside=true;}}
    if(clamped)*clamped=outside;return outside?Point{Center+dx,Center+dy}:p;
}
inline Point TargetPoint(const View& v,const guidance::Navigator& n,bool* clamped=nullptr){
    Vec target=n.Target();return ClampShape(v.Project(target.x,target.y),v.shape,TargetRadius,clamped);
}
inline Point TeamPoint(const View& v,Vec p,bool* clamped=nullptr){return ClampShape(v.Project(p.x,p.y),v.shape,TeamRadius,clamped);}
inline float NorthBadge(float markerScale){return float(Limit(int(7*markerScale+.5f),5,13));}
inline Point NorthPoint(const View& v){
    Point north=v.Project(v.player.x,v.player.y+v.range);float dx=north.x-Center,dy=north.y-Center,d=Root(dx*dx+dy*dy);
    float r=TickOuter-NorthBadge(v.markerScale)-3;if(d<=.001f)return {Center,Center-r};
    if(!v.shape)return {Center+dx*r/d,Center+dy*r/d};
    float m=nav::Max(nav::Abs(dx),nav::Abs(dy));return ClampShape({Center+dx*r/m,Center+dy*r/m},1,r);
}
// Outer coverage and the bright rim both span several texture pixels. A one-pixel
// colour step stays stair-stepped after the 320 map is scaled up.
constexpr float EdgeAa=5.f,RimFade=8.f;
// Built once per texture size and shape. Geometry stays in logical map pixels.
template<int Size>
struct DiscMaskAt {
    static constexpr float LogicalStep=float(Pixels)/Size;
    enum : unsigned char {Outside,Map,Casing,Accent};
    unsigned char alpha[Size*Size],shade[Size*Size],frame[Size*Size],accent[Size*Size],kind[Size*Size];
    explicit DiscMaskAt(int shape){
        auto depthAt=[&](float px,float py){float dx=px-Center,dy=py-Center;
            if(!shape)return Rim-Root(dx*dx+dy*dy);
            float ax=nav::Abs(dx)-(Rim-SquareCorner),ay=nav::Abs(dy)-(Rim-SquareCorner);
            float sdf=Root(nav::Max(ax,0.f)*nav::Max(ax,0.f)+nav::Max(ay,0.f)*nav::Max(ay,0.f))+nav::Min(nav::Max(ax,ay),0.f)-SquareCorner;
            return -sdf;};
        for(int y=0;y<Size;++y)for(int x=0;x<Size;++x){int at=y*Size+x;
            float centerDepth=depthAt((x+.5f)*LogicalStep,(y+.5f)*LogicalStep),fade;
            if(!shape){float d=Rim-centerDepth;fade=(d-RingInner*.78f)/(RingInner*.22f);}
            else fade=(26-centerDepth)/26;
            float cover=0,rim=0,band=0;
            for(int sy=0;sy<2;++sy)for(int sx=0;sx<2;++sx){float depth=depthAt((x+.25f+sx*.5f)*LogicalStep,(y+.25f+sy*.5f)*LogicalStep);
                float edge=(depth+EdgeAa*.5f)/EdgeAa;if(edge<0)edge=0;else if(edge>1)edge=1;cover+=edge;
                float t=1.f-depth/RimFade;if(t<0)t=0;else if(t>1)t=1;rim+=t*t*(3.f-2.f*t);
                float bump=1.f-nav::Abs(depth-3.f)/4.f;if(bump<0)bump=0;band+=bump*bump;}
            cover*=.25f;rim*=.25f;band*=.25f;
            alpha[at]=(unsigned char)(cover<=0?0:cover>=1?255:int(cover*255.f+.5f));
            frame[at]=(unsigned char)(rim<=0?0:rim>=1?255:int(rim*255.f+.5f));
            accent[at]=(unsigned char)(band<=0?0:int(band*154.f+.5f));
            kind[at]=!alpha[at]?Outside:!frame[at]&&!accent[at]?Map:Casing;
            shade[at]=(unsigned char)(fade<=0?255:255-int(nav::Min(fade,1.f)*58));
        }
    }
};
using DiscMask=DiscMaskAt<Pixels>;
template<int Size=Pixels>
inline const DiscMaskAt<Size>& Mask(int shape){
    if(shape){
        static const DiscMaskAt<Size> square(1);
        return square;
    }
    static const DiscMaskAt<Size> disc(0);
    return disc;
}
inline const DiscMask& Disc(){return Mask(0);}
struct DiscPalette {unsigned casing,accent,major,minor,letter,badge;};
inline DiscPalette Palette(int style){
    return style?DiscPalette{Color(6,14,9),Color(192,167,111),Color(217,191,135),Color(112,99,76),Color(240,214,154),Color(10,20,13)}
                :DiscPalette{Color(9,16,21),Color(133,171,184),Color(161,200,211),Color(80,102,116),Color(226,240,238),Color(13,22,30)};
}
template<int Size>
struct RasterAt {
    static constexpr int TextureSize=Size;
    static constexpr float Scale=float(Size)/Pixels;
    static constexpr unsigned TerrainPixelLimit=unsigned(2000000ull*Size*Size/Pixels/Pixels);
    static Point TexturePoint(Point p){return {p.x*Scale,p.y*Scale};}
    unsigned rgba[Size*Size]{};
    unsigned terrain[Size*Size]{};unsigned terrainBuilds=0;
    unsigned char coverage[Size*Size]{};
    unsigned char heightColor[Size*Size]{};
    // Render-only topology: no coverage, height, or NAV connection is changed.
    unsigned char detail[Size*Size]{};
    unsigned flood[Size*Size]{};
    unsigned softenedHoles=0,softenedIslands=0;
    unsigned activeAreas=0,pixelWork=0;bool budgetExceeded=false;
    // Clip world-space projections before rasterizing the stroke.
    bool Clip(Point& a,Point& b){
        float dx=b.x-a.x,dy=b.y-a.y,t0=0,t1=1;
        const float p[]={-dx,dx,-dy,dy},q[]={a.x-3,Pixels-4-a.x,a.y-3,Pixels-4-a.y};
        for(int i=0;i<4;++i){if(nav::Abs(p[i])<.00001f){if(q[i]<0)return false;continue;}float t=q[i]/p[i];if(p[i]<0){if(t>t1)return false;t0=nav::Max(t0,t);}else{if(t<t0)return false;t1=nav::Min(t1,t);}}
        Point origin=a;a={origin.x+dx*t0,origin.y+dy*t0};b={origin.x+dx*t1,origin.y+dy*t1};return true;
    }
    void Blend(int x,int y,unsigned color,unsigned alpha){
        if(x<3||y<3||x>=Size-3||y>=Size-3)return;auto& dest=rgba[y*Size+x];unsigned inv=255-alpha;
        dest=(dest&0xff000000u)|(Color(((dest&255)*inv+(color&255)*alpha)/255,(((dest>>8)&255)*inv+((color>>8)&255)*alpha)/255,(((dest>>16)&255)*inv+((color>>16)&255)*alpha)/255)&0xffffffu);
    }
    // Sweep along the major axis. Each column visits only a narrow band
    // around the capsule, even for routes crossing the whole map diagonally.
    void Stroke(Point a,Point b,unsigned color,int radius){
        a=TexturePoint(a);b=TexturePoint(b);
        const bool transpose=nav::Abs(b.y-a.y)>nav::Abs(b.x-a.x);
        if(transpose){a={a.y,a.x};b={b.y,b.x};}
        if(a.x>b.x){const Point start=a;a=b;b=start;}
        const float dx=b.x-a.x,dy=b.y-a.y;
        const float invLengthSq=dx>0.f?1.f/(dx*dx+dy*dy):0.f;
        const float slope=dx>0.f?dy/dx:0.f;
        const float inner=(radius+.5f)*Scale-.5f,outer=inner+1.f;
        const float outerSq=outer*outer,innerSq=inner*inner;
        const float band=outer*(1.f+nav::Abs(slope));
        const int first=Limit(int(a.x-outer),3,Size-4),last=Limit(int(b.x+outer),3,Size-4);
        for(int u=first;u<=last;++u){
            const float px=u+.5f-a.x;
            const float middle=a.y+slope*Limit(px,0.f,dx);
            const int low=Limit(int(middle-band),3,Size-4),high=Limit(int(middle+band),3,Size-4);
            for(int v=low;v<=high;++v){
                const float py=v+.5f-a.y;
                const float along=Limit((px*dx+py*dy)*invLengthSq,0.f,1.f);
                const float ex=px-dx*along,ey=py-dy*along,distSq=ex*ex+ey*ey;
                if(distSq>=outerSq)continue;
                const unsigned alpha=distSq<=innerSq?255u:unsigned((outer-Root(distSq))*255.f+.5f);
                Blend(transpose?v:u,transpose?u:v,color,alpha);
            }
        }
    }
    void Dot(Point at,unsigned color,int radius){Stroke(at,at,color,radius);}
    void Line(Point a,Point b,unsigned color,int radius=0){
        if(Clip(a,b))Stroke(a,b,color,radius);
    }
    static float Side(Point a,Point b,Point p){return (b.x-a.x)*(p.y-a.y)-(b.y-a.y)*(p.x-a.x);}
    void Triangle(Point a,Point b,Point c,unsigned color,unsigned alpha=255){
        a=TexturePoint(a);b=TexturePoint(b);c=TexturePoint(c);
        int x0=Limit(int(nav::Min(a.x,nav::Min(b.x,c.x)))-1,3,Size-4),x1=Limit(int(nav::Max(a.x,nav::Max(b.x,c.x)))+1,3,Size-4);
        int y0=Limit(int(nav::Min(a.y,nav::Min(b.y,c.y)))-1,3,Size-4),y1=Limit(int(nav::Max(a.y,nav::Max(b.y,c.y)))+1,3,Size-4);
        float sign=Side(a,b,c)>=0?1.f:-1.f;
        for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){unsigned covered=0;for(int j=0;j<2;++j)for(int i=0;i<2;++i){Point p{float(x)+.25f+i*.5f,float(y)+.25f+j*.5f};if(Side(a,b,p)*sign>=0&&Side(b,c,p)*sign>=0&&Side(c,a,p)*sign>=0)++covered;}if(covered)Blend(x,y,color,alpha*covered/4);}
    }
    void Cover(int at,unsigned char level,unsigned char tint){
        if(level>coverage[at]||(level==coverage[at]&&nav::Abs(float(tint)-128)<nav::Abs(float(heightColor[at])-128))){coverage[at]=level;heightColor[at]=tint;}
    }
    // Only real ground links across a shared, step-height seam extend the visible floor.
    static bool WalkSeam(const nav::Area& a,const nav::Area& b){
        constexpr float seam=4.f,step=18.f; // L4D2 NAV StepHeight
        constexpr unsigned jump=0x2;
        if(((a.flags|b.flags)&jump)||!guidance::Walkable(b))return false;
        const float ox=nav::Min(a.x2,b.x2)-nav::Max(a.x1,b.x1);
        const float oy=nav::Min(a.y2,b.y2)-nav::Max(a.y1,b.y1);
        if(!((nav::Abs(ox)<=seam&&oy>seam)||(nav::Abs(oy)<=seam&&ox>seam)))return false;
        const Vec p=guidance::Portal(a,b);
        return nav::Abs(nav::Height(b,p.x,p.y)-p.z)<=step;
    }
    unsigned walkBits[(nav::MaxAreas+31)/32]{};
    bool WalkConnected(unsigned index)const{
        return index<nav::MaxAreas&&(walkBits[index/32]&(1u<<(index%32)))!=0;
    }
    void FindWalkableFloor(const nav::Mesh& mesh,const View& v){
        memset(walkBits,0,((mesh.count+31)/32)*sizeof(unsigned));
        if(!v.layering||v.groundArea>=mesh.count||!guidance::Walkable(mesh.areas[v.groundArea]))return;
        unsigned queue[512],head=0,tail=0,budget=2048;
        auto add=[&](unsigned i){walkBits[i/32]|=1u<<(i%32);queue[tail++]=i;};
        add(v.groundArea);
        const float reach=v.range*1.5f;
        while(head<tail&&tail<_countof(queue)&&budget){
            const auto& a=mesh.areas[queue[head++]];
            for(unsigned e=0;e<a.edgeCount&&tail<_countof(queue)&&budget;++e){
                --budget;
                const unsigned to=mesh.edges[a.firstEdge+e];
                if(to>=mesh.count||WalkConnected(to))continue;
                const auto& b=mesh.areas[to];
                if(b.x2<v.player.x-reach||b.x1>v.player.x+reach||b.y2<v.player.y-reach||b.y1>v.player.y+reach)continue;
                if(WalkSeam(a,b))add(to);
            }
        }
    }
    void Area(const nav::Area& a,const View& v,bool connected=false){
        if(budgetExceeded)return;
        float reach=v.range*1.5f;
        if(a.x2<v.player.x-reach||a.x1>v.player.x+reach||a.y2<v.player.y-reach||a.y1>v.player.y+reach)return;
        float lo=nav::Min(nav::Min(a.z1,a.z2),nav::Min(a.zNE,a.zSW)),hi=nav::Max(nav::Max(a.z1,a.z2),nav::Max(a.zNE,a.zSW));
        if(v.layering&&!connected&&(hi<v.LayerZ()-v.band-500||lo>v.LayerZ()+v.band+500))return;
        if(a.x2-a.x1<=.01f||a.y2-a.y1<=.01f)return;
        const bool flat=hi-lo<.01f;float dz=a.z1-v.LayerZ();
        unsigned char flatLevel=(!v.layering||connected||nav::Abs(dz)<=v.band)?2:1;
        unsigned char flatTint=(unsigned char)Limit(int(128+dz*.18f),1,255);
        const float invX=1/(a.x2-a.x1),invY=1/(a.y2-a.y1);
        const float du=(v.rotate?v.s:1)*invX/(v.scale*Scale),dv=(v.rotate?-v.c:0)*invY/(v.scale*Scale);
        Point p[]={v.Project(a.x1,a.y1),v.Project(a.x2,a.y1),v.Project(a.x2,a.y2),v.Project(a.x1,a.y2)};
        for(auto& point:p)point=TexturePoint(point);
        float lowY=p[0].y,highY=lowY;for(int i=1;i<4;++i){lowY=nav::Min(lowY,p[i].y);highY=nav::Max(highY,p[i].y);}
        int first=Limit(int(lowY),2,Size-3),last=Limit(int(highY)+1,2,Size-3);bool counted=false;
        for(int y=first;y<=last;++y){float scan=y+.5f,left=1e20f,right=-1e20f;int hits=0;
            for(int edge=0;edge<4;++edge){Point u=p[edge],w=p[(edge+1)%4];if((u.y<=scan&&w.y>scan)||(w.y<=scan&&u.y>scan)){float x=u.x+(scan-u.y)*(w.x-u.x)/(w.y-u.y);left=nav::Min(left,x);right=nav::Max(right,x);++hits;}}
            if(hits<2||right<2||left>=Size-2)continue;
            int x0=Limit(int(left+.5f),2,Size-3),x1=Limit(int(right),2,Size-3);
            pixelWork+=unsigned(nav::Max(0.f,float(x1-x0+1)));
            if(pixelWork>TerrainPixelLimit){budgetExceeded=true;return;}
            if(flat){for(int x=x0;x<=x1;++x)Cover(y*Size+x,flatLevel,flatTint);if(flatLevel==2&&x1>=x0&&!counted){counted=true;++activeAreas;}continue;}
            Vec world=v.World((x0+.5f)/Scale,(y+.5f)/Scale);float u=(world.x-a.x1)*invX,w=(world.y-a.y1)*invY;
            for(int x=x0;x<=x1;++x,u+=du,w+=dv){float uu=Limit(u,0.f,1.f),ww=Limit(w,0.f,1.f);
                float z=(a.z1+(a.zNE-a.z1)*uu)*(1-ww)+(a.zSW+(a.z2-a.zSW)*uu)*ww,dz=z-v.LayerZ();
                unsigned char level=(!v.layering||connected||nav::Abs(dz)<=v.band)?2:1;
                Cover(y*Size+x,level,(unsigned char)Limit(int(128+dz*.18f),1,255));
                if(level==2&&!counted){counted=true;++activeAreas;}
            }
        }
    }
    static bool ClipHeight(Vec& a,Vec& b,float z,float band){
        float dz=b.z-a.z;if(nav::Abs(dz)<.001f)return nav::Abs(a.z-z)<=band;
        float lo=(z-band-a.z)/dz,hi=(z+band-a.z)/dz;if(lo>hi){float swap=lo;lo=hi;hi=swap;}
        lo=nav::Max(lo,0.f);hi=nav::Min(hi,1.f);if(lo>hi)return false;
        Vec start=a,delta=b-a;a=start+delta*lo;b=start+delta*hi;return true;
    }
    void ClassifyDetail(const View& v){
        softenedHoles=softenedIslands=0;for(auto& d:detail)d=0;
        const int holeSpan=int(Limit(int(20*v.markerScale+.5f),12,40)*Scale),islandSpan=int(Limit(int(10*v.markerScale+.5f),6,20)*Scale);
        const unsigned holeArea=unsigned(220*v.markerScale*v.markerScale*Scale*Scale),islandArea=unsigned(36*v.markerScale*v.markerScale*Scale*Scale);
        // Flood four-connected horizontal runs, not individual pixels. Large
        // open regions then enqueue one record per row instead of per pixel.
        static_assert(Size<=512, "minimap flood runs use nine-bit coordinates");
        constexpr int low=2,high=Size-3;
        constexpr int playerLow=Size/2-int(16*Scale),playerHigh=Size/2+int(16*Scale);
        for(int y=low;y<=high;++y)for(int x=low;x<=high;++x){
            const int start=y*Size+x;
            if(detail[start])continue;
            const bool floor=coverage[start]==2;
            bool border=false,player=false;
            unsigned head=0,tail=0,area=0;
            int minX=x,maxX=x,minY=y,maxY=y;
            auto open=[&](int at){return !detail[at]&&(coverage[at]==2)==floor;};
            auto addRun=[&](int row,int seed){
                const int at=row*Size;
                int left=seed,right=seed;
                while(left>low&&open(at+left-1))--left;
                while(right<high&&open(at+right+1))++right;
                const int width=right-left+1;
                memset(detail+at+left,1,width);
                area+=width;
                flood[tail++]=(unsigned(row)<<18)|(unsigned(left)<<9)|unsigned(right);
                if(left<minX)minX=left;
                if(right>maxX)maxX=right;
                if(row<minY)minY=row;
                if(row>maxY)maxY=row;
                border|=row==low||row==high||left==low||right==high;
                player|=row>=playerLow&&row<=playerHigh&&left<=playerHigh&&right>=playerLow;
                return right;
            };
            addRun(y,x);
            while(head<tail){
                const unsigned run=flood[head++];
                const int row=int(run>>18),left=int((run>>9)&511u),right=int(run&511u);
                for(int adjacent=row-1;adjacent<=row+1;adjacent+=2){
                    if(adjacent<low||adjacent>high)continue;
                    const int at=adjacent*Size;
                    for(int col=left;col<=right;++col)
                        if(open(at+col))col=addRun(adjacent,col);
                }
            }
            // Keep the identical outline policy: only enclosed small voids
            // and small islands that do not contain the view center are softened.
            unsigned char mode=1;
            if(!floor&&!border&&area<=holeArea&&maxX-minX<holeSpan&&maxY-minY<holeSpan){mode=2;++softenedHoles;}
            if(floor&&!border&&!player&&area<=islandArea&&maxX-minX<islandSpan&&maxY-minY<islandSpan){mode=3;++softenedIslands;}
            if(mode!=1)for(unsigned i=0;i<tail;++i){
                const unsigned run=flood[i];
                const int row=int(run>>18),left=int((run>>9)&511u),right=int(run&511u);
                memset(detail+row*Size+left,mode,right-left+1);
            }
        }
    }
    void BuildTerrain(const nav::Mesh& mesh,const View& v){
        ++terrainBuilds;
        const bool tactical=v.style!=0;
        activeAreas=pixelWork=0;budgetExceeded=false;for(int i=0;i<Size*Size;++i){coverage[i]=0;heightColor[i]=0;rgba[i]=tactical?Color(13,23,22):Color(15,24,34);}
        FindWalkableFloor(mesh,v);
        const float reach=v.range*1.5f;
        mesh.grid.Query(mesh.areas,mesh.count,v.player.x-reach,v.player.y-reach,v.player.x+reach,v.player.y+reach,
            [&](unsigned i){if(!budgetExceeded)Area(mesh.areas[i],v,WalkConnected(i));});
        ClassifyDetail(v);
        for(int y=2;y<Size-2;++y)for(int x=2;x<Size-2;++x){int at=y*Size+x;unsigned char level=coverage[at];
            if(level==2){bool edge=coverage[at-1]!=2||coverage[at+1]!=2||coverage[at-Size]!=2||coverage[at+Size]!=2;
                bool major=(coverage[at-1]!=2&&detail[at-1]!=2)||(coverage[at+1]!=2&&detail[at+1]!=2)||(coverage[at-Size]!=2&&detail[at-Size]!=2)||(coverage[at+Size]!=2&&detail[at+Size]!=2);
                unsigned h=heightColor[at];
                rgba[at]=tactical
                    ? detail[at]==3?Color(46,73,58):edge?(major?Color(151,183,149):Color(87,118,96)):Color(49+h/20,78+h/22,67+h/24)
                    : detail[at]==3?Color(53,75,91):edge?(major?Color(145,175,195):Color(91,117,134)):Color(61+h/21,88+h/21,108+h/20);}
            else if(level==1)rgba[at]=tactical?Color(27,42,36):Color(29,44,57);
            else if(detail[at]==2)rgba[at]=tactical?Color(48,70,57):Color(48,69,84);
        }
        FilterTerrain();
    }
    // Filter the finished contour colors into the terrain cache. NAV coverage,
    // marker edges and the map silhouette have their own independent inputs.
    void FilterTerrain(){
        for(int i=0;i<Size*Size;++i)terrain[i]=rgba[i];
        constexpr unsigned rb=0x00ff00ffu,green=0x0000ff00u;
        for(int y=1;y<Size-1;++y)for(int x=1;x<Size-1;++x){
            const int i=y*Size+x;
            const unsigned c=rgba[i],l=rgba[i-1],r=rgba[i+1],u=rgba[i-Size],d=rgba[i+Size];
            if(c==l&&c==r&&c==u&&c==d)continue;
            const unsigned ul=rgba[i-Size-1],ur=rgba[i-Size+1],dl=rgba[i+Size-1],dr=rgba[i+Size+1];
            auto channel=[&](unsigned mask){
                // Retain half the contour's center color so the filter smooths
                // steps without washing out the one-pixel contour.
                const unsigned weighted=8*(c&mask)+(l&mask)+(r&mask)+(u&mask)+(d&mask)
                    +(ul&mask)+(ur&mask)+(dl&mask)+(dr&mask);
                return (weighted>>4)&mask;
            };
            terrain[i]=(c&0xff000000u)|channel(rb)|channel(green);
        }
    }
    void Compose(const nav::Mesh& mesh,const View& v,const Vec* teammates=nullptr,int count=0,const guidance::Navigator* navigator=nullptr){
        for(int i=0;i<Size*Size;++i)rgba[i]=terrain[i];
        if(navigator)Navigation(mesh,v,*navigator);
        for(int i=0;i<count;++i)Teammate(v,teammates[i]);
        // Heading marker is always drawn, even when NAV is missing.
        float kMarker=v.markerScale;int casing=Limit(int(2*kMarker+.5f),1,4);
        float dx=v.rotate?0:v.c,dy=v.rotate?-1:-v.s;Point center{Pixels*.5f,Pixels*.5f};
        Point tip{center.x+dx*12*kMarker,center.y+dy*12*kMarker},left{center.x-dx*7*kMarker-dy*7*kMarker,center.y-dy*7*kMarker+dx*7*kMarker},right{center.x-dx*7*kMarker+dy*7*kMarker,center.y-dy*7*kMarker-dx*7*kMarker};
        Triangle(center,{center.x+dx*39*kMarker-dy*21*kMarker,center.y+dy*39*kMarker+dx*21*kMarker},{center.x+dx*39*kMarker+dy*21*kMarker,center.y+dy*39*kMarker-dx*21*kMarker},Color(244,242,220),18);
        Line(tip,left,Color(8,17,22),casing);Line(left,right,Color(8,17,22),casing);Line(right,tip,Color(8,17,22),casing);
        Triangle(tip,left,right,Color(244,242,220));Triangle(center,left,right,Color(203,207,192));
        // One pass over the existing texture: disc coverage, rim and inner shading.
        const auto& mask=Mask<Size>(v.shape);const DiscPalette palette=Palette(v.style);
        auto mix=[&](unsigned dst,unsigned src,unsigned w){unsigned inv=255-w;
            return Color(((dst&255)*inv+(src&255)*w)/255,(((dst>>8)&255)*inv+((src>>8)&255)*w)/255,(((dst>>16)&255)*inv+((src>>16)&255)*w)/255);};
        for(int i=0;i<Size*Size;++i){if(!mask.alpha[i]){rgba[i]=0;continue;}
            unsigned c=rgba[i],s=mask.shade[i];c=Color((c&255)*s/255,((c>>8)&255)*s/255,((c>>16)&255)*s/255);
            if(mask.frame[i])c=mix(c,palette.casing,mask.frame[i]);
            if(mask.accent[i])c=mix(c,palette.accent,mask.accent[i]);
            rgba[i]=(c&0xffffffu)|(unsigned(mask.alpha[i])<<24);}
        Point north=NorthPoint(v);
        if(!v.shape){
            // Twelve bearings; cardinals are longer and north carries its own badge.
            float nx=(north.x-Center)/(TickOuter-NorthBadge(kMarker)-3),ny=(north.y-Center)/(TickOuter-NorthBadge(kMarker)-3);
            for(int i=1;i<12;++i){float s,c;SinCos(i*30.f,s,c);float tx=nx*c-ny*s,ty=nx*s+ny*c;
                float length=i%3?5.f:9.f;Line({Center+tx*(TickOuter-length),Center+ty*(TickOuter-length)},{Center+tx*TickOuter,Center+ty*TickOuter},i%3?palette.minor:palette.major);}
            if(v.style)for(int side=-1;side<=1;side+=2){float s,c;SinCos(side*9.f,s,c);float tx=nx*c-ny*s,ty=nx*s+ny*c;
                Line({Center+tx*(TickOuter-4),Center+ty*(TickOuter-4)},{Center+tx*TickOuter,Center+ty*TickOuter},palette.major);}
        }else{
            // Square: corner brackets frame the map; the tactical style adds edge-centre ticks.
            const float corner=TickOuter-9,arm=18;
            for(int sx=-1;sx<=1;sx+=2)for(int sy=-1;sy<=1;sy+=2){Point c{Center+sx*corner,Center+sy*corner};
                Line(c,{c.x-sx*arm,c.y},palette.major);Line(c,{c.x,c.y-sy*arm},palette.major);}
            if(v.style)for(int side=-1;side<=1;side+=2){
                Line({Center+side*TickOuter,Center-5},{Center+side*(TickOuter-6),Center-5},palette.minor);Line({Center+side*TickOuter,Center+5},{Center+side*(TickOuter-6),Center+5},palette.minor);
                Line({Center-5,Center+side*TickOuter},{Center-5,Center+side*(TickOuter-6)},palette.minor);Line({Center+5,Center+side*TickOuter},{Center+5,Center+side*(TickOuter-6)},palette.minor);}
        }
        int badge=int(NorthBadge(kMarker));Dot(north,palette.accent,badge+1);Dot(north,palette.badge,badge);
        float n=kMarker*.8f;
        Line({north.x-3*n,north.y+4*n},{north.x-3*n,north.y-4*n},palette.letter);Line({north.x-3*n,north.y-4*n},{north.x+3*n,north.y+4*n},palette.letter);Line({north.x+3*n,north.y+4*n},{north.x+3*n,north.y-4*n},palette.letter);
        // Keep the silhouette authoritative for final texture opacity.
        for(int i=0;i<Size*Size;++i){unsigned a=mask.alpha[i];rgba[i]=a?(rgba[i]&0xffffffu)|(a<<24):0;}
    }
    void Build(const nav::Mesh& mesh,const View& v,const Vec* teammates=nullptr,int count=0,const guidance::Navigator* navigator=nullptr){
        BuildTerrain(mesh,v);Compose(mesh,v,teammates,count,navigator);
    }
    void RouteSegment(const View& v,Vec from,Vec to,unsigned color=Color(101,220,209),bool dashed=false,bool connected=false){
        if(v.layering&&!connected&&!ClipHeight(from,to,v.LayerZ(),v.band))return;
        Point a=v.Project(from.x,from.y),b=v.Project(to.x,to.y);if(!Clip(a,b))return;
        int stroke=Limit(int(v.markerScale+.5f),1,2);
        Stroke(a,b,Color(8,17,22),stroke+1);
        if(!dashed){Stroke(a,b,color,stroke);return;}
        const float dx=b.x-a.x,dy=b.y-a.y;
        const int steps=int(nav::Max(nav::Abs(dx),nav::Abs(dy)))+1;
        const int period=Limit(int(10*v.markerScale),6,20),dash=Limit(int(6*v.markerScale),4,12);
        auto at=[&](int i){const float t=float(i)/steps;return Point{a.x+dx*t,a.y+dy*t};};
        for(int i=0;i<=steps;i+=period)Stroke(at(i),at(Limit(i+dash-1,0,steps)),color,stroke);
    }
    void LadderMarker(const View& v,Vec at){
        if(v.layering&&nav::Abs(at.z-v.LayerZ())>v.band)return;Point p=v.Project(at.x,at.y);if(p.x<9||p.x>Pixels-10||p.y<9||p.y>Pixels-10)return;
        unsigned c=Color(130,201,255);Dot(p,Color(7,22,24),7);Line({p.x-3,p.y-5},{p.x-3,p.y+5},c);Line({p.x+3,p.y-5},{p.x+3,p.y+5},c);
        for(int y=-3;y<=3;y+=3)Line({p.x-3,p.y+y},{p.x+3,p.y+y},c);
    }
    void Navigation(const nav::Mesh& mesh,const View& v,const guidance::Navigator& n){
        if(n.selected<0||unsigned(n.selected)>=n.goalCount)return;
        Vec entry=v.player;
        for(unsigned i=1;n.state==guidance::State::Route&&i<n.routeCount;++i){
            unsigned from=n.route[i-1],to=n.route[i];if(from>=mesh.count||to>=mesh.count)break;
            const auto& a=mesh.areas[from];const auto& b=mesh.areas[to];
            entry={Limit(entry.x,a.x1,a.x2),Limit(entry.y,a.y1,a.y2),0};entry.z=nav::Height(a,entry.x,entry.y);
            const unsigned edgeIndex=n.nodes[from].edge;if(edgeIndex>=n.linkCount)break;
            const auto& link=n.links[edgeIndex];
            if(link.ladder<mesh.ladderCount){
                const auto& l=mesh.ladders[link.ladder];Vec bottom=link.down?l.top:l.bottom,top=link.down?l.bottom:l.top;
                RouteSegment(v,entry,bottom);RouteSegment(v,bottom,top,Color(130,201,255));
                LadderMarker(v,bottom);LadderMarker(v,top);entry=top;
            }else{
                Vec exit=guidance::Portal(a,b,link.direction);
                const bool connected=WalkConnected(from)&&WalkConnected(to)&&WalkSeam(a,b);
                RouteSegment(v,entry,exit,Color(101,220,209),false,connected);
                entry={Limit(exit.x,b.x1,b.x2),Limit(exit.y,b.y1,b.y2),0};entry.z=nav::Height(b,entry.x,entry.y);
                if(link.unusual){Vec d=entry-exit;if(d.Dot(d)<1)entry=guidance::Center(b);RouteSegment(v,exit,entry,Color(242,188,112),true); }
                else RouteSegment(v,exit,entry,Color(101,220,209),false,connected);
            }
            if(i+1==n.routeCount)RouteSegment(v,entry,n.Target(),Color(101,220,209),false,WalkConnected(to));
        }
        bool edge=false;Point at=TargetPoint(v,n,&edge);
        float dx=at.x-Center,dy=at.y-Center;
        float k=v.markerScale;auto point=[&](float x,float y){return Point{at.x+x*k,at.y+y*k};};
        unsigned color=(n.state==guidance::State::Route||n.state==guidance::State::AtGoal)?Color(101,220,209):n.state==guidance::State::Searching?Color(172,189,197):Color(242,188,112);
        Dot(at,Color(8,17,22),Limit(int(9*k),6,18));
        Line(point(-6,-1),point(0,-7),color,1);Line(point(0,-7),point(6,-1),color,1);
        Line(point(-4,0),point(-4,6),color);Line(point(-4,6),point(4,6),color);Line(point(4,6),point(4,0),color);
        if(edge){float scale=Root(dx*dx+dy*dy);dx/=scale;dy/=scale;Point tip=point(dx*13,dy*13);
            Line(tip,{tip.x+(-dx*4-dy*3)*k,tip.y+(-dy*4+dx*3)*k},color);Line(tip,{tip.x+(-dx*4+dy*3)*k,tip.y+(-dy*4-dx*3)*k},color);}
    }
    void Teammate(const View& v,Vec p){bool edge=false;Point at=TeamPoint(v,p,&edge);float k=v.markerScale;
        if(edge){float dx=at.x-Center,dy=at.y-Center,len=Root(dx*dx+dy*dy);dx/=len;dy/=len;
            Point tip{at.x+dx*5*k,at.y+dy*5*k},left{at.x+(-dx*4-dy*4)*k,at.y+(-dy*4+dx*4)*k},right{at.x+(-dx*4+dy*4)*k,at.y+(-dy*4-dx*4)*k};
            Line(tip,left,Color(8,17,22),2);Line(tip,right,Color(8,17,22),2);Triangle(tip,left,right,Color(137,183,255));return;}
        Dot(at,Color(8,17,22),Limit(int(5*k+.5f),3,10));Dot(at,Color(137,183,255),Limit(int(3*k+.5f),2,6));
        float dz=p.z-v.player.z;if(nav::Abs(dz)>100){float dir=dz>0?-1.f:1.f;Point a{at.x-3*k,at.y+dir*9*k},b{at.x,at.y+dir*12*k},c{at.x+3*k,at.y+dir*9*k};Line(a,b,Color(137,183,255));Line(b,c,Color(137,183,255));}
    }
};
using Raster=RasterAt<Pixels>;
}

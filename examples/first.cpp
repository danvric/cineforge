#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

namespace {
constexpr int W = 320, H = 180, FPS = 20, FRAMES = 120;
constexpr float PI = 3.14159265358979323846f;
struct V {
    float x{}, y{}, z{};
    V operator+(V b) const { return {x+b.x,y+b.y,z+b.z}; }
    V operator-(V b) const { return {x-b.x,y-b.y,z-b.z}; }
    V operator*(float s) const { return {x*s,y*s,z*s}; }
    V operator/(float s) const { return {x/s,y/s,z/s}; }
};
float dot(V a,V b){ return a.x*b.x+a.y*b.y+a.z*b.z; }
V cross(V a,V b){ return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
float len(V a){ return std::sqrt(dot(a,a)); }
V norm(V a){ float l=len(a); return l>1e-8f?a/l:V{}; }
V mul(V a,V b){ return {a.x*b.x,a.y*b.y,a.z*b.z}; }
V clampv(V a){ return {std::clamp(a.x,0.f,1.f),std::clamp(a.y,0.f,1.f),std::clamp(a.z,0.f,1.f)}; }

struct Ray { V o,d; };
struct Tri { V a,b,c,col; };
struct Hit { float t=1e30f; V p,n,col; bool floor=false,ok=false; };

V rotate(V p,float ax,float ay) {
    float cx=std::cos(ax), sx=std::sin(ax);
    float cy=std::cos(ay), sy=std::sin(ay);
    V q{p.x, p.y*cx-p.z*sx, p.y*sx+p.z*cx};
    return {q.x*cy+q.z*sy,q.y,-q.x*sy+q.z*cy};
}
bool triHit(const Ray& r,const Tri& t,float& d,V& n) {
    V e1=t.b-t.a,e2=t.c-t.a,p=cross(r.d,e2);
    float det=dot(e1,p);
    if(std::fabs(det)<1e-7f) return false;
    float inv=1.f/det;
    V s=r.o-t.a;
    float u=dot(s,p)*inv;
    if(u<0.f||u>1.f) return false;
    V q=cross(s,e1);
    float v=dot(r.d,q)*inv;
    if(v<0.f||u+v>1.f) return false;
    float x=dot(e2,q)*inv;
    if(x<0.001f||x>=d) return false;
    d=x; n=norm(cross(e1,e2));
    if(dot(n,r.d)>0.f)n=n*-1.f;
    return true;
}
bool sphereHit(const Ray& r,V c,float radius,float& d,V& n) {
    V oc=r.o-c;
    float b=dot(oc,r.d), k=dot(oc,oc)-radius*radius;
    float h=b*b-k;
    if(h<0.f)return false;
    h=std::sqrt(h);
    float x=-b-h;
    if(x<0.001f)x=-b+h;
    if(x<0.001f||x>=d)return false;
    d=x; n=norm(r.o+r.d*x-c); return true;
}
V sphereAt(float t){ return {std::sin(t*2.2f)*1.35f,-0.55f,std::cos(t*2.2f)*0.25f}; }

std::vector<Tri> makeCube(float t) {
    const std::array<V,8> v{{
        {-0.8f,-0.8f,-0.8f},{0.8f,-0.8f,-0.8f},
        {0.8f,0.8f,-0.8f},{-0.8f,0.8f,-0.8f},
        {-0.8f,-0.8f,0.8f},{0.8f,-0.8f,0.8f},
        {0.8f,0.8f,0.8f},{-0.8f,0.8f,0.8f}
    }};
    const int ix[12][3]={{0,2,1},{0,3,2},{4,5,6},{4,6,7},
        {0,1,5},{0,5,4},{3,7,6},{3,6,2},
        {0,4,7},{0,7,3},{1,2,6},{1,6,5}};
    const V colors[6]={{0.12f,0.48f,0.95f},{0.08f,0.72f,0.66f},
        {0.95f,0.28f,0.12f},{0.92f,0.68f,0.12f},
        {0.48f,0.2f,0.85f},{0.12f,0.78f,0.3f}};
    std::vector<Tri> out; out.reserve(12);
    float ax=0.35f+std::sin(t*0.7f)*0.18f, ay=t*1.1f;
    for(int i=0;i<12;++i) {
        V a=rotate(v[ix[i][0]],ax,ay)+V{0.f,-0.05f,0.f};
        V b=rotate(v[ix[i][1]],ax,ay)+V{0.f,-0.05f,0.f};
        V c=rotate(v[ix[i][2]],ax,ay)+V{0.f,-0.05f,0.f};
        out.push_back({a,b,c,colors[i/2]});
    }
    return out;
}
Hit trace(const Ray& r,const std::vector<Tri>& cube,V sphere) {
    Hit h;
    for(const Tri& tr:cube) {
        float d=h.t; V n;
        if(triHit(r,tr,d,n)) h={d,r.o+r.d*d,n,tr.col,false,true};
    }
    float d=h.t; V n;
    if(sphereHit(r,sphere,0.48f,d,n))
        h={d,r.o+r.d*d,n,{0.95f,0.16f,0.12f},false,true};
    if(std::fabs(r.d.y)>1e-7f) {
        d=(-1.35f-r.o.y)/r.d.y;
        if(d>0.001f&&d<h.t) {
            V p=r.o+r.d*d;
            int cx=(int)std::floor(p.x), cz=(int)std::floor(p.z);
            V c=((cx+cz)&1)?V{0.16f,0.18f,0.21f}:V{0.55f,0.57f,0.6f};
            h={d,p,{0,1,0},c,true,true};
        }
    }
    return h;
}
bool shadow(V p,V light,const std::vector<Tri>& cube,V sphere) {
    Ray r{p+light*0.003f,light};
    for(const Tri& tr:cube){float d=1e30f;V n;if(triHit(r,tr,d,n))return true;}
    float d=1e30f;V n;
    return sphereHit(r,sphere,0.48f,d,n);
}
V shade(const Ray& r,const std::vector<Tri>& cube,V sphere) {
    Hit h=trace(r,cube,sphere);
    if(!h.ok) {
        float k=0.5f*(r.d.y+1.f);
        return V{0.035f,0.055f,0.09f}*(1.f-k)+V{0.22f,0.34f,0.5f}*k;
    }
    V light=norm(V{-0.55f,0.9f,0.65f});
    float diff=std::max(0.f,dot(h.n,light));
    bool blocked=shadow(h.p+h.n*0.002f,light,cube,sphere);
    float lit=0.2f+(blocked?0.f:0.8f*diff);
    V view=norm(r.o-h.p), halfv=norm(light+view);
    float spec=blocked?0.f:std::pow(std::max(0.f,dot(h.n,halfv)),48.f)*0.28f;
    return clampv(h.col*lit+V{spec,spec,spec});
}
uint8_t byte(float x) {
    x=std::clamp(x,0.f,1.f);
    x=x<=0.0031308f?12.92f*x:1.055f*std::pow(x,1.f/2.4f)-0.055f;
    return (uint8_t)std::clamp((int)(x*255.f+0.5f),0,255);
}

void u16(std::ofstream& f,uint16_t v){f.put((char)v);f.put((char)(v>>8));}
void u32(std::ofstream& f,uint32_t v){for(int i=0;i<4;++i)f.put((char)(v>>(i*8)));}
void tag(std::ofstream& f,const char* s){f.write(s,4);}
std::streampos beginChunk(std::ofstream& f,const char* id) {
    tag(f,id); auto p=f.tellp(); u32(f,0); return p;
}
void endChunk(std::ofstream& f,std::streampos p) {
    auto e=f.tellp(); f.seekp(p); u32(f,(uint32_t)(e-p-std::streamoff(4))); f.seekp(e);
}
void writeAvi(const char* path,const std::vector<std::vector<uint8_t>>& frames) {
    const uint32_t row=(W*3u+3u)&~3u, img=row*H;
    std::ofstream f(path,std::ios::binary);
    if(!f)throw std::runtime_error("cannot create output video");
    tag(f,"RIFF"); auto riff=f.tellp(); u32(f,0); tag(f,"AVI ");
    auto hdrl=beginChunk(f,"LIST"); tag(f,"hdrl");
    auto avih=beginChunk(f,"avih");
    u32(f,1000000u/FPS);u32(f,img*FPS);u32(f,0);u32(f,0x10);
    u32(f,(uint32_t)frames.size());u32(f,0);u32(f,1);u32(f,img);
    u32(f,W);u32(f,H);for(int i=0;i<4;++i)u32(f,0);
    endChunk(f,avih);
    auto strl=beginChunk(f,"LIST");tag(f,"strl");
    auto strh=beginChunk(f,"strh");tag(f,"vids");tag(f,"DIB ");
    u32(f,0);u16(f,0);u16(f,0);u32(f,0);u32(f,1);u32(f,FPS);
    u32(f,0);u32(f,(uint32_t)frames.size());u32(f,img);u32(f,0xffffffffu);
    u32(f,0);u16(f,0);u16(f,0);u16(f,(uint16_t)W);u16(f,(uint16_t)H);
    endChunk(f,strh);
    auto strf=beginChunk(f,"strf");
    u32(f,40);u32(f,W);u32(f,H);u16(f,1);u16(f,24);u32(f,0);
    u32(f,img);u32(f,0);u32(f,0);u32(f,0);u32(f,0);
    endChunk(f,strf);endChunk(f,strl);endChunk(f,hdrl);

    auto movi=beginChunk(f,"LIST");tag(f,"movi");
    auto moviData=f.tellp();
    std::vector<uint32_t> offsets; offsets.reserve(frames.size());
    std::vector<uint8_t> rowbuf(row);
    for(const auto& frame:frames) {
        offsets.push_back((uint32_t)(f.tellp()-moviData));
        tag(f,"00db");u32(f,img);
        for(int y=H-1;y>=0;--y) {
            for(int x=0;x<W;++x) {
                size_t s=((size_t)y*W+x)*3;
                rowbuf[x*3+0]=frame[s+2];
                rowbuf[x*3+1]=frame[s+1];
                rowbuf[x*3+2]=frame[s+0];
            }
            f.write((const char*)rowbuf.data(),row);
        }
    }
    endChunk(f,movi);
    auto idx=beginChunk(f,"idx1");
    for(uint32_t off:offsets){tag(f,"00db");u32(f,0x10);u32(f,off);u32(f,img);}
    endChunk(f,idx);
    auto e=f.tellp();f.seekp(riff);u32(f,(uint32_t)(e-std::streamoff(8)));f.seekp(e);
    if(!f)throw std::runtime_error("video write failed");
}
std::vector<uint8_t> render(float time) {
    auto cube=makeCube(time); V sphere=sphereAt(time);
    V cam{4.2f,2.7f,6.2f}, target{0.f,-0.25f,0.f};
    V forward=norm(target-cam), right=norm(cross(forward,{0,1,0}));
    V up=norm(cross(right,forward));
    float aspect=(float)W/H, scale=std::tan(PI/6.f);
    std::vector<uint8_t> pix((size_t)W*H*3);
    for(int y=0;y<H;++y)for(int x=0;x<W;++x) {
        float sx=(2.f*(x+0.5f)/W-1.f)*aspect*scale;
        float sy=(1.f-2.f*(y+0.5f)/H)*scale;
        Ray r{cam,norm(forward+right*sx+up*sy)};
        V c=shade(r,cube,sphere);
        size_t i=((size_t)y*W+x)*3;
        pix[i]=byte(c.x);pix[i+1]=byte(c.y);pix[i+2]=byte(c.z);
    }
    return pix;
}
}

int main() {
    try {
        std::filesystem::create_directories("output");
        std::vector<std::vector<uint8_t>> frames;
        frames.reserve(FRAMES);
        for(int i=0;i<FRAMES;++i) {
            float t=(float)i/FPS;
            frames.push_back(render(t));
            std::cout<<"\rRendering "<<(i+1)<<"/"<<FRAMES<<std::flush;
        }
        writeAvi("output/first.avi",frames);
        std::cout<<"\nCreated output/first.avi ("<<W<<"x"<<H<<", "<<FPS<<" fps, "
                 <<FRAMES/FPS<<" seconds)\n";
    } catch(const std::exception& e) {
        std::cerr<<"\nError: "<<e.what()<<"\n";
        return 1;
    }
    return 0;
}
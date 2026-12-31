#include "cineforge.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <limits>
#include <vector>
#include <utility>

namespace cf {
namespace {

constexpr double PI = 3.14159265358979323846;
constexpr double EPS = 1e-5;

double dot(Vec3 a, Vec3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}
double length(Vec3 a) { return std::sqrt(dot(a,a)); }
Vec3 unit(Vec3 a) {
    double n = length(a);
    return n > 1e-12 ? a*(1.0/n) : Vec3{0,1,0};
}
Vec3 reflect(Vec3 v, Vec3 n) { return v-n*(2.0*dot(v,n)); }
Color add(Color a, Color b) { return {a.r+b.r,a.g+b.g,a.b+b.b}; }
Color mul(Color a, double s) { return {a.r*s,a.g*s,a.b*s}; }
Color had(Color a, Color b) { return {a.r*b.r,a.g*b.g,a.b*b.b}; }
double clamp(double x, double a, double b) { return std::max(a,std::min(b,x)); }

struct Ray { Vec3 o, d; };

struct Hit {
    double t = std::numeric_limits<double>::max();
    Vec3 p, n;
    Material mat;
    bool found = false;
};

bool hit_sphere(const Ray& ray, Vec3 center, double radius, double& t) {
    Vec3 oc = ray.o-center;
    double b = dot(oc,ray.d);
    double h = b*b-dot(oc,oc)+radius*radius;
    if (h < 0) return false;
    h = std::sqrt(h);
    double a = -b-h, c = -b+h;
    t = a > EPS ? a : c;
    return t > EPS;
}

Hit trace(const Ray& ray, const Scene::Item* items, std::size_t count,
          bool has_ground, double ground_y, const Material& ground_mat,
          double time) {
    Hit hit;
    for (std::size_t i=0;i<count;i++) {
        Vec3 center = items[i].motion ? items[i].motion(time) : items[i].position;
        double t;
        if (hit_sphere(ray,center,items[i].radius,t) && t<hit.t) {
            hit.t=t; hit.p=ray.o+ray.d*t; hit.n=unit(hit.p-center);
            hit.mat=items[i].material; hit.found=true;
        }
    }
    if (has_ground && std::abs(ray.d.y)>1e-10) {
        double t=(ground_y-ray.o.y)/ray.d.y;
        if (t>EPS && t<hit.t) {
            hit.t=t; hit.p=ray.o+ray.d*t; hit.n={0,1,0};
            hit.mat=ground_mat; hit.found=true;
        }
    }
    return hit;
}

bool blocked(Vec3 p, Vec3 light, const Scene::Item* items,
             std::size_t count, double time, double max_t) {
    Vec3 d=unit(light-p);
    Ray r{p+d*EPS,d};
    for (std::size_t i=0;i<count;i++) {
        Vec3 center=items[i].motion?items[i].motion(time):items[i].position;
        double t;
        if (hit_sphere(r,center,items[i].radius,t) && t<max_t-EPS) return true;
    }
    return false;
}

Color shade(const Hit& h, Vec3 view, const Scene::Lamp* lamps,
            std::size_t lamp_count, const Scene::Item* items,
            std::size_t item_count, double time) {
    Color out=mul(h.mat.color,0.035);
    double rough=clamp(h.mat.rough,0.035,1.0);
    double a=rough*rough, a2=a*a;
    double nv=std::max(0.0,dot(h.n,view));
    for (std::size_t i=0;i<lamp_count;i++) {
        Vec3 delta=lamps[i].position-h.p;
        double dist2=std::max(0.01,dot(delta,delta));
        double dist=std::sqrt(dist2);
        Vec3 l=delta*(1.0/dist);
        double nl=std::max(0.0,dot(h.n,l));
        if (nl<=0 || blocked(h.p,lamps[i].position,items,item_count,time,dist)) continue;
        Vec3 halfv=unit(l+view);
        double nh=std::max(0.0,dot(h.n,halfv));
        double vh=std::max(0.0,dot(view,halfv));
        double den=nh*nh*(a2-1.0)+1.0;
        double D=a2/(PI*den*den+1e-9);
        double k=(rough+1.0)*(rough+1.0)/8.0;
        double Gv=nv/(nv*(1.0-k)+k+1e-9);
        double Gl=nl/(nl*(1.0-k)+k+1e-9);
        Color f0=add(mul({0.04,0.04,0.04},1.0-h.mat.metal),
                     mul(h.mat.color,h.mat.metal));
        double fres=std::pow(1.0-vh,5.0);
        Color F=add(f0,mul(add({1,1,1},mul(f0,-1)),fres));
        Color spec=mul(F,D*Gv*Gl/(4.0*nv*nl+1e-8));
        Color diff=mul(had(h.mat.color,add({1,1,1},mul(F,-1))),
                       (1.0-h.mat.metal)/PI);
        Color brdf=add(diff,spec);
        Color energy=mul(lamps[i].color,lamps[i].power/dist2*nl);
        out=add(out,had(brdf,energy));
    }
    return out;
}

double aces(double x) {
    x=std::max(0.0,x);
    return clamp((x*(2.51*x+0.03))/(x*(2.43*x+0.59)+0.14),0.0,1.0);
}
std::uint8_t byte(double x) {
    x=std::pow(aces(x),1.0/2.2);
    return static_cast<std::uint8_t>(clamp(x,0,1)*255.0+0.5);
}
void tag(std::fstream& f,const char* s) { f.write(s,4); }
void u16(std::fstream& f,std::uint16_t x) {
    f.put(static_cast<char>(x)); f.put(static_cast<char>(x>>8));
}
void u32(std::fstream& f,std::uint32_t x) {
    u16(f,static_cast<std::uint16_t>(x));
    u16(f,static_cast<std::uint16_t>(x>>16));
}
void patch32(std::fstream& f,std::streampos p,std::uint32_t x) {
    auto end=f.tellp(); f.seekp(p); u32(f,x); f.seekp(end);
}

} // namespace

Material Material::Metal(Color c,double r) { return {c,1.0,r}; }
Material Material::Matte(Color c) { return {c,0.0,0.8}; }

Scene::Scene() : has_ground_(false), ground_y_(0),
    ground_material_(Material::Matte()), cam_pos_(0,3,-9),
    cam_target_(0,1,0), focal_(0.72) {}

Object Scene::sphere(double radius) {
    Item item; item.radius=std::max(0.001,radius);
    items_.push_back(item);
    return Object(this,items_.size()-1);
}
Scene& Scene::ground(double y,Material m) {
    has_ground_=true; ground_y_=y; ground_material_=m; return *this;
}
Scene& Scene::light(Vec3 p,Color c,double power) {
    lamps_.push_back({p,c,power}); return *this;
}
Scene& Scene::camera(Vec3 p,Vec3 target,double focal) {
    cam_pos_=p; cam_target_=target; focal_=std::max(0.05,focal); return *this;
}
Object& Object::position(double x,double y,double z) {
    scene_->items_[id_].position={x,y,z}; return *this;
}
Object& Object::material(const Material& m) {
    scene_->items_[id_].material=m; return *this;
}
Object& Object::animate(std::function<Vec3(double)> fn) {
    scene_->items_[id_].motion=std::move(fn); return *this;
}

bool Scene::render(const std::string& file,double seconds,int fps,int width,int height) {
    if (seconds<=0 || fps<=0 || width<=0 || height<=0 ||
        width>65535 || height>65535) return false;
    const std::uint32_t frames=static_cast<std::uint32_t>(std::ceil(seconds*fps));
    const std::uint32_t stride=(static_cast<std::uint32_t>(width)*3+3)&~3u;
    const std::uint32_t frame_size=stride*static_cast<std::uint32_t>(height);
    std::fstream f(file,std::ios::binary|std::ios::out|std::ios::trunc);
    if(!f) return false;

    tag(f,"RIFF"); auto riff_pos=f.tellp(); u32(f,0); tag(f,"AVI ");
    tag(f,"LIST"); u32(f,0); tag(f,"hdrl");
    tag(f,"avih"); u32(f,56);
    u32(f,1000000u/static_cast<std::uint32_t>(fps)); u32(f,0); u32(f,0);
    u32(f,0); u32(f,frames); u32(f,0); u32(f,1); u32(f,frame_size);
    u32(f,width); u32(f,height); for(int i=0;i<4;i++)u32(f,0);
    tag(f,"LIST"); u32(f,116); tag(f,"strl");
    tag(f,"strh"); u32(f,56); tag(f,"vids"); tag(f,"DIB ");
    u32(f,0); u16(f,0); u16(f,0); u32(f,0); u32(f,1);
    u32(f,fps); u32(f,0); u32(f,frames); u32(f,frame_size);
    u32(f,0xffffffffu); u32(f,0); u16(f,0); u16(f,0);
    u16(f,static_cast<std::uint16_t>(width)); u16(f,static_cast<std::uint16_t>(height));
    tag(f,"strf"); u32(f,40); u32(f,40); u32(f,width); u32(f,height);
    u16(f,1); u16(f,24); u32(f,0); u32(f,frame_size);
    u32(f,0); u32(f,0); u32(f,0); u32(f,0);
    patch32(f,static_cast<std::streampos>(16),184);

    tag(f,"LIST"); auto movi_size_pos=f.tellp(); u32(f,0); tag(f,"movi");
    auto movi_start=f.tellp();
    Vec3 forward=unit(cam_target_-cam_pos_);
    Vec3 right=unit(cross(forward,{0,1,0}));
    if(length(right)<0.5) right={1,0,0};
    Vec3 up=unit(cross(right,forward));
    std::vector<char> image(frame_size);

    for(std::uint32_t frame=0;frame<frames;frame++) {
        double time=static_cast<double>(frame)/fps;
        for(int y=0;y<height;y++) for(int x=0;x<width;x++) {
            double sx=(2.0*(x+0.5)/width-1.0)*width/height;
            double sy=1.0-2.0*(y+0.5)/height;
            Vec3 dir=unit(forward+right*(sx*focal_)+up*(sy*focal_));
            Hit h=trace({cam_pos_,dir},items_.data(),items_.size(),
                        has_ground_,ground_y_,ground_material_,time);
            Color c=h.found?shade(h,unit(cam_pos_-h.p),lamps_.data(),
                lamps_.size(),items_.data(),items_.size(),time):Color{0.025,0.035,0.055};
            std::size_t row=static_cast<std::size_t>(height-1-y)*stride;
            std::size_t i=row+static_cast<std::size_t>(x)*3;
            image[i]=static_cast<char>(byte(c.b));
            image[i+1]=static_cast<char>(byte(c.g));
            image[i+2]=static_cast<char>(byte(c.r));
        }
        tag(f,"00db"); u32(f,frame_size); f.write(image.data(),frame_size);
        if(!f) return false;
    }
    auto end=f.tellp();
    patch32(f,movi_size_pos,static_cast<std::uint32_t>(end-movi_start+4));
    patch32(f,riff_pos,static_cast<std::uint32_t>(end-8));
    f.close();
    return f.good();
}

} // namespace cf

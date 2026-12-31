#include <cstdint>
#include <fstream>
#include <vector>
#include <cmath>
#include <algorithm>

constexpr int W = 640;
constexpr int H = 360;
constexpr int FPS = 30;
constexpr int FRAMES = 180;

struct V {
    double x, y, z;

    V operator+(V b) const { return {x+b.x,y+b.y,z+b.z}; }
    V operator-(V b) const { return {x-b.x,y-b.y,z-b.z}; }
    V operator*(double s) const { return {x*s,y*s,z*s}; }
};

double dot(V a, V b) {
    return a.x*b.x+a.y*b.y+a.z*b.z;
}

V norm(V a) {
    double l=std::sqrt(dot(a,a));
    return a*(1.0/l);
}

struct Color {
    double r,g,b;

    Color operator+(Color c) const {
        return {r+c.r,g+c.g,b+c.b};
    }
    Color operator*(double s) const {
        return {r*s,g*s,b*s};
    }
};

struct Ray {
    V o,d;
};

bool sphere(Ray r, V c, double radius, double& t) {
    V oc=r.o-c;
    double b=dot(oc,r.d);
    double q=dot(oc,oc)-radius*radius;
    double h=b*b-q;

    if(h<0) return false;

    h=std::sqrt(h);
    double a=-b-h;
    double z=-b+h;

    t=a>0?a:z;
    return t>0;
}

bool plane(Ray r, double y, double& t) {
    if(std::abs(r.d.y)<1e-8) return false;
    t=(y-r.o.y)/r.d.y;
    return t>0;
}

bool shadow(V p, V light, V center, double radius) {
    V d=norm(light-p);
    double t;
    Ray r{p+d*0.001,d};
    return sphere(r,center,radius,t) &&
           t<std::sqrt(dot(light-p,light-p));
}

Color render(Ray ray, V ball, V light) {
    double ts=1e30,tp=1e30;
    bool hs=sphere(ray,ball,1.0,ts);
    bool hp=plane(ray,0,tp);

    if(!hs && !hp)
        return {0.025,0.035,0.055};

    bool isBall=hs && ts<tp;
    V p=ray.o+ray.d*(isBall?ts:tp);
    V n;
    Color base;

    if(isBall) {
        n=norm(p-ball);
        base={0.12,0.38,0.85};
    } else {
        n={0,1,0};
        base={0.35,0.36,0.39};
    }

    V l=norm(light-p);
    double diff=std::max(0.0,dot(n,l));
    double occ=shadow(p,light,ball,1.0)?0.18:1.0;
    double ambient=0.12;
    double spec=0;

    if(diff>0) {
        V view=norm(ray.o-p);
        V h=norm(l+view);
        spec=std::pow(std::max(0.0,dot(n,h)),48)*0.35;
    }

    double intensity=ambient+diff*occ*0.85;
    Color c=base*intensity;
    c=c+Color{1,1,1}*spec;

    if(!isBall) {
        int checker=(int(std::floor(p.x))+int(std::floor(p.z)))%2;
        if(checker!=0) c=c*0.78;
    }

    return c;
}

uint8_t channel(double x) {
    x=std::max(0.0,std::min(1.0,x));
    x=x/(1.0+x);
    x=std::pow(x,1.0/2.2);
    return uint8_t(x*255);
}

void u16(std::ofstream& f, uint16_t x) {
    f.put(char(x));
    f.put(char(x>>8));
}

void u32(std::ofstream& f, uint32_t x) {
    u16(f,uint16_t(x));
    u16(f,uint16_t(x>>16));
}

void tag(std::ofstream& f, const char* s) {
    f.write(s,4);
}

int main() {
    const uint32_t stride=(W*3+3)&~3;
    const uint32_t frameSize=stride*H;
    const uint32_t dataSize=frameSize*FRAMES;

    std::ofstream f("output.avi",std::ios::binary);
    if(!f) return 1;

    tag(f,"RIFF"); u32(f,224+dataSize-8);
    tag(f,"AVI ");

    tag(f,"LIST"); u32(f,192);
    tag(f,"hdrl");

    tag(f,"avih"); u32(f,56);
    u32(f,1000000/FPS);
    u32(f,0);
    u32(f,0);
    u32(f,0x10);
    u32(f,FRAMES);
    u32(f,0);
    u32(f,1);
    u32(f,frameSize);
    u32(f,W); u32(f,H);
    for(int i=0;i<4;i++) u32(f,0);

    tag(f,"LIST"); u32(f,116);
    tag(f,"strl");

    tag(f,"strh"); u32(f,56);
    tag(f,"vids"); tag(f,"DIB ");
    u32(f,0);
    u16(f,0); u16(f,0);
    u32(f,0);
    u32(f,1);
    u32(f,FPS);
    u32(f,0);
    u32(f,FRAMES);
    u32(f,frameSize);
    u32(f,0xffffffff);
    u32(f,0);
    u16(f,0); u16(f,0);
    u16(f,W); u16(f,H);

    tag(f,"strf"); u32(f,40);
    u32(f,40);
    u32(f,W); u32(f,H);
    u16(f,1); u16(f,24);
    u32(f,0);
    u32(f,frameSize);
    u32(f,0); u32(f,0);
    u32(f,0); u32(f,0);

    tag(f,"LIST"); u32(f,dataSize+4);
    tag(f,"movi");

    std::vector<char> image(frameSize);
    V light{-4,7,-4};
    V camera{0,3,-9};

    for(int frame=0;frame<FRAMES;frame++) {
        double time=double(frame)/FPS;
        double phase=std::fmod(time,1.5);
        double y=1.0+4.0*std::abs(std::sin(phase*3.141592653589793/1.5));
        V ball{0,y,0};

        V forward=norm(V{0,1,0}-camera);
        V right=norm(V{forward.z,0,-forward.x});
        V up=norm(V{
            right.y*forward.z-right.z*forward.y,
            right.z*forward.x-right.x*forward.z,
            right.x*forward.y-right.y*forward.x
        });

        for(int py=0;py<H;py++) {
            for(int px=0;px<W;px++) {
                double x=(2.0*(px+0.5)/W-1.0)*double(W)/H;
                double z=1.0-2.0*(py+0.5)/H;
                V dir=norm(forward+right*x*0.65+up*z*0.65);
                Color c=render({camera,dir},ball,light);

                int i=py*stride+px*3;
                image[i+0]=char(channel(c.b));
                image[i+1]=char(channel(c.g));
                image[i+2]=char(channel(c.r));
            }
        }

        tag(f,"00db");
        u32(f,frameSize);
        f.write(image.data(),frameSize);
    }

    return f.good()?0:2;
}

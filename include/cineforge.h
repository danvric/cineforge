#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace cf {

struct Vec3 {
    double x = 0, y = 0, z = 0;
    Vec3() = default;
    Vec3(double x, double y, double z) : x(x), y(y), z(z) {}
    Vec3 operator+(Vec3 b) const { return {x+b.x,y+b.y,z+b.z}; }
    Vec3 operator-(Vec3 b) const { return {x-b.x,y-b.y,z-b.z}; }
    Vec3 operator*(double s) const { return {x*s,y*s,z*s}; }
};

struct Color {
    double r = 1, g = 1, b = 1;
    Color() = default;
    Color(double r, double g, double b) : r(r), g(g), b(b) {}
};

struct Material {
    Color color{0.7, 0.7, 0.7};
    double metal = 0.0;
    double rough = 0.45;

    static Material Metal(Color color = {0.8, 0.82, 0.86},
                          double rough = 0.2);
    static Material Matte(Color color = {0.7, 0.7, 0.7});
};

class Scene;

class Object {
public:
    Object& position(double x, double y, double z);
    Object& material(const Material& value);
    Object& animate(std::function<Vec3(double)> fn);

private:
    friend class Scene;
    Object(Scene* scene, std::size_t id) : scene_(scene), id_(id) {}
    Scene* scene_;
    std::size_t id_;
};

class Scene {
public:
    Scene();

    Object sphere(double radius = 1.0);
    Scene& ground(double y = 0.0, Material material = Material::Matte({0.32,0.34,0.38}));
    Scene& light(Vec3 position, Color color = {1,1,1}, double power = 90.0);
    Scene& camera(Vec3 position, Vec3 target = {0,1,0},
                  double focal = 0.72);
    bool render(const std::string& file, double seconds, int fps = 30,
                int width = 640, int height = 360);

public:
    // Internal render data; exposed for the renderer implementation.
    struct Item {
        double radius = 1;
        Vec3 position{0,1,0};
        Material material;
        std::function<Vec3(double)> motion;
    };
    struct Lamp {
        Vec3 position;
        Color color;
        double power;
    };

private:
    friend class Object;
    std::vector<Item> items_;
    std::vector<Lamp> lamps_;
    bool has_ground_;
    double ground_y_;
    Material ground_material_;
    Vec3 cam_pos_, cam_target_;
    double focal_;
};

} // namespace cf

#include <cineforge.h>
#include <cmath>

int main() {
    cf::Scene scene;

    auto ball = scene.sphere(1.0);
    ball.material(cf::Material::Metal({0.12, 0.38, 0.85}, 0.24));
    ball.animate([](double t) {
        double phase = std::fmod(t, 1.5);
        double y = 1.0 + 4.0 * std::abs(std::sin(phase * 3.141592653589793 / 1.5));
        return cf::Vec3(0, y, 0);
    });

    scene.ground();
    scene.light({-4, 7, -4}, {1.0, 0.93, 0.82}, 180.0);
    scene.light({4, 3, -1}, {0.35, 0.5, 1.0}, 45.0);
    scene.camera({0, 3, -9}, {0, 1.5, 0}, 0.72);

    return scene.render("ball.avi", 6.0, 30, 640, 360) ? 0 : 1;
}

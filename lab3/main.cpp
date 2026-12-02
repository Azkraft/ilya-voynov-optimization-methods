#include "minimizer.h"
#include <array>
#include <iomanip>
#include <iostream>
#include <string>

using Point = std::array<double, 3>;
constexpr int V = 7;

double polynomial(double x) {
    return ((((x-V)*x)*x+V)*x-10)*x*x+x;
}

Point line(double t) { return {2-t, 1+2*t, V+t}; }

double objective(Point point) {
    const auto [x, y, z] = point;
    return x*x+V*y*y+z*z+3*x*y-V*x*z-y*z+x-V*y+z;
}

double restriction(double t) { return objective(line(t)); }

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void tests() {
    const TangentMinimizer parabola([](double x) { return (x-2)*(x-2)+1; });
    auto p = parabola.minimize(-2, 5);
    require(p.converged && std::abs(p.x-2) < 1e-7, "Parabola");
    const TangentMinimizer exp([](double x) { return std::exp(x)-2*x; });
    auto e = exp.minimize(-1, 2);
    require(e.converged && std::abs(e.x-std::log(2.0)) < 1e-7, "Exponential");
    bool rejected = false;
    try { parabola.minimize(3, 5); }
    catch (const std::invalid_argument&) { rejected = true; }
    require(rejected, "Invalid bracket");
    Configuration short_run;
    short_run.max_iterations = 1;
    require(!TangentMinimizer([](double x) { return std::exp(x)-2*x; },
                              short_run).minimize(-1, 2).converged, "Iteration limit");
    require(std::abs(restriction(-1)-(-61)) < 1e-12 &&
            std::abs(restriction(0)-(-37)) < 1e-12 &&
            std::abs(restriction(1)-45) < 1e-12, "Directional polynomial");
    auto d = TangentMinimizer(restriction).minimize(-2, 0);
    require(d.converged && std::abs(d.x+53.0/58) < 1e-7, "Directional minimum");
    std::cout << "6 tests passed\n";
}

void print(const char* name, Minimum result, double original_value) {
    require(result.converged, "Optimization did not converge");
    std::cout << name << ": x = " << result.x << ", F = " << original_value
              << "\n  gradient = " << result.gradient
              << ", iterations = " << result.iterations
              << ", stop = " << result.stop << '\n';
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "--test") {
        tests();
        return 0;
    }
    std::cout << std::fixed << std::setprecision(10) << "Variant " << V << '\n';
    const TangentMinimizer minimize(polynomial);
    const TangentMinimizer maximize([](double x) { return -polynomial(x); });
    for (auto [a, b] : {std::pair{-1.1, -.9}, std::pair{5.5, 6.0}}) {
        const auto result = minimize.minimize(a, b);
        print("minimum", result, result.value);
    }
    const auto top = maximize.minimize(0, .1);
    print("maximum", top, -top.value);
    const auto t = TangentMinimizer(restriction).minimize(-2, 0);
    print("direction (x is t)", t, t.value);
    const auto point = line(t.x);
    std::cout << "point = (" << point[0] << ", " << point[1] << ", " << point[2] << ")\n";
}

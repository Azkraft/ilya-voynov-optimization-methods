#include <cmath>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>

double objective(double x, double y) {
    return (x + y - 7) * std::exp(-(x*x - x*y + y*y));
}

void check(double center, bool maximum, unsigned seed) {
    constexpr int samples = 10000;
    constexpr double radius = 0.05;
    std::mt19937 generator(seed);
    std::uniform_real_distribution<double> uniform(0, 1);
    const double reference = objective(center, center);
    double lowest = reference, highest = reference;
    int violations = 0;
    for (int i = 0; i < samples; ++i) {
        const double r = radius * std::sqrt(uniform(generator));
        const double angle = 2 * std::acos(-1.0) * uniform(generator);
        const double value = objective(center + r * std::cos(angle),
                                       center + r * std::sin(angle));
        if (i == 0 || value < lowest) lowest = value;
        if (i == 0 || value > highest) highest = value;
        if (maximum ? value > reference : value < reference) ++violations;
    }
    std::cout << (maximum ? "maximum" : "minimum") << ", center = "
              << center << ", F = " << reference << '\n'
              << "radius = " << radius << ", samples = " << samples
              << ", seed = " << seed << '\n'
              << "sample range = [" << lowest << ", " << highest << "]"
              << ", violations = " << violations << "\n\n";
    if (violations != 0) throw std::runtime_error("Extremum check failed");
}

int main() {
    std::cout << std::fixed << std::setprecision(12);
    const double root = std::sqrt(57.0);
    check((7 + root) / 4, true, 2026);
    check((7 - root) / 4, false, 2027);
}

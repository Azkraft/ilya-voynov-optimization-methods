#include "bbv_analyzer.h"
#include "bmv_analyzer.h"
#include <cassert>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <numbers>
#include <string>

namespace {
constexpr int V = 1;
constexpr double PI = 3.14159265358979323846;

double f(double x) { return std::sin(V * x) + std::sqrt(x * x + V * x); }
double fPrime(double x) {
    return V * std::cos(V * x) + (2 * x + V) / (2 * std::sqrt(x * x + V * x));
}
double fSecond(double x) {
    return -V * V * std::sin(V * x)
           - std::pow(V, 2) / (4 * std::pow(x * x + V * x, 1.5));
}
double fThird(double x) {
    return -std::pow(V, 3) * std::cos(V * x)
           + 3 * std::pow(V, 2) * (2 * x + V)
             / (8 * std::pow(x * x + V * x, 2.5));
}
double antiderivative(double x) {
    const double q = x * x + V * x;
    const double shifted = x + V / 2.0;
    return -std::cos(V * x) / V
           + 0.5 * shifted * std::sqrt(q)
           - V * V / 8.0 * std::log(shifted + std::sqrt(q));
}

template<class Method>
lab1::BMVAnalyzer errorAnalyzer(Method method, double exact) {
    return lab1::BMVAnalyzer([=](double h) { return std::abs(method(h) - exact); });
}

void printResult(const std::string& title, const lab1::BMVAnalyzer& analyzer,
                 double start, double finish, std::size_t count) {
    const auto table = analyzer.makeTable(start, finish, count);
    const auto result = analyzer.fit(table);
    std::cout << "\n--- " << title << " ---\n";
    lab1::BMVAnalyzer::printTable(table);
    std::cout << "alpha = " << result.alpha << "\nC = " << result.C
              << "\nR^2 = " << result.r_squared << "\n";
}

void runTests() {
    using lab1::BMVAnalyzer;
    const BMVAnalyzer exact([](double x) { return 3.0 * std::pow(x, 1.5); });
    assert(exact.isInfinitesimal());
    const auto fit = exact.analyze();
    assert(std::abs(fit.alpha - 1.5) < 1e-12);
    assert(std::abs(fit.C - 3.0) < 1e-11);
    assert(fit.r_squared > 1.0 - 1e-12);

    const auto growth = lab1::BBVAnalyzer::analyze({100, 200, 500, 1000, 2000, 5000});
    assert(std::abs(growth.alpha - 2.0) < 0.01);
    assert(std::abs(growth.C - 0.5) < 0.04);

    assert(std::abs(fPrime(1.0) - (std::cos(1.0) + 3.0 / (2 * std::sqrt(2.0)))) < 1e-14);
    assert(std::abs((antiderivative(2.0) - antiderivative(1.0)) - 2.891440587174172) < 1e-12);
    std::cout << "All 7 checks passed.\n";
}
} // namespace

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--test") { runTests(); return 0; }
    std::cout << std::setprecision(10)
              << "Laboratory work 1, variant V = " << V << "\n";
    const double x0 = V;
    const double exact_derivative = fPrime(x0);
    auto right = errorAnalyzer([=](double h) { return (f(x0 + h) - f(x0)) / h; }, exact_derivative);
    auto central = errorAnalyzer([=](double h) { return (f(x0 + h) - f(x0 - h)) / (2 * h); }, exact_derivative);
    printResult("right derivative", right, 1e-2, 1e-5, 10);
    printResult("central derivative", central, 1e-2, 1e-4, 9);
    std::cout << "theory: C_right=" << std::abs(fSecond(x0)) / 2
              << ", C_central=" << std::abs(fThird(x0)) / 6 << "\n";

    const double a = V, b = 2.0 * V, exact_integral = antiderivative(b) - antiderivative(a);
    auto midpoint = errorAnalyzer([=](double requested_h) {
        const int n = std::max(1, static_cast<int>(std::llround((b - a) / requested_h)));
        const double h = (b - a) / n;
        double sum = 0; for (int i = 0; i < n; ++i) sum += f(a + (i + 0.5) * h);
        return h * sum;
    }, exact_integral);
    auto trapezoid = errorAnalyzer([=](double requested_h) {
        const int n = std::max(1, static_cast<int>(std::llround((b - a) / requested_h)));
        const double h = (b - a) / n;
        double sum = (f(a) + f(b)) / 2; for (int i = 1; i < n; ++i) sum += f(a + i * h);
        return h * sum;
    }, exact_integral);
    printResult("midpoint rectangles", midpoint, 1e-1, 1e-3, 7);
    printResult("trapezoids", trapezoid, 1e-1, 1e-3, 7);
    std::cout << "theory: C_mid=" << std::abs(fPrime(b) - fPrime(a)) / 24
              << ", C_trap=" << std::abs(fPrime(b) - fPrime(a)) / 12 << "\n";

    const lab1::BMVAnalyzer test([](double x) { return 3 * std::pow(x, 1.5); });
    printResult("BMV class test: 3*x^1.5", test, 1e-1, 1e-6, 8);
    const auto growth = lab1::BBVAnalyzer::analyze({100, 200, 500, 1000, 2000, 5000});
    std::cout << "\n--- bubble sort comparisons ---\nalpha = " << growth.alpha
              << "\nC = " << growth.C << "\nR^2 = " << growth.r_squared << "\n";

    std::cout << "\n--- fractional derivatives ---\n"
              << "D^(1/2)x^3(0) = 0\n"
              << "D^(1/2)x^3(2) = " << std::tgamma(4.0) / std::tgamma(3.5) * std::pow(2.0, 2.5) << '\n'
              << "D^(5/2)x^3(0) = 0\n"
              << "D^(1/2)sqrt(x)(0) = D^(1/2)sqrt(x)(2) = " << std::sqrt(PI) / 2 << '\n';

    const double c1 = std::sqrt(5.0) / 2.0;
    const double c2 = 0.15;
    std::cout << "\n--- multivariate analysis ---\n"
              << "r1=(2/sqrt(5),1/sqrt(5)): alpha=1, C=" << c1 << '\n'
              << "r_perp=(1/sqrt(10),3/sqrt(10)): alpha=2, C=" << c2 << '\n';
    return 0;
}

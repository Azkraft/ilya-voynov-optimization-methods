#ifndef LAB3_MULTIDIM_H
#define LAB3_MULTIDIM_H

#include <vector>
#include <cmath>
#include <functional>
#include <iostream>
#include <iomanip>
#include "optimization1d.h"

namespace lab3 {

using Vector = std::vector<double>;

Vector add(const Vector& a, const Vector& b) {
    Vector c(a.size());
    for (size_t i = 0; i < a.size(); ++i) c[i] = a[i] + b[i];
    return c;
}

Vector scale(const Vector& a, double s) {
    Vector c(a.size());
    for (size_t i = 0; i < a.size(); ++i) c[i] = a[i] * s;
    return c;
}

double dot(const Vector& a, const Vector& b) {
    double sum = 0;
    for (size_t i = 0; i < a.size(); ++i) sum += a[i] * b[i];
    return sum;
}

double norm(const Vector& v) {
    return std::sqrt(dot(v, v));
}

Vector normalize(const Vector& v) {
    double n = norm(v);
    if (n == 0) return v;
    return scale(v, 1.0 / n);
}

Vector gradient(const std::function<double(const Vector&)>& f, const Vector& x, double h = 1e-6) {
    Vector grad(x.size());
    for (size_t i = 0; i < x.size(); ++i) {
        Vector x_plus = x, x_minus = x;
        x_plus[i] += h;
        x_minus[i] -= h;
        grad[i] = (f(x_plus) - f(x_minus)) / (2 * h);
    }
    return grad;
}

OptimizationResult optimizeAlongDirection(
    const std::function<double(const Vector&)>& f,
    const Vector& x0,
    const Vector& direction,
    const OptimizationConfig& config = {}
) {
    Vector r = normalize(direction);
    
    auto f1d = [&](double t) -> double {
        Vector x = add(x0, scale(r, t));
        return f(x);
    };
    
    OptimizationConfig cfg = config;
    cfg.verbose = false;
    
    return goldenSectionMethod(f1d, 0.0, cfg);
}

void task1_1d_optimization(int V) {
    std::cout << "\n=== Task 1: 1D Optimization (V = " << V << ") ===\n\n";
    
    auto F = [V](double x) {
        return x*x*x*x*x*x - V*x*x*x*x*x + V*x*x*x - 10*x*x + x;
    };
    
    std::cout << "F(x) = x^6 - " << V << "x^5 + " << V << "x^3 - 10x^2 + x\n\n";
    
    OptimizationConfig config;
    config.max_iterations = 500;
    config.tol_x = 1e-8;
    config.initial_step = 1.0;
    config.verbose = false;
    
    std::vector<double> start_points = {-5.0, -2.0, -1.0, 0.0, 0.5, 1.0, 2.0, 3.0, 5.0, 10.0};
    
    std::cout << "Testing from multiple starting points:\n";
    for (double x0 : start_points) {
        auto r1 = bisectionMethod(F, x0, config);
        auto r2 = goldenSectionMethod(F, x0, config);
        auto r3 = newtonMethod(F, x0, config);
        auto r4 = secantMethod(F, x0, config);
        
        if (r1.converged || r2.converged || r3.converged || r4.converged) {
            std::cout << "x0 = " << x0 << ":\n";
            if (r1.converged) printResult("  Bisection", r1);
            if (r2.converged) printResult("  Golden Section", r2);
            if (r3.converged) printResult("  Newton", r3);
            if (r4.converged) printResult("  Secant", r4);
        }
    }
}

void task2_multidim_optimization(int V) {
    std::cout << "\n=== Task 2: Multi-dimensional Optimization Along Direction (V = " << V << ") ===\n\n";
    
    auto F = [V](const Vector& x) {
        double x1 = x[0], x2 = x[1], x3 = x[2];
        return x1*x1 + V*x2*x2 + x3*x3 + 3*x1*x2 - V*x1*x3 - x2*x3 + x1 - V*x2 + x3;
    };
    
    Vector x0 = {2.0, 1.0, static_cast<double>(V)};
    Vector r = {-1.0, 2.0, 1.0};
    
    std::cout << "F(x) = x1^2 + " << V << "x2^2 + x3^2 + 3x1x2 - " << V << "x1x3 - x2x3 + x1 - " << V << "x2 + x3\n";
    std::cout << "x0 = (2, 1, " << V << ")\n";
    std::cout << "r = (-1, 2, 1)\n\n";
    
    OptimizationConfig config;
    config.max_iterations = 500;
    config.tol_x = 1e-8;
    config.initial_step = 1.0;
    
    auto result = optimizeAlongDirection(F, x0, r, config);
    
    Vector x_min = add(x0, scale(normalize(r), result.x_min));
    
    std::cout << "Result:\n";
    std::cout << "  t_min = " << std::setprecision(10) << result.x_min << "\n";
    std::cout << "  x_min = (" << x_min[0] << ", " << x_min[1] << ", " << x_min[2] << ")\n";
    std::cout << "  f_min = " << std::setprecision(10) << result.f_min << "\n";
    std::cout << "  iterations = " << result.iterations << "\n";
    std::cout << "  converged = " << (result.converged ? "yes" : "no") << "\n";
    
    auto grad = gradient(F, x_min);
    std::cout << "  Gradient at minimum: (" << grad[0] << ", " << grad[1] << ", " << grad[2] << ")\n";
    std::cout << "  Gradient norm: " << norm(grad) << "\n";
}

void runTests() {
    std::cout << "\n=== Unit Tests ===\n\n";
    
    auto f1 = [](double x) { return (x - 2.0) * (x - 2.0); };
    auto f2 = [](double x) { return x*x*x*x - 4*x*x + 1; };
    auto f3 = [](double x) { return std::sin(x) + 0.1 * x * x; };
    
    OptimizationConfig config;
    config.max_iterations = 200;
    config.tol_x = 1e-8;
    
    std::cout << "Test 1: f(x) = (x-2)^2, minimum at x=2\n";
    auto r1 = goldenSectionMethod(f1, 0.0, config);
    std::cout << "  Result: x=" << r1.x_min << ", f=" << r1.f_min << " (expected x=2, f=0)\n";
    
    std::cout << "\nTest 2: f(x) = x^4 - 4x^2 + 1, minima at x=±sqrt(2)\n";
    auto r2 = goldenSectionMethod(f2, 0.5, config);
    std::cout << "  Result: x=" << r2.x_min << ", f=" << r2.f_min << " (expected x≈±1.414, f=-3)\n";
    
    std::cout << "\nTest 3: f(x) = sin(x) + 0.1x^2\n";
    auto r3 = goldenSectionMethod(f3, 0.0, config);
    std::cout << "  Result: x=" << r3.x_min << ", f=" << r3.f_min << "\n";
    
    std::cout << "\nTest 4: Newton method on f(x) = (x-3)^2\n";
    auto f4 = [](double x) { return (x - 3.0) * (x - 3.0); };
    auto r4 = newtonMethod(f4, 0.0, config);
    std::cout << "  Result: x=" << r4.x_min << ", f=" << r4.f_min << " (expected x=3, f=0)\n";
    
    std::cout << "\nTest 5: Secant method on f(x) = (x-1)^2\n";
    auto f5 = [](double x) { return (x - 1.0) * (x - 1.0); };
    auto r5 = secantMethod(f5, 0.0, config);
    std::cout << "  Result: x=" << r5.x_min << ", f=" << r5.f_min << " (expected x=1, f=0)\n";
    
    std::cout << "\nTest 6: Multidimensional - quadratic bowl\n";
    auto f6 = [](const Vector& x) { return x[0]*x[0] + 2*x[1]*x[1] + 3*x[2]*x[2]; };
    Vector x0 = {1.0, 1.0, 1.0};
    Vector r6 = {-1.0, -1.0, -1.0};
    auto res6 = optimizeAlongDirection(f6, x0, r6, config);
    std::cout << "  Result: t=" << res6.x_min << ", f=" << res6.f_min << " (expected t=-1, f=0)\n";
    
    std::cout << "\nAll tests completed.\n";
}

} // namespace lab3

#endif // LAB3_MULTIDIM_H
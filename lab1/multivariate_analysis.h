#ifndef MULTIVARIATE_ANALYSIS_H
#define MULTIVARIATE_ANALYSIS_H

#include <vector>
#include <cmath>
#include <iostream>
#include <iomanip>
#include <string>
#include "bmv_analyzer.h"

namespace lab1 {

struct Vector {
    std::vector<double> data;

    Vector() = default;
    Vector(std::initializer_list<double> init) : data(init) {}
    Vector(int n, double val = 0.0) : data(n, val) {}

    double& operator[](int i) { return data[i]; }
    const double& operator[](int i) const { return data[i]; }
    int size() const { return data.size(); }

    Vector operator+(const Vector& other) const {
        Vector result(size());
        for (int i = 0; i < size(); ++i) result[i] = data[i] + other[i];
        return result;
    }

    Vector operator-(const Vector& other) const {
        Vector result(size());
        for (int i = 0; i < size(); ++i) result[i] = data[i] - other[i];
        return result;
    }

    Vector operator*(double scalar) const {
        Vector result(size());
        for (int i = 0; i < size(); ++i) result[i] = data[i] * scalar;
        return result;
    }
};

double dot(const Vector& a, const Vector& b) {
    double sum = 0;
    for (int i = 0; i < a.size(); ++i) sum += a[i] * b[i];
    return sum;
}

double norm(const Vector& v) {
    return std::sqrt(dot(v, v));
}

Vector normalize(const Vector& v) {
    double n = norm(v);
    if (n == 0) return v;
    return v * (1.0 / n);
}

Vector gradient(const std::function<double(const Vector&)>& f, const Vector& x, double h = 1e-6) {
    Vector grad(x.size());
    for (int i = 0; i < x.size(); ++i) {
        Vector x_plus = x;
        Vector x_minus = x;
        x_plus[i] += h;
        x_minus[i] -= h;
        grad[i] = (f(x_plus) - f(x_minus)) / (2 * h);
    }
    return grad;
}

Vector perpendicularToGradient(const std::function<double(const Vector&)>& f, const Vector& x0) {
    Vector grad = gradient(f, x0);
    Vector perp(grad.size());
    if (grad.size() >= 2) {
        perp[0] = -grad[1];
        perp[1] = grad[0];
        for (int i = 2; i < grad.size(); ++i) perp[i] = 0;
    }
    return normalize(perp);
}

using AsymptoteResult = lab1::AsymptoteResult;

AsymptoteResult analyzeDirection(
    const std::function<double(const Vector&)>& f,
    const Vector& x0,
    const Vector& r,
    double h_start = 1e-2,
    double h_end = 1e-10,
    int num_points = 50
) {
    auto g = [&](double t) -> double {
        Vector xt = x0 + r * t;
        return f(xt) - f(x0);
    };
    BMVAnalyzer analyzer(g, 0.0);
    return analyzer.analyze(h_start, h_end, num_points);
}

void printVector(const Vector& v, const std::string& name) {
    std::cout << name << " = (";
    for (int i = 0; i < v.size(); ++i) {
        std::cout << v[i];
        if (i < v.size() - 1) std::cout << ", ";
    }
    std::cout << ")\n";
}

void testMultivariateAnalysis(int V = 1) {
    using namespace std;

    cout << "=== Multivariate Analysis (V = " << V << ") ===\n\n";

    auto f = [V](const Vector& x) -> double {
        double x1 = x[0];
        double x2 = x[1];
        return x1*x1 - V * std::sqrt(x1 * x2);
    };

    Vector x0 = {1.0, 1.0};
    Vector r1 = {1.0, V / 2.0};
    r1 = normalize(r1);

    cout << "4.1 Direction r = (1, V/2) / sqrt(1 + V^2/4):\n";
    printVector(x0, "x0");
    printVector(r1, "r");

    auto result1 = analyzeDirection(f, x0, r1);
    cout << "Order of smallness (alpha): " << result1.alpha << "\n";
    cout << "Coefficient C: " << result1.C << "\n\n";

    cout << "4.2 Direction perpendicular to gradient:\n";
    Vector r2 = perpendicularToGradient(f, x0);
    printVector(r2, "r_perp");

    auto result2 = analyzeDirection(f, x0, r2);
    cout << "Order of smallness (alpha): " << result2.alpha << " (should be > " << result1.alpha << ")\n";
    cout << "Coefficient C: " << result2.C << "\n\n";

    cout << "4.3 Multiple directions:\n";
    vector<Vector> directions = {
        normalize(Vector{1.0, 0.0}),
        normalize(Vector{0.0, 1.0}),
        normalize(Vector{1.0, 1.0}),
        normalize(Vector{1.0, -1.0}),
        r1,
        r2
    };

    cout << std::setw(20) << "Direction" << " "
         << std::setw(10) << "alpha" << " "
         << std::setw(12) << "C" << "\n";
    cout << string(45, '-') << "\n";

    for (const auto& dir : directions) {
        auto res = analyzeDirection(f, x0, dir);
        cout << std::fixed << std::setprecision(3)
             << std::setw(8) << dir[0] << ", " << std::setw(8) << dir[1] << " "
             << std::setw(10) << res.alpha << " "
             << std::setw(12) << res.C << "\n";
    }
}

} // namespace lab1

#endif // MULTIVARIATE_ANALYSIS_H
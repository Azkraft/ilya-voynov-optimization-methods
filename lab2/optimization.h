#ifndef LAB2_OPTIMIZATION_H
#define LAB2_OPTIMIZATION_H

#include <vector>
#include <cmath>
#include <iostream>
#include <iomanip>
#include <functional>
#include <random>
#include "matrix.h"

namespace lab2 {

using Vector = std::vector<double>;
using Func1D = std::function<double(double)>;
using Func2D = std::function<double(double, double)>;
using FuncND = std::function<double(const Vector&)>;

Vector gradient(const FuncND& f, const Vector& x, double h = 1e-6) {
    Vector grad(x.size());
    for (size_t i = 0; i < x.size(); ++i) {
        Vector x_plus = x, x_minus = x;
        x_plus[i] += h;
        x_minus[i] -= h;
        grad[i] = (f(x_plus) - f(x_minus)) / (2 * h);
    }
    return grad;
}

Matrix hessian(const FuncND& f, const Vector& x, double h = 1e-4) {
    int n = x.size();
    Matrix H(n, std::vector<double>(n));
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            Vector x_pp = x, x_pm = x, x_mp = x, x_mm = x;
            x_pp[i] += h; x_pp[j] += h;
            x_pm[i] += h; x_pm[j] -= h;
            x_mp[i] -= h; x_mp[j] += h;
            x_mm[i] -= h; x_mm[j] -= h;
            H[i][j] = (f(x_pp) - f(x_pm) - f(x_mp) + f(x_mm)) / (4 * h * h);
        }
    }
    return H;
}

Vector gradient2D(const Func2D& f, double x, double y, double h = 1e-6) {
    return {(f(x + h, y) - f(x - h, y)) / (2 * h),
            (f(x, y + h) - f(x, y - h)) / (2 * h)};
}

Matrix hessian2D(const Func2D& f, double x, double y, double h = 1e-4) {
    Matrix H(2, std::vector<double>(2));
    H[0][0] = (f(x + h, y) - 2*f(x, y) + f(x - h, y)) / (h * h);
    H[1][1] = (f(x, y + h) - 2*f(x, y) + f(x, y - h)) / (h * h);
    H[0][1] = H[1][0] = (f(x + h, y + h) - f(x + h, y - h) - f(x - h, y + h) + f(x - h, y - h)) / (4 * h * h);
    return H;
}

void task4_level_lines(int V) {
    std::cout << "\n=== Task 4: Level Lines (V = " << V << ") ===\n\n";
    
    std::cout << "4.1-4.3: f(x1, x2) = -V*x1 + 2V*x2\n";
    std::cout << "Level lines are straight lines: -x1 + 2*x2 = alpha/V\n";
    for (double alpha : {0.0, 1.0, 2.0}) {
        std::cout << "  U_" << alpha << ": x2 = " << (alpha/V)/2.0 << " + 0.5*x1\n";
    }
    
    std::cout << "\n4.4: f(x1, x2) = x1^2 - V*x1*x2 + 2*x2^2 + V*x1\n";
    auto f = [V](double x1, double x2) { return x1*x1 - V*x1*x2 + 2*x2*x2 + V*x1; };
    
    double x = 1.0, y = 1.0;
    auto grad = gradient2D(f, x, y);
    std::cout << "At point (1, 1):\n";
    std::cout << "  f(1, 1) = " << f(1, 1) << "\n";
    std::cout << "  Gradient: (" << grad[0] << ", " << grad[1] << ")\n";
    std::cout << "  Level line U_3: x1^2 - V*x1*x2 + 2*x2^2 + V*x1 = 3\n";
}

Vector quadraticApproximation(const FuncND& f, const Vector& x0) {
    Vector g = gradient(f, x0);
    Matrix H = hessian(f, x0);
    return g;
}

void task6_taylor(int V) {
    std::cout << "\n=== Task 6: Taylor Formula (V = " << V << ") ===\n\n";
    
    auto F = [V](const Vector& x) {
        double x1 = x[0], x2 = x[1];
        return (x1 + x2 - V) * std::exp(-(x1*x1 - x1*x2 + x2*x2));
    };
    
    Vector x0 = {1.0, 1.0};
    Vector g = gradient(F, x0);
    Matrix H = hessian(F, x0);
    
    std::cout << "F(x, y) = (x + y - V) * exp(-(x^2 - xy + y^2))\n";
    std::cout << "Point: (1, 1)\n";
    std::cout << "F(1, 1) = " << F(x0) << "\n";
    std::cout << "Gradient: (" << g[0] << ", " << g[1] << ")\n";
    std::cout << "Hessian:\n";
    printMatrix(H, "H");
    
    std::cout << "\nQuadratic approximation:\n";
    std::cout << "F(x) ≈ F(x0) + g^T*(x-x0) + 0.5*(x-x0)^T*H*(x-x0)\n";
}

struct StationaryPoint {
    Vector x;
    double f_value;
    std::string type;
};

Vector newtonStep(const FuncND& f, const Vector& x, double h = 1e-4) {
    Vector g = gradient(f, x, h);
    Matrix H = hessian(f, x, h);
    Matrix H_inv = gaussJordanInverse(H);
    return multiply(H_inv, scale(g, -1.0));
}

Vector findStationaryNewton(const FuncND& f, Vector x, double tol = 1e-8, int max_iter = 100) {
    for (int iter = 0; iter < max_iter; ++iter) {
        Vector g = gradient(f, x);
        double g_norm = norm(g);
        if (g_norm < tol) break;
        Vector step = newtonStep(f, x);
        for (size_t i = 0; i < x.size(); ++i) x[i] += step[i];
    }
    return x;
}

std::vector<StationaryPoint> findStationaryPoints(const FuncND& f, const std::vector<Vector>& starts, double tol = 1e-8) {
    std::vector<StationaryPoint> points;
    for (const auto& start : starts) {
        Vector x = findStationaryNewton(f, start, tol);
        Vector g = gradient(f, x);
        if (norm(g) < 1e-6) {
            Matrix H = hessian(f, x);
            std::string type = definiteness(H);
            bool duplicate = false;
            for (const auto& p : points) {
                if (norm(add(p.x, scale(x, -1))) < 1e-4) { duplicate = true; break; }
            }
            if (!duplicate) points.push_back({x, f(x), type});
        }
    }
    return points;
}

void task7_extrema(int V) {
    std::cout << "\n=== Task 7: Local Extrema (V = " << V << ") ===\n\n";
    
    auto F = [V](const Vector& x) {
        double x1 = x[0], x2 = x[1];
        return (x1 + x2 - V) * std::exp(-(x1*x1 - x1*x2 + x2*x2));
    };
    
    std::cout << "F(x, y) = (x + y - V) * exp(-(x^2 - xy + y^2))\n";
    
    std::vector<Vector> starts = {
        {0.0, 0.0}, {1.0, 1.0}, {-1.0, -1.0}, {2.0, 0.0},
        {0.0, 2.0}, {-2.0, 0.0}, {0.0, -2.0}, {1.5, 0.5},
        {0.5, 1.5}, {-1.5, -0.5}
    };
    
    auto points = findStationaryPoints(F, starts);
    
    std::cout << "\nFound stationary points:\n";
    for (const auto& p : points) {
        std::cout << "  (" << std::fixed << std::setprecision(6) << p.x[0] << ", " << p.x[1] 
                  << ")  f = " << p.f_value << "  Type: " << p.type << "\n";
    }
    
    std::cout << "\n7.2 Verification by random sampling:\n";
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(-0.1, 0.1);
    
    for (const auto& p : points) {
        if (p.type.find("minimum") != std::string::npos || p.type.find("maximum") != std::string::npos) {
            double min_val = p.f_value, max_val = p.f_value;
            for (int i = 0; i < 10000; ++i) {
                Vector test = {p.x[0] + dis(gen), p.x[1] + dis(gen)};
                double val = F(test);
                min_val = std::min(min_val, val);
                max_val = std::max(max_val, val);
            }
            std::cout << "  Near (" << p.x[0] << ", " << p.x[1] << "): f in [" << min_val << ", " << max_val << "]\n";
        }
    }
}

void task5_matrix_analysis() {
    std::cout << "\n=== Task 5: Matrix Characteristics ===\n\n";
    
    Matrix H = {{2, 4}, {4, 10}};
    std::cout << "5.2 Hessian of f(x,y) = x^2 + 4xy + 5y^2 at (1,0):\n";
    printMatrix(H, "H");
    
    double det = determinant(H);
    std::cout << "Determinant: " << det << "\n";
    
    double cond = conditionNumber(H);
    std::cout << "Condition number: " << cond << "\n";
    
    auto eig = qrAlgorithm(H);
    std::cout << "Eigenvalues: ";
    printVector(eig.eigenvalues);
    std::cout << "Eigenvectors:\n";
    printMatrix(eig.eigenvectors);
    
    auto svd_res = svd(H);
    std::cout << "Singular values: ";
    printVector(svd_res.singular_values);
    
    std::cout << "\n5.3 Level line U_1 at (1,0): f(x,y) = 1\n";
    std::cout << "f(x,y) = x^2 + 4xy + 5y^2\n";
    std::cout << "At (1,0): f = 1, so level line is x^2 + 4xy + 5y^2 = 1\n";
    std::cout << "Semi-axes lengths: 1/sqrt(lambda_i) = ";
    for (double v : eig.eigenvalues) std::cout << 1.0/std::sqrt(v) << " ";
    std::cout << "\n";
    
    std::cout << "\n5.1 Definitions:\n";
    std::cout << "  Determinant: Product of eigenvalues, measures volume scaling\n";
    std::cout << "  Condition number: Ratio of max/min singular values, measures sensitivity\n";
    std::cout << "  Eigenvalues: Scaling factors of eigenvectors under transformation\n";
    std::cout << "  Eigenvectors: Directions unchanged by transformation\n";
    std::cout << "  Singular values: Square roots of eigenvalues of A^T*A\n";
}

} // namespace lab2

#endif // LAB2_OPTIMIZATION_H
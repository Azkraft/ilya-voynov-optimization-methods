#ifndef FRACTIONAL_DERIVATIVES_H
#define FRACTIONAL_DERIVATIVES_H

#include <cmath>
#include <functional>
#include "gamma_function.h"

namespace lab1 {

double fractional_derivative_power(double x, double n, double alpha) {
    if (x == 0.0 && n - alpha < 0) {
        return 0.0;
    }
    if (x == 0.0 && n - alpha == 0) {
        return lab1::gamma(n + 1.0) / lab1::gamma(n - alpha + 1.0);
    }
    return (lab1::gamma(n + 1.0) / lab1::gamma(n - alpha + 1.0)) * std::pow(x, n - alpha);
}

template<typename Func>
double fractional_derivative_numerical(Func f, double x, double alpha, double h = 1e-4) {
    if (alpha == 0.0) return f(x);
    if (alpha < 0) return 0.0;

    int n = static_cast<int>(std::ceil(alpha));
    double result = 0.0;

    for (int k = 0; k <= n; ++k) {
        double coeff = 1.0;
        for (int i = 1; i <= k; ++i) {
            coeff *= (alpha - i + 1.0) / i;
        }
        if (k % 2 == 1) coeff = -coeff;
        result += coeff * f(x + (n - k) * h);
    }
    result /= std::pow(h, alpha);
    return result;
}

double D_half_x3_at_0() {
    return 0.0;
}

double D_half_x3_at_2() {
    return (lab1::gamma(4.0) / lab1::gamma(3.5)) * std::pow(2.0, 2.5);
}

double D_5_2_x3_at_0() {
    return 0.0;
}

double D_half_sqrt_x_at_0() {
    return lab1::gamma(1.5) / lab1::gamma(1.0);
}

double D_half_sqrt_x_at_2() {
    return (lab1::gamma(1.5) / lab1::gamma(1.0)) * std::pow(2.0, 0.0);
}

void testFractionalDerivatives() {
    using namespace std;

    cout << "=== Fractional Derivatives Tests ===\n\n";

    cout << "3.1 f(x) = x^3:\n";
    cout << "D^(1/2) f(0) = " << D_half_x3_at_0() << " (expected 0)\n";
    cout << "D^(1/2) f(2) = " << D_half_x3_at_2() << "\n";
    cout << "D^(5/2) f(0) = " << D_5_2_x3_at_0() << " (expected 0)\n\n";

    cout << "3.2 g(x) = x^(1/2):\n";
    cout << "D^(1/2) g(0) = " << D_half_sqrt_x_at_0() << " = gamma(1.5)/gamma(1) = " << lab1::gamma(1.5)/lab1::gamma(1.0) << "\n";
    cout << "D^(1/2) g(2) = " << D_half_sqrt_x_at_2() << "\n\n";

    cout << "3.3 Puiseux series for f(x) = 2*x^(1/2) + 3*x^(5/4):\n";
    cout << "f(x) = 2*x^(1/2) + 3*x^(5/4)\n";
    cout << "This is already a Puiseux series with fractional exponents 1/2 and 5/4\n\n";

    auto f1 = [](double x) { return x*x*x; };
    auto f2 = [](double x) { return std::sqrt(x); };

    cout << "Numerical verification (Grünwald-Letnikov):\n";
    cout << "D^(0.5) x^3 at x=2: " << fractional_derivative_numerical(f1, 2.0, 0.5) << " (analytic: " << D_half_x3_at_2() << ")\n";
    cout << "D^(0.5) sqrt(x) at x=2: " << fractional_derivative_numerical(f2, 2.0, 0.5) << " (analytic: " << D_half_sqrt_x_at_2() << ")\n";
}

} // namespace lab1

#endif // FRACTIONAL_DERIVATIVES_H
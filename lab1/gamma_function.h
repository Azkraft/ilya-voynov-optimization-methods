#ifndef GAMMA_FUNCTION_H
#define GAMMA_FUNCTION_H

#include <cmath>

namespace lab1 {

constexpr double PI = 3.14159265358979323846;

double gamma_approx(double x) {
    static const double p[8] = {
        -1.71618513886549492533811e+0,
         2.47656508055759199108314e+1,
        -3.79804256470945635097577e+2,
         6.29331155312818442661052e+2,
         8.66966202790413211295064e+2,
        -3.14512729688483675254357e+4,
        -3.61444134186911729807069e+4,
         6.64561438202405440627855e+4
    };
    static const double q[8] = {
        -3.08402300119738975254353e+1,
         3.15350626979604161529144e+2,
        -1.01515636749021914166146e+3,
        -3.10777167157231109440444e+3,
         2.25381184209801510330112e+4,
         4.75584627752788110767815e+3,
        -1.34659959864969306392456e+5,
        -1.15132259675553483497211e+5
    };

    double z = x - 1.0;
    double a = 0.0;
    double b = 1.0;
    for (int i = 0; i < 8; ++i) {
        a = (a + p[i]) * z;
        b = b * z + q[i];
    }
    return a / b + 1.0;
}

double gamma(double z) {
    if (z > 0.0 && z < 1.0) {
        return gamma(z + 1.0) / z;
    }
    if (z > 2.0) {
        return (z - 1.0) * gamma(z - 1.0);
    }
    if (z <= 0.0) {
        return PI / (std::sin(PI * z) * gamma(1.0 - z));
    }
    return gamma_approx(z);
}

double factorial(double n) {
    return gamma(n + 1.0);
}

} // namespace lab1

#endif // GAMMA_FUNCTION_H
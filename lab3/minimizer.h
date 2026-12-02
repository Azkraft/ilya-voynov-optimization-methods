#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <stdexcept>
#include <utility>

struct Configuration {
    double derivative_step = 1e-5;
    double argument_tolerance = 1e-9;
    double gradient_tolerance = 1e-8;
    int max_iterations = 100;
};

struct Minimum {
    double x, value, gradient;
    int iterations;
    const char* stop;
    bool converged;
};

// Secant intersections of tangent models, safeguarded by a derivative bracket.
class TangentMinimizer {
public:
    explicit TangentMinimizer(std::function<double(double)> function,
                              Configuration config = {})
        : function_(std::move(function)), config_(config) {
        if (!function_ || !(config.derivative_step > 0) ||
            !(config.argument_tolerance > 0) || !(config.gradient_tolerance > 0) ||
            config.max_iterations < 1)
            throw std::invalid_argument("Invalid minimizer configuration");
    }

    double derivative(double x) const {
        const double h = config_.derivative_step * std::max(1.0, std::abs(x));
        return (evaluate(x+h) - evaluate(x-h))/(2*h);
    }

    Minimum minimize(double a, double b) const {
        if (!(a < b) || !std::isfinite(a) || !std::isfinite(b))
            throw std::invalid_argument("Invalid interval");
        double ga = derivative(a), gb = derivative(b);
        if (!(ga < 0 && gb > 0))
            throw std::invalid_argument("Expected derivative signs (-,+)");

        for (int k = 1; k <= config_.max_iterations; ++k) {
            const double width = b-a;
            double x = a-ga/(gb-ga)*width;
            if (x <= a+.1*width || x >= b-.1*width)
                x = a+width/2;
            const double g = derivative(x);
            if (std::abs(g) <= config_.gradient_tolerance)
                return {x, evaluate(x), g, k, "gradient", true};
            if (width <= config_.argument_tolerance)
                return {x, evaluate(x), g, k, "argument bracket", true};
            if (g < 0) { a = x; ga = g; }
            else       { b = x; gb = g; }
        }
        const double x = a+(b-a)/2;
        return {x, evaluate(x), derivative(x), config_.max_iterations,
                "iteration limit", false};
    }

private:
    double evaluate(double x) const {
        const double value = function_(x);
        if (!std::isfinite(value)) throw std::domain_error("Nonfinite objective");
        return value;
    }

    std::function<double(double)> function_;
    Configuration config_;
};

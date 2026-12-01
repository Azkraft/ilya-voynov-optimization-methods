#ifndef BMV_ANALYZER_H
#define BMV_ANALYZER_H

#include <vector>
#include <functional>
#include <cmath>
#include <iostream>
#include <iomanip>
#include <limits>
#include <algorithm>

namespace lab1 {

struct LogLogPoint {
    double x;
    double y;
    double log_x;
    double log_y;
};

struct AsymptoteResult {
    double alpha;  // order of smallness (slope)
    double C;      // coefficient
    double a;      // intercept (log10(C))
    double k;      // slope (alpha)
    bool valid;
};

class BMVAnalyzer {
public:
    using Func = std::function<double(double)>;

    BMVAnalyzer(Func f, double x0 = 0.0) : func_(f), x0_(x0) {}

    BMVAnalyzer() : func_(nullptr), x0_(0.0) {}

    void setFunction(Func f, double x0 = 0.0) {
        func_ = f;
        x0_ = x0;
    }

    bool isInfinitesimal(double eps = 1e-10) const {
        if (!func_) return false;
        const double h = 1e-6;
        double val = std::abs(func_(x0_ + h));
        return val < eps;
    }

    std::vector<LogLogPoint> generateTable(double h_start, double h_end, int num_points) const {
        std::vector<LogLogPoint> table;
        table.reserve(num_points);

        for (int i = 0; i < num_points; ++i) {
            double t = static_cast<double>(i) / (num_points - 1);
            double h = h_start * std::pow(h_end / h_start, t);
            double x = x0_ + h;
            double y = func_(x);
            if (y > 0) {
                table.push_back({h, y, std::log10(h), std::log10(y)});
            }
        }
        return table;
    }

    AsymptoteResult findAsymptote(const std::vector<LogLogPoint>& table) const {
        AsymptoteResult result{0, 0, 0, 0, false};
        if (table.size() < 2) return result;

        double sum_x = 0, sum_y = 0, sum_xy = 0, sum_x2 = 0;
        int n = table.size();

        for (const auto& pt : table) {
            sum_x += pt.log_x;
            sum_y += pt.log_y;
            sum_xy += pt.log_x * pt.log_y;
            sum_x2 += pt.log_x * pt.log_x;
        }

        double denom = n * sum_x2 - sum_x * sum_x;
        if (std::abs(denom) < 1e-15) return result;

        result.k = (n * sum_xy - sum_x * sum_y) / denom;
        result.a = (sum_y - result.k * sum_x) / n;
        result.alpha = result.k;
        result.C = std::pow(10.0, result.a);
        result.valid = true;
        return result;
    }

    AsymptoteResult analyze(double h_start = 1e-2, double h_end = 1e-10, int num_points = 50) const {
        if (!func_) return {0, 0, 0, 0, false};
        auto table = generateTable(h_start, h_end, num_points);
        return findAsymptote(table);
    }

    void printTable(const std::vector<LogLogPoint>& table) const {
        std::cout << std::setw(12) << "h" << " "
                  << std::setw(15) << "f(x0+h)" << " "
                  << std::setw(12) << "log10(h)" << " "
                  << std::setw(12) << "log10(f)" << "\n";
        std::cout << std::string(55, '-') << "\n";
        for (const auto& pt : table) {
            std::cout << std::scientific << std::setprecision(4)
                      << std::setw(12) << pt.x << " "
                      << std::setw(15) << pt.y << " "
                      << std::fixed << std::setprecision(4)
                      << std::setw(12) << pt.log_x << " "
                      << std::setw(12) << pt.log_y << "\n";
        }
    }

    void printResult(const AsymptoteResult& r) const {
        if (!r.valid) {
            std::cout << "Failed to find asymptote\n";
            return;
        }
        std::cout << "Order of smallness (alpha): " << r.alpha << "\n";
        std::cout << "Coefficient C: " << r.C << "\n";
        std::cout << "Asymptote: log10(f) = " << r.a << " + " << r.k << " * log10(h)\n";
        std::cout << "Approximation: f(h) ≈ " << r.C << " * h^" << r.alpha << "\n";
    }

private:
    Func func_;
    double x0_;
};

} // namespace lab1

#endif // BMV_ANALYZER_H
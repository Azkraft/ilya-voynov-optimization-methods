#ifndef LAB1_BMV_ANALYZER_H
#define LAB1_BMV_ANALYZER_H

#include <cmath>
#include <functional>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace lab1 {

struct LogPoint {
    double x{};
    double value{};
    double log_x{};
    double log_value{};
};

struct PowerLaw {
    double alpha{};
    double C{};
    double intercept{};
    double r_squared{};
};

class BMVAnalyzer {
public:
    using Function = std::function<double(double)>;

    explicit BMVAnalyzer(Function function) : function_(std::move(function)) {
        if (!function_) throw std::invalid_argument("Function is not set");
    }

    bool isInfinitesimal(double h1 = 1e-3, double h2 = 1e-6,
                         double factor = 0.2) const {
        const double y1 = std::abs(function_(h1));
        const double y2 = std::abs(function_(h2));
        return std::isfinite(y1) && std::isfinite(y2) && y2 < factor * y1;
    }

    std::vector<LogPoint> makeTable(double start, double finish,
                                    std::size_t count) const {
        if (!(start > finish && finish > 0.0) || count < 2)
            throw std::invalid_argument("Expected start > finish > 0 and count >= 2");
        std::vector<LogPoint> table;
        table.reserve(count);
        for (std::size_t i = 0; i < count; ++i) {
            const double t = static_cast<double>(i) / (count - 1);
            const double x = start * std::pow(finish / start, t);
            const double value = std::abs(function_(x));
            if (value > 0.0 && std::isfinite(value))
                table.push_back({x, value, std::log10(x), std::log10(value)});
        }
        return table;
    }

    PowerLaw fit(const std::vector<LogPoint>& points) const {
        if (points.size() < 2) throw std::invalid_argument("At least two points are required");
        double sx = 0, sy = 0, sxx = 0, sxy = 0;
        for (const auto& p : points) {
            sx += p.log_x; sy += p.log_value;
            sxx += p.log_x * p.log_x; sxy += p.log_x * p.log_value;
        }
        const double n = static_cast<double>(points.size());
        const double denominator = n * sxx - sx * sx;
        if (std::abs(denominator) < 1e-15) throw std::runtime_error("Degenerate data");
        const double alpha = (n * sxy - sx * sy) / denominator;
        const double intercept = (sy - alpha * sx) / n;
        const double mean_y = sy / n;
        double residual = 0, total = 0;
        for (const auto& p : points) {
            const double predicted = intercept + alpha * p.log_x;
            residual += std::pow(p.log_value - predicted, 2);
            total += std::pow(p.log_value - mean_y, 2);
        }
        return {alpha, std::pow(10.0, intercept), intercept,
                total == 0.0 ? 1.0 : 1.0 - residual / total};
    }

    PowerLaw analyze(double start = 1e-2, double finish = 1e-6,
                     std::size_t count = 13) const {
        return fit(makeTable(start, finish, count));
    }

    static void printTable(const std::vector<LogPoint>& points) {
        std::cout << "        x             |f(x)|       lg(x)      lg|f(x)|\n";
        for (const auto& p : points)
            std::cout << std::scientific << std::setprecision(6)
                      << std::setw(13) << p.x << "  " << std::setw(13) << p.value
                      << std::fixed << std::setprecision(6) << "  "
                      << std::setw(10) << p.log_x << "  " << std::setw(12)
                      << p.log_value << '\n';
    }

private:
    Function function_;
};

} // namespace lab1
#endif

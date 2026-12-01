#ifndef BBV_ANALYZER_H
#define BBV_ANALYZER_H

#include <vector>
#include <functional>
#include <cmath>
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <random>

namespace lab1 {

struct BBVPoint {
    double N;
    double operations;
    double log_N;
    double log_ops;
};

struct BBVResult {
    double alpha;  // order of growth
    double C;      // coefficient
    bool valid;
};

class BBVAnalyzer {
public:
    static std::vector<double> generateRandomArray(int n, std::mt19937& gen) {
        std::vector<double> arr(n);
        std::uniform_real_distribution<> dis(-100.0, 100.0);
        for (int i = 0; i < n; ++i) {
            arr[i] = dis(gen);
        }
        return arr;
    }

    static long long bubbleSortOps(std::vector<double>& arr) {
        long long comparisons = 0;
        long long swaps = 0;
        int n = arr.size();
        for (int i = 0; i < n - 1; ++i) {
            for (int j = 0; j < n - i - 1; ++j) {
                comparisons++;
                if (arr[j] > arr[j + 1]) {
                    std::swap(arr[j], arr[j + 1]);
                    swaps++;
                }
            }
        }
        return comparisons + swaps;
    }

    static BBVResult analyze(int min_N = 10, int max_N = 500, int num_points = 20, int trials = 5) {
        BBVResult result{0, 0, false};
        std::vector<BBVPoint> points;
        points.reserve(num_points);

        std::random_device rd;
        std::mt19937 gen(rd());

        for (int i = 0; i < num_points; ++i) {
            double t = static_cast<double>(i) / (num_points - 1);
            int N = static_cast<int>(min_N + t * (max_N - min_N));
            if (N < 2) N = 2;

            long long total_ops = 0;
            for (int trial = 0; trial < trials; ++trial) {
                auto arr = generateRandomArray(N, gen);
                total_ops += bubbleSortOps(arr);
            }
            double avg_ops = static_cast<double>(total_ops) / trials;

            points.push_back({static_cast<double>(N), avg_ops, std::log10(N), std::log10(avg_ops)});
        }

        if (points.size() < 2) return result;

        double sum_x = 0, sum_y = 0, sum_xy = 0, sum_x2 = 0;
        int n = points.size();

        for (const auto& pt : points) {
            sum_x += pt.log_N;
            sum_y += pt.log_ops;
            sum_xy += pt.log_N * pt.log_ops;
            sum_x2 += pt.log_N * pt.log_N;
        }

        double denom = n * sum_x2 - sum_x * sum_x;
        if (std::abs(denom) < 1e-15) return result;

        double k = (n * sum_xy - sum_x * sum_y) / denom;
        double a = (sum_y - k * sum_x) / n;

        result.alpha = k;
        result.C = std::pow(10.0, a);
        result.valid = true;
        return result;
    }

    static void printPoints(const std::vector<BBVPoint>& points) {
        std::cout << std::setw(10) << "N" << " "
                  << std::setw(15) << "Operations" << " "
                  << std::setw(12) << "log10(N)" << " "
                  << std::setw(12) << "log10(ops)" << "\n";
        std::cout << std::string(55, '-') << "\n";
        for (const auto& pt : points) {
            std::cout << std::fixed << std::setprecision(0)
                      << std::setw(10) << pt.N << " "
                      << std::scientific << std::setprecision(4)
                      << std::setw(15) << pt.operations << " "
                      << std::fixed << std::setprecision(4)
                      << std::setw(12) << pt.log_N << " "
                      << std::setw(12) << pt.log_ops << "\n";
        }
    }

    static void printResult(const BBVResult& r) {
        if (!r.valid) {
            std::cout << "Failed to analyze BBV\n";
            return;
        }
        std::cout << "Order of growth (alpha): " << r.alpha << " (expected ~2.0 for bubble sort)\n";
        std::cout << "Coefficient C: " << r.C << "\n";
        std::cout << "Approximation: f(N) ≈ " << r.C << " * N^" << r.alpha << "\n";
    }
};

} // namespace lab1

#endif // BBV_ANALYZER_H
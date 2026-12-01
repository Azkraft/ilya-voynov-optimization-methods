#ifndef LAB1_BBV_ANALYZER_H
#define LAB1_BBV_ANALYZER_H

#include "bmv_analyzer.h"
#include <algorithm>
#include <cstdint>
#include <random>
#include <vector>

namespace lab1 {

class BBVAnalyzer {
public:
    static std::uint64_t bubbleSortComparisons(std::vector<int> values) {
        std::uint64_t comparisons = 0;
        for (std::size_t pass = 0; pass + 1 < values.size(); ++pass)
            for (std::size_t j = 0; j + 1 < values.size() - pass; ++j) {
                ++comparisons;
                if (values[j] > values[j + 1]) std::swap(values[j], values[j + 1]);
            }
        return comparisons;
    }

    static std::vector<LogPoint> makeTable(const std::vector<int>& sizes) {
        std::mt19937 generator(2026);
        std::vector<LogPoint> points;
        for (int n : sizes) {
            std::vector<int> values(static_cast<std::size_t>(n));
            for (int& value : values) value = static_cast<int>(generator());
            const double operations = static_cast<double>(bubbleSortComparisons(values));
            points.push_back({static_cast<double>(n), operations,
                              std::log10(static_cast<double>(n)), std::log10(operations)});
        }
        return points;
    }

    static PowerLaw analyze(const std::vector<int>& sizes) {
        BMVAnalyzer regression([](double x) { return x; });
        return regression.fit(makeTable(sizes));
    }
};

} // namespace lab1
#endif

#include <iostream>
#include <iomanip>
#include <cmath>
#include <functional>
#include "gamma_function.h"
#include "bmv_analyzer.h"
#include "bbv_analyzer.h"
#include "fractional_derivatives.h"
#include "multivariate_analysis.h"

using namespace lab1;
using namespace std;

double f_lab1(double x, int V) {
    return std::sin(V * x) + std::sqrt(x * x + V * x);
}

double f_prime_exact(double x, int V) {
    return V * std::cos(V * x) + (2 * x + V) / (2 * std::sqrt(x * x + V * x));
}

double f_double_prime_exact(double x, int V) {
    return -V * V * std::sin(V * x) + (V * V) / (4 * std::pow(x * x + V * x, 1.5));
}

void task1_numerical_diff(int V) {
    cout << "\n=== Task 1: Numerical Differentiation Errors (V = " << V << ") ===\n\n";
    double x0 = V;

    auto phi_right = [&](double h) -> double {
        double approx = (f_lab1(x0 + h, V) - f_lab1(x0, V)) / h;
        double exact = f_prime_exact(x0, V);
        return std::abs(approx - exact);
    };

    auto phi_central = [&](double h) -> double {
        double approx = (f_lab1(x0 + h, V) - f_lab1(x0 - h, V)) / (2 * h);
        double exact = f_prime_exact(x0, V);
        return std::abs(approx - exact);
    };

    cout << "1.1 Right difference formula:\n";
    BMVAnalyzer analyzer_right(phi_right, 0.0);
    cout << "Is infinitesimal: " << (analyzer_right.isInfinitesimal() ? "Yes" : "No") << "\n";
    auto table_right = analyzer_right.generateTable(1e-2, 1e-10, 20);
    analyzer_right.printTable(table_right);
    auto result_right = analyzer_right.findAsymptote(table_right);
    analyzer_right.printResult(result_right);
    cout << "Expected alpha: 1\n\n";

    cout << "1.2 Central difference formula:\n";
    BMVAnalyzer analyzer_central(phi_central, 0.0);
    cout << "Is infinitesimal: " << (analyzer_central.isInfinitesimal() ? "Yes" : "No") << "\n";
    auto table_central = analyzer_central.generateTable(1e-2, 1e-10, 20);
    analyzer_central.printTable(table_central);
    auto result_central = analyzer_central.findAsymptote(table_central);
    analyzer_central.printResult(result_central);
    cout << "Expected alpha: 2\n";
}

void task2_integration(int V) {
    cout << "\n=== Task 2: Numerical Integration Errors (V = " << V << ") ===\n\n";
    double a = V;
    double b = 2 * V;

    auto exact_integral = [&](double x) -> double {
        return -std::cos(V * x) / V + (2.0 / 3.0) * std::pow(x * x + V * x, 1.5) / (x + V/2.0);
    };
    double exact = exact_integral(b) - exact_integral(a);

    auto phi_rect = [&](double h) -> double {
        int n = static_cast<int>((b - a) / h);
        double sum = 0;
        for (int i = 0; i < n; ++i) {
            double x_mid = a + (i + 0.5) * h;
            sum += f_lab1(x_mid, V);
        }
        double approx = sum * h;
        return std::abs(approx - exact);
    };

    auto phi_trap = [&](double h) -> double {
        int n = static_cast<int>((b - a) / h);
        double sum = 0.5 * (f_lab1(a, V) + f_lab1(b, V));
        for (int i = 1; i < n; ++i) {
            sum += f_lab1(a + i * h, V);
        }
        double approx = sum * h;
        return std::abs(approx - exact);
    };

    cout << "2.1 Rectangle method (midpoint):\n";
    BMVAnalyzer analyzer_rect(phi_rect, 0.0);
    cout << "Is infinitesimal: " << (analyzer_rect.isInfinitesimal() ? "Yes" : "No") << "\n";
    auto table_rect = analyzer_rect.generateTable(1e-1, 1e-4, 20);
    analyzer_rect.printTable(table_rect);
    auto result_rect = analyzer_rect.findAsymptote(table_rect);
    analyzer_rect.printResult(result_rect);
    cout << "Expected alpha: 2\n\n";

    cout << "2.2 Trapezoid method:\n";
    BMVAnalyzer analyzer_trap(phi_trap, 0.0);
    cout << "Is infinitesimal: " << (analyzer_trap.isInfinitesimal() ? "Yes" : "No") << "\n";
    auto table_trap = analyzer_trap.generateTable(1e-1, 1e-4, 20);
    analyzer_trap.printTable(table_trap);
    auto result_trap = analyzer_trap.findAsymptote(table_trap);
    analyzer_trap.printResult(result_trap);
    cout << "Expected alpha: 2\n";
}

void task3_bmv_class_test() {
    cout << "\n=== Task 3: BMV Analyzer Class Test ===\n\n";
    auto f_test = [](double x) -> double { return 3.0 * std::pow(x, 1.5); };
    BMVAnalyzer analyzer(f_test, 0.0);

    cout << "Test function: f(x) = 3 * x^1.5\n";
    cout << "Expected: C = 3, alpha = 1.5\n\n";

    cout << "Is infinitesimal: " << (analyzer.isInfinitesimal() ? "Yes" : "No") << "\n";
    auto table = analyzer.generateTable(1e-2, 1e-10, 20);
    analyzer.printTable(table);
    auto result = analyzer.findAsymptote(table);
    analyzer.printResult(result);
    cout << "\nError in C: " << std::abs(result.C - 3.0) << "\n";
    cout << "Error in alpha: " << std::abs(result.alpha - 1.5) << "\n";
}

void task4_bbv_analyzer() {
    cout << "\n=== Task 4: BBV Analyzer (Bubble Sort Complexity) ===\n\n";
    auto result = BBVAnalyzer::analyze(10, 500, 20, 5);
    BBVAnalyzer::printResult(result);
}

int main() {
    int V = 1;

    cout << "=====================================================\n";
    cout << "  LABORATORY WORK 1: Orders of Smallness/Growth\n";
    cout << "  Variant V = " << V << "\n";
    cout << "=====================================================\n";

    task1_numerical_diff(V);
    task2_integration(V);
    task3_bmv_class_test();
    task4_bbv_analyzer();

    cout << "\n=====================================================\n";
    cout << "  FRACTIONAL DERIVATIVES\n";
    cout << "=====================================================\n";
    testFractionalDerivatives();

    cout << "\n=====================================================\n";
    cout << "  MULTIVARIATE ANALYSIS\n";
    cout << "=====================================================\n";
    testMultivariateAnalysis(V);

    return 0;
}
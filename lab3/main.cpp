#include <iostream>
#include <iomanip>
#include "optimization1d.h"
#include "multidim.h"

using namespace lab3;
using namespace std;

int main() {
    int V = 1;
    
    cout << "=====================================================\n";
    cout << "  LABORATORY WORK 3: One-dimensional Optimization\n";
    cout << "  Methods and Stopping Criteria\n";
    cout << "  Variant V = " << V << "\n";
    cout << "=====================================================\n";
    
    cout << "\nI. THEORETICAL REVIEW\n\n";
    cout << "1.1 Convergence Rates:\n";
    cout << "  Linear: alpha=1, C>0\n";
    cout << "  Superlinear: alpha=1, C=0\n";
    cout << "  Quadratic: alpha=2, 0<C<1\n\n";
    
    cout << "1.2 Stopping Criteria:\n";
    cout << "  By argument: |x_{k+1} - x_k| < eps\n";
    cout << "  By value: |f(x_{k+1}) - f(x_k)| < eps\n";
    cout << "  By gradient: |f'(x_k)| < eps\n\n";
    
    cout << "1.3 Method Configuration:\n";
    cout << "  Initial point selection, bracket bounds, stopping parameters\n\n";
    
    cout << "1.4 Localization Interval:\n";
    cout << "  Find [a,b] containing at least one minimum\n\n";
    
    cout << "1.5 One-dimensional Optimization Methods:\n";
    cout << "  - Bisection (dichotomy): linear convergence, C=0.5\n";
    cout << "  - Golden section: linear convergence, C=0.618\n";
    cout << "  - Secant (tangent) method: superlinear\n";
    cout << "  - Newton method: quadratic convergence\n\n";
    
    task1_1d_optimization(V);
    task2_multidim_optimization(V);
    runTests();
    
    cout << "\n=====================================================\n";
    cout << "  LABORATORY WORK 3 COMPLETED\n";
    cout << "=====================================================\n";
    
    return 0;
}
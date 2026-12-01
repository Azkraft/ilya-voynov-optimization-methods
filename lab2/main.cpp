#include <iostream>
#include <iomanip>
#include "matrix.h"
#include "optimization.h"

using namespace lab2;
using namespace std;

void printTheoreticalPart() {
    cout << "=====================================================\n";
    cout << "  LABORATORY WORK 2: Practical Implementation of\n";
    cout << "  Optimality Criteria\n";
    cout << "=====================================================\n\n";
    
    cout << "I. THEORETICAL REVIEW\n\n";
    
    cout << "1.1 Unconditional Extremum Research\n";
    cout << "Task: f(x) -> extr, x in R^n\n";
    cout << "1) Necessary condition 1st order: grad f(x*) = 0\n";
    cout << "2) Necessary condition 2nd order:\n";
    cout << "   - Local minimum: Hessian H(x*) positive semi-definite\n";
    cout << "   - Local maximum: Hessian H(x*) negative semi-definite\n";
    cout << "3) Sufficient condition 2nd order:\n";
    cout << "   - H(x*) positive definite -> strict local minimum\n";
    cout << "   - H(x*) negative definite -> strict local maximum\n";
    cout << "   - H(x*) indefinite -> not an extremum\n";
    cout << "   - H(x*) semi-definite -> need additional research\n";
    cout << "Stationary point: grad f(x*) = 0\n";
    cout << "Convex/concave functions: stationary points are global min/max\n\n";
    
    cout << "Assignment 1: Classification of optimization problems and methods\n";
    cout << "  By constraints: unconstrained, constrained (equality, inequality)\n";
    cout << "  By objectives: single-objective, multi-objective\n";
    cout << "  By function type: linear, quadratic, nonlinear, convex\n";
    cout << "  By solution character: global, local\n";
    cout << "  By variable type: continuous, discrete, mixed\n";
    cout << "  By variable count: 1D, nD\n\n";
    
    cout << "Assignment 2: Geometric and physical properties of derivatives\n";
    cout << "  1st derivative: slope, rate of change, velocity\n";
    cout << "  2nd derivative: curvature, concavity, acceleration\n";
    cout << "  Gradient: direction of steepest ascent, normal to level sets\n";
    cout << "  Hessian: curvature matrix, quadratic form coefficients\n\n";
    
    cout << "Assignment 3: Optimality criteria\n";
    cout << "  1st order necessary: grad f(x*) = 0\n";
    cout << "  2nd order necessary: H(x*) semi-definite (appropriate sign)\n";
    cout << "  2nd order sufficient: H(x*) definite (appropriate sign)\n\n";
}

int main() {
    int V = 1;
    
    printTheoreticalPart();
    
    task4_level_lines(V);
    task5_matrix_analysis();
    task6_taylor(V);
    task7_extrema(V);
    
    cout << "\n=====================================================\n";
    cout << "  LABORATORY WORK 2 COMPLETED\n";
    cout << "=====================================================\n";
    
    return 0;
}
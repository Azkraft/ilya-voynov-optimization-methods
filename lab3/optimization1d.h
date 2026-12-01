#ifndef LAB3_OPTIMIZATION_H
#define LAB3_OPTIMIZATION_H

#include <vector>
#include <cmath>
#include <functional>
#include <iostream>
#include <iomanip>
#include <limits>
#include <stdexcept>
#include <algorithm>

namespace lab3 {

struct OptimizationConfig {
    int max_iterations = 1000;
    double tol_x = 1e-8;
    double tol_f = 1e-10;
    double tol_grad = 1e-8;
    double initial_step = 0.1;
    double bracket_expand = 2.0;
    int max_bracket_iter = 100;
    double delta = 1e-4;
    bool verbose = false;
};

struct OptimizationResult {
    double x_min;
    double f_min;
    int iterations;
    int func_evals;
    bool converged;
    std::string message;
};

double derivative(const std::function<double(double)>& f, double x, double h = 1e-6) {
    return (f(x + h) - f(x - h)) / (2 * h);
}

double secondDerivative(const std::function<double(double)>& f, double x, double h = 1e-4) {
    return (f(x + h) - 2 * f(x) + f(x - h)) / (h * h);
}

std::pair<double, double> findBracket(const std::function<double(double)>& f, double x0, double step, const OptimizationConfig& config) {
    double a = x0, b = x0;
    double fa = f(a), fb = fa;
    double step_size = step;
    
    for (int i = 0; i < config.max_bracket_iter; ++i) {
        double a_new = a - step_size;
        double b_new = b + step_size;
        double fa_new = f(a_new);
        double fb_new = f(b_new);
        
        if (fa_new < fa) {
            b = a; fb = fa;
            a = a_new; fa = fa_new;
        } else if (fb_new < fb) {
            a = b; fa = fb;
            b = b_new; fb = fb_new;
        } else {
            return {a_new, b_new};
        }
        step_size *= config.bracket_expand;
    }
    return {a, b};
}

std::pair<double, double> bracketMinimum(const std::function<double(double)>& f, double x0, double step, const OptimizationConfig& config) {
    double a = x0;
    double b = x0;
    double fa = f(a);
    double fb = fa;
    
    double step_size = step;
    double prev_fa = fa;
    
    for (int i = 0; i < config.max_bracket_iter; ++i) {
        double a_new = a - step_size;
        double fa_new = f(a_new);
        
        if (fa_new < fa) {
            b = a;
            fb = fa;
            a = a_new;
            fa = fa_new;
            step_size *= config.bracket_expand;
        } else {
            b = a_new;
            fb = fa_new;
            break;
        }
        if (i > 0 && fa >= prev_fa) {
            break;
        }
        prev_fa = fa;
    }
    
    step_size = step;
    prev_fa = fb;
    
    for (int i = 0; i < config.max_bracket_iter; ++i) {
        double b_new = b + step_size;
        double fb_new = f(b_new);
        
        if (fb_new < fb) {
            a = b;
            fa = fb;
            b = b_new;
            fb = fb_new;
            step_size *= config.bracket_expand;
        } else {
            a = b_new;
            fa = fb_new;
            break;
        }
        if (i > 0 && fb >= prev_fa) {
            break;
        }
        prev_fa = fb;
    }
    
    if (a > b) std::swap(a, b);
    return {a, b};
}

OptimizationResult bisectionMethod(const std::function<double(double)>& f, double x0, OptimizationConfig config = {}) {
    OptimizationResult result;
    result.iterations = 0;
    result.func_evals = 0;
    result.converged = false;
    
    auto bracket = bracketMinimum(f, x0, config.initial_step, config);
    double a = bracket.first, b = bracket.second;
    double fa = f(a), fb = f(b);
    result.func_evals += 2;
    
    for (int iter = 0; iter < config.max_iterations; ++iter) {
        result.iterations++;
        double c = (a + b) / 2;
        double d = c + config.delta * (b - a);
        
        double fc = f(c);
        double fd = f(d);
        result.func_evals += 2;
        
        if (fc < fd) {
            b = d;
            fb = fd;
        } else {
            a = c;
            fa = fc;
        }
        
        if (config.verbose) {
            std::cout << "Iter " << iter << ": a=" << a << ", b=" << b << ", c=" << c << ", f(c)=" << fc << "\n";
        }
        
        if (std::abs(b - a) < config.tol_x) {
            result.x_min = (a + b) / 2;
            result.f_min = f(result.x_min);
            result.converged = true;
            result.message = "Converged";
            result.func_evals++;
            return result;
        }
    }
    
    result.x_min = (a + b) / 2;
    result.f_min = f(result.x_min);
    result.message = "Max iterations reached";
    return result;
}

OptimizationResult goldenSectionMethod(const std::function<double(double)>& f, double x0, OptimizationConfig config = {}) {
    OptimizationResult result;
    result.iterations = 0;
    result.func_evals = 0;
    result.converged = false;
    
    auto bracket = bracketMinimum(f, x0, config.initial_step, config);
    double a = bracket.first, b = bracket.second;
    double fa = f(a), fb = f(b);
    result.func_evals += 2;
    
    const double phi = (std::sqrt(5.0) - 1.0) / 2.0;
    double c = b - phi * (b - a);
    double d = a + phi * (b - a);
    double fc = f(c);
    double fd = f(d);
    result.func_evals += 2;
    
    for (int iter = 0; iter < config.max_iterations; ++iter) {
        result.iterations++;
        
        if (fc < fd) {
            b = d;
            d = c;
            fd = fc;
            c = b - phi * (b - a);
            fc = f(c);
            result.func_evals++;
        } else {
            a = c;
            c = d;
            fc = fd;
            d = a + phi * (b - a);
            fd = f(d);
            result.func_evals++;
        }
        
        if (config.verbose) {
            std::cout << "Iter " << iter << ": a=" << a << ", b=" << b << ", f(c)=" << fc << ", f(d)=" << fd << "\n";
        }
        
        if (std::abs(b - a) < config.tol_x) {
            result.x_min = (a + b) / 2;
            result.f_min = f(result.x_min);
            result.converged = true;
            result.message = "Converged";
            result.func_evals++;
            return result;
        }
    }
    
    result.x_min = (a + b) / 2;
    result.f_min = f(result.x_min);
    result.message = "Max iterations reached";
    return result;
}

OptimizationResult newtonMethod(const std::function<double(double)>& f, double x0, OptimizationConfig config = {}) {
    OptimizationResult result;
    result.iterations = 0;
    result.func_evals = 0;
    result.converged = false;
    
    double x = x0;
    double fx = f(x);
    result.func_evals++;
    
    for (int iter = 0; iter < config.max_iterations; ++iter) {
        result.iterations++;
        double fp = derivative(f, x);
        double fpp = secondDerivative(f, x);
        result.func_evals += 2;
        
        if (std::abs(fpp) < 1e-12) {
            result.message = "Second derivative near zero";
            break;
        }
        
        double x_new = x - fp / fpp;
        double fx_new = f(x_new);
        result.func_evals++;
        
        if (config.verbose) {
            std::cout << "Iter " << iter << ": x=" << x << ", f'=" << fp << ", f''=" << fpp << ", x_new=" << x_new << "\n";
        }
        
        if (std::abs(x_new - x) < config.tol_x || std::abs(fx_new - fx) < config.tol_f || std::abs(fp) < config.tol_grad) {
            result.x_min = x_new;
            result.f_min = fx_new;
            result.converged = true;
            result.message = "Converged";
            return result;
        }
        
        x = x_new;
        fx = fx_new;
    }
    
    result.x_min = x;
    result.f_min = fx;
    result.message = "Max iterations reached";
    return result;
}

OptimizationResult secantMethod(const std::function<double(double)>& f, double x0, OptimizationConfig config = {}) {
    OptimizationResult result;
    result.iterations = 0;
    result.func_evals = 0;
    result.converged = false;
    
    double x_prev = x0 - config.initial_step;
    double x_curr = x0;
    double fp_prev = derivative(f, x_prev);
    double fp_curr = derivative(f, x_curr);
    result.func_evals += 2;
    
    for (int iter = 0; iter < config.max_iterations; ++iter) {
        result.iterations++;
        
        if (std::abs(fp_curr - fp_prev) < 1e-12) {
            result.message = "Derivative difference near zero";
            break;
        }
        
        double x_new = x_curr - fp_curr * (x_curr - x_prev) / (fp_curr - fp_prev);
        double fp_new = derivative(f, x_new);
        result.func_evals++;
        
        if (config.verbose) {
            std::cout << "Iter " << iter << ": x=" << x_curr << ", f'=" << fp_curr << ", x_new=" << x_new << "\n";
        }
        
        if (std::abs(x_new - x_curr) < config.tol_x || std::abs(fp_new) < config.tol_grad) {
            result.x_min = x_new;
            result.f_min = f(x_new);
            result.converged = true;
            result.message = "Converged";
            result.func_evals++;
            return result;
        }
        
        x_prev = x_curr;
        x_curr = x_new;
        fp_prev = fp_curr;
        fp_curr = fp_new;
    }
    
    result.x_min = x_curr;
    result.f_min = f(x_curr);
    result.message = "Max iterations reached";
    result.func_evals++;
    return result;
}

void printResult(const std::string& method_name, const OptimizationResult& result) {
    std::cout << method_name << ":\n";
    std::cout << "  x_min = " << std::setprecision(10) << result.x_min << "\n";
    std::cout << "  f_min = " << std::setprecision(10) << result.f_min << "\n";
    std::cout << "  iterations = " << result.iterations << "\n";
    std::cout << "  func_evals = " << result.func_evals << "\n";
    std::cout << "  converged = " << (result.converged ? "yes" : "no") << "\n";
    std::cout << "  message = " << result.message << "\n\n";
}

} // namespace lab3

#endif // LAB3_OPTIMIZATION_H
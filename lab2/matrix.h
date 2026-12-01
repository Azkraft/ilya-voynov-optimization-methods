#ifndef LAB2_MATRIX_H
#define LAB2_MATRIX_H

#include <vector>
#include <cmath>
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <stdexcept>
#include <functional>

namespace lab2 {

using Matrix = std::vector<std::vector<double>>;
using Vector = std::vector<double>;

Matrix identity(int n) {
    Matrix I(n, std::vector<double>(n, 0.0));
    for (int i = 0; i < n; ++i) I[i][i] = 1.0;
    return I;
}

Matrix transpose(const Matrix& A) {
    int n = A.size(), m = A[0].size();
    Matrix AT(m, std::vector<double>(n));
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < m; ++j)
            AT[j][i] = A[i][j];
    return AT;
}

Matrix multiply(const Matrix& A, const Matrix& B) {
    int n = A.size(), m = A[0].size(), p = B[0].size();
    Matrix C(n, std::vector<double>(p, 0.0));
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < p; ++j)
            for (int k = 0; k < m; ++k)
                C[i][j] += A[i][k] * B[k][j];
    return C;
}

Vector multiply(const Matrix& A, const Vector& x) {
    int n = A.size(), m = A[0].size();
    Vector b(n, 0.0);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < m; ++j)
            b[i] += A[i][j] * x[j];
    return b;
}

Vector add(const Vector& a, const Vector& b) {
    Vector c(a.size());
    for (size_t i = 0; i < a.size(); ++i) c[i] = a[i] + b[i];
    return c;
}

Vector scale(const Vector& a, double s) {
    Vector c(a.size());
    for (size_t i = 0; i < a.size(); ++i) c[i] = a[i] * s;
    return c;
}

double dot(const Vector& a, const Vector& b) {
    double sum = 0;
    for (size_t i = 0; i < a.size(); ++i) sum += a[i] * b[i];
    return sum;
}

double norm(const Vector& v) {
    return std::sqrt(dot(v, v));
}

void printMatrix(const Matrix& A, const std::string& name = "") {
    if (!name.empty()) std::cout << name << ":\n";
    for (const auto& row : A) {
        for (double v : row) std::cout << std::setw(12) << std::setprecision(6) << v << " ";
        std::cout << "\n";
    }
}

void printVector(const Vector& v, const std::string& name = "") {
    if (!name.empty()) std::cout << name << ": ";
    for (double x : v) std::cout << std::setw(12) << std::setprecision(6) << x << " ";
    std::cout << "\n";
}

Matrix gaussJordanInverse(Matrix A) {
    int n = A.size();
    Matrix I = identity(n);
    
    for (int col = 0; col < n; ++col) {
        int pivot = col;
        for (int row = col + 1; row < n; ++row)
            if (std::abs(A[row][col]) > std::abs(A[pivot][col]))
                pivot = row;
        
        if (std::abs(A[pivot][col]) < 1e-12)
            throw std::runtime_error("Matrix is singular");
        
        if (pivot != col) {
            std::swap(A[pivot], A[col]);
            std::swap(I[pivot], I[col]);
        }
        
        double div = A[col][col];
        for (int j = 0; j < n; ++j) {
            A[col][j] /= div;
            I[col][j] /= div;
        }
        
        for (int row = 0; row < n; ++row) {
            if (row == col) continue;
            double factor = A[row][col];
            for (int j = 0; j < n; ++j) {
                A[row][j] -= factor * A[col][j];
                I[row][j] -= factor * I[col][j];
            }
        }
    }
    return I;
}

double determinant(Matrix A) {
    int n = A.size();
    double det = 1.0;
    
    for (int col = 0; col < n; ++col) {
        int pivot = col;
        for (int row = col + 1; row < n; ++row)
            if (std::abs(A[row][col]) > std::abs(A[pivot][col]))
                pivot = row;
        
        if (std::abs(A[pivot][col]) < 1e-12) return 0.0;
        
        if (pivot != col) {
            std::swap(A[pivot], A[col]);
            det = -det;
        }
        
        det *= A[col][col];
        double div = A[col][col];
        for (int j = col; j < n; ++j) A[col][j] /= div;
        
        for (int row = col + 1; row < n; ++row) {
            double factor = A[row][col];
            for (int j = col; j < n; ++j)
                A[row][j] -= factor * A[col][j];
        }
    }
    return det;
}

struct EigenResult {
    Vector eigenvalues;
    Matrix eigenvectors;
};

EigenResult powerIteration(const Matrix& A, int max_iter = 1000, double tol = 1e-10) {
    int n = A.size();
    Vector v(n, 1.0);
    v = scale(v, 1.0 / norm(v));
    
    double lambda_old = 0;
    for (int iter = 0; iter < max_iter; ++iter) {
        Vector Av = multiply(A, v);
        double lambda = dot(v, Av);
        v = scale(Av, 1.0 / norm(Av));
        
        if (std::abs(lambda - lambda_old) < tol) break;
        lambda_old = lambda;
    }
    
    double lambda = dot(v, multiply(A, v));
    return {{lambda}, {v}};
}

EigenResult qrAlgorithm(Matrix A, int max_iter = 1000, double tol = 1e-10) {
    int n = A.size();
    Matrix V = identity(n);
    
    for (int iter = 0; iter < max_iter; ++iter) {
        Matrix Q(n, std::vector<double>(n));
        Matrix R(n, std::vector<double>(n));
        
        for (int j = 0; j < n; ++j) {
            Vector v(n);
            for (int i = 0; i < n; ++i) v[i] = A[i][j];
            
            for (int k = 0; k < j; ++k) {
                double qk_dot_v = 0;
                for (int i = 0; i < n; ++i) qk_dot_v += Q[i][k] * v[i];
                for (int i = 0; i < n; ++i) v[i] -= qk_dot_v * Q[i][k];
                R[k][j] = qk_dot_v;
            }
            
            double norm_v = norm(v);
            if (norm_v < 1e-12) {
                for (int i = 0; i < n; ++i) Q[i][j] = 0;
                R[j][j] = 0;
            } else {
                for (int i = 0; i < n; ++i) Q[i][j] = v[i] / norm_v;
                R[j][j] = norm_v;
            }
        }
        
        A = multiply(R, Q);
        V = multiply(V, Q);
        
        bool converged = true;
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < i; ++j)
                if (std::abs(A[i][j]) > tol) { converged = false; break; }
        if (converged) break;
    }
    
    Vector eigenvalues(n);
    for (int i = 0; i < n; ++i) eigenvalues[i] = A[i][i];
    
    Matrix eigenvectors(n, std::vector<double>(n));
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i)
            eigenvectors[i][j] = V[i][j];
    
    return {eigenvalues, eigenvectors};
}

struct SVDResult {
    Matrix U;
    Vector singular_values;
    Matrix VT;
};

SVDResult svd(const Matrix& A) {
    int m = A.size(), n = A[0].size();
    Matrix ATA = multiply(transpose(A), A);
    auto eig = qrAlgorithm(ATA);
    
    Vector s = eig.eigenvalues;
    for (double& val : s) val = std::max(val, 0.0);
    std::sort(s.begin(), s.end(), std::greater<double>());
    for (double& val : s) val = std::sqrt(val);
    
    Matrix V = eig.eigenvectors;
    Matrix U(m, std::vector<double>(n));
    
    for (int j = 0; j < n; ++j) {
        if (s[j] > 1e-12) {
            Vector Av = multiply(A, V[j]);
            for (int i = 0; i < m; ++i) U[i][j] = Av[i] / s[j];
        } else {
            for (int i = 0; i < m; ++i) U[i][j] = 0;
        }
    }
    
    Matrix VT = transpose(V);
    return {U, s, VT};
}

double conditionNumber(const Matrix& A) {
    auto svd_result = svd(A);
    double max_sv = *std::max_element(svd_result.singular_values.begin(), svd_result.singular_values.end());
    double min_sv = *std::min_element(svd_result.singular_values.begin(), svd_result.singular_values.end());
    if (min_sv < 1e-12) return 1e12;
    return max_sv / min_sv;
}

bool isPositiveDefinite(const Matrix& A) {
    auto eig = qrAlgorithm(A);
    for (double v : eig.eigenvalues)
        if (v <= 1e-10) return false;
    return true;
}

bool isNegativeDefinite(const Matrix& A) {
    auto eig = qrAlgorithm(A);
    for (double v : eig.eigenvalues)
        if (v >= -1e-10) return false;
    return true;
}

std::string definiteness(const Matrix& A) {
    auto eig = qrAlgorithm(A);
    bool pos = true, neg = true;
    for (double v : eig.eigenvalues) {
        if (v <= 1e-10) pos = false;
        if (v >= -1e-10) neg = false;
    }
    if (pos) return "Positive definite";
    if (neg) return "Negative definite";
    
    bool pos_semi = true, neg_semi = true;
    for (double v : eig.eigenvalues) {
        if (v < -1e-10) pos_semi = false;
        if (v > 1e-10) neg_semi = false;
    }
    if (pos_semi) return "Positive semi-definite";
    if (neg_semi) return "Negative semi-definite";
    return "Indefinite";
}

} // namespace lab2

#endif // LAB2_MATRIX_H
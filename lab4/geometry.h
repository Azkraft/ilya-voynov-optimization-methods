#pragma once
#include <cmath>

struct Vec2 {
    double x, y;
    Vec2 operator+(Vec2 v) const { return {x+v.x, y+v.y}; }
    Vec2 operator-(Vec2 v) const { return {x-v.x, y-v.y}; }
    Vec2 operator*(double k) const { return {k*x, k*y}; }
    double dot(Vec2 v) const { return x*v.x+y*v.y; }
    double norm() const { return std::hypot(x,y); }
};

struct Mat2 {
    double a, b, c, d;
    double det() const { return a*d-b*c; }
    Vec2 eigenvaluesSymmetric() const {
        const double half = (a+d)/2;
        const double radius = std::hypot((a-d)/2,b);
        return {half-radius,half+radius};
    }
    Vec2 solve(Vec2 rhs) const {
        return {(d*rhs.x-b*rhs.y)/det(), (a*rhs.y-c*rhs.x)/det()};
    }
};

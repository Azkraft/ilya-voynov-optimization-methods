#include "../lab4/geometry.h"
#include <algorithm>
#include <array>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

struct Constraint { Vec2 a; double b; };
using Constraints = std::array<Constraint,8>;
constexpr Vec2 center{5,-10};
constexpr Constraints limits{{{{-1,3},12},{{2,5},30},{{3,2},22},{{1,-3},0},
                              {{-2,-5},-10},{{-5,-1},-5},{{-1,0},0},{{0,-1},0}}};

bool feasible(Vec2 p, const Constraints& c) {
    return std::all_of(c.begin(),c.end(),[&](auto row){return row.a.dot(p)<=row.b+1e-10;});
}

std::vector<Vec2> vertices(const Constraints& c) {
    std::vector<Vec2> out;
    for (std::size_t i=0;i<c.size();++i)
        for (std::size_t j=i+1;j<c.size();++j) {
            Mat2 matrix{c[i].a.x,c[i].a.y,c[j].a.x,c[j].a.y};
            if (matrix.det()==0) continue;
            Vec2 p=matrix.solve({c[i].b,c[j].b});
            if (feasible(p,c)) out.push_back(p);
        }
    return out;
}

// Projection candidates: the point itself, edge interiors, and vertices.
Vec2 project(Vec2 z, const Constraints& c) {
    if (feasible(z,c)) return z;
    double smallest=std::numeric_limits<double>::infinity();
    Vec2 best{};
    auto consider=[&](Vec2 p) {
        const double distance=(p-z).norm();
        if (feasible(p,c) && distance<smallest) { smallest=distance; best=p; }
    };
    for (auto row : c) {
        const Vec2 a=row.a;
        consider(z-a*((a.dot(z)-row.b)/a.dot(a)));
    }
    for (Vec2 vertex : vertices(c)) consider(vertex);
    if (!std::isfinite(smallest)) throw std::runtime_error("Projection failed");
    return best;
}

double objective(Vec2 p) { const Vec2 d=p-center; return d.dot(d); }

struct Result { Vec2 p; int iterations; };

Result projectedGradient(Vec2 start, const Constraints& c) {
    Vec2 x=project(start,c);
    for (int k=1;k<=100;++k) {
        const Vec2 next=project(x-(x-center)*.5,c);
        if ((next-x).norm()<=1e-10) return {next,k};
        x=next;
    }
    throw std::runtime_error("Iteration limit");
}

int main(int argc, char** argv) {
    const Vec2 exact{30.0/11,10.0/11};
    if (argc==2 && std::string(argv[1])=="--test") {
        auto require=[](bool ok){if (!ok) throw std::runtime_error("Test failed");};
        require(feasible(exact,limits));
        require(std::abs(objective(exact)-15025.0/121)<1e-12);
        require((project({3,2},limits)-Vec2{3,2}).norm()<1e-12);
        require((projectedGradient({6,3},limits).p-exact).norm()<1e-9);
        for (double delta : {-.1,.1}) {
            auto changed=limits;
            changed[4].b+=delta;
            const Vec2 theoretical{(30-3*delta)/11,(10-delta)/11};
            require((projectedGradient({3,2},changed).p-theoretical).norm()<1e-9);
        }
        std::cout<<"6 checks passed\n";
        return 0;
    }
    std::cout<<std::fixed<<std::setprecision(10);
    for (Vec2 start : {Vec2{3,2},Vec2{6,3},Vec2{0,3}}) {
        const Result r=projectedGradient(start,limits);
        std::cout<<"start=("<<start.x<<','<<start.y<<")  x=("<<r.p.x<<','
                 <<r.p.y<<")\n  F="<<objective(r.p)<<", iter="<<r.iterations
                 <<", error="<<(r.p-exact).norm()<<'\n';
    }
    for (double delta : {-.1,.1}) {
        auto changed=limits;
        changed[4].b+=delta;
        const auto r=projectedGradient({3,2},changed);
        std::cout<<"delta="<<delta<<", F="<<objective(r.p)
                 <<", change="<<objective(r.p)-objective(exact)
                 <<", linear="<<-90.0*delta/121<<'\n';
    }
}

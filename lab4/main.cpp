#include "geometry.h"
#include <algorithm>
#include <array>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

double objective(Vec2 p) {
    const double a = p.x*p.x;
    const double v = p.x-p.y;
    return -a*std::exp(1-a-v*v);
}

struct Result { Vec2 point; double value; int iterations, evaluations; bool converged; };

Result minimize(Vec2 start, double eps) {
    struct Vertex { Vec2 p; double f; };
    int evaluations = 0;
    auto evaluate = [&](Vec2 p) { ++evaluations; return Vertex{p,objective(p)}; };
    std::array<Vertex,3> s{evaluate(start),evaluate(start+Vec2{.5,0}),
                           evaluate(start+Vec2{0,.5})};
    constexpr int limit = 500;
    for (int k=0; k<=limit; ++k) {
        std::sort(s.begin(),s.end(),[](Vertex a, Vertex b){ return a.f<b.f; });
        const auto [best,middle,worst] = s;
        const double diameter = std::max({(middle.p-best.p).norm(),
            (worst.p-best.p).norm(),(worst.p-middle.p).norm()});
        if (diameter<=eps && worst.f-best.f<=eps)
            return {best.p,best.f,k,evaluations,true};
        if (k==limit) return {best.p,best.f,k,evaluations,false};
        const Vec2 center = (best.p+middle.p)*.5;
        const Vertex reflected = evaluate(center+(center-worst.p));
        if (reflected.f<best.f) {
            const Vertex expanded = evaluate(center+(reflected.p-center)*2);
            s[2] = expanded.f<reflected.f ? expanded : reflected;
        } else if (reflected.f<middle.f) {
            s[2] = reflected;
        } else {
            const bool outside = reflected.f<worst.f;
            const Vertex target = outside ? reflected : worst;
            const Vertex contracted = evaluate(center+(target.p-center)*.5);
            if (contracted.f<=target.f) s[2]=contracted;
            else {
                s[1]=evaluate(best.p+(middle.p-best.p)*.5);
                s[2]=evaluate(best.p+(worst.p-best.p)*.5);
            }
        }
    }
    throw std::logic_error("Unreachable iteration");
}

int main(int argc, char** argv) {
    auto require = [](bool ok){ if (!ok) throw std::runtime_error("Test failed"); };
    if (argc==2 && std::string(argv[1])=="--test") {
        require(objective({1,1})==-1 && objective({-1,-1})==-1 && objective({0,2})==0);
        Vec2 e=Mat2{6,-2,-2,2}.eigenvaluesSymmetric();
        require(std::abs(e.x*e.y-8)<1e-12);
        for (Vec2 start : {Vec2{2,2},Vec2{-2,-1},Vec2{0,0},Vec2{.2,1.5}}) {
            auto r=minimize(start,1e-6);
            require(r.converged && std::abs(r.value+1)<1e-10 &&
                std::min((r.point-Vec2{1,1}).norm(),(r.point-Vec2{-1,-1}).norm())<2e-6);
        }
        std::cout<<"6 checks passed\n";
        return 0;
    }
    std::cout<<std::scientific<<std::setprecision(9);
    for (Vec2 start : {Vec2{2,2},Vec2{-2,-1},Vec2{0,0},Vec2{.2,1.5}})
        for (double eps : {1e-2,1e-4,1e-6}) {
            auto r=minimize(start,eps);
            const double error=std::min((r.point-Vec2{1,1}).norm(),
                                        (r.point-Vec2{-1,-1}).norm());
            std::cout<<start.x<<' '<<start.y<<' '<<eps<<' '<<r.point.x<<' '
                     <<r.point.y<<' '<<r.value<<' '<<error<<' '<<r.value+1<<' '
                     <<r.iterations<<' '<<r.evaluations<<' '<<r.converged<<'\n';
        }
}

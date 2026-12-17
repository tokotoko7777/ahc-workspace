#pragma GCC optimize("O3")
#include "../library/conditional-ordinal-coordinate.hpp"
#define ahc045_axis ahc045_axis_fast
#include "../fastlibrary/conditional-ordinal-coordinate.hpp"
#undef ahc045_axis
#include <iostream>
using Point=std::array<int,2>;
int main(){
    std::mt19937 rng(24561419);
    int trials=0,orders=0,withdrawn=0;
    for(int z=0;z<1200;++z){
        const int n=5+rng()%26,k=15+rng()%100;
        std::vector<ahc045_axis::BoundingBox> b(n);
        std::vector<ahc045_axis_fast::BoundingBox> b2(n);
        std::vector<Point> h(n),initial(n);
        for(int i=0;i<n;++i)for(int j=0;j<2;++j){
            b[i].low[j]=rng()%23;b[i].high[j]=b[i].low[j]+rng()%31;
            h[i][j]=std::uniform_int_distribution<int>(b[i].low[j],b[i].high[j])(rng);
            initial[i][j]=std::uniform_int_distribution<int>(b[i].low[j],b[i].high[j])(rng);
            b2[i].low[j]=b[i].low[j];b2[i].high[j]=b[i].high[j];
        }
        auto key=[&](const std::vector<Point>& x,int a){
            const int u=a/n,v=a%n,dx=x[u][0]-x[v][0],dy=x[u][1]-x[v][1];
            return std::pair{int(std::sqrt(double(dx*dx+dy*dy))),a};
        };
        auto edge=[&](){
            int u=rng()%n,v=(u+1+rng()%(n-1))%n;
            return std::min(u,v)*n+std::max(u,v);
        };
        std::vector<std::pair<int,int>> q;
        for(int i=0;i<k;++i){
            int u=edge(),v=edge();
            if(i%3==0){
                auto a=u/n,b=u%n;
                const int x=(a+1+rng()%(n-1))%n;
                v=std::min(a,x)*n+std::max(a,x);
            }
            if(u==v)continue;
            if(key(h,u)<key(h,v))std::swap(u,v);
            q.emplace_back(u,v);
            withdrawn+=key(initial,v)>key(initial,u);
        }
        orders+=q.size();
        const ahc045_axis::AxisModel model(b,q);
        const ahc045_axis_fast::AxisModel fast(b2,q);
        const auto nums=[](const auto& s){
            return std::array{s.tries,s.candidate,s.accepted,s.rejected_active,s.scanned_ineq,s.local_lengths,
                    s.singleton,s.before_bad,s.after_bad,s.before_loss,s.after_loss};
        };
        for(bool clip:{false,true}){
            auto x=initial,y=initial;
            const std::uint64_t seed=rng();
            const auto sx=model.repair(x,3*n,4,seed,clip);
            const auto sy=fast.repair(y,3*n,4,seed,clip);
            assert(x==y&&nums(sx)==nums(sy));
            for(auto [a,b]:q)if(key(initial,b)<key(initial,a))assert(key(x,b)<key(x,a));
            assert(model.loss(x)==fast.loss(y));
            ++trials;
        }
    }
    std::cout<<trials<<" repair variants; "<<orders<<" generated consistent rank predicates, "<<withdrawn
       <<" initially broken; coordinates, counts, violations, existing constraints all checked\n";
}

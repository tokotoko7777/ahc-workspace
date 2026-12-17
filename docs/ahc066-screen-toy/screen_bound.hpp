#ifndef AHC066_SCREEN_TOY_HPP
#define AHC066_SCREEN_TOY_HPP
// Synthetic audit only. Ball and macro rules: https://atcoder.jp/contests/ahc066/tasks/ahc066_a
#include <algorithm>
#include <array>
#include <cstddef>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace boundtest {
constexpr int inf=1'000'000;
constexpr std::string_view flr="FLR";
struct Scene { int h,w; std::set<std::pair<int,int>> walls;std::vector<int> pickup,basket; };
struct Scope {
    bool direct,pure_literal;
    int registrations;
    bool applicable() const { return direct&&pure_literal&&registrations==1; }
};
inline void ensure(bool ok,const char* label){if(!ok)throw std::logic_error(label);}
using Grid=std::vector<std::vector<int>>;
using Matrix=std::vector<std::vector<int>>;
inline std::vector<int> bfs(const Grid& graph,const std::vector<int>& roots) {
    std::vector<int> q=roots,d(graph.size(),inf);
    for(const int p:roots)d[static_cast<std::size_t>(p)]=0;
    for(std::size_t i=0;i<q.size();++i){
        const auto p=static_cast<std::size_t>(q[i]);
        for(const int z:graph[p]) if(d[static_cast<std::size_t>(z)]==inf) {
            d[static_cast<std::size_t>(z)]=d[p]+1;q.push_back(z);
        }
    }
    return d;
}
inline int assign(const Matrix& score) {
    const int n=static_cast<int>(score.size());
    const auto side=score.size()+1;
    std::vector<int> row(side),col(side),job(side),prev(side);
    for(int i=1;i<=n;++i) {
        job[0]=i;
        int j0=0;
        std::vector<int> mn(side,4*inf);
        std::vector<unsigned char> used(side,0);
        do {
            used[static_cast<std::size_t>(j0)]=1;
            const int a=job[static_cast<std::size_t>(j0)];
            int step=4*inf,next=-1;
            for(int j=1;j<=n;++j) {
                const auto x=static_cast<std::size_t>(j);
                if(used[x])continue;
                const int moved=score[static_cast<std::size_t>(a-1)][x-1]-row[static_cast<std::size_t>(a)]-col[x];
                if(moved<mn[x]){mn[x]=moved;prev[x]=j0;}
                if(mn[x]<step){step=mn[x];next=j;}
            }
            ensure(next>=1,"assignment could not augment");
            for(int j=0;j<=n;++j){
                const auto x=static_cast<std::size_t>(j);
                if(used[x]){row[static_cast<std::size_t>(job[x])]+=step;col[x]-=step;}
                else mn[x]-=step;
            }
            j0=next;
        } while(job[static_cast<std::size_t>(j0)]!=0);
        do {
            const int j=prev[static_cast<std::size_t>(j0)];
            job[static_cast<std::size_t>(j0)]=job[static_cast<std::size_t>(j)];j0=j;
        } while(j0!=0);
    }
    int answer=0;
    for(int j=1;j<=n;++j) {
        const auto x=static_cast<std::size_t>(j);
        const int price=score[static_cast<std::size_t>(job[x]-1)][x-1];
        ensure(price<inf,"used prohibited assignment");
        answer+=price;
    }
    return answer;
}

struct Audit {
    std::vector<int> global,c_simple,c_exact;
    Matrix assignment;
    int kappa=0,empty=0,coarse=0,full=0,first_reject_bound=0;
    std::size_t bfs_to_certify=0;
    bool reject=false;
};
class Screen {
    const Scene& s;
    int V, size;
    Matrix cells;
    std::vector<std::array<int,3>> move;
    std::map<int,int> assigned;
    Matrix travel(int k) const {
        Matrix w(s.pickup.size()+1,std::vector<int>(s.pickup.size()+1,0));
        for(std::size_t i=0;i<w.size();++i) {
            for(std::size_t j=0;j<s.pickup.size();++j) {
                const int src=i==0?0:s.basket[i-1];
                if(i==j+1)w[i][j]=inf;
                else w[i][j]=(cells[static_cast<std::size_t>(src)][static_cast<std::size_t>(s.pickup[j])]+k-1)/k;
            }
        }
        w[0].back()=inf;return w;
    }
public:
    explicit Screen(const Scene& g):s(g),V(4*g.h*g.w),size(g.h*g.w),
      move(static_cast<std::size_t>(V)) {
        Grid links(static_cast<std::size_t>(size));
        constexpr int dr[]{0,1,0,-1},dc[]{1,0,-1,0};
        for(int p=0;p<V;++p){
            const int x=p/4,d=p%4;
            const int ry=x/s.w+dr[d],cx=x%s.w+dc[d];
            const int z=ry*s.w+cx;
            int f=p;
            if(ry>=0&&cx>=0&&ry<s.h&&cx<s.w&&!s.walls.contains({std::min(x,z),std::max(x,z)})) {
                links[static_cast<std::size_t>(x)].push_back(z); f=z*4+d;
            }
            move[static_cast<std::size_t>(p)]={f,x*4+(d+3)%4,x*4+(d+1)%4};
        }
        for(int i=0;i<size;++i) cells.push_back(bfs(links,{i}));
        ensure(std::none_of(cells[0].begin(),cells[0].end(),[](int x){return x==inf;}),"board disconnected");
    }
    std::optional<Audit> scoped(Scope flags,std::string_view w,int incumbent) {
        if(!flags.applicable())return {};
        return test(w,incumbent);
    }
private:
    Audit test(std::string_view w,int incumbent) {
        ensure(w.find_first_not_of(flr)==w.npos,"not a pure literal FRL word");
        Audit ret;
        ret.kappa=1;
        Grid reverse(static_cast<std::size_t>(V));
        for(int p=0;p<V;++p) {
            int z=p; const auto pi=static_cast<std::size_t>(p);
            for (const char c:w) z=move[static_cast<std::size_t>(z)][flr.find(c)];
            ret.global.push_back(z);
            ret.kappa=std::max(ret.kappa,cells[static_cast<std::size_t>(p/4)][static_cast<std::size_t>(z/4)]);
            for(const int x:move[pi])reverse[static_cast<std::size_t>(x)].push_back(p);
            reverse[static_cast<std::size_t>(z)].push_back(p);
        }
        ret.assignment=travel(ret.kappa);
        auto j=assigned.find(ret.kappa);
        if(j==assigned.end())j=assigned.emplace(ret.kappa,assign(ret.assignment)).first;
        ret.empty=j->second;
        int lb=2*static_cast<int>(s.pickup.size())+static_cast<int>(w.size())+1+ret.empty;
        for(std::size_t i=0;i<s.pickup.size();++i) {
            const int d=cells[static_cast<std::size_t>(s.pickup[i])][static_cast<std::size_t>(s.basket[i])];
            ret.c_simple.push_back((d+ret.kappa-1)/ret.kappa);lb+=ret.c_simple.back();
        }
        ret.coarse=lb;
        ret.reject=lb>incumbent;
        if(ret.reject)ret.first_reject_bound=lb;
        // Complete all values for the audit oracle, but record where a live screen would stop.
        for(std::size_t i=0;i<s.pickup.size();++i) {
            const int b=s.basket[i]*4,a=s.pickup[i]*4;
            const auto d=bfs(reverse,{b,b+1,b+2,b+3});
            const int val=std::min({d[static_cast<std::size_t>(a)],d[static_cast<std::size_t>(a+1)],
                                    d[static_cast<std::size_t>(a+2)],d[static_cast<std::size_t>(a+3)]});
            ret.c_exact.push_back(val);lb+=val-ret.c_simple[i];
            if(!ret.reject){
                ++ret.bfs_to_certify;
                if(lb>incumbent){
                    ret.reject=true;ret.first_reject_bound=lb;
                }
            }
        }
        ret.full=lb; return ret;
    }
};
} // namespace boundtest
#endif


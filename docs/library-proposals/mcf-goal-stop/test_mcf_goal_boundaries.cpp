#pragma GCC optimize("O3")
#include "mcf_base_count.hpp"
#include "mcf_goal_dual_qa.hpp"
#include <cassert>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>

using I=long long;
using Answer=std::pair<int,I>;
struct E{int u,v,capacity;I cost;};
struct Result{Answer answer;std::vector<int> tape;};

template<class G>
static Result replay(int n,std::vector<E> E,int source,int sink,int wanted,int halt=-1){
    G g(n);
    for(auto e:E)g.add_edge(e.u,e.v,e.capacity,e.cost);
    int stop_calls=0;
    auto a=g.flow_until(source,sink,wanted,[&]{return halt>=0&&stop_calls++>=halt;});
    // Valid residual network even when the callback stopped an augmentation sequence.
    for(int i=0;i<n;++i)for(int j=0;j<int(g.graph[i].size());++j){
        const auto& e=g.graph[i][j];
        const auto& r=g.graph[e.to][e.reverse_index];
        assert(r.to==i&&r.reverse_index==j&&e.capacity>=0&&r.capacity>=0);
        assert(e.cost+r.cost==I{});
    }
    Result out;out.answer=a;
    I total=0;std::vector<I> balance(n);
    for(int j=0;j<int(E.size());++j){
        auto z=g.get_edge(j);auto e=E[j];
        assert(z.capacity==e.capacity&&z.from==e.u&&z.to==e.v&&z.cost==e.cost&&z.flow>=0&&z.flow<=z.capacity);
        out.tape.push_back(z.flow);
        total+=z.cost*z.flow;balance[z.from]-=z.flow;balance[z.to]+=z.flow;
    }
    for(int i=0;i<n;++i)assert(balance[i]==(i==source?-a.first:i==sink?a.first:0));
    assert(total==a.second);
    return out;
}
int main(int argc,char**){
    using Old=MinCostFlow<int,I>;using Fast=MinCostFlowGoal<int,I>;
    if(argc>1){
        Fast f(3);
        f.add_edge(0,1,1,-1); // Outside the contract; assertion expected.
        return 5;
    }
    const std::vector<E> clipped{{0,3,1,5},{0,1,1,9},{1,3,1,0},{4,3,1,0},
                                 {2,1,1,14},{1,2,1,57},{4,4,2,0},{1,1,3,7}};
    Answer expected{2,14};
    assert(replay<Old>(5,clipped,0,3,2).answer==expected);
    assert(replay<Fast>(5,clipped,0,3,2).answer==expected);
    expected={1,5};
    assert(replay<Fast>(5,clipped,0,3,7,1).answer==expected);
    expected={2,14};
    assert(replay<Fast>(5,clipped,0,3,7).answer==expected);
    // Near safe arithmetic bounds, residual reverse arcs and an unused path
    // that enters the sink's domain from outside its reachable component.
    const I max=std::numeric_limits<I>::max(),w=max/72;
    const std::vector<E> large{{0,1,7,w},{1,3,7,2*w},{0,2,5,2*w},{2,3,5,2*w},{4,3,7,w}};
    expected={12,41*w};
    assert(replay<Old>(5,large,0,3,12).answer==expected);
    assert(replay<Fast>(5,large,0,3,12).answer==expected);
    expected={7,21*w};
    assert(replay<Fast>(5,large,0,3,12,1).answer==expected);
    std::mt19937 r(17358179);int distinct=0,checks=0;
    for(int z=0;z<3100;++z){
        const int n=3+r()%11;
        std::vector<E> e;
        for(int j=0,q=r()%(n*n+1);j<q;++j)
            e.push_back({int(r()%n),int(r()%n),int(r()%4),I(r()%4)});
        const int ask=r()%12,cap=z%3==0?int(r()%9):-1;
        auto a=replay<Old>(n,e,0,n-1,ask,cap);
        auto b=replay<Fast>(n,e,0,n-1,ask,cap);
        // A count-of-augmentations stop can push different flow on each tie
        // path if path bottlenecks differ. Compare price for the same flow.
        if(a.answer.first==b.answer.first)assert(a.answer==b.answer);
        else {
            assert(cap>=0);
            auto reevaluate=replay<Old>(n,e,0,n-1,b.answer.first);
            assert(reevaluate.answer==b.answer);
        }
        if(a.answer==b.answer&&a.tape!=b.tape){
            ++distinct;
            if(distinct==1){
                std::cout<<"equal-flow/cost distinct tape witness: n="<<n<<" requested="<<ask<<" cap="<<cap
                         <<" -> "<<a.answer.first<<','<<a.answer.second<<'\n';
                for(std::size_t i=0;i<e.size();++i)if(a.tape[i]!=b.tape[i])
                    std::cout<<" edge "<<i<<": "<<a.tape[i]<<" -> "<<b.tape[i]<<'\n';
            }
        }
        ++checks;
    }
    std::cout<<checks<<" residual invariant checks; "<<distinct<<" equal-cost cases with different edge flows; "
             <<"unreachable/unsettled vertices, ties, safe integer range and flow truncation verified\n";
}

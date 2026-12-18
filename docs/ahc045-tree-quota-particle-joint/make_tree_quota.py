#!/usr/bin/env python3
from hashlib import sha256
from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('base',type=Path);p.add_argument('header',type=Path);p.add_argument('out',type=Path)
p.add_argument('--mode',type=int,choices=[1,2,3],default=1)
a=p.parse_args()
assert sha256(a.base.read_bytes()).hexdigest()=='6f5e8ce44d5d88474de6b424514e6709e328abf8e949ad6df9157781933be5db'
s=a.base.read_text()
def patch(x,y):
    global s
    assert s.count(x)==1,x
    s=s.replace(x,y)
patch('namespace initial_construction045 {',a.header.read_text()+'\n#define TREE_DP_MODE045 '+str(a.mode)+'\nnamespace initial_construction045 {')
patch('    int64_t mst_work=0;\n    double gain=0;',
      '    int64_t mst_work=0,tree_dp_work=0,tree_dp_us=0;\n'
      '    int tree_dp_tried=0,tree_dp_legal=0,tree_dp_best=0;\n    double gain=0,tree_dp_difference=0;')
patch('        std::vector<float> best(n,1e20f);\n        std::vector<unsigned char> seen(n);best[seed%n]=0;', '        auto& best_cut=best;\n        std::vector<float> best(n,1e20f);\n        std::vector<unsigned char> seen(n);best[seed%n]=0;')
patch('        dfs(dfs,seed%n);\n        assert(int(order.size())==n);\n        d.mst_work+=int64_t(n)*n;\n        attempt(order);',r'''        dfs(dfs,seed%n);
        assert(int(order.size())==n);
        d.mst_work+=int64_t(n)*n;
        auto try_tree=[&](){
            if(m.limit>6||k>5||Clock::now()>=stop)return false;
            using MR=std::chrono::microseconds;
            const auto start=Clock::now();
            ++d.tree_dp_tried;
            std::vector<double> wt(n);
            for(int i=0;i<n;++i)if(parent[i]>=0)wt[i]=w[nodes[i]*m.n+nodes[parent[i]]];
            auto c=tree_quota_cut::solve(parent,wt,sz);
            d.tree_dp_work+=c.visited;
            if(c.feasible()){
                ++d.tree_dp_legal;
                G proposal(k);
                for(int i=0;i<n;++i)proposal[c.group[i]].push_back(nodes[i]);
                double total=0;
                for(auto& z:proposal){
                    total+=dense_mst(w,m.n,z);
                    d.mst_work+=z.size()*z.size();++d.mst_calls;
                }
                assert(total<=c.cost+0.005);
                if(total+0.005<best_cut.cost){
                    d.tree_dp_difference+=best_cut.cost-total;
                    ++d.tree_dp_best;
                    if constexpr(TREE_DP_MODE045!=2){
                        Candidate next{std::move(proposal),total,false};
                        record(next);
                        if(next.cost<best_cut.cost)best_cut=std::move(next);
                    }
                }
            }
            d.tree_dp_us+=std::chrono::duration_cast<MR>(Clock::now()-start).count();
            return c.feasible();
        };
        if constexpr(TREE_DP_MODE045==3){if(!try_tree())attempt(order);}
        else {
            attempt(order);
            try_tree();
        }''')
patch('        return {tried,accepted};\n    }\n};',r'''#ifdef TREE_DP045_AUDIT
        std::cerr<<"TREEDP "<<d.tree_dp_tried<<' '<<d.tree_dp_legal<<' '<<d.tree_dp_best<<' '
          <<d.tree_dp_work<<' '<<d.tree_dp_us<<' '<<d.tree_dp_difference<<' '
          <<d.mst_work<<' '<<d.attempts<<' '<<d.committed<<'\n';
#endif
        return {tried,accepted};
    }
};''')
a.out.write_text(s)


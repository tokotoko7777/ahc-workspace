#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include "strip_path.hpp"

namespace path_cross48 {
using namespace std;
struct Request {
    int pure=-1;
    vector<int> k;
};
struct Size {
    vector<int> units;
    int ops=0,pours=0,mixed=0,isolated=0,positive=0,wraps=0,chunks=0,
        depletions=0,leftover=0,detaches=0,cuts=0,opens=0;
};
static Size size_of(int q,int K,const vector<Request>& req){
    assert(q>0&&K>0);
    Size a;a.units.assign(K,0);
    for(const auto& r:req){
        if(r.pure>=0){
            assert(r.pure<K&&all_of(r.k.begin(),r.k.end(),[](int z){return z==0;}));++a.pours;continue;
        }
        assert(int(r.k.size())==K&&accumulate(r.k.begin(),r.k.end(),0)==q);
        ++a.mixed;
        for(int c=0;c<K;++c)if(r.k[c]){
            assert(0<r.k[c]&&r.k[c]<=q);
            ++a.positive;
            a.wraps+=r.k[c]>q-a.units[c]%q;
            a.units[c]+=r.k[c];
        }
    }
    for(int c=0;c<K;++c)if(a.units[c]){
        ++a.isolated;
        const auto b=ahc::batch_usage(q,a.units[c]);
        a.pours+=int(b.fills);a.depletions+=int(b.depleted);
        a.leftover+=q*int(b.fills)-a.units[c];a.detaches+=int(b.fills)-1;
    }
    a.chunks=a.positive+a.wraps;
    a.opens=a.chunks;a.cuts=a.chunks-a.depletions;
    a.ops=int(req.size())+a.pours+a.opens+a.cuts+a.detaches;
    assert(a.leftover==q*(a.pours-int(req.size())));
    return a;
}
template<class Plate>
void emit(Plate& p,const Size& s,const pathdose48::Layout& layout,const vector<Request>& requests){
    const int n=p.N,q=p.q,K=p.K;
    assert(layout.n==n&&int(layout.paths.size())==2*K&&int(requests.size())==p.H&&s.ops<=p.T);
    p.horiz.assign(n,vector<int>(n-1,1));p.vert.assign(n-1,vector<int>(n,1));
    p.ops.clear();p.ops.reserve(s.ops);p.pours=p.used=0;
    for(int r=0;r+1<n;++r)p.vert[r][layout.spine]=0;
    const auto open=[&](int a,int b){
        const int r=a/n,c=a%n,x=b/n,y=b%n;
        assert(abs(r-x)+abs(c-y)==1);
        (r==x?p.horiz[r][min(c,y)]:p.vert[min(r,x)][c])=0;
    };
    const auto edge=[&](int a,int b){
        const int r=a/n,c=a%n,x=b/n,y=b%n;
        assert(abs(r-x)+abs(c-y)==1);
        p.edge(r,c,x,y);
    };
    const auto inlet=[&](int a){return a/n*n+layout.spine;};
    vector<bool> cells(n*n,false),active(2*K,false),pending(2*K,false);
    for(int b=0;b<2*K;++b)if(s.units[b/2]){
        ++p.used;
        const auto& lane=layout.paths[b];
        assert(int(lane.size())==q&&abs(lane[0]%n-layout.spine)==1);
        for(int j=0;j<q;++j){
            const int u=lane[j];
            assert(0<=u&&u<n*n&&u%n!=layout.spine&&!cells[u]);cells[u]=true;
            if(j)open(lane[j-1],u);
        }
    }
    vector<int> ready(2*K),side(K),remaining=s.units,exhausted;
    int wraps=0,detach=0,openings=0,cuts=0;
    for(const auto& r:requests){
        assert(exhausted.empty());
        if(r.pure>=0){
            p.pour(0,layout.spine,r.pure);p.ops.push_back({2,0,layout.spine,0,0});continue;
        }
        for(int c=0;c<K;++c)if(r.k[c]){
            int k=r.k[c],chunks=0;
            while(k){
                ++chunks;
                const int index=2*c+side[c];
                auto& z=ready[index];const auto& lane=layout.paths[index];
                assert(!pending[index]);
                if(!z){
                    assert(!active[index]);z=q;
                    p.pour(lane[0]/n,lane[0]%n,c);
                }
                const int first=q-z,take=min(z,k),last=first+take-1;
                assert(0<=first&&first<=last&&last<q&&active[index]==(first>0));
                if(last+1<q)edge(lane[last],lane[last+1]),++cuts;
                edge(first?lane[first-1]:inlet(lane[0]),lane[first]);++openings;
                active[index]=true;k-=take;z-=take;remaining[c]-=take;
                assert(remaining[c]>=0);
                if(!z){
                    side[c]^=1;
                    if(remaining[c]){exhausted.push_back(index);pending[index]=true;}
                }
            }
            assert(chunks==1||chunks==2);wraps+=chunks==2;
        }
        p.ops.push_back({2,0,layout.spine,0,0});
        for(int index:exhausted){
            // Before serving this lane is *not dry*: its former prefix shares the mix.
            // It is safe to detach only now.
            assert(ready[index]==0&&active[index]&&pending[index]);
            const int v=layout.paths[index][0];
            edge(v,inlet(v));++detach;active[index]=pending[index]=false;
        }
        exhausted.clear();
    }
    assert(all_of(remaining.begin(),remaining.end(),[](int x){return x==0;}));
    assert(p.pours==s.pours&&int(p.ops.size())==s.ops&&wraps==s.wraps&&detach==s.detaches&&openings==s.opens&&cuts==s.cuts);
}
} // namespace path_cross48

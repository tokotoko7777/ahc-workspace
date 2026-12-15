#define AHC045_UNIT
#include "candidate.cpp"
#include <random>

static double reference(const PriorRegroup& q,const std::vector<int>& use){
    using E=PriorRegroup::E;
    std::vector<E> f;
    for(size_t i=0;i<use.size();++i)for(size_t j=0;j<i;++j)f.push_back(q.edge(use[i],use[j]));
    std::sort(f.begin(),f.end());
    std::vector<int> comp(q.n);
    std::iota(comp.begin(),comp.end(),0);
    double s=0;int left=use.size()-1;
    for(auto e:f)if(comp[e.a]!=comp[e.b]){
        s+=e.w;--left;int a=comp[e.a],b=comp[e.b];
        for(auto& v:comp)if(v==b)v=a;
    }
    assert(!left);
    return s;
}

int main(){
    std::mt19937_64 r(45091713);
    int checks=0,ties=0;
    for(int i=0;i<2800;++i){
        Model m;m.n=3+r()%66;m.m=1;
        PriorRegroup q(m);
        for(int a=0;a<m.n;++a)for(int b=0;b<a;++b)q.w[a*m.n+b]=q.w[b*m.n+a]=r()%((i%2)?10:15663);
        std::vector<int> all(m.n-1);
        std::iota(all.begin(),all.end(),0);
        auto base=q.mst(all);
        assert(base.total==reference(q,all));
        for(int j=0;j<8;++j){
            int u=r()%(m.n-1),v=m.n-1;
            auto found=q.removeThenInsert(all,base,u,v);
            auto target=all;target[u]=v;
            assert(found.total==reference(q,target));
            assert(found.edges.size()+1==target.size());
            std::vector<char> member(m.n);
            for(int a:target)member[a]=1;
            PriorRegroup::DSU tree(m.n);
            for(auto e:found.edges)assert(member[e.a]&&member[e.b]&&tree.join(e.a,e.b));
            ++checks;ties+=(i%2);
        }
    }
    std::cout<<"vertex_exchanges="<<checks<<" tied_weights="<<ties<<" independent_complete_kruskal=PASS\n";
}

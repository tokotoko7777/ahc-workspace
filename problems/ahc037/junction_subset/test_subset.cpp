#define AHC037_TEST
#include "junction_subset.cpp"

redo::Tree heap_join(const vector<Point>& p,int wx,int wy){
    return agglomerative_pair_merge(p,[&](Point a,Point b){
        auto q=meet(a,b);
        return pair{1LL*wx*q.first+1LL*wy*q.second,q==a||q==b};
    },meet);
}
long long merge_order(vector<Point> p) {
    if(p.size()<=1)return 0;
    long long best=-1;
    for(int a=0;a<int(p.size());++a)for(int b=a+1;b<int(p.size());++b){
        vector<Point> lower;
        for(int j=0;j<int(p.size());++j)if(j!=a&&j!=b)lower.push_back(p[j]);
        const Point joint=meet(p[a],p[b]);
        lower.push_back(joint);
        best=max(best,weight(joint)+merge_order(std::move(lower)));
    }
    return best;
}
void verify(const vector<Point>& p,const redo::Tree& tree){
    set<Point> got{Root};
    auto made=redo::materialize(tree);
    assert(made.size()<=2*p.size()-1);
    for(auto [a,b]:made){
        assert(precedes(a,b)&&got.contains(a));
        got.insert(b);
    }
    for(auto x:p)assert(got.contains(x));
    assert(cost(made)==redo::tree_cost(tree));
}

int main(){
    auto forever=Clock::time_point::max();
    vector<Point> small{{7,4},{11,1},{2,9},{5,6}};
    auto tree=heap_join(small,1,1);
    mt19937 rng(37981);
    redo::Metrics one;
    assert(redo::tree_cost(tree)==27);
    assert(redo::patch(tree,6,rng,one,4)==1&&redo::tree_cost(tree)==26);
    verify(small,tree);
    int tested=0,three=0;
    for(int z=0;z<1600;++z){
        const int n=1+rng()%51;
        vector<Point> p(n);
        for(auto& v:p){
            if(z%7==0)v={int(rng()%2),int(rng()%2)};
            else if(z%7==1){int x=rng()%10;v={x,10-x};}
            else if(z%7==2)v={7,7};
            else v={int(rng()%89),int(rng()%91)};
        }
        const int wx=z%3?28+rng()%201:1;
        const int wy=z%3?28+rng()%201:1;
        const auto a=heap_join(p,wx,wy),b=redo::ordered_join(p,wx,wy,forever);
        assert(a.values==b.values&&a.children==b.children);
        verify(p,b);++tested;
        if(wx==1&&wy==1){
            for(int i=n;i<int(b.values.size());++i){
                auto c=b;redo::Metrics m;
                for(int r=0;r<4;++r)assert(redo::patch(c,i,rng,m,3)==0);
                three+=4;
            }
        }
    }
    int wins=0,patches=0;
    for(int i=0;i<380;++i){
        vector<Point> ends(2+rng()%5);
        for(auto& v:ends)v={int(rng()%39),int(rng()%42)};
        redo::Subset exact(ends);
        assert(exact.value[(1<<ends.size())-1]==merge_order(ends));
        auto base=redo::ordered_join(ends,1,1,forever);
        auto c=base;redo::Metrics m;
        const auto old=redo::tree_cost(c);
        redo::refine(c,rng(),m,forever,3);
        assert(old-redo::tree_cost(c)==m.savings&&m.savings>=0);
        verify(ends,c);
        wins+=m.accepted>0;patches+=m.accepted;
    }
    using NS=chrono::nanoseconds;
    long long old=0,now=0;
    for(int r=0;r<10;++r){
        vector<Point> p(1000);
        for(auto& x:p)x={int(rng()%1'000'000'000),int(rng()%1'000'000'000)};
        redo::Tree a,b;
        auto h=[&]{auto start=Clock::now();a=heap_join(p,1,1);
            old+=chrono::duration_cast<NS>(Clock::now()-start).count();};
        auto c=[&]{auto start=Clock::now();b=redo::ordered_join(p,1,1,forever);
            now+=chrono::duration_cast<NS>(Clock::now()-start).count();};
        if(r&1){c();h();}else{h();c();}
        assert(a.values==b.values&&a.children==b.children);
        verify(p,b);
    }
    cout<<"4 terminal fixture: 27 -> 26\n";
    cout<<"MATCH complete merge trees "<<tested+10<<", weighted/tied/small and 10 x N=1000\n";
    cout<<"Three-branch attempts on unweighted original greedy: "<<three<<", zero improvement\n";
    cout<<"Subset DP matches exhaustive pair merging 380/380. Refine wins "<<wins<<", accepted "<<patches<<'\n';
    cout<<"Fixed-work 10 x 999 merges. Heap "<<old*1e-9<<" s -> ordered "<<now*1e-9<<" s\n";
}

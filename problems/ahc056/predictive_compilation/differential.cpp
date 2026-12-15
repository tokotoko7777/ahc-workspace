#pragma GCC optimize("O3")
#define main ahc056_submission_main
#include "final_solver.cpp"
#undef main

// Partition enumeration with labels directly assigned in restricted growth
// strings, independent of the closure implementation's dynamic unions.
static void partitions(int n,vector<vector<int>>& result,vector<int>& a,int next,int max_id) {
    if(next==n){result.push_back(a);return;}
    for(int id=0;id<=max_id+1;++id){
        a[next]=id;partitions(n,result,a,next+1,max(max_id,id));
    }
}
static vector<vector<int>> partitions(int n) {
    vector<vector<int>> res;vector<int> a(n);
    partitions(n,res,a,1,0);return res;
}
static bool legal(const Program& p,const vector<int>& c,const vector<int>& q){
    map<pair<int,int>,tuple<int,int,int>> seen;
    for(auto r:p.rules){
        auto key=pair(c[r.c],q[r.q]);auto val=tuple(c[r.a],q[r.s],r.d);
        auto [i,b]=seen.emplace(key,val);if(!b&&i->second!=val)return false;
    }
    return true;
}
int main(){
    mt19937 rng(70134919);
    long long partitions_checked=0,feasible=0,queries=0,success=0,forced=0,pairs=0,visits=0;
    for(int z=0;z<1800;++z){
        int C=2+rng()%4,Q=2+rng()%4;
        Program p{C,Q,{},{}};
        for(int c=0;c<C;++c)for(int q=0;q<Q;++q)if(rng()%3!=0)
            p.rules.push_back({c,q,int(rng()%C),int(rng()%Q),int(rng()%4)});
        auto colors=partitions(C),states=partitions(Q);
        vector<pair<int,int>> possible;
        for(int c=0;c<int(colors.size());++c)for(int q=0;q<int(states.size());++q){
            ++partitions_checked;
            if(legal(p,colors[c],states[q]))possible.emplace_back(c,q),++feasible;
        }
        Quotient056 close(p);
        for(int sort=0;sort<2;++sort)for(int i=0;i<(sort?Q:C);++i)for(int j=0;j<i;++j){
            ++queries;
            bool exists=false;
            Parts056 u(C,Q);u.seed(sort,i,j);
            int64_t scans=0;int more=close.close(u,false,scans);
            visits+=scans;
            for(auto [c,q]:possible){
                auto& equal=sort?states[q]:colors[c];
                if(equal[i]!=equal[j])continue;
                exists=true;
                assert(more>=0);
                for(auto [ur,actual]:{pair(&u.color,&colors[c]),pair(&u.state,&states[q])})
                    for(int a=0;a<int(ur->size());++a)for(int b=0;b<a;++b){
                        ++pairs;
                        if(Parts056::find(*ur,a)==Parts056::find(*ur,b))assert((*actual)[a]==(*actual)[b]);
                    }
            }
            assert(exists==(more>=0));
            if(more>=0){
                ++success;forced+=more>0;
                vector<int> c(C),q(Q);
                for(int i=0;i<C;++i)c[i]=Parts056::find(u.color,i);
                for(int i=0;i<Q;++i)q[i]=Parts056::find(u.state,i);
                assert(legal(p,c,q));
                assert(u.score()==C+Q-1-more);
            }
        }
    }
    Program cascade{6,3,{},{{0,0,2,1,3},{1,0,3,2,3},{2,1,4,0,0},{3,2,5,0,0}}};
    Parts056 root(6,3);root.seed(0,0,1);
    int64_t visits0=0;
    assert(Quotient056(cascade).close(root,false,visits0)==3);
    assert(Parts056::find(root.color,4)==Parts056::find(root.color,5));
    cascade.rules.back().d=1;
    root=Parts056(6,3);root.seed(0,0,1);
    assert(Quotient056(cascade).close(root,false,visits0)==-1);
    cout<<"1800 partial tables; "<<partitions_checked<<" partition pairs; "<<feasible<<" feasible; "
        <<queries<<" seed tests; "<<success<<" feasible; "<<forced<<" cascades; "
        <<pairs<<" least-closure equality checks; "<<visits<<" scanned rules\n";
    assert(forced>100&&success>1000&&partitions_checked>100000);
}

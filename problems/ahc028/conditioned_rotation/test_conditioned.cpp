#define AHC028_ROTATION_UNIT
#include "rotation.cpp"
using namespace rotation;

template<class Func>
long long ns(Func f){
    const auto t=Clock::now();f();
    return chrono::duration_cast<chrono::nanoseconds>(Clock::now()-t).count();
}

int main(int argc,char** argv){
    assert(argc>1);
    long long slow=0,fast=0,enum_time=0,subset_time=0;
    int scores=0,cache=0,ordered=0,patched=0,novel=0,perms=0,bounds=0;
    for(int arg=1;arg<argc;++arg){
        ifstream data(argv[arg]);assert(data);
        auto* old=cin.rdbuf(data.rdbuf());
        cin.clear();
        Problem p;p.read();
        cin.rdbuf(old);cin.clear();
        Precompute k(p);
        const bool ready=k.build(Clock::time_point::max());assert(ready);
        auto o=p.greedy();
        State s(p,k,o);
        assert(s.cost==p.type(s.o).first);
        mt19937 rng(89281+arg);
        struct Cut{int a,b,c;};
        auto pick=[&]{
            const int l=rng()%(p.m-3);
            const int md=min(p.m-l-2,(rng()&3)?10:36);
            const int a=2+rng()%(md-1);
            const int me=min(p.m-l-a,(rng()&3)?10:36);
            const int b=2+rng()%(me-1);
            return Cut{l,l+a,l+a+b};
        };
        vector<Cut> trial;
        for(int i=0;i<24000;++i)trial.push_back(pick());
        trial[0]={0,2,4};trial[1]={p.m-4,p.m-2,p.m};trial[2]={0,100,p.m};
        bounds+=3;
        vector<int> got(trial.size()),want(trial.size());
        auto dense=[&]{
            array<int,M> replacement;
            for(int i=0;i<int(trial.size());++i){
                const auto [a,b,c]=trial[i];
                auto last=copy(s.o.begin()+b,s.o.begin()+c,replacement.begin());
                copy(s.o.begin()+a,s.o.begin()+b,last);
                want[i]=s.generic(a,c,replacement.data());
            }
        };
        auto tree=[&]{
            for(int i=0;i<int(trial.size());++i){
                const auto [a,b,c]=trial[i];
                got[i]=s.rotated(a,b,c);
            }
        };
        if(arg%2==0){slow+=ns(dense);fast+=ns(tree);}
        else{fast+=ns(tree);slow+=ns(dense);}
        assert(got==want);cache+=trial.size();
        for(int j=0;j<64;++j){
            const auto [a,b,c]=trial[j];
            auto z=s.o;
            rotate(z.begin()+a,z.begin()+b,z.begin()+c);
            assert(got[j]==p.type(z).first);
            ++scores;
        }
        for(int bit=0;bit<20;++bit){
            auto [a,b,c]=pick();
            const int v=s.rotated(a,b,c);
            rotate(s.o.begin()+a,s.o.begin()+b,s.o.begin()+c);
            s.rebuild();
            assert(s.cost==v&&s.cost==p.type(s.o).first);
            ++patched;
        }
        Window w;
        for(int t=0;t<16;++t){
            const int l=t==0?0:t==1?p.m-W:rng()%(p.m-W+1),r=l+W;
            int exact=-1;
            subset_time+=ns([&]{exact=w.solve(s,l,Clock::time_point::max());});
            array<int,W> a;
            copy(s.o.begin()+l,s.o.begin()+r,a.begin());sort(a.begin(),a.end());
            int brute=INF;
            enum_time+=ns([&]{
                do {brute=min(brute,s.generic(l,r,a.data()));++perms;}
                while(next_permutation(a.begin(),a.end()));
            });
            assert(exact<=s.cost&&exact==brute&&exact==s.generic(l,r,w.result.data()));
            auto full=s.o;
            copy(w.result.begin(),w.result.end(),full.begin()+l);
            assert(exact==p.type(full).first);
            ++ordered;novel+=exact<s.cost;
        }
        cout<<"CASE "<<arg<<" with "<<k.get(p.m,s.o.front()).out<<" initial keys\n";
    }
    cout<<"ROTATION "<<cache<<" range_vs_exact "<<scores<<" full_DP "<<patched
        <<" mutated_rebuilds "<<bounds<<" edge_cuts "<<slow<<" dense_ns "<<fast<<" cache_ns\n";
    cout<<"WINDOW "<<ordered<<" exact "<<perms<<" permutations "<<novel
        <<" better "<<enum_time<<" enum_ns "<<subset_time<<" subset_ns\n";
}

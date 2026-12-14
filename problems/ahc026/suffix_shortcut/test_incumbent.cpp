#define main ahc026_original_entry
#include "incumbent.cpp"
#undef main
#define AHC026_UNIT
#include "shortcut.cpp"

int main(int argc,char** argv){
    using namespace boxes;
    assert(argc>1);
    long long old_us=0,new_us=0,checks=0;
    for(int i=1;i<argc;++i){
        ifstream f(argv[i]);
        BoxRolloutProblem old;
        f>>old.n>>old.m;
        assert(old.n==N&&old.m==M);
        BoxRolloutProblem::State a;
        a.stacks.assign(M,vector<int>(N/M));a.location.assign(N+1,-1);
        for(int z=0;z<M;++z)for(int& v:a.stacks[z])f>>v,a.location[v]=z;
        Initial piles=a.stacks;
        DeterministicRolloutRunner<BoxRolloutProblem> oracle(old,false);
        oracle.reserve(N+1);
        vector<vector<int>> expected;
        vector<int> choices;
        auto t=Clock::now();
        while(a.next_target<=N){
            int act=oracle.choose_action(a);
            expected.push_back(oracle.last_scores());
            choices.push_back(act);
            old.apply_action(a,act);
        }
        old_us+=chrono::duration_cast<chrono::microseconds>(Clock::now()-t).count();
        auto b=from_initial(piles);
        Plan result;
        t=Clock::now();
        while(b.next<=N){
            const int target=b.next,n=N-target+1;
            int arg=-1,best=INT_MAX;
            for(int w=0;w<n;++w){
                int val=fixed_cost(b,w);
                assert(val==expected[target-1][w]);
                ++checks;
                if(val<best)best=val,arg=w;
            }
            assert(arg==choices[target-1]);
            result.energy+=step<true>(b,arg,&result.ops);
        }
        new_us+=chrono::duration_cast<chrono::microseconds>(Clock::now()-t).count();
        result.complete=true;
        assert(result.ops==a.answer.operations&&result.energy==a.answer.energy&&guard(piles,result));
    }
    cout<<checks<<" fixed-range evaluations and full emitted moves identical on "<<argc-1<<" inputs\n";
    cout<<"Original "<<old_us<<" us, array "<<new_us<<" us\n";
}

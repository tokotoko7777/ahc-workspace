#define AHC031_TEST
#include "candidate.cpp"
// Fixed-work ablation of dense vs critical y labels over real generated plates.
// Run with one or more official-format input paths. Compare optimum costs, not
// exact coordinates, because a dense solver may choose a different tied path.
int main(int argc,char** argv){
    using Clock=chrono::steady_clock;
    long long ns[2]{},visited[2]{},gain=0;int tracks=0;
    for(int i=1;i<argc;++i){
        ifstream f(argv[i]);Solver s;
        if(!(f>>s.w>>s.d>>s.n))return 1;
        s.area.assign(s.d,vector<int>(s.n));
        for(auto& row:s.area)for(int& a:row)f>>a;
        auto b=regimes::old_result(s);regimes::Counters c;
        regimes::run(s,b,2,Clock::now()+chrono::milliseconds(42),c);
        auto list=temporal31::all(b.p);
        for(int j=0;j<int(list.size());++j){
            const auto [g,k,z]=list[j];
            temporal31::Track t(s,b.p,g,k,k,0,s.d);
            auto base=b.p,compressed=b.p;Score v[2]{};
            for(int n=0;n<2;++n){
                int mode=(j+i+n)&1;auto prev=temporal31::st.states;
                auto start=Clock::now();
                temporal31::single(t,mode?compressed:base,mode);
                ns[mode]+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-start).count();
                visited[mode]+=temporal31::st.states-prev;
                v[mode]=regimes::score(s,mode?compressed:base).value();
            }
            assert(v[0]==v[1]);gain+=b.c.value()-v[0];++tracks;
        }
    }
    cout<<"track_count "<<tracks<<" dense_states "<<visited[0]<<" critical_states "<<visited[1]
        <<" dense_ns "<<ns[0]<<" critical_ns "<<ns[1]<<" sum_of_independent_track_gains "<<gain<<'\n';
}

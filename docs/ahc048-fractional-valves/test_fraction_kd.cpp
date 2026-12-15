#define AHC048_DOSE_TEST
#include "fraction_bus_study.cpp"
int main(int argc,char** argv){
    int done=0,outputs=0;long long elapsed[2]{};
    for(int f=1;f<argc;++f){
        ifstream in(argv[f]);Plate p;
        in>>p.N>>p.K>>p.H>>p.T>>p.D;assert(in);
        p.tube.resize(p.K);p.target.resize(p.H);
        for(auto& c:p.tube)for(double& x:c)in>>x;
        for(auto& c:p.target)for(double& x:c)in>>x;
        for(int k:{3,4,6,8}) {
            Plate q[2]{p,p};long long s[2]{};
            for(int i=0;i<2;++i){
                int j=(f+k+i)&1;const auto x=Clock::now();s[j]=q[j].solve(k,x+chrono::seconds(60),j!=0);
                elapsed[j]+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-x).count();
            }
            assert(s[0]==s[1]);++done;
            if(s[0]!=LLONG_MAX){
                assert(q[0].recipes==q[1].recipes&&q[0].ops==q[1].ops&&q[0].pours==q[1].pours);
                ++outputs;
            }
        }
    }
    cout<<"Exact same feasible nearest recipes and operations "<<outputs<<"/"<<done
        <<" subproblems (remainder shape-or-turn infeasible), dense ns "<<elapsed[0]
        <<", k-d tree ns "<<elapsed[1]<<", recipe preparation included\n";
}

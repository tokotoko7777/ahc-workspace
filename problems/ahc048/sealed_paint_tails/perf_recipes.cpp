#pragma GCC optimize("O3")
#include "split_reserve.hpp"
#include <fstream>
#include <iomanip>
#include <iostream>
using namespace std;
using namespace split_reserve;
struct Query{Color seek;int q;};

int main(int argc,char** argv) {
    assert(argc>1);
    double KD=0,brute=0,setup=0,max_error=0;
    uint64_t queries=0,scans=0;
    for(int file=1;file<argc;++file) {
        int n,k,h,t,d;
        ifstream in(argv[file]);
        in>>n>>k>>h>>t>>d;
        assert(in&&h>=960);
        vector<Color> tube(k),target(h);
        for(auto& v:tube)for(auto& x:v)in>>x;
        for(auto& v:target)for(auto& x:v)in>>x;
        auto start=Clock::now();
        const Recipes kd(tube);
        setup+=chrono::duration<double>(Clock::now()-start).count();
        array<vector<Color>,5> simple;
        auto build=[&](auto&& walk,int depth,int lo,Color sum)->void {
            if(depth)simple[depth].push_back(sum);
            if(depth>=4)return;
            for(int i=lo;i<k;++i) {
                Color u=sum;
                for(int j=0;j<3;++j)u[j]+=tube[i][j];
                walk(walk,depth+1,i,u);
            }
        };
        build(build,0,0,Color{});
        vector<Query> query;
        for(int i=0;i<960;++i) {
            const int q=1+(i%4),base=(i*927+613)%h;
            const double mass=(i%9)*.375;
            Color goal{};
            for(int a=0;a<3;++a)goal[a]=target[i][a]*(mass+q)-target[base][a]*mass;
            query.push_back({goal,q});scans+=simple[q].size();
        }
        queries+=query.size();
        vector<double> got(query.size()),expect(query.size());
        for(int epoch=0;epoch<9;++epoch) {
            for(int side=0;side<2;++side) {
                start=Clock::now();
                if((epoch^side)&1) {
                    for(int i=0;i<int(query.size());++i) {
                        const auto& q=query[i];
                        got[i]=norm_squared(kd.get(q.q,q.seek).sum,q.seek);
                    }
                    KD+=chrono::duration<double>(Clock::now()-start).count();
                } else {
                    for(int i=0;i<int(query.size());++i) {
                        const auto& q=query[i];
                        double x=1e100;
                        for(const auto& c:simple[q.q])x=min(x,norm_squared(c,q.seek));
                        expect[i]=x;
                    }
                    brute+=chrono::duration<double>(Clock::now()-start).count();
                }
            }
        }
        for(int i=0;i<int(got.size());++i) {
            assert(abs(got[i]-expect[i])<1e-12);
            max_error=max(max_error,abs(got[i]-expect[i]));
        }
    }
    cout<<setprecision(10)<<"fixed inputs="<<argc-1<<" queries="<<queries
        <<" exhaustive_per_round="<<scans<<" repeats=9 brute_s="<<brute<<" KD_s="<<KD
        <<" KD_setup_once_s="<<setup<<" max_error="<<max_error<<'\n';
}


#define AHC023_GATE_TEST_ONLY
#define A23_ARM 2
#define A23_FX_CHANGE 1
#include "engine.cpp"
using namespace std;
int main(){
    using gate_lns::PhaseAccess;
    using gate_lns::Slot;
    using gate_lns::Rng;
    Rng rng;
    int cases=0,singles=0,roll=0,commits=0,path=0;
    for(int iter=0;iter<72;++iter){
        int H=3+rng.index(4),W=3+rng.index(4),n=H*W,T=15+rng.index(15),root=0;
        vector<vector<int>> g(n);
        auto add=[&](int a,int b){g[a].push_back(b);g[b].push_back(a);};
        for(int p=0;p<n;++p){
            if(p/W+1<H)add(p,p+W);
            if(p%W+1<W&&(p/W==0||rng.index(8)<5))add(p,p+1);
        }
        vector<Crop> job;
        for(int p=0;p<3*n;++p){int s=1+rng.index(T-1),e=s+1+rng.index(T-s);job.push_back({s,e});}
        vector<Task> out;
        PhaseAccess a(T,root,job,g,out);
        vector<int> order(n-1);iota(order.begin(),order.end(),1);
        for(int j=int(order.size())-1;j>0;--j)swap(order[j],order[rng.index(j+1)]);
        for(int v:order){auto [z,lane]=a.proposal(v);if(z)a.apply(v,lane,out);}
        assert(gate_lns::exact_valid(root,T,job,g,out));
        a.suggestPath(gate_lns::Clock::time_point::min(),0,1,0);
        for(int j=0;j<100;++j){
            const int i=rng.index(job.size()),v=rng.index(n);
            auto before=a.tasks();bool used=false;
            for(auto t:before)used|=t.crop==i;
            if(used)continue;
            int want=0;
            for(int p=job[i].start;p>0;--p) {
                auto alt=before;alt.push_back({i,v,p});
                const bool full=gate_lns::exact_valid(root,T,job,g,alt);
                assert(full==a.singleAllowed(v,i,p));
                if(full&&!want)want=p;
                ++singles;
            }
            assert(a.bestDate(v,i)==want);
        }
        const auto eq=[&](const vector<Task>& a,const vector<Task>& b){
          if(a.size()!=b.size())return false;
          for(size_t i=0;i<a.size();++i)
            if(tie(a[i].crop,a[i].cell,a[i].start)!=tie(b[i].crop,b[i].cell,b[i].start))return false;
          return true;
        };
        auto weight=[&](auto a){int s=0;for(auto q:a)s+=job[q.crop].end-job[q.crop].start+1;return s;};
        for(int j=0;j<16;++j){
            auto old=a.tasks();
            auto b=a.blockers(false);if(b.empty())continue;
            auto x=b[rng.index(b.size())];
            auto z=a.releaseOne(x,rng,j%2?2:0,3,10,true);
            assert(eq(old,a.tasks()));++roll;
            z=a.releaseOne(x,rng,j%2?2:0,3,10);
            auto after=a.tasks();assert(gate_lns::exact_valid(root,T,job,g,after));
            assert(weight(after)-weight(old)==max(0,z.actual));
            commits+=z.actual>0;
            old=after;int id=rng.index(job.size());
            a.targetOne(id,3,17,rng,true);
            assert(eq(old,a.tasks()));
            int delta=a.targetOne(id,3,17,rng);
            after=a.tasks();
            assert(weight(after)-weight(old)==delta);
            assert(gate_lns::exact_valid(root,T,job,g,after));
            path+=delta>0;
        }
        ++cases;
    }
    cout<<"verified "<<cases<<" calendars "<<singles<<" independent concrete planting checks "
        <<roll<<" rollback chains "<<commits<<" gate commits "<<path<<" target-first commits\n";
}

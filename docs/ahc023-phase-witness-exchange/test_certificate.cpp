
#define AHC023_GATE_TEST_ONLY
#define A23_ARM 3
#define A23_ANNEAL 0
#include "certificate.cpp"
using namespace std;
int main(){
    using gate_lns::Rng;using gate_lns::PhaseAccess;
    Rng r;int moves=0,revised=0,bfs=0,positive=0;
    {
      vector<vector<int>> g{{1,2},{0,3},{0,3},{1,2}};
      const vector<Crop> crops{{3,4},{2,5},{1,6}};
      vector<Task> initial{{0,1,3},{1,3,2}};
      PhaseAccess a(12,0,crops,g,initial);
      a.buildWitness(r,0,0);
      assert(!a.witSafe(1,1)&&!a.witSafe(1,5)); // chosen route uses cell 1
      assert(a.certificateMove(1,r,1)==4);
      assert(a.certificateUp>=2&&gate_lns::exact_valid(0,12,crops,g,a.tasks()));
      ++positive;revised+=a.certificateUp;++moves;bfs+=a.certificateBfs;
    }
    for(int k=0;k<138;++k){
        int H=3+r.index(6),W=3+r.index(5),n=H*W,t=18+r.index(12);
        vector<vector<int>> g(n);
        auto join=[&](int a,int b){g[a].push_back(b);g[b].push_back(a);};
        for(int v=0;v<n;++v){
            if(v/W+1<H)join(v,v+W);
            if(v%W+1<W&&(v/W==0||r.index(7)<5))join(v,v+1);
        }
        vector<Crop> jobs;
        for(int i=0;i<n*4;++i){int s=1+r.index(t-1),d=s+1+r.index(t-s);jobs.push_back({s,d});}
        vector<Task> start;
        PhaseAccess a(t,0,jobs,g,start);
        for(int v=n-1;v>0;--v){if(r.index(5)<2)continue;auto [s,w]=a.proposal(v);if(w.size()>1&&r.index(3))w.pop_back();if(s)a.apply(v,w,start);}
        assert(gate_lns::exact_valid(0,t,jobs,g,start));
        a.buildWitness(r,1,k);
        auto score=[&](auto z){int s=0;for(auto q:z)s+=jobs[q.crop].end-jobs[q.crop].start+1;return s;};
        for(int j=0;j<140;++j){
            int v=1+r.index(n-1),old=score(a.tasks());
            int gain=a.certificateMove(v,r,j%2+1);moves++;positive+=gain>0;
            const auto next=a.tasks();
            assert(score(next)==old+gain&&gain>=0);
            assert(gate_lns::exact_valid(0,t,jobs,g,next));
            if(j%32==31)a.buildWitness(r,1,k+j);
        }
        revised+=a.certificateUp;bfs+=a.certificateBfs;
    }
    cout<<moves<<" window attempts; "<<positive<<" score-positive; "<<bfs<<" exact BFS checks; "<<revised<<" witness-day rebuilds; all valid\n";
}

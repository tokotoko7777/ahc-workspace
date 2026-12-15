#ifndef AHC030_WEIGHTED_CUT
#define AHC030_WEIGHTED_CUT 0
#endif
#ifndef AHC030_WEIGHTED_CUT_K
#define AHC030_WEIGHTED_CUT_K 15
#endif
namespace weightedcut30 {
struct Block {array<uint8_t,Limit> counts{};Mask support;double weight=0.;int group=-1;};
struct Move {int cell=-1,group=-1;double cost=1e100;};
struct Tree{
    vector<Mask> supports;
    vector<Block> b;
    vector<unsigned> groups;
    vector<pair<int,vector<unsigned>>> q;
    vector<double> mass,memo;
    vector<int> pick;
    bool guess=true,timeout=false;
    int nodes=0;
    Clock::time_point stop;
    Tree(vector<Block> w,int L,bool g,Clock::time_point e):b(move(w)),guess(g),stop(e){
        const int K=b.size();mass.assign(1u<<K,0.);memo.assign(1u<<K,-1.);pick.resize(1u<<K);memo[0]=0.;
        for(int i=0;i<K;++i){
            auto a=find(supports.begin(),supports.end(),b[i].support);
            if(a==supports.end()){b[i].group=supports.size();supports.push_back(b[i].support);groups.push_back(0);}
            else b[i].group=a-supports.begin();
            groups[b[i].group]|=1u<<i;
        }
        for(unsigned s=1;s<mass.size();++s)mass[s]=mass[s&(s-1)]+b[countr_zero(s)].weight;
        set<vector<unsigned>> used;
        for(int c=0;c<L;++c){
            array<unsigned,21> a{};
            for(int i=0;i<K;++i)a[b[i].counts[c]]|=1u<<i;
            vector<unsigned> w;for(auto x:a)if(x)w.push_back(x);
            if(w.size()<2)continue;
            sort(w.begin(),w.end());
            if(used.insert(w).second)q.emplace_back(c,move(w));
        }
    }
    double solve(unsigned m){
        if(memo[m]>=0.)return memo[m];
        if((++nodes&127)==0&&Clock::now()>=stop){timeout=true;return 1e99;}
        for(int i=0;i<int(groups.size());++i)if((m&groups[i])==m){
            pick[m]=-i-1;return memo[m]=0.;
        }
        double best=1e99;int key=0;
        if(guess){
            vector<double> order;
            for(unsigned a:groups)if(m&a)order.push_back(mass[m&a]);
            sort(order.begin(),order.end(),greater<double>());
            best=0.;for(int i=0;i<int(order.size());++i)best+=i*order[i];
            for(int i=0;i<int(groups.size());++i)if(mass[m&groups[i]]==order[0]){key=-i-1;break;}
        }
        for(int i=0;i<int(q.size());++i){
            double v=mass[m];bool ok=v<best;
            if(!ok)continue;
            for(unsigned a:q[i].second)if(a&m){
                if((a&m)==m){ok=false;break;}
                v+=solve(a&m);if(v>=best){ok=false;break;}
            }
            if(timeout)return 1e99;
            if(ok){best=v;key=i+1;}
        }
        if(guess)for(int i=0;i<int(groups.size());++i)if(m&groups[i]){
            unsigned left=m&~groups[i];double v=mass[left];
            if(v>=best)continue;
            v+=solve(left);if(v<best){best=v;key=-i-1;}
            if(timeout)return 1e99;
        }
        assert(key!=0);pick[m]=key;return memo[m]=best;
    }
    Move plan(){
        unsigned m=mass.size()-1;double cost=solve(m);
        if(timeout)return {};
        const int r=pick[m];
        if(r<0)return {-1,-r-1,cost};
        return {q[r-1].first,-1,cost};
    }
};
struct Answer{double cost=1e100;int cell=-1,group=-1,work=0;};
template<class B> Answer select(const B& b,const Solver&s,bool can_guess,Clock::time_point t){
    vector<Block> w;vector<int> b_index;
    unordered_map<string,int> ids;
    for(int i:b.live){
        const auto& x=b.w[i].w;
        string sig((char*)x.counts.data(),s.L);
        auto [it,yes]=ids.try_emplace(move(sig),w.size());
        if(yes){
            w.push_back({x.counts,x.support,b.prob[i],-1});
            b_index.push_back(i);
        }else w[it->second].weight+=b.prob[i];
        if(w.size()>AHC030_WEIGHTED_CUT_K)return {};
    }
    if(w.empty())return {};
    auto end=min(t,Clock::now()+chrono::milliseconds(6));
    Tree plan(move(w),s.L,can_guess,end);
    auto a=plan.plan();
    int g=-1;
    if(a.group>=0){
        const Mask& support=plan.supports[a.group];
        auto q=find(b.masks.begin(),b.masks.end(),support);
        assert(q!=b.masks.end());
        g=q-b.masks.begin();
    }
    return {a.cost,a.cell,g,plan.nodes};
}
}

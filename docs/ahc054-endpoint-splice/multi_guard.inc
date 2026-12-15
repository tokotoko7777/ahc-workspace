#ifndef AHC054_MULTI_GUARD
#define AHC054_MULTI_GUARD 2
#endif
#ifndef AHC054_GUARD_MS
#define AHC054_GUARD_MS 170
#endif
namespace multiguard54{
struct Trial{
    vector<char> q;int samples=0,shocks=0;double x=0,y=0,ss=0,score=0;
    int kind;
};
struct Stats {int entrants=0,shocks=0,base=0,test=0,finish=0;};
Stats count;
vector<char> elect(const Problem& p,const vector<char>& fallback,const vector<char>& best,
                const vector<vector<char>>& bank,Clock::time_point end){
    vector<Trial> cand;
    const int K=AHC054_MULTI_GUARD==3?5:4;
    auto add=[&](const vector<char>& b,int kind){
        if(b==fallback)return;
        for(auto& a:cand)if(a.q==b)return;
        cand.push_back({b,0,0,0,0,0,0,kind});
    };
    add(best,1);
    // Use both the untouched shortlist winner and structurally different
    // backup layouts rather than four near-identical cuts of the same tree.
    if(!bank.empty())add(bank.front(),2);
    for(int j=1;j<int(bank.size())&&int(cand.size())<K;++j){
        bool different=true;
        for(auto& a:cand){
            int count=0;for(int k=0;k<int(a.q.size());++k)count+=a.q[k]!=bank[j][k];
            if(count<int(a.q.size()/28)){different=false;break;}
        }
        if(different)add(bank[j],3);
    }
    for(int j=1;j<int(bank.size())&&int(cand.size())<K;++j)add(bank[j],3);
    count.entrants=cand.size();
    if(cand.empty())return fallback;
    constexpr int M=32;
    const int n=p.n*p.n;
    vector<vector<int>> tape(M,vector<int>(n));
    vector<int> ref(M,-1);
    mt19937 rng(527142591);
    for(auto& g:tape){iota(g.begin(),g.end(),0);g.erase(g.begin()+p.start);shuffle(g.begin(),g.end(),rng);}
    Fictional sim(p);
    vector<int> alive(cand.size());iota(alive.begin(),alive.end(),0);
    int acceptable=-1,best_round=0;
    for(int stage:{8,16,24,32}){
        if(Clock::now()+chrono::milliseconds(5)>=end)break;
        vector<int> next;
        for(int j:alive){
            auto &c=cand[j];
            bool finish=true;
            for(int i=c.samples;i<stage;++i){
                if(Clock::now()+chrono::milliseconds(2)>=end){finish=false;break;}
                if(ref[i]<0)ref[i]=sim.evaluate(fallback,tape[i],end);
                int s=sim.evaluate(c.q,tape[i],end);
                if(ref[i]<=0||s<=0){finish=false;break;}
                const int r=ref[i],d=s-r;
                c.samples++;c.x+=r;c.y+=s;c.ss+=double(d)*d;++count.test;
                if(r-s>max(280.,.47*r)){++c.shocks;++count.shocks;}
                if(c.shocks>3||(c.samples>=10&&c.samples<=16&&c.shocks>=3&&AHC054_MULTI_GUARD!=2)){finish=false;break;}
            }
            if(!finish)continue;
            const int z=c.samples;
            const double m=(c.y-c.x)/z,sd=z>1?sqrt(max(0.0,(c.ss-z*m*m)/(z-1))):0;
            c.score=m-0.20*sd/sqrt(z)-0.015*c.x/z;
            const double required=max((AHC054_MULTI_GUARD==2?.025:.035)*c.x/z,sd/sqrt(z)*.22);
            if(z>=16&&m>=required&&c.shocks<=max(1,z/10)){
                if(best_round<z||acceptable<0||c.score>cand[acceptable].score)acceptable=j,best_round=z;
            }
            if(m>=-0.08*c.x/z || (stage==8&&int(next.size())<2))next.push_back(j);
        }
        if(next.empty())break;
        stable_sort(next.begin(),next.end(),[&](int a,int b){return cand[a].score>cand[b].score;});
        if(stage>=16&&next.size()>2)next.resize(2);
        else if(stage==8&&next.size()>3)next.resize(3);
        alive.swap(next);
    }
    acceptable=-1;double top=-1e30;
    for(int i=0;i<int(cand.size());++i){
        const auto &c=cand[i];const int z=c.samples;
        if(z<16||c.shocks>max(1,z/10))continue;
        const double m=(c.y-c.x)/z,sd=sqrt(max(0.0,(c.ss-z*m*m)/(z-1)));
        const double required=max((AHC054_MULTI_GUARD==2?.025:.035)*c.x/z,sd/sqrt(z)*.22);
        const double score=m-0.20*sd/sqrt(z)-0.015*c.x/z;
        if(m>=required&&score>top){top=score;acceptable=i;best_round=z;}
    }
    if(acceptable<0){guard54::st.fallback=1;++count.base;return fallback;}
    ++count.finish;
    guard54::st.checks=best_round;guard54::st.losses=cand[acceptable].shocks;
    splice54::st.chosen=13+cand[acceptable].kind;
    return cand[acceptable].q;
}
}

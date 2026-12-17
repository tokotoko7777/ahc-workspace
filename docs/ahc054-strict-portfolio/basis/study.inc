namespace basis54 {
struct Move {
    int add=-1,cut=-1,dist=0,span=0,activate=0;
    int potential=0,rank=0;
    int heuristic=0,rev=0;
    int agency=0;
    array<int,20> score{};
};
struct Explorer {
    Problem& p;
    vector<char> base;
    vector<int> par,ds,dg,sizes,tin,tout,degree;
    vector<vector<int>> child;
    vector<FastFictional::MotionTrace> traces;
    vector<int> score;
    vector<vector<int>> tapes;
    vector<char> open;
    int P;
    mt19937 rn{3516291171};
    FastFictional sim;
    long long shared=0,evals=0,crosschecks=0;
    Explorer(Problem& p,vector<char> x)
     :p(p),base(move(x)),par(base.size(),-1),ds(base.size(),-1),dg(base.size(),-1),sizes(base.size()),tin(base.size(),-1),
      tout(base.size(),-1),degree(base.size()),child(base.size()),traces(20),score(20,-1),tapes(20,vector<int>(base.size())),
      open(base.size()),P(0),sim(p) {
        int at=0;
        auto dfs=[&](auto self,int v,int parent,int d)->void{
            par[v]=parent;ds[v]=d;tin[v]=at++;
            for(int u:p.adj[v])if(base[u]){
                ++degree[v];
                if(u!=parent){child[v].push_back(u);self(self,u,v,d+1);}
            }
            tout[v]=at;
        };
        dfs(dfs,p.start,-1,0);
        P=ds[p.goal];assert(P>0&&fold54::tree(p,base,P));
        auto dfsgoal=[&](auto self,int v,int prev,int d)->void{
            dg[v]=d;
            for(int u:p.adj[v])if(base[u]&&u!=prev)self(self,u,v,d+1);
        };
        dfsgoal(dfsgoal,p.goal,-1,0);
        for(auto& t:tapes){
            iota(t.begin(),t.end(),0);t.erase(t.begin()+p.start);shuffle(t.begin(),t.end(),rn);
        }
    }
    bool ancestor(int v,int u)const{return tin[v]<=tin[u]&&tin[u]<tout[v];}
    int convert(int v)const {return v<0?-1:(v/sim.w-1)*p.n+(v%sim.w-1);}
    void prepare(const Clock::time_point end) {
        for(int i=0;i<20;++i){
            score[i]=sim.evaluate(base,tapes[i],end,nullptr,-1,-1,nullptr,-1,true,&traces[i]);
            assert(score[i]>0);
        }
    }
    int first(const Move& m,int i) const{
        const auto& tr=traces[i];
        return min(tr.seen_at[sim.pad[m.add]],tr.seen_at[sim.pad[m.cut]]);
    }
    int suffix(const Move& m,int i,Clock::time_point end) {
        int f=first(m,i);++evals;
        if(f==INT_MAX){shared+=score[i];return score[i];}
        const auto& tr=traces[i];
        vector<char> known(base.size());
        for(int u=0;u<int(base.size());++u)if(tr.seen_at[sim.pad[u]]<f) known[u]=1+!open[u];
        const int after=sim.evaluate(open,tapes[i],end,&known,convert(tr.position[f]),convert(tr.target[f]),
                                     nullptr,-1,true,nullptr,tr.cursor[f]);
        shared+=f;
        if(after<0)return after;
        return f+after;
    }
    int evaluate(Move& m,int count,Clock::time_point until,bool exact){
        open=base;open[m.add]=1;open[m.cut]=0;
        assert(fold54::tree(p,open,m.dist));
        int total=0;
        for(int i=0;i<count;++i){
            if(m.score[i]==0){
                int x=suffix(m,i,until);if(x<0)return INT_MIN;
                if(exact&&i%3==0){
                    ++crosschecks;
                    assert(x==sim.evaluate(open,tapes[i],until));
                }
                m.score[i]=x;
            }
            total+=m.score[i]-score[i];
        }
        return total;
    }
    void metadata(Move& m)const {
        for(int i=0;i<5;++i){
            int t=first(m,i);
            if(t<score[i]){
                ++m.activate;
                m.potential+=100*t/max(1,score[i]);
            }else m.potential+=100;
        }
        m.heuristic=3*m.span+4*(m.dist-P)+m.potential*(2+(m.span&1));
    }
    vector<Move> exchange()const{
        vector<Move> pool;
        for(int r=0;r<int(base.size());++r)if(p.empty[r]&&!base[r]){
            array<int,4> b{};
            int N=0;
            for(int u:p.adj[r])if(base[u])b[N++]=u;
            if(N!=2)continue;
            auto [u,v,_,__]=b;
            int a=u,c=v;
            vector<int> path;
            while(a!=c){
                if(ds[a]>ds[c]){path.push_back(a);a=par[a];}
                else {path.push_back(c);c=par[c];}
            }
            path.push_back(a);
            const int len=path.size();
            if(len<12)continue;
            for(int f:path)if(f!=p.start&&f!=p.goal&&f!=u&&f!=v&&degree[f]==2){
                int D=P;
                if(ds[f]+dg[f]==P){
                    int in=ancestor(f,u)?u:v,other=in^u^v;
                    assert(ancestor(f,in)&&!ancestor(f,other));
                    D=ds[other]+2+dg[in];
                }
                if(D*100<P*90)continue;
                Move move{r,f,D,len};
                metadata(move);
                if(move.activate)pool.push_back(move);
            }
        }
        return pool;
    }
    vector<Move> leaves()const{
        vector<int> tips;
        for(int u=0;u<int(base.size());++u)if(base[u]&&degree[u]==1&&u!=p.start&&u!=p.goal)tips.push_back(u);
        vector<Move> pool;
        for(int r=0;r<int(base.size());++r)if(p.empty[r]&&!base[r]){
            int a=-1,N=0;
            for(int u:p.adj[r])if(base[u])a=u,++N;
            if(N!=1||a==p.goal)continue;
            for(int cut:tips)if(cut!=a){
                Move move{r,cut,P,abs(ds[a]-ds[cut])};
                metadata(move);
                if(move.activate)pool.push_back(move);
            }
        }
        return pool;
    }
    vector<Move> presample(vector<Move> a,int cap){
        // Shape diversity matters: a set with 50 variants of the same
        // missing bridge is not equivalent to 50 physical opportunities.
        stable_sort(a.begin(),a.end(),[](auto& x,auto& y){return x.heuristic>y.heuristic;});
        vector<Move> out;
        vector<int> quota(base.size()),other(base.size());
        for(auto& v:a)if(quota[v.add]<2&&other[v.cut]<3){
            out.push_back(v);++quota[v.add];++other[v.cut];
            if(int(out.size())>=cap*2/3)break;
        }
        shuffle(a.begin(),a.end(),rn);
        for(auto& v:a)if(quota[v.add]<3&&other[v.cut]<5&&none_of(out.begin(),out.end(),[&](auto& o){return o.add==v.add&&o.cut==v.cut;})){
            out.push_back(v);++quota[v.add];++other[v.cut];
            if(int(out.size())>=cap)break;
        }
        return out;
    }
    Move race(vector<Move> bank,Clock::time_point until,bool exact){
        Move best;
        for(auto [cnt,keep]:array<pair<int,int>,3>{{{4,12},{9,5},{20,2}}}){
            for(auto& v:bank)v.rank=evaluate(v,cnt,until,exact);
            stable_sort(bank.begin(),bank.end(),[](auto a,auto b){return a.rank>b.rank;});
            if(bank.empty()||bank.front().rank<0)return best;
            if(bank.size()>size_t(keep))bank.resize(keep);
        }
        for(auto& v:bank){
            int large=0,maxbad=0;
            for(int i=0;i<20;++i){
                int lost=score[i]-v.score[i];
                large+=lost>270&&lost*100>score[i]*40;
                maxbad=max(maxbad,lost);
            }
            if(large<=1&&v.rank>=max(120,accumulate(score.begin(),score.end(),0)/35))return v;
        }
        return best;
    }
};
static int study(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;p.read();
    vector<char> measured;
    string s;
    const char* f=getenv("AHC054_CACHED_PLAN");
    if(!f||!(ifstream(f)>>s)||s.size()!=size_t(p.n*p.n))return 2;
    for(char c:s){assert(c=='0'||c=='1');measured.push_back(c=='1');}
    Explorer ex(p,move(measured));
    const auto until=Clock::now()+chrono::seconds(45);
    ex.prepare(until);
    auto a=ex.leaves(),b=ex.exchange();
    size_t na=a.size(),nb=b.size();
    bool exact=getenv("AHC054_BASIS_EXACT");
    const auto ea=ex.evals;
    const auto sa=ex.shared;
    auto la=ex.race(ex.presample(move(a),64),until,exact);
    auto qa=ex.evals-ea,xa=ex.shared-sa;
    const auto eb=ex.evals;
    const auto sb=ex.shared;
    auto lb=ex.race(ex.presample(move(b),64),until,exact);
    auto qb=ex.evals-eb,xb=ex.shared-sb;
    auto out=[&](string name,Move m){
        auto plan=ex.base;
        if(m.add>=0){plan[m.add]=1;plan[m.cut]=0;}
        cout<<name<<' '<<(m.add>=0?m.dist:ex.P)<<" 0 0 "<<m.span
            <<' '<<(m.add>=0?2:0)<<' '<<m.rank<<' '<<(m.add>=0?20:0)<<' ';
        for(char v:plan)cout<<int(v);cout<<'\n';
    };
    out("old",{});out("leaf",la);out("basis",lb);
    cerr<<"STRUCT "<<na<<' '<<nb<<' '<<qa<<' '<<qb<<' '<<xa<<' '<<xb<<' '<<ex.crosschecks
        <<' '<<ex.sim.visits<<' '<<ex.sim.ray_visits<<' '<<la.add<<' '<<lb.add<<'\n';
    return 0;
}
}
int main(){return basis54::study();}

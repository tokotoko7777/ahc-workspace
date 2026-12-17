#ifndef AHC054_BASIS_MODE
#define AHC054_BASIS_MODE 2
#endif
#ifndef AHC054_BASIS_MS
#define AHC054_BASIS_MS 1260
#endif
namespace basis54 {
struct Choice {vector<char> board;int mode=0,planned=0,did=0,add=-1,cut=-1,shift=0,samples=0,candidates=0;};
static Choice select(Problem& p,Clock::time_point t0){
    const int Z=p.n*p.n;
    vector<vector<int>> trails,bank;
    auto path=flat_trail(p,t0+chrono::milliseconds(280),30,&trails);
    vector<char> initial(Z);
    for(int v:path)initial[v]=1;
    p.spurs(path,initial);
    fold54::Report rep;
    auto old=fold54::choose(p,path,initial,t0+chrono::milliseconds(760),rep,nullptr,&trails);
    Choice result{old,AHC054_BASIS_MODE,rep.simulations};
    if(AHC054_BASIS_MODE==0)return result;
    const auto stop=t0+chrono::milliseconds(AHC054_BASIS_MS);
    Explorer x(p,old);
    if(AHC054_BASIS_MODE==3){
        (void)flat_trail(p,min(stop-chrono::milliseconds(110),Clock::now()+chrono::milliseconds(130)),45,&bank);
        trails.insert(trails.end(),bank.begin(),bank.end());
        stable_sort(trails.begin(),trails.end(),[](const auto& a,const auto& b){return a.size()>b.size();});
        struct E {vector<char>a;int s=0;vector<int> v;};
        vector<E> e{{old,0,{}}};
        vector<vector<int>> q(20,vector<int>(Z));
        mt19937 g(3516291171);
        for(auto& t:q){iota(t.begin(),t.end(),0);t.erase(t.begin()+p.start);shuffle(t.begin(),t.end(),g);}
        const auto cut=min(stop-chrono::milliseconds(100),Clock::now()+chrono::milliseconds(80));
        for(int i=0;i<108&&e.size()<54&&Clock::now()<cut&&!trails.empty();++i){
            const auto& route=trails[(i<37?i:5*i)%trails.size()];
            if(route.size()*100<path.size()*72 && i<37)continue;
            vector<char> a(Z);
            for(int v:route)a[v]=1;
            fold54::fill_board(p,route,a,i+41,i%3!=0);
            if(any_of(e.begin(),e.end(),[&](const E& b){return a==b.a;}))continue;
            assert(fold54::tree(p,a,int(route.size())-1));
            e.push_back({move(a),0,{}});
        }
        vector<int> v(e.size());iota(v.begin(),v.end(),0);
        result.candidates=e.size()-1;
        RouteFictional sim(p);
        auto eval=[&](int i,int cap,Clock::time_point until){
            auto& a=e[i];
            while(int(a.v.size())<cap){
                int value=sim.evaluate(a.a,q[a.v.size()],until);
                if(value<0)return false;
                a.v.push_back(value);++result.samples;
            }
            a.s=accumulate(a.v.begin(),a.v.begin()+cap,0);return true;
        };
        for(auto [cap,max_keep,reserve]:array<array<int,3>,3>{{{4,12,190},{9,5,115},{20,1,0}}}){
            if(Clock::now()>=stop-chrono::milliseconds(reserve))break;
            vector<int> active;
            for(int i:v)if(eval(i,cap,stop-chrono::milliseconds(reserve)))active.push_back(i);
            if(active.empty())break;
            stable_sort(active.begin(),active.end(),[&](int a,int b){return e[a].s>e[b].s;});
            if(int(active.size())>max_keep)active.resize(max_keep);
            if(!count(active.begin(),active.end(),0)&&max_keep>1)active.push_back(0);
            v=move(active);
            bool fixed=cap==20 && int(e[0].v.size())==20;
            if((fixed||cap==9) && v.front()!=0&&e[v.front()].s>=e[0].s+cap*8){
                // Preserve the same original floor rule as the exchange when
                // enough independent scenarios fit in the matched deadline.
                int bad=0;
                for(int i=0;i<cap&&i<int(e[0].v.size());++i){
                    int y=e[0].v[i]-e[v.front()].v[i];
                    bad+=y>=270&&y*100>e[0].v[i]*40;
                }
                if(bad<=1){result.board=e[v.front()].a;result.did=1;result.shift=e[v.front()].s-e[0].s;}
            }
        }
        return result;
    }
    if(!x.prepare(stop-chrono::milliseconds(135)))return result;
    auto pool=AHC054_BASIS_MODE==1?x.leaves():x.exchange();
    result.candidates=pool.size();
    auto out=x.race(x.presample(move(pool),64),stop,false);
    result.samples=x.evals;
    if(out.add>=0){
        result.board[out.add]=1;result.board[out.cut]=0;
        result.did=1;result.add=out.add;result.cut=out.cut;result.shift=out.rank;
        assert(fold54::tree(p,result.board,out.dist));
    }
    return result;
}
}
int main(){
    const auto begin=Clock::now();
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;p.read();
    auto result=basis54::select(p,begin);
#ifdef AHC054_BASIS_TRACE
    cerr<<"BASIS "<<result.mode<<' '<<result.planned<<' '<<result.did<<' '<<result.add<<' '
        <<result.cut<<' '<<result.shift<<' '<<result.samples<<' '<<result.candidates<<' '
        <<chrono::duration<double,milli>(Clock::now()-begin).count()<<'\n';
#endif
    int y,x,k;
    if(!(cin>>y>>x>>k))return 0;
    for(int i=0,a,b;i<k;++i)cin>>a>>b;
    vector<int> command;
    for(int u=0;u<p.n*p.n;++u)if(p.empty[u]&&!result.board[u])command.push_back(u);
    output_action(p,command);
    if(!(cin>>y>>x>>k)||y*p.n+x==p.goal)return 0;
    for(int i=0,a,b;i<k;++i)cin>>a>>b;
    cout<<"-1\n"<<flush;
    return 0;
}

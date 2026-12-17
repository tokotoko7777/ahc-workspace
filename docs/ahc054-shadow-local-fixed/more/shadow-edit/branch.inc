namespace local_shadow54{
struct Summary{int candidates=0,evals=0;long long prefix_steps=0;};
static vector<basis54::Move> bank(basis54::Explorer& e,vector<basis54::Move> a,Clock::time_point until,Summary& s){
    s.candidates=a.size();a=e.presample(move(a),64);
    const long long n=e.evals,pre=e.shared;
    for(auto [count,keep]:array<pair<int,int>,3>{{{4,14},{9,7},{20,7}}}){
        for(auto& v:a)v.rank=e.evaluate(v,count,until,false);
        stable_sort(a.begin(),a.end(),[](const auto& x,const auto& y){return x.rank>y.rank;});
        if(a.size()>size_t(keep))a.resize(keep);
    }
    s.evals=e.evals-n;s.prefix_steps=e.shared-pre;return a;
}
static int count_safe(basis54::Explorer& e,const basis54::Move& m,
                      const vector<char>& grid){
    MaskedBfsWorkspace w(grid.size());
    w.run(e.p.adj,e.p.goal,[&](int i){return grid[i];});
    int guaranteed=0;
    for(int i=0;i<20;++i){
        int t=e.first(m,i);
        if(t==INT_MAX){++guaranteed;continue;}
        int current=e.convert(e.traces[i].position[t]);
        int suffix=w.distance(current);
        assert(suffix>=0);
        // This is only a lower bound for an artificial tape with a known
        // equal prefix, not a lower bound on the real judge's relative gain.
        if(20*(e.score[i]-t-suffix)<=max(6000,8*e.score[i]))++guaranteed;
    }
    return guaranteed;
}
static basis54::Move select(basis54::Explorer& e,const vector<basis54::Move>& a,int mode){
    basis54::Move best;
    int value=0;
    const int total=accumulate(e.score.begin(),e.score.end(),0);
    for(auto& v:a){
        if(v.rank<max(160,total/40))continue;
        array<int,20> d{};
        int large=0;
        for(int i=0;i<20;++i){d[i]=v.score[i]-e.score[i];large+=-d[i]>max(300,e.score[i]*52/100);}
        if(large>0)continue;
        std::sort(d.begin(),d.end());
        int u=v.rank;
        if(mode==1)u+=4*accumulate(d.begin(),d.begin()+5,0);
        if(mode==2){
            auto grid=e.base;grid[v.add]=1;grid[v.cut]=0;
            int safe=count_safe(e,v,grid);
            if(safe<18)continue;
        }
        if(u>value){value=u;best=v;}
    }
    return best;
}
static int study(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;p.read();
    string s;cin>>s;
    assert(int(s.size())==p.n*p.n);
    vector<char> a;
    for(char c:s){assert(c=='1'||c=='0');a.push_back(c=='1');}
    basis54::Explorer ex(p,a);
    const auto end=Clock::now()+chrono::seconds(34);
    ex.prepare(end);
    Summary one,two;
    auto leaves=bank(ex,ex.leaves(),end,one);
    auto exchanges=bank(ex,ex.exchange(),end,two);
    auto out=[&](string label,basis54::Move m){
        auto board=ex.base;
        if(m.add>=0){board[m.add]=1;board[m.cut]=0;assert(fold54::tree(p,board,m.dist));}
        cout<<label<<' ';
        for(char x:board)cout<<int(x);
        cout<<'\n';
    };
    out("shadow",{});out("leaves",select(ex,leaves,1));out("exchange-mean",select(ex,exchanges,0));
    out("exchange-tail",select(ex,exchanges,1));out("exchange-floor",select(ex,exchanges,2));
    cerr<<"LOCAL "<<one.candidates<<' '<<two.candidates<<' '<<one.evals<<' '<<two.evals<<' '
        <<one.prefix_steps<<' '<<two.prefix_steps<<' '<<ex.sim.visits<<' '<<ex.sim.ray_visits<<'\n';
    return 0;
}
}
int main(){return local_shadow54::study();}

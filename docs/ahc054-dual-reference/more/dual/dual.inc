namespace dual54{
struct Result {
    int dose=0,min_pair=INT_MAX,q25=INT_MIN,wins=0,catastrophic=0;
};
struct E {
    vector<char> board;
    vector<int> values;
    int phys=0,type=0;
    double average=0;
};
struct Study {
    Problem& p;
    int z;
    vector<char> prior,shadow;
    vector<vector<int>> tapes;
    vector<int> y,zeta;
    RouteFictional fict;
    int full_eval=0;
    explicit Study(Problem& p,vector<char> prior,vector<char> shadow):
      p(p),z(p.n*p.n),prior(move(prior)),shadow(move(shadow)),fict(p){}
    void prepare(bool strata,Clock::time_point end){
        vector<vector<int>> all(36,vector<int>(z));vector<int> first,second,per(36),rx(36),ry(36);
        mt19937 rng(1428213399);
        bool eql=prior==shadow;
        for(auto& tape:all){
            iota(tape.begin(),tape.end(),0);
            tape.erase(tape.begin()+p.start);
            shuffle(tape.begin(),tape.end(),rng);
            int a=fict.evaluate(prior,tape,end),b=eql?a:fict.evaluate(shadow,tape,end);
            assert(a>0&&b>0);
            first.push_back(a);second.push_back(b);
            full_eval+=eql?1:2;
        }
        iota(per.begin(),per.end(),0);
        stable_sort(per.begin(),per.end(),[&](int a,int b){return first[a]<first[b];});
        for(int i=0;i<36;++i)rx[per[i]]=i;
        stable_sort(per.begin(),per.end(),[&](int a,int b){return second[a]<second[b];});
        for(int i=0;i<36;++i)ry[per[i]]=i;
        stable_sort(per.begin(),per.end(),[&](int a,int b){
            int ma=max(rx[a],ry[a]),mb=max(rx[b],ry[b]);
            return pair{ma,rx[a]+ry[a]}<pair{mb,rx[b]+ry[b]};
        });
        if(strata)for(int j=0;j<4;++j)shuffle(per.begin()+9*j,per.begin()+9*(j+1),rng);
        else shuffle(per.begin(),per.end(),rng);
        for(int k=0;k<5;++k)for(int j=0;j<4;++j){
            const int i=per[9*j+k];
            y.push_back(first[i]);zeta.push_back(second[i]);
            tapes.push_back(move(all[i]));
        }
        if(getenv("AHC054_DUAL_REVERSE_WITNESS")){
            // Reorder within each screening band, keeping every Arm's
            // tape and both reference scores indivisible.
            for(auto [l,r]:array<pair<int,int>,3>{{{0,4},{4,12},{12,20}}}){
                reverse(tapes.begin()+l,tapes.begin()+r);
                reverse(y.begin()+l,y.begin()+r);
                reverse(zeta.begin()+l,zeta.begin()+r);
            }
        }
    }
    Result differences(const vector<int>& x,const vector<int>& target,int count) const{
        assert(int(x.size())>=count&&int(target.size())>=count);
        Result r;vector<int> del;
        for(int j=0;j<count;++j){
            int d=x[j]-target[j];
            r.dose+=d;r.min_pair=min(r.min_pair,d);r.wins+=d>=0;
            r.catastrophic+=-d>max(300,52*target[j]/100);
            del.push_back(d);
        }
        ranges::sort(del);
        r.q25=del[max(0,count/4-1)];
        return r;
    }
    void evaluate(E& e,int count,Clock::time_point end){
        for(int i=e.values.size();i<count;++i){
            int v=fict.evaluate(e.board,tapes[i],end);
            assert(v>0);e.values.push_back(v);++full_eval;
        }
        auto a=differences(e.values,y,count),b=differences(e.values,zeta,count);
        e.average=min(1.0*a.dose/accumulate(y.begin(),y.begin()+count,0),
                       1.0*b.dose/accumulate(zeta.begin(),zeta.begin()+count,0));
    }
    vector<E> roll_pool(vector<vector<int>> source,const int flavor,Clock::time_point end){
        vector<E> pool;
        stable_sort(source.begin(),source.end(),[](const auto& a,const auto& b){return a.size()>b.size();});
        for(int i=0;i<112&&int(pool.size())<46&&!source.empty();++i){
            auto& path=source[(i<23?i:7*i)%source.size()];
            vector<char> t(z);
            for(int v:path)t[v]=1;
            fold54::fill_board(p,path,t,i+flavor,i%5!=2);
            if(t==prior||t==shadow||any_of(pool.begin(),pool.end(),[&](const auto& e){return e.board==t;}))continue;
            assert(fold54::tree(p,t,int(path.size())-1));
            pool.push_back({move(t),{},int(path.size())-1,flavor,0});
        }
        return pool;
    }
    vector<E> sort_stages(vector<E> w,Clock::time_point end){
        for(auto [cap,remain]:array<pair<int,int>,3>{{{4,16},{12,7},{20,7}}}){
            for(auto& e:w)evaluate(e,cap,end);
            stable_sort(w.begin(),w.end(),[](const E& a,const E& b){return a.average>b.average;});
            if(w.size()>size_t(remain))w.resize(remain);
        }
        return w;
    }
    vector<char> select(vector<E>& w,int rule){
        // All treatment variants compare exactly the same completed portfolio
        // with exactly the same 20 fictitious permutations in this fixed-work study.
        for(auto& entry:w){
            const auto a=differences(entry.values,y,20);
            const auto b=differences(entry.values,zeta,20);
            if(min(a.dose,b.dose)<20*8)continue;
            if(rule>=1 && (a.catastrophic>0||a.q25<0))continue;
            if(rule>=2 && (b.catastrophic>0||b.q25<0))continue;
            return entry.board;
        }
        return shadow;
    }
};
static vector<char> read_layout(int sz){
    string s;cin>>s;assert(int(s.size())==sz);
    vector<char> a;
    for(char c:s){assert(c=='0'||c=='1');a.push_back(c=='1');}
    return a;
}
static int main_study(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;p.read();
    int Z=p.n*p.n;
    auto old=read_layout(Z),shadow=read_layout(Z);
    Study s(p,old,shadow);
    const auto end=Clock::now()+chrono::seconds(35);
    s.prepare(getenv("AHC054_DUAL_UNSTRAT")==nullptr,end);
    vector<vector<int>> raw,old_bank,new_bank;
    (void)flat_trail(p,Clock::now()+chrono::milliseconds(650),75,&raw);
    for(int i=0;i<int(raw.size());++i){
        if(i<30)old_bank.push_back(raw[i]);
        else new_bank.push_back(raw[i]);
    }
    auto a=s.roll_pool(move(old_bank),201,end),b=s.roll_pool(move(new_bank),39,end);
    const int began=a.size(),beg_b=b.size();
    auto A=s.sort_stages(move(a),end),B=s.sort_stages(move(b),end);
    auto out=[&](string label,const vector<char>& q){
        cout<<label<<' ';
        for(char v:q)cout<<int(v);
        cout<<'\n';
    };
    out("old",old);
    out("shadow",shadow);
    out("extra-old-dual",s.select(A,2));
    out("mean-dual",s.select(B,0));
    out("old-tail",s.select(B,1));
    out("dual-tail",s.select(B,2));
    int hidden_behind_positive=0,below_zero_both=0,heavy_shadow=0;
    for(auto& e:B){
        auto a=s.differences(e.values,s.y,20),b=s.differences(e.values,s.zeta,20);
        hidden_behind_positive+=a.dose>0&&b.dose<0;
        below_zero_both+=a.q25<0&&b.q25<0;
        heavy_shadow+=b.catastrophic>0;
    }
    cerr<<"DUAL "<<began<<' '<<beg_b<<' '<<s.full_eval<<' '<<s.fict.visits<<' '<<s.fict.ray_visits<<' '
        <<hidden_behind_positive<<' '<<below_zero_both<<' '<<heavy_shadow<<'\n';
    return 0;
}
}
int main(){return dual54::main_study();}

int main(int argc,char** argv){
    if(argc!=3)return 2;
    if(!freopen(argv[1],"r",stdin))return 3;
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;p.read();
    ifstream f(argv[2]);string s;f>>s;
    assert(int(s.size())==p.n*p.n);
    vector<char> b;
    for(char c:s){assert(c=='0'||c=='1');b.push_back(c=='1');}
    vector<int> tape(b.size());
    FastFictional old(p);RouteFictional now(p);
    const auto end=Clock::now()+chrono::seconds(35);
    mt19937 rng(90533179);
    int steps=0;
    int matches=0;
    for(int j=0;j<32;++j){
        iota(tape.begin(),tape.end(),0);tape.erase(tape.begin()+p.start);shuffle(tape.begin(),tape.end(),rng);
        FastFictional::MotionTrace before,after;
        const int x=old.evaluate(b,tape,end,nullptr,-1,-1,nullptr,-1,true,&before);
        const int y=now.evaluate(b,tape,end,nullptr,-1,-1,nullptr,-1,true,&after);
        assert(x>0&&x==y);
        assert(before.seen_at==after.seen_at && before.target==after.target && before.cursor==after.cursor && before.position==after.position);
        steps+=x;++matches;
        for(int t:array<int,3>{x/4,x/2,3*x/4}){
            vector<char> known(b.size());
            for(int u=0;u<int(b.size());++u)if(before.seen_at[old.pad[u]]<t)known[u]=1+!b[u];
            const auto unp=[&](int v){return v<0?-1:(v/old.w-1)*p.n+(v%old.w-1);};
            const int a=old.evaluate(b,tape,end,&known,unp(before.position[t]),unp(before.target[t]),nullptr,-1,true,nullptr,before.cursor[t]);
            const int q=now.evaluate(b,tape,end,&known,unp(before.position[t]),unp(before.target[t]),nullptr,-1,true,nullptr,before.cursor[t]);
            assert(a==q&&a==x-t);++matches;
        }
        tape.resize(b.size());
    }
    cout<<matches<<' '<<steps<<' '<<old.visits<<' '<<now.visits<<' '<<old.ray_visits<<' '
        <<now.ray_visits<<' '<<now.path_reused<<' '<<now.path_hit<<' '<<now.rebuilds<<' '<<now.revealed_walls<<'\n';
}

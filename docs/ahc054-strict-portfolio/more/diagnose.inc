// Use only measured board geometry and fixed fictitious priority tapes.
// The first argument is an official-format input, but Problem::read consumes
// only N, the flower coordinates and the public terrain. Never read the tail.
int main(int argc,char** argv){
    if(argc!=7)return 2;
    if(!freopen(argv[1],"r",stdin))return 3;
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;p.read();
    const auto seed=stoul(argv[2]);
    const int z=p.n*p.n;
    mt19937 rng(seed);
    vector<vector<int>> tapes(20,vector<int>(z));
    for(auto& t:tapes){iota(t.begin(),t.end(),0);t.erase(t.begin()+p.start);shuffle(t.begin(),t.end(),rng);}
    RouteFictional s(p);
    for(int i=3;i<7;++i){
        ifstream f(argv[i]);int q;assert(f>>q&&q>=0);
        auto board=p.empty;
        for(int j=0;j<q;++j){
            int y,x;assert(f>>y>>x);board[y*p.n+x]=0;
        }
        MaskedBfsWorkspace w(z);w.run(p.adj,p.start,[&](int v){return board[v];});
        assert(fold54::tree(p,board,w.distance(p.goal)));
        cout<<i-3;
        for(auto& t:tapes){
            int k=s.evaluate(board,t,Clock::now()+chrono::seconds(10));
            assert(k>0);cout<<','<<k;
        }
        cout<<'\n';
    }
}

#pragma GCC optimize("O3")
#define main initial_probe_driver
#include "../src/initial.cpp"
#undef main
using Raw=std::vector<std::vector<int>>;
Raw bare(const State& s){Raw a(s.size());for(size_t i=0;i<s.size();++i)for(int j=0;j<s[i].h;++j)a[i].push_back(s[i].a[j]);return a;}
bool independent(const Board& b,Raw& s,Jump a){
    static constexpr int dr[4]={-1,1,0,0},dc[4]={0,0,-1,1};
    if(a.v<0||a.v>=b.cells||a.dir<0||a.dir>=4||a.k<0||a.k>=int(s[a.v].size())||
       a.len<1||a.len>a.k+1||!b.open[a.v])return false;
    int r=a.v/b.n,c=a.v%b.n,p=a.v;
    for(int j=0;j<a.len;++j){
        r+=dr[a.dir];c+=dc[a.dir];
        if(r<0||r>=b.n||c<0||c>=b.n)return false;
        p=r*b.n+c;if(!b.open[p])return false;
    }
    if(s[p].size()+s[a.v].size()-a.k>8)return false;
    auto add=s[a.v].size()-a.k;
    for(size_t i=0;i<add;++i){s[p].push_back(s[a.v].back());s[a.v].pop_back();}
    for(int x:{p,a.v})while(!s[x].empty()&&s[x].back()==b.nest[x])s[x].pop_back();
    return true;
}
int main(int argc,char**argv){
    const int N=12,Y=4,X=5;
    vector<string> g(N,string(N,'#'));
    for(int i=0;i<N;++i){g[Y][i]='.';g[i][X]='.';}
    g[10][5]='A';g[0][5]='B';g[4][0]='C';g[4][11]='D';
    for(int x:{1,2,3,7,8,9})g[Y][x]='a';
    Board b(N,4,g);
    auto dd=distance_floor(b);
    Cluster c{0,10*N+X,Y*N+X,0,{vector<int>{Y*N+1,Y*N+2,Y*N+3},vector<int>{Y*N+7,Y*N+8,Y*N+9}},{}};
    alternate_points(b,dd,c);
    auto d=study(b,dd,c);
    int chain_exact=inf,direct_exact=inf,merge_exact=inf;
    int cchecks=0,dchecks=0;
    for(auto [z,q]:orders(dd,all_sites(c),c.home)){
        auto a=chain(b,c,q,d.end);
        assert(a.ok);chain_exact=min(chain_exact,int(a.seq.size()));++cchecks;
    }
    auto x=orders(dd,c.branch[0],c.point),y=orders(dd,c.branch[1],c.point);
    for(auto [p,a]:x)for(auto [q,z]:y){
        Tape k{{a,z},c.point};
        auto f=split(b,c,k,-1,d.end),g0=split(b,c,k,c.point,d.end);
        assert(f.ok&&g0.ok);
        direct_exact=min(direct_exact,int(f.seq.size()));merge_exact=min(merge_exact,int(g0.seq.size()));++dchecks;
    }
    assert(merge_exact<min(chain_exact,direct_exact));
    for(auto& z:d.arm){
        auto literal=bare(b.initial);
        for(auto a:z.r.seq)assert(independent(b,literal,a));
        assert(literal==bare(d.end));
    }
    cout<<"cross full ordered candidate counts "<<cchecks<<' '<<dchecks<<", best chain "<<chain_exact
        <<", best direct fixed split "<<direct_exact<<", best fixed merge "<<merge_exact<<'\n';
    cout<<"cross tape "<<d.arm[0].length<<','<<d.arm[1].length<<','<<d.arm[2].length<<','<<d.arm[3].length<<'\n';
    // Open path to C with a temporary B support. Once another branch has
    // consumed the B support, the old k=1 two-cell move is no longer valid.
    Board wall(4,3,{".b..","a###","A###","BC##"});
    auto BEFORE=wall.initial;BEFORE[0].add(0);BEFORE[4].h=0;
    auto AFTER=BEFORE;AFTER[1].h=0;
    Moves longer,shorter;Detail q,t;
    assert(leg(wall,BEFORE,shorter,q,0,3,1));
    assert(leg(wall,AFTER,longer,t,0,3,1));
    assert(shorter.size()==2&&longer.size()==3);
    auto without=bare(wall.initial);without[0].push_back(0);without[4].clear();without[1].clear();
    bool false_route=false;
    for(auto m:shorter)if(!independent(wall,without,m)){false_route=true;break;}
    assert(false_route);
    cout<<"consumed support: same order and destination 2->3; stale k=1 path rejected\n";
    if(argc==2){
        auto out=filesystem::path(argv[1]);filesystem::create_directories(out);
        ofstream i(out/"input.txt");
        i<<N<<" 4\n";for(auto& x:g)i<<x<<'\n';
        for(int a=0;a<4;++a){ofstream o(out/("made."+to_string(a)));auto z=d.arm[a].r.seq;write(b,z,o);}
    }
}

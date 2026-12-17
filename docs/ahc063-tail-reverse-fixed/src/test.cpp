#include <bits/stdc++.h>
#define AHC063_TEST
#include "incumbent.cpp"
#include "reverse.inc"
using namespace std;
static string enc(string_view s){
    string x;for(char c:s)x.push_back(char(string_view("UDLR").find(c)));return x;
}
static Problem make(int N,int M=16,int C=5){
    Problem p;p.n=N;p.m=M;p.c=C;
    p.goal.resize(M,1);
    for(int i=0;i<N*N;++i){
        int y=i/N,x=i%N;
        p.adj[i]={y?i-N:-1,y+1<N?i+N:-1,x?i-1:-1,x+1<N?i+1:-1};
    }
    p.initial.body={4*N,3*N,2*N,N,0};
    p.initial.colors.assign(5,1);
    return p;
}
static Problem constructed(){
    auto p=make(8);
    const vector<int> goal{1,1,1,1,1,5,4,3,2,1,2,3,4,5,2,3};
    p.goal=goal;
    p.initial.food[6*8+5]=2;p.initial.food[6*8+4]=3;
    p.initial.food[5*8+4]=4;p.initial.food[5*8+3]=5;
    vector<int> future{3,4,5,6,7,15,23};
    for(int i=0;i<int(future.size());++i)p.initial.food[future[i]]=goal[9+i];
    return p;
}
static void check(const Problem& p,const State& slow,const Problem::FState& fast){
    assert(slow.body.size()==fast.k&&slow.colors.size()==fast.k);
    for(int j=0;j<fast.k;++j)assert(slow.body[j]==fast.at(j)&&slow.colors[j]==fast.col[j]);
    for(int v=0;v<p.n*p.n;++v)assert(slow.food[v]==fast.food[v]);
}
int main(int argc,char** argv){
    auto p=constructed();
    const string before=enc("RRRRRRDDLLULURULUUURRRRDD");
    assert(reverse63::truth(p,before)==40025);
    reverse63::Limit lim{0,85000,Clock::time_point::max(),true};
    auto a=reverse63::solve(p,before,true,lim,24,12,16,13,3);
    assert(a.E1==0&&a.M1==0&&a.cost==int(a.op.size())&&a.cost<100&&a.c.suffixValid>0&&a.c.oldFoodExact>0);
    reverse63::Limit lim2{0,85000,Clock::time_point::max(),true};
    auto b=reverse63::solve(p,before,false,lim2,24,12,16,13,3);
    assert(b.cost==40025);
    if(argc>1){
        cout<<p.n<<' '<<p.m<<' '<<p.c<<'\n';
        for(int j=0;j<p.m;++j)cout<<p.goal[j]<<(j+1==p.m?'\n':' ');
        for(int i=0;i<p.n*p.n;++i)cout<<p.initial.food[i]<<(i%p.n+1==p.n?'\n':' ');
        if(argc>2){
            ofstream f(argv[2]);assert(f);for(unsigned c:a.op)f<<Problem::letters[c]<<'\n';
        }
        return 0;
    }
    int walks=0,checks=0,rollback=0,bites=0,tails=0;
    mt19937 rng(33107971);
    for(int ii=0;ii<100;++ii){
        auto p=make(8+rng()%7,35,6);
        vector<int> cells(p.n*p.n);iota(cells.begin(),cells.end(),0);
        shuffle(cells.begin(),cells.end(),rng);
        for(int i=0,n=0;i<int(cells.size())&&n<p.m-5;++i)if(ranges::find(p.initial.body,cells[i])==p.initial.body.end())
            p.initial.food[cells[i]]=1+rng()%p.c,++n;
        Problem::CompactSearch e(p,INT_MAX,{});
        auto s=e.root();auto q=p.initial;
        for(int i=0;i<240;++i){
            const int d=rng()%4;
            const auto old=s.k;
            const bool x=e.apply(s,d),y=p.apply(q,d);assert(x==y);
            check(p,q,s);bites+=(s.k<old);
            if(i%5||s.k<5)continue;
            auto u=s;auto v=q;
            reverse63::Limit lim{0,400,Clock::time_point::max(),true};
            reverse63::Paths nav(p,u,lim,reverse63::FREE,rng()%(p.n*p.n),0,i%4);
            (void)nav.path(0,7);
            for(int j=0;j<p.n*p.n;++j)assert(nav.last[j]==-reverse63::BIG);
            ++rollback;
            auto g=s;
            reverse63::Paths h(p,g,lim,reverse63::FREE,0,0,0);
            for(int t=0;t<14;++t){
                for(int x=0;x<p.n*p.n;++x) {
                    int b=reverse63::BIG;
                    for(int j=0;j<u.k;++j)if(u.at(j)==x){b=j;break;}
                    const int a=h.depth(x,t);
                    assert(a>=u.k?b==reverse63::BIG:b==a);++checks;
                }
                int c=-1;for(int k=0;k<4;++k){
                    int d=(k+i+t)%4,x=p.adj[u.head()][d];
                    if(x<0||u.food[x]||x==u.at(1))continue;
                    if(h.depth(x,t)+2<u.k)continue;
                    if(h.depth(x,t)==u.k-2)++tails;
                    c=d;break;
                }
                if(c<0)break;
                const int was=u.k;assert(e.apply(u,c)&&p.apply(v,c)&&u.k==was);
                const int dest=u.head();h.last[dest]=t+1;++walks;
                check(p,v,u);
            }
        }
    }
    cout<<"synthetic_old=40025 synthetic_new="<<a.cost<<" synthetic_forward="<<b.cost
        <<" full_suffix="<<a.c.suffixValid<<" cut="<<a.cut<<" recapture="<<a.pickup<<" return="<<a.home
        <<" depth_checks="<<checks<<" rollback="<<rollback<<" tail_equal_entries="<<tails<<" random_bites="<<bites
        <<" incremental_walks="<<walks<<'\n';
}

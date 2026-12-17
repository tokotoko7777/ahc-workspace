#pragma GCC optimize("O3")
#define main relay_probe_entry
#include "../src/probe.cpp"
#undef main
using Raw=vector<vector<int>>;
Raw raw(const State& s){Raw a(s.size());for(size_t i=0;i<s.size();++i)for(int j=0;j<s[i].h;++j)a[i].push_back(s[i].a[j]);return a;}
bool literal(const Board& b,Raw& a,Jump m,int* end=nullptr){
    constexpr int rr[4]={-1,1,0,0},cc[4]={0,0,-1,1};
    if(m.v<0||m.v>=int(a.size())||m.k<0||m.k>=int(a[m.v].size())||m.len<1||m.len>m.k+1||m.dir<0||m.dir>=4)return false;
    int y=m.v/b.n,x=m.v%b.n,q=m.v;if(!b.open[q])return false;
    for(int i=0;i<m.len;++i){
        y+=rr[m.dir];x+=cc[m.dir];
        if(y<0||y>=b.n||x<0||x>=b.n||!b.open[y*b.n+x])return false;
        q=y*b.n+x;
    }
    if(a[q].size()+a[m.v].size()-m.k>8)return false;
    auto& s=a[m.v];auto& t=a[q];
    while(int(s.size())>m.k){t.push_back(s.back());s.pop_back();}
    for(int p:{m.v,q})while(!a[p].empty()&&a[p].back()==b.nest[p])a[p].pop_back();
    if(end)*end=q;
    return true;
}
State packed(const Raw& a){
    State z(a.size());for(int i=0;i<int(a.size());++i)for(int x:a[i])z[i].add(x);return z;
}
int reference(const Board& b,Raw a,const Raw& target,int source,int dest,int count,Boost boost,bool requireBoost){
    struct Node{Raw a;int pos,len;bool used;};
    queue<Node> q;q.push({a,source,0,false});
    set<tuple<Raw,int,bool>> seen;seen.insert({a,source,false});
    while(!q.empty()){
        auto top=std::move(q.front());q.pop();
        if(top.a==target&&(!requireBoost||top.used))return top.len;
        const int at=top.pos,k=int(top.a[at].size())-count;
        if(k<0)continue;
        for(int d=0;d<4;++d)for(int len=1;len<=k+1;++len){
            Jump j{at,k,d,len};
            auto nxt=top.a;
            int p=-1;
            if(!literal(b,nxt,j,&p)||p==boost.avoid)continue;
            const bool now=top.used||(at==boost.pos&&len==boost.old_h+2);
            if(p==dest&&nxt==target&&(!requireBoost||now))return top.len+1;
            // Random no-nest tests keep the complete board; dedicated nest
            // examples below use explicitly expected endpoint colors/counts.
            if(seen.emplace(nxt,p,now).second)q.push({std::move(nxt),p,top.len+1,now});
        }
    }
    return inf;
}
int main(){
    vector<string> g(7,string(7,'#'));
    for(int i=0;i<7;++i){g[i][3]='.';g[3][i]='.';}
    g[0][3]='C';g[6][3]='B';g[3][6]='A';g[3][0]='D';g[3][1]='E';
    g[2][3]='a';g[3][4]='b';g[4][3]='c';g[3][2]='d';g[3][3]='e';
    Board b(7,5,g);
    const int a=2*7+3,center=3*7+3,d=4*7+3,side=3*7+4;
    Moves m{{a,0,1,1},{center,1,3,2},{3*7+5,0,3,1},
            {side,0,2,1},{center,1,1,2},{5*7+3,0,1,1},
            {d,0,0,1},{center,1,0,2},{1*7+3,0,0,1}};
    auto old=snapshots(b,b.initial,m);
    auto runs=service_runs(b,m,old);assert(runs.size()==3);
    Tri t{runs[0],runs[1],runs[2]};Stats w;
    auto q=study(b,m,old,t,w);assert((q.cost==array<int,4>{9,9,9,8}));
    auto station=Anchor{3*7+2,center,3,1,1};array<Route,3> base;
    for(int i=0;i<3;++i)base[i]=packet(b,old[t[i].l],old[t[i].r],t[i].v,t[i].w,t[i].amount,{},w.work).any;
    auto h=build_routes(b,old,t,station,base,w);
    assert(get_episode(h,0,0,1,station,base)->cost==4);
    assert(get_episode(h,0,1,3,station,base)->cost==6);
    assert(get_episode(h,0,2,7,station,base)->cost==8);
    auto yes=compose(b,m,old,t,q.plan[3]);auto z=replace(m,yes);assert(z.size()+1==m.size());
    auto check=raw(b.initial);
    for(auto j:z)assert(literal(b,check,j));
    assert(check==raw(old.back()));
    cout<<"witness setup+teardown: 1 service 3->4, 2 services 6->6, 3 services 9->8\n";
    cout<<"witness 3-service ordered exact rejoin\n";write(b,z,cout);
    mt19937 rng(371029451);
    int n=0, yesBoost=0, blocked=0;
    for(int r=0;r<260;++r){
        vector<string> g(4,"....");
        for(int i=0;i<3;++i)g[rng()%4][rng()%4]='#';
        Board p(4,6,g);int start=rng()%16;if(!p.open[start])continue;
        State s(16);
        for(int i=0;i<16;++i)if(p.open[i]){
            int h=rng()%5==0?int(rng()%6):0;
            for(int j=0;j<h;++j)s[i].add(rng()%6);
        }
        int count=1+rng()%4;
        s[start].h=0;
        for(int j=0;j<count;++j)s[start].add(rng()%6);
        Boost a{int(rng()%16),0,-1};
        if(a.pos==start||!p.open[a.pos]||s[a.pos].h<1||s[a.pos].h>3)a.pos=-1;
        if(a.pos>=0)a.old_h=s[a.pos].h-1;
        Raw who=raw(s);int pos=start;
        const int extent=1+rng()%4;
        for(int k=0;k<extent;++k){
            vector<pair<Raw,int>> opts;
            const int lo=who[pos].size()-count;assert(lo>=0);
            for(int d=0;d<4;++d)for(int l=1;l<=lo+1;++l){
                auto next=who;int q=-1;
                if(literal(p,next,{pos,lo,d,l},&q))opts.emplace_back(next,q);
            }
            if(opts.empty()){++blocked;break;}
            auto move=std::move(opts[rng()%opts.size()]);who=std::move(move.first);pos=move.second;
        }
        auto z=packet(p,s,packed(who),start,pos,count,a,w.work);
        const int base=reference(p,raw(s),who,start,pos,count,a,false);
        assert(z.any.len==base);
        if(a.pos>=0){
            const int yy=reference(p,raw(s),who,start,pos,count,a,true);
            assert(z.boost.len==yy);yesBoost+=yy<inf;
        }
        ++n;
    }
    // On a two-cell corridor an odd final jump count is forced. Reject a
    // target with the same multiset but an incompatible tower order.
    Board p(2,6,{"..","##"});
    State s(4);s[0].add(4);s[0].add(5);
    State tgt(4);tgt[1]=s[0];
    assert(!packet(p,s,tgt,0,1,2,{},w.work).any.found());
    // A third moving slime still exceeds height 8 before an A nest pops it.
    Board x(2,6,{".A","##"});State v(4);for(int i=0;i<3;++i)v[0].add(0);
    for(int i=0;i<6;++i)v[1].add(1);
    State want=v;want[0].h=0;
    assert(!packet(x,v,want,0,1,3,{},w.work).any.found());
    auto value=raw(v);assert(!literal(x,value,{0,0,3,1}));
    // Before departure there are two support slimes on A; both return
    // immediately once the non-A top leaves. The first jump can still be 3.
    Board y(4,6,{"A...","####","####","####"});
    State u(16);u[0].add(0);u[0].add(0);u[0].add(1);
    State after(16);after[3].add(1);
    auto l=packet(y,u,after,0,3,1,{},w.work).any;assert(l.len==1&&l.path[0].len==3);
    auto yval=raw(u);assert(literal(y,yval,l.path[0])&&yval==raw(after));
    cout<<"literal fixed-packet "<<n<<" random boards, finite enhanced "<<yesBoost
        <<", blocked generation steps "<<blocked<<"; order, premature landing-cap, normalized departure agree\n";
}

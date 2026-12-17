#pragma once
#include <bits/stdc++.h>
namespace path6 {
using namespace std;
using W=array<int,6>;
constexpr int N=20,L=N*N,Q=30;
using Edge=pair<int,int>;
using Walls=array<bitset<L>,L>; // true means connected
inline int row(int c){return c/N;}
inline int col(int c){return c%N;}
inline bool adjacent(int a,int b){return a>=0&&a<L&&b>=0&&b<L&&abs(row(a)-row(b))+abs(col(a)-col(b))==1;}
struct Layout {int spine;vector<vector<int>> branch;};
inline int lane_count(int x,int q){
    int z=0;for(int w:{x,N-1-x})if(w)z+=N/((q+w-1)/w);
    return z;
}
inline Layout layout(int s,int q){
    Layout g{s,{}};
    for(int dir:{-1,+1}){
        const int w=dir<0?s:N-1-s;
        if(!w)continue;
        const int band=(q+w-1)/w;
        for(int r=0;r+band<=N;r+=band){
            vector<int> p;
            for(int i=0;i<band&&int(p.size())<q;++i)
                for(int j=0;j<w&&int(p.size())<q;++j) {
                    const int depth=i%2?w-j:j+1;
                    p.push_back((r+i)*N+s+dir*depth);
                }
            g.branch.push_back(move(p));
        }
    }
    assert(int(g.branch.size())==lane_count(s,q));
    return g;
}
inline Walls initial(const Layout& g,int q){
    Walls a{};
    array<int,L> seen{};
    auto add=[&](int u,int v){assert(adjacent(u,v)&&!a[u][v]);a[u][v]=a[v][u]=true;};
    for(int y=0;y<N;++y){const int s=y*N+g.spine;seen[s]=1;if(y)add(s-N,s);}
    for(auto& p:g.branch){
        assert(int(p.size())==q&&adjacent(p[0],row(p[0])*N+g.spine));
        for(int j=0;j<q;++j){const int u=p[j];assert(0<=u&&u<L&&!seen[u]);seen[u]=1;if(j)add(p[j-1],u);}
    }
    assert(accumulate(seen.begin(),seen.end(),0)==N+int(g.branch.size())*q);
    return a;
}
struct Op {int mode,site,extra;}; // add(tube), deliver(), toggle(neighbor)
struct Counts {
    int pulls=0,injects=0,pieces=0,cuts=0,detach=0,wrap=0,left=0,active=0,requested=0,
        used_colors=0,remainder_colors=0,delta=0,full_batches=0,draw_color_count=0,imbalance=0;
};
struct Render {vector<Op> op;Counts st;};
inline Render render(const Layout& g,const vector<W>& targets){
    const int H=int(targets.size());assert(g.branch.size()==12&&H>=1);
    W need{};
    int M=0,S=0;for(auto& w:targets){
        assert(accumulate(w.begin(),w.end(),0)==Q);
        int k=0;for(int d:w){assert(d>=0);k+=d>0;}
        if(k==1)continue;
        ++M;S+=k;
        for(int i=0;i<6;++i)need[i]+=w[i];
    }
    Render z;auto& n=z.st;
    n.requested=H;n.active=M;n.draw_color_count=S;
    for(int v:need){
        n.used_colors+=v>0;n.remainder_colors+=v%Q>0;n.delta+=v%Q;n.full_batches+=v/Q;
    }
    assert(n.delta%Q==0);n.delta/=Q;
    const int a=n.used_colors,r=n.remainder_colors,delta=n.delta,G=n.full_batches;
    assert(G==M-delta&&r<=a);const int B=G+r;
    int tot=0;
    struct State{int head=0;bool loaded=false;};
    array<State,12> stock{};
    array<int,6> id{};
    const int at=g.spine;
    const auto gate=[&](int lane){const int p=g.branch[lane][0];return row(p)*N+g.spine;};
    auto add=[&](int p,int c){z.op.push_back({1,p,c});++n.injects;};
    auto close=[&](int p,int t){assert(adjacent(p,t));z.op.push_back({4,p,t});};
    for(auto& w:targets){
        auto pure=find(w.begin(),w.end(),Q);
        vector<int> release;
        if(pure!=w.end())add(at,int(pure-w.begin()));
        else for(int c=0;c<6;++c){
            int want=w[c];
            while(want>0) {
                const int lane=2*c+id[c];const auto& p=g.branch[lane];auto& s=stock[lane];
                if(!s.loaded){assert(!s.head);s.loaded=true;add(p.back(),c);}
                const int quota=Q-s.head,insert=min(quota,want),tail=s.head+insert;
                if(tail<Q){close(p[tail-1],p[tail]);++n.cuts;}
                close(s.head?p[s.head-1]:gate(lane),p[s.head]);++n.pieces;
                need[c]-=insert;want-=insert;s.head=tail;
                if(tail==Q){
                    s={};id[c]^=1;
                    if(need[c]>0)release.push_back(lane);
                }
                if(want>0){++n.wrap;assert(tail==Q);}
            }
        }
        ++n.pulls;z.op.push_back({2,at,0});
        // Exhausted branches are not empty until delivery.
        for(int j:release){close(gate(j),g.branch[j][0]);++n.detach;}
    }
    assert(all_of(need.begin(),need.end(),[](int n){return n==0;}));
    n.left=Q*(n.injects-H);n.imbalance=2*r-delta-a;
    assert(n.injects==H-M+B&&n.cuts==n.pieces-G&&n.detach==B-a&&n.pieces==S+n.wrap&&n.wrap<=G);
    const int actual=H+n.injects+2*n.pieces-G+B-a;
    assert(actual==2*H+2*n.pieces+n.imbalance&&actual==int(z.op.size()));
    assert(n.injects<=H+5&&actual<=16*H+6);
    if(r>0)assert(actual<=16*H+3);else assert(actual<=16*H);
    return z;
}
// Independent, exact physical replay. No layer head/queue/tube-state information from render.
struct Well{int rep,size;};
class Sim {
    Walls a;
    array<W,L> mass{};
    Well well(int s)const{
        bitset<L> seen;array<int,L> fifo;int l=0,r=0;seen[s]=true;fifo[r++]=s;
        int rep=s;
        while(l<r){
            const int v=fifo[l++];rep=min(rep,v);
            for(int d:{-N,-1,1,N}){
                const int u=v+d;
                if(adjacent(u,v)&&a[u][v]&&!seen[u]){seen[u]=true;fifo[r++]=u;}
            }
        }
        return {rep,r};
    }
    static int vol(const W& p){return accumulate(p.begin(),p.end(),0);}
public:
    explicit Sim(Walls a):a(move(a)){}
    void play(const vector<Op>& o,const vector<W>& target,int T,int want_left){
        assert(o.size()<=size_t(T));size_t deliver=0;
        for(auto [t,p,q]:o){
            assert(0<=p&&p<L);
            Well x=well(p);W cx=mass[x.rep];
            if(t==1){
                assert(0<=q&&q<6&&vol(cx)+Q<=Q*x.size);
                mass[x.rep][q]+=Q;
            }else if(t==2){
                assert(deliver<target.size()&&vol(cx)==Q&&cx==target[deliver++]);
                mass[x.rep]={};
            }else{
                assert(t==4&&adjacent(p,q));
                if(a[p][q]){
                    const int full=x.size;
                    a[p][q]=a[q][p]=false;
                    auto y=well(p),z=well(q);
                    // The layout graph is a forest and the toggled edge must split.
                    assert(y.rep!=z.rep&&y.size+z.size==full);
                    mass[x.rep]={};
                    for(int i=0;i<6;++i){
                        assert(cx[i]*y.size%full==0); // exact q-dose allocation in this stress family
                        mass[y.rep][i]=cx[i]*y.size/full;
                        mass[z.rep][i]=cx[i]-mass[y.rep][i];
                    }
                }else{
                    const auto y=well(q);
                    assert(x.rep!=y.rep);
                    a[p][q]=a[q][p]=true;
                    const auto z=well(p);
                    assert(z.rep==min(x.rep,y.rep)&&z.size==x.size+y.size);
                    for(int i=0;i<6;++i)cx[i]+=mass[y.rep][i];
                    mass[x.rep]={};mass[y.rep]={};mass[z.rep]=cx;
                    assert(vol(cx)<=z.size*Q);
                }
            }
        }
        assert(deliver==target.size());
        int residual=0;for(auto& x:mass)residual+=vol(x);
        assert(residual==want_left);
    }
};
} // namespace path6

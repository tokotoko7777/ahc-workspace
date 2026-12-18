// AHC023: optimize root-connected phase calendars; exact global crop stock
// allocation given those calendars. Source: https://github.com/tokotoko7777/ahc-workspace
#pragma GCC optimize("O3")
#include <algorithm>
#include <array>
#include <bit>
#include <bitset>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <queue>
#include <tuple>
#include <vector>
using namespace std;
using Clock=chrono::steady_clock;
using Mask=unsigned __int128;
constexpr int V=400,T=100,Q=T+2,MODE=5;
static Mask bit(int p){return Mask(1)<<p;}
static int low(Mask z){
    assert(z);const uint64_t a=z;
    return a?countr_zero(a):64+countr_zero(uint64_t(z>>64));
}
static int high(Mask z){
    assert(z);const uint64_t a=z>>64;
    return a?127-countl_zero(a):63-countl_zero(uint64_t(z));
}
struct Xor {
    uint64_t x=0x6be8f917f4ac19bfULL;
    uint64_t draw(){x^=x<<13;x^=x>>7;x^=x<<17;return x;}
    int take(int n){assert(n>0);return draw()%unsigned(n);}
    double unit(){return (draw()>>11)*0x1p-53;}
};
struct Crop{int s,d;};
struct Task{int id,v,p;};
struct Grid{
    int t,h,w,n,r;
    array<vector<int>,V> adj;
    vector<Crop> crops;
    bool read(){
        int row;if(!(cin>>t>>h>>w>>row))return false;
        n=h*w;r=row*w;
        if(min(h,w)<1||n>V||t>T||t<1||row<0||row>=h)return false;
        auto add=[&](int u,int v){adj[u].push_back(v);adj[v].push_back(u);};
        for(int y=0;y<h-1;++y){
            string s;cin>>s;if(int(s.size())!=w)return false;
            for(int x=0;x<w;++x)if(s[x]=='0')add(y*w+x,(y+1)*w+x);
        }
        for(int y=0;y<h;++y)if(w>=2){
            string s;cin>>s;if(int(s.size())!=w-1)return false;
            for(int x=0;x<w-1;++x)if(s[x]=='0')add(y*w+x,y*w+x+1);
        }
        int k;cin>>k;crops.resize(k);
        for(auto& c:crops){cin>>c.s>>c.d;if(c.s<1||c.s>=c.d||c.d>t)return false;}
        return true;
    }
};
struct Tree{
    array<int,V> parent{};
    vector<int> order;
};
static Tree makeTree(const Grid& g,int mode){
    array<int,V> ds;ds.fill(1<<20);
    Tree tr;tr.parent.fill(-1);
    if(mode==0){
        tr.order={g.r};ds[g.r]=0;
        for(int i=0;i<int(tr.order.size());++i){
            int u=tr.order[i];
            for(int v:g.adj[u])if(ds[v]==1<<20)ds[v]=ds[u]+1,tr.order.push_back(v);
        }
        for(int i=1;i<int(tr.order.size());){
            int j=i+1,d=ds[tr.order[i]];
            while(j<int(tr.order.size())&&ds[tr.order[j]]==d)++j;
            int left=j-i;
            while(left){
                int best=-1,gain=0;
                for(int k=i;k<j;++k){
                    int v=tr.order[k];if(tr.parent[v]>=0)continue;
                    for(int u:g.adj[v])if(ds[u]+1==d){
                        int cnt=0;
                        for(int x:g.adj[u])cnt+=ds[x]==d&&tr.parent[x]<0;
                        if(cnt>gain)best=u,gain=cnt;
                    }
                }
                assert(best>=0);
                for(int v:g.adj[best])if(ds[v]==d&&tr.parent[v]<0)tr.parent[v]=best,--left;
            }
            i=j;
        }
    }else{
        using P=pair<int,int>;
        priority_queue<P,vector<P>,greater<P>> q;
        q.emplace(ds[g.r]=0,g.r);
        while(!q.empty()){
            auto [d,u]=q.top();q.pop();
            if(d!=ds[u])continue;
            tr.order.push_back(u);
            for(int v:g.adj[u]){
                uint64_t key=min(u,v)*0xdec1483e423f376bULL+max(u,v)*0x358677da6310f327ULL+mode*0xfa15637129f463bdULL;
                key=(key^(key>>29))*0x9e3779b97f4a7c15ULL;
                int weight=(mode<=2?11:7)+int(key>>60)%11;
                int nd=d+weight;
                if(nd<ds[v]){ds[v]=nd;tr.parent[v]=u;q.emplace(nd,v);}
            }
        }
    }
    assert(int(tr.order.size())==g.n);
    return tr;
}
struct Request{Mask own[V]{};array<uint8_t,Q> route{};};
struct Edit{int v,d,old;};
struct State{
    const Grid& g;
    array<Tree,MODE> tree;
    array<Mask,V> access{};
    array<array<uint16_t,V>,Q> cover{};
    array<bitset<V>,Q> terms{};
    int stock[Q][Q]{},slot[Q][Q]{},value[Q]{};
    int touched[Q]{},nt=0;
    bool dirty[Q]{};
    Request curr;
    int score=0;
    long long cellChanges=0,evalDates=0;
    explicit State(const Grid& gg):g(gg) {
        for(int mode=0;mode<MODE;++mode)tree[mode]=makeTree(g,mode);
        for(auto [s,d]:g.crops)++stock[d][s];
        for(int i=0;i<g.n;++i){
            access[i]=bit(1)|bit(g.t+1);
            if(i!=g.r)addSlot(1,g.t+1,1);
        }
        refresh();
    }
    void addSlot(int p,int q,int delta){
        if(p>=q-1)return; // Need P <= S < D=q-1.
        int d=q-1;
        slot[d][p]+=delta;
        assert(slot[d][p]>=0);
        if(!dirty[d])dirty[d]=true,touched[nt++]=d;
    }
    void mark(int v,int d,bool on){
        if(v==g.r)return;
        Mask old=access[v],b=bit(d);
        assert(bool(old&b)!=on);
        int l=high(old&(b-1)),r=low(old&~(b|(b-1)));
        if(on){
            addSlot(l,r,-1);addSlot(l,d,1);addSlot(d,r,1);
            access[v]|=b;
        }else{
            addSlot(l,d,-1);addSlot(d,r,-1);addSlot(l,r,1);
            access[v]^=b;
        }
        ++cellChanges;
    }
    int endingValue(int d)const{
        int avail=0,total=0;
        for(int s=1;s<d;++s){
            avail+=slot[d][s];
            const int take=min(avail,stock[d][s]);
            avail-=take;total+=take*(d-s+1);
        }
        return total;
    }
    int refresh(){
        const int before=score;
        evalDates+=nt;
        for(int i=0;i<nt;++i){
            int d=touched[i];dirty[d]=false;
            int v=endingValue(d);score+=v-value[d];value[d]=v;
        }
        nt=0;return score-before;
    }
    void setTerm(int v,int d,bool on,vector<Edit>* edit){
        assert(d>=2&&d<=g.t&&v!=g.r);
        const bool old=terms[d][v];if(old==on)return;
        if(edit)edit->push_back({v,d,old});
        terms[d][v]=on;
        curr.own[v]^=bit(d);
        const auto& tr=tree[curr.route[d]];
        if(on){
            for(int u=v;u>=0;u=tr.parent[u])if(cover[d][u]++==0)mark(u,d,true);
        }else{
            for(int u=v;u>=0;u=tr.parent[u]){assert(cover[d][u]>0);if(--cover[d][u]==0)mark(u,d,false);}
        }
    }
    void setRoute(int d,int m,vector<Edit>* edit){
        assert(d>=2&&d<=g.t&&0<=m&&m<MODE);
        if(m==curr.route[d])return;
        if(edit)edit->push_back({-1,d,curr.route[d]});
        curr.route[d]=m;
        const auto& tr=tree[m];
        array<uint16_t,V> temp{};
        for(int v=0;v<g.n;++v)temp[v]=terms[d][v];
        for(auto it=tr.order.rbegin();it!=tr.order.rend();++it){
            const int v=*it;
            if(v!=g.r)temp[tr.parent[v]]+=temp[v];
            bool o=cover[d][v]>0,b=temp[v]>0;
            if(o!=b)mark(v,d,b);
        }
        cover[d]=temp;
    }
    void rollback(const vector<Edit>& ed,int old){
        for(auto it=ed.rbegin();it!=ed.rend();++it){
            auto [v,d,x]=*it;
            if(v<0)setRoute(d,x,nullptr);else setTerm(v,d,x,nullptr);
        }
        refresh();assert(score==old);
    }
    void load(const Request& req){
        for(int v=0;v<g.n;++v){
            for(Mask x=curr.own[v]^req.own[v];x;x&=x-1){
                const int d=low(x);
                setTerm(v,d, bool(req.own[v]&bit(d)),nullptr);
            }
        }
        for(int d=2;d<=g.t;++d)setRoute(d,req.route[d],nullptr);
        refresh();
    }
    // Full audit of count, opened path union and global score; independent
    // of the incremental addSlot/mark and truncated empty windows.
    void audit()const{
        assert(nt==0);
        int counts[Q][Q]{};
        array<Mask,V> masks;
        fill(masks.begin(),masks.end(),bit(1)|bit(g.t+1));
        for(int d=2;d<=g.t;++d){
            array<int,V> plain{};
            for(int v=0;v<g.n;++v){
                bool exists=bool(curr.own[v]&bit(d));
                assert(exists==terms[d][v]);
                if(exists)for(int u=v;u>=0;u=tree[curr.route[d]].parent[u])++plain[u];
            }
            for(int v=0;v<g.n;++v){
                assert(plain[v]==cover[d][v]);
                if(plain[v]>0&&v!=g.r)masks[v]|=bit(d);
            }
        }
        for(int v=0;v<g.n;++v){
            assert(masks[v]==access[v]);
            if(v==g.r)continue;
            int last=1;
            for(int d=2;d<=g.t+1;++d)if(masks[v]&bit(d)){
                if(d-last>=2)++counts[d-1][last];
                last=d;
            }
        }
        int s=0;
        for(int d=1;d<=g.t;++d){
            for(int p=1;p<=g.t;++p)assert(counts[d][p]==slot[d][p]);
            s+=endingValue(d);
        }
        assert(s==score);
    }
    vector<Task> output()const{
        array<vector<pair<int,int>>,Q> demand;
        array<vector<pair<int,int>>,Q> inventory;
        for(int v=0;v<g.n;++v)if(v!=g.r){
            int p=1;
            for(Mask x=access[v]&~bit(1);x;x&=x-1){
                int q=low(x);
                if(q-p>=2)demand[q-1].emplace_back(p,v);
                p=q;
            }
        }
        for(int i=0;i<int(g.crops.size());++i)
            inventory[g.crops[i].d].emplace_back(g.crops[i].s,i);
        vector<Task> out;
        int exact=0;
        for(int d=2;d<=g.t;++d){
            auto &a=demand[d],&b=inventory[d];
            sort(a.begin(),a.end());sort(b.begin(),b.end());
            int i=0;
            for(auto [s,id]:b){
                if(i>=int(a.size()))break;
                if(a[i].first>s)continue;
                auto [p,v]=a[i++];out.push_back({id,v,p});exact+=d-s+1;
            }
        }
        assert(exact==score);
        return out;
    }
};
struct Search {
    State s;
    Xor rng;
    vector<int> leaves,nodes;
    array<vector<int>,V> children,sub;
    int n,t;
    explicit Search(const Grid& g):s(g),n(g.n),t(g.t){
        const auto& tr=s.tree[0];
        for(int v:tr.order)if(v!=g.r)children[tr.parent[v]].push_back(v);
        auto walk=[&](auto&& self,int u)->void{
            if(u!=g.r)nodes.push_back(u);
            if(children[u].empty()&&u!=g.r)leaves.push_back(u);
            sub[u].push_back(u);
            for(int v:children[u]){
                self(self,v);
                sub[u].insert(sub[u].end(),sub[v].begin(),sub[v].end());
            }
        };
        walk(walk,g.r);
    }
    Request calendar(int period,int bias,bool dispersal=false){
        Request v;
        for(int i=0;i<int(leaves.size());++i){
            const int u=leaves[i];
            const int off=(dispersal?rng.take(period):((i*period)/int(leaves.size())+bias)%period);
            for(int d=2+off;d<=t;d+=period)v.own[u]|=bit(d);
        }
        return v;
    }
    int randomOwned(int u){
        Mask z=s.curr.own[u];
        int cnt=popcount(uint64_t(z))+popcount(uint64_t(z>>64));
        if(!cnt)return -1;
        for(int k=rng.take(cnt);k--;z&=z-1){}
        return low(z);
    }
    void propose(int mode,vector<Edit>& edits){
        const int v=(rng.take(7)==0?nodes[rng.take(nodes.size())]:leaves[rng.take(leaves.size())]);
        int action=rng.take(100),x=randomOwned(v);
        if(mode>=2&&action<17){
            int d=2+rng.take(t-1);s.setRoute(d,rng.take(MODE),&edits);
            return;
        }
        if(mode>=1&&action>=17&&action<40){
            int a=v;
            for(int steps=1+rng.take(4);steps--&&s.tree[0].parent[a]!=s.g.r;)
                a=s.tree[0].parent[a];
            if(sub[a].size()>80)a=v;
            if(x<0)x=2+rng.take(t-1);
            const int shift=(rng.take(2)?-1:1)*(1+rng.take(4));
            const int lo=max(2,x-rng.take(3)),hi=min(t,x+rng.take(3));
            for(int u:sub[a]){
                Mask z=s.curr.own[u];
                for(int d=lo;d<=hi;++d)if(z&bit(d)){
                    int e=d+shift;
                    if(e<2||e>t||(z&bit(e)))continue;
                    s.setTerm(u,d,false,&edits);s.setTerm(u,e,true,&edits);
                }
            }
            return;
        }
        if(x<0||action>=88){
            int d=2+rng.take(t-1);
            s.setTerm(v,d,true,&edits);
        }else if(action>=80){
            s.setTerm(v,x,false,&edits);
        }else{
            const int delta=(rng.take(2)?-1:1)*(1+rng.take(action<67?4:11));
            int y=x+delta;
            if(y>=2&&y<=t&&!(s.curr.own[v]&bit(y))){
                s.setTerm(v,x,false,&edits);s.setTerm(v,y,true,&edits);
            }
        }
    }
    vector<Task> run(int ms,int mode,bool instrumentation){
        if(nodes.empty()||t<2)return {};
        Clock::time_point start=Clock::now();
        Request best;
        int value=-1,starts=0;
        for(int period:{8,10,12,14,17,20})for(int bias:{0,3}){
            s.load(calendar(period,bias));
            if(s.score>value){value=s.score;best=s.curr;}
            ++starts;
        }
        s.load(best);
        int initial=value,steps=0,trials=0,accepted=0,updates=0,route=0;
        const int fixed=ms<0?-ms:0;
        vector<Edit> edits;edits.reserve(240);
        double progress=0,temp=28;
        const int cap=ms>0?ms:1;
        if(!fixed && ms==0)progress=1;
        for(;progress<1;++steps){
            if((steps&63)==0){
                progress=fixed? double(steps)/fixed :
                  chrono::duration<double,milli>(Clock::now()-start).count()/cap;
                if(progress>=1|| (fixed&&steps>=fixed))break;
                temp=24*pow(0.035,max(0.0,progress));
            }
            if(fixed&&steps>=fixed)break;
            edits.clear();
            int old=s.score;
            propose(mode,edits);
            if(edits.empty())continue;
            ++trials;
            const int delta=s.refresh();
            if(delta>=0||rng.unit()<exp(delta/temp)){
                ++accepted;
                route+=edits[0].v<0;
                if(s.score>value){value=s.score;best=s.curr;++updates;}
            } else s.rollback(edits,old);
            if(instrumentation&&(steps&127)==0)s.audit();
        }
        s.load(best);s.audit();
        assert(s.score==value);
        cerr<<"season mode="<<mode<<" initial="<<initial<<" area="<<s.score
            <<" starts="<<starts<<" steps="<<steps<<" trials="<<trials
            <<" accepted="<<accepted<<" best_updates="<<updates<<" route_kept="<<route
            <<" changed="<<s.cellChanges<<" date_updates="<<s.evalDates<<" leaves="<<leaves.size()<<"\n";
        return s.output();
    }
};
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Grid g;if(!g.read())return 1;
    const int ms=argc>1?stoi(argv[1]):500;
    const int mode=argc>2?stoi(argv[2]):2;
    const bool audit=argc>3;
    if(mode<0||mode>2)return 2;
    Search solver(g);
    auto out=solver.run(ms,mode,audit);
    cout<<out.size()<<"\n";
    for(auto [id,v,p]:out)cout<<id+1<<" "<<v/g.w<<" "<<v%g.w<<" "<<p<<"\n";
}

#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "../library/regional-permutation.hpp"
namespace {
using namespace std;
using namespace regional_permutation;
constexpr int W=4;
constexpr uint32_t inf=1000000000;
struct E{int u,v,w;};
struct Arc{int v;uint32_t w;};
struct Radix{
    using Key=pair<uint32_t,int>;
    array<vector<Key>,32> a;
    uint32_t lower=0;int num=0;
    void clear(){for(auto& x:a)x.clear();lower=0;num=0;}
    void push(uint32_t k,int i){assert(k>=lower);a[bit_width(k^lower)].emplace_back(k,i);++num;}
    Key pop(){
        if(a[0].empty()){
            int s=1;while(a[s].empty())++s;
            uint32_t lo=UINT_MAX;
            for(auto [k,_]:a[s])lo=min(lo,k);
            lower=lo;
            for(auto v:a[s]){const int j=bit_width(v.first^lower);assert(j<s);a[j].push_back(v);}
            a[s].clear();
        }
        auto q=a[0].back();a[0].pop_back();--num;return q;
    }
};
struct Score {I all=INF,sample=INF;int dijk=0;};
struct Cost {
    int n,m,days,k;
    vector<E> e;vector<int> old;
    vector<pair<int,int>> pxy;
    vector<int> root_hit,offset,last;
    vector<Arc> graph;
    vector<uint32_t> ds;
    Radix q;
    bool read(const string& i,const string& o) {
        ifstream in(i),out(o);
        if(!(in>>n>>m>>days>>k))return false;
        assert(n<=1000&&5<=days&&days<=30&&m<=3000);
        e.resize(m);old.resize(m);pxy.resize(n);
        for(int j=0;j<m;++j){auto& a=e[j];in>>a.u>>a.v>>a.w;--a.u;--a.v;out>>old[j];--old[j];assert(0<=old[j]&&old[j]<days);}
        for(auto& p:pxy)in>>p.first>>p.second;
        root_hit.resize(n);offset.resize(n+1);last.resize(n);graph.resize(2*m);ds.resize(n);
        return bool(in)&&bool(out);
    }
    void mark(){
        auto center=[&](int a){auto [x,y]=pxy[a];return (x-500)*(x-500)+(y-500)*(y-500);};
        int f=0;for(int j=1;j<n;++j)if(center(j)<center(f))f=j;
        vector<int> near(n,1<<29),parent(n,-1),root;
        for(int t=0;t<8;++t){
            root.push_back(f);
            auto [x,y]=pxy[f];
            for(int j=0;j<n;++j){auto [a,b]=pxy[j];int z=(x-a)*(x-a)+(y-b)*(y-b);
                if(z<near[j])near[j]=z,parent[j]=f;
            }
            f=int(max_element(near.begin(),near.end())-near.begin());
        }
        for(int i:parent)++root_hit[i];
    }
    template<class Closed> Score eval(Closed closed){
        fill(offset.begin(),offset.end(),0);
        for(int j=0;j<m;++j)if(!closed(j)){auto [u,v,w]=e[j];++offset[u+1];++offset[v+1];}
        partial_sum(offset.begin(),offset.end(),offset.begin());
        copy_n(offset.begin(),n,last.begin());
        for(int j=0;j<m;++j)if(!closed(j)){auto [u,v,w]=e[j];graph[last[u]++]={v,uint32_t(w)};graph[last[v]++]={u,uint32_t(w)};}
        I a=0,b=0;
        for(int s=0;s<n;++s){
            if(s==n-1&&!root_hit[s])break;
            q.clear();fill(ds.begin(),ds.end(),inf);
            ds[s]=0;q.push(0,s);
            while(q.num){
                auto [d,u]=q.pop();
                if(d!=ds[u])continue;
                for(int j=offset[u];j<offset[u+1];++j){
                    const auto [v,w]=graph[j];
                    if(d+w<ds[v]){ds[v]=d+w;q.push(ds[v],v);}
                }
            }
            if(s==0&&std::find(ds.begin(),ds.end(),inf)!=ds.end())return {INF,INF,1};
            for(int j=s+1;j<n;++j)a+=ds[j];
            if(root_hit[s])b+=I(root_hit[s])*std::accumulate(ds.begin(),ds.end(),0LL);
        }
        return {a,b,n};
    }
    long long official(I total,I ref)const{
        I scaled=int64_t(n)*(n-1)/2*days;
        return I((__int128(2000)*(total-days*ref)+scaled)/(2*scaled));
    }
};

vector<int> make_order(const Cost& m,const vector<unsigned char>& inner,const array<int,W>& days,
                      const Swap<W>& pick){
    auto out=m.old;
    vector<int> loc(m.days,-1);
    for(int j=0;j<W;++j)loc[days[pick[j]]]=days[j];
    vector<int> load(m.days);
    for(int a=0;a<m.m;++a){
        if(inner[a]&&loc[out[a]]>=0)out[a]=loc[out[a]];
        assert(++load[out[a]]<=m.k);
    }
    return out;
}
void write(const string& name,const vector<int>& out){
    ofstream f(name);assert(f);
    for(int i=0;i<int(out.size());++i)f<<out[i]+1<<(i+1==int(out.size())?'\n':' ');
}
}
int main(int argc,char** argv){
    using namespace std;
    if(argc!=4)return 1;
    Cost m;if(!m.read(argv[1],argv[2]))return 2;m.mark();
    const auto ref=m.eval([](int){return false;});
    vector<Score> baseline(m.days);
    I total=0;
    vector<int> full_load(m.days);
    for(int d:m.old)++full_load[d];
    for(int d=0;d<m.days;++d){
        baseline[d]=m.eval([&](int j){return m.old[j]==d;});
        assert(baseline[d].all!=INF);total+=baseline[d].all;
    }
    const std::string file=argv[3];
    I exact_delta=0,step_delta=0,local_delta=0,sample_truth=0,sample_delta=0;
    vector<int> best=m.old,step=m.old,local=m.old,approx=m.old;
    int idx_exact=-1,idx_sample=-1;
    for(int region=0;region<4;++region){
        vector<pair<int,int>> pos(m.m);
        for(int i=0;i<m.m;++i){
            auto [u,v,w]=m.e[i];
            auto [x0,y0]=m.pxy[u];auto [x1,y1]=m.pxy[v];
            int x=x0+x1,y=y0+y1;
            int code=region==0?x:region==1?y:region==2?x+y:x-y;
            pos[i]={code,i};
        }
        sort(pos.begin(),pos.end());
        vector<unsigned char> inner(m.m,0);
        const int starts[4]={18,25,40,24};
        int from=m.m*starts[region]/100,to=m.m*(starts[region]+34)/100;
        vector<int> inside_load(m.days);
        for(int r=from;r<to;++r){const int e=pos[r].second;inner[e]=1;++inside_load[m.old[e]];}
        vector<int> chosen;
        for(int i=0;i<m.days;++i)if(inside_load[i]>=3)chosen.push_back(i);
        stable_sort(chosen.begin(),chosen.end(),[&](int x,int y){return baseline[x].all>baseline[y].all;});
        if(chosen.size()<W)continue;
        array<int,W> days;
        copy_n(chosen.begin(),W,days.begin());
        Matrix<W> full,rough;
        int invalid_capacity=0,invalid_graph=0,trials=0,dijk=0;
        for(int r=0;r<W;++r)for(int j=0;j<W;++j){
            const int d=days[r],s=days[j];
            if(r==j){
                full[r][j]=baseline[d].all;rough[r][j]=baseline[d].sample;continue;
            }
            if(full_load[d]-inside_load[d]+inside_load[s]>m.k){
                ++invalid_capacity;full[r][j]=rough[r][j]=INF;continue;
            }
            auto z=m.eval([&](int e){return inner[e]?m.old[e]==s:m.old[e]==d;});
            ++trials;dijk+=z.dijk;invalid_graph+=z.all==INF;
            full[r][j]=z.all;rough[r][j]=z.sample;
        }
        const auto same=regional_permutation::identity<W>();
        const I capital=cost<W>(full,same),hist=cost<W>(rough,same);
        const auto one=local_pair<W>(full,false),hc=local_pair<W>(full,true);
        const auto got=exact<W>(full),estimated=exact<W>(rough);
        const I seen_truth=cost<W>(full,estimated.p);
        int moved=0,cl=largest_cycle<W>(got.p);
        for(int r=0;r<W;++r)if(got.p[r]!=r)moved+=inside_load[days[got.p[r]]];
        cout<<"R "<<region<<' '<<to-from<<' '<<invalid_capacity<<' '<<invalid_graph<<' '<<trials<<' '<<dijk<<' '
            <<one.val-capital<<' '<<hc.val-capital<<' '<<got.val-capital<<' '
            <<estimated.val-hist<<' '<<seen_truth-capital<<' '<<moved<<' '<<cl;
        for(int a:days)cout<<' '<<a+1;cout<<'\n';
        if(one.val-capital<step_delta){step=make_order(m,inner,days,one.p);step_delta=one.val-capital;}
        if(hc.val-capital<local_delta){local=make_order(m,inner,days,hc.p);local_delta=hc.val-capital;}
        if(got.val-capital<exact_delta){best=make_order(m,inner,days,got.p);exact_delta=got.val-capital;idx_exact=region;}
        if(estimated.val-hist<sample_delta){
            approx=make_order(m,inner,days,estimated.p);sample_delta=estimated.val-hist;
            sample_truth=seen_truth-capital;idx_sample=region;
        }
    }
    cout<<"FINAL "<<m.official(total,ref.all)<<' '<<m.official(total+step_delta,ref.all)<<' '
        <<m.official(total+local_delta,ref.all)<<' '<<m.official(total+exact_delta,ref.all)<<' '
        <<m.official(total+sample_truth,ref.all)<<' '<<idx_exact<<' '<<idx_sample<<'\n';
    write(file+".pair",step);write(file+".hill",local);write(file+".cycle",best);write(file+".sample",approx);
    return 0;
}

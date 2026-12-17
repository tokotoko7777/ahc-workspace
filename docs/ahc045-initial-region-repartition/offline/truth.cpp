// DIAGNOSTIC ONLY. Reads private true positions from generated official cases.
// It is never linked into, or used as a data source by, the interactive solver.
#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
using V=vector<int>;using Groups=vector<V>;using P=pair<int,int>;
struct DSU{
    V p;explicit DSU(int n):p(n,-1){}
    int root(int a){return p[a]<0?a:p[a]=root(p[a]);}
    bool add(int a,int b){a=root(a);b=root(b);if(a==b)return false;
        if(p[a]>p[b])swap(a,b);p[a]+=p[b];p[b]=a;return true;}
};
struct Work{
    const int n,m;
    const vector<P>& xy;
    const V& sz;
    vector<uint16_t> d;
    vector<V> nearest;
    uint64_t rng=0x7635ba893db71f00ULL;
    int attempts=0,changes=0,complex_moves=0;
    int64_t relax=0;
    Work(const vector<P>& co,const V& sizes):n(co.size()),m(sizes.size()),xy(co),sz(sizes),d(n*n),nearest(n){
        for(int a=0;a<n;++a) for(int b=0;b<a;++b){
            int dx=xy[a].first-xy[b].first,dy=xy[a].second-xy[b].second;
            d[a*n+b]=d[b*n+a]=uint16_t(sqrt(double(dx*dx+dy*dy)));
        }
        V S(n);iota(S.begin(),S.end(),0);
        for(int a=0;a<n;++a) {
            auto v=S;int K=min(32,n);
            partial_sort(v.begin(),v.begin()+K,v.end(),[&](int x,int y){return pair{d[a*n+x],x}<pair{d[a*n+y],y};});
            v.resize(K);nearest[a]=move(v);
        }
    }
    unsigned pick(unsigned mod){rng^=rng<<13;rng^=rng>>7;rng^=rng<<17;return (rng>>1)%mod;}
    int64_t lower()const {
        struct E{uint16_t w,a,b;bool operator<(const E& o)const{return tie(w,a,b)<tie(o.w,o.a,o.b);}};
        vector<E> es;es.reserve(n*(n-1)/2);
        for(int a=0;a<n;++a)for(int b=0;b<a;++b)es.push_back({d[a*n+b],uint16_t(a),uint16_t(b)});
        sort(es.begin(),es.end());
        DSU s(n); int left=n-m;int64_t ans=0;
        for(auto e:es)if(left&&s.add(e.a,e.b)){ans+=e.w;if(!--left)break;}
        assert(left==0);return ans;
    }
    int eval(const V& s){
        int k=s.size();assert(k>=1);if(k==1)return 0;
        relax+=int64_t(k)*k;
        // A fixed full-evaluation kernel. True solver has no contest time claims.
        array<uint16_t,800> best;array<unsigned char,800> used;
        fill_n(best.begin(),k,uint16_t(65000));fill_n(used.begin(),k,0);best[0]=0;
        int t=0;
        for(int j=0;j<k;++j){
            int at=-1;
            for(int u=0;u<k;++u)if(!used[u]&&(at<0||best[u]<best[at]))at=u;
            t+=best[at];used[at]=1;
            auto w=&d[n*s[at]];
            for(int u=0;u<k;++u)if(!used[u])best[u]=min(best[u],w[s[u]]);
        }
        return t;
    }
    int64_t cost(const Groups& g){int64_t t=0;for(const auto& s:g)t+=eval(s);return t;}
    void assertPartition(const Groups& s)const{
        assert(int(s.size())==m);vector<unsigned char> covered(n);
        for(int i=0;i<m;++i){
            assert(int(s[i].size())==sz[i]);
            for(int j:s[i]){assert(0<=j&&j<n&&!covered[j]);covered[j]=1;}
        }
        assert(std::count(covered.begin(),covered.end(),1)==n);
    }
    static int64_t projection(P v,int k){
        const auto [x,y]=v;
        constexpr int a[]={1,0,1,1,2,2,1,1},b[]={0,1,1,-1,1,-1,2,-2};
        return a[k]*int64_t(x)+b[k]*int64_t(y);
    }
    Groups construction(int kind){
        V all(n),slots(m);iota(all.begin(),all.end(),0);iota(slots.begin(),slots.end(),0);
        Groups res(m);
        if(kind%4==0)sort(slots.begin(),slots.end(),[&](int a,int b){return pair{sz[a],a}<pair{sz[b],b};});
        else if(kind%4==1)sort(slots.begin(),slots.end(),[&](int a,int b){return pair{-sz[a],a}<pair{-sz[b],b};});
        else for(int i=m;i>1;--i)swap(slots[i-1],slots[pick(i)]);
        auto build=[&](auto&& rec,int li,int ri,int gl,int gr,int depth)->void{
            if(gl+1==gr){res[slots[gl]]=V(all.begin()+li,all.begin()+ri);return;}
            int total=ri-li,taken=0,half=gl;
            while(half+1<gr && (half==gl||abs(2*(taken+sz[slots[half]])-total)<=abs(2*taken-total))){
                taken+=sz[slots[half++]];
            }
            assert(half>gl&&half<gr&&taken>0&&taken<total);
            int dir=0;int64_t best=-1;
            for(int j=0;j<8;++j){
                if((kind/4)%3==1&&((j+depth)%2==0))continue;
                if((kind/4)%3==2&&((j+depth)%2==1))continue;
                int64_t lo=1LL<<32,hi=-lo;
                for(int i=li;i<ri;++i){
                    auto x=projection(xy[all[i]],j);lo=min(lo,x);hi=max(hi,x);
                }
                constexpr int den[]={10,10,14,14,22,22,22,22};
                int64_t spread=(hi-lo)*100/den[j];
                if(spread>best)best=spread,dir=j;
            }
            auto less=[&](int a,int b){return pair{projection(xy[a],dir),a}<pair{projection(xy[b],dir),b};};
            nth_element(all.begin()+li,all.begin()+li+taken,all.begin()+ri,less);
            rec(rec,li,li+taken,gl,half,depth+1);rec(rec,li+taken,ri,half,gr,depth+1);
        };
        build(build,0,n,0,m,0);return res;
    }
    void swaps(Groups& g,int trials,int64_t work){
        V own(n),index(n),price(m);for(int k=0;k<m;++k){
            price[k]=eval(g[k]);
            for(int j=0;j<int(g[k].size());++j)own[g[k][j]]=k,index[g[k][j]]=j;
        }
        auto end=relax+work;
        for(int i=0;i<trials&&relax<end;++i){
            int a=pick(n),A=own[a];int b=-1;
            if(i%5==0)b=pick(n);
            else for(int k=0;k<8;++k){int x=nearest[a][pick(nearest[a].size())];if(own[x]!=A){b=x;break;}}
            if(b<0||A==own[b])continue;
            int B=own[b];
            if(sz[A]==1&&sz[B]==1)continue;
            ++attempts;
            swap(g[A][index[a]],g[B][index[b]]);
            int x=eval(g[A]),y=eval(g[B]);
            if(x+y<price[A]+price[B]){
                price[A]=x;price[B]=y;swap(own[a],own[b]);swap(index[a],index[b]);++changes;
            }else swap(g[A][index[a]],g[B][index[b]]);
        }
    }
    void repartition(Groups& g,int trials,int64_t work){
        V own(n),price(m);
        for(int i=0;i<m;++i){price[i]=eval(g[i]);for(int a:g[i])own[a]=i;}
        auto end=relax+work;
        for(int z=0;z<trials&&relax<end;++z){
            int x=pick(n),A=own[x]; V gs={A},nodes;
            for(int j=0;j<24&&gs.size()<size_t(2+int(z%3==0));++j){
                int y=nearest[x][pick(nearest[x].size())],b=own[y];
                if(find(gs.begin(),gs.end(),b)==gs.end())gs.push_back(b);
            }
            if(gs.size()<2)continue;
            int before=0;
            for(int g0:gs){nodes.insert(nodes.end(),g[g0].begin(),g[g0].end());before+=price[g0];}
            if(before==0)continue;
            int best=before;Groups proposal;
            auto save=[&](Groups other){
                int now=0;for(auto& l:other)now+=eval(l);
                if(now<best){best=now;proposal=move(other);}
            };
            // Exact local regrouping when the whole two-group region is small.
            if(gs.size()==2&&nodes.size()<=12){
                const int k=nodes.size(),full=(1<<k)-1;
                Groups p(2);
                for(int s=1;s<full;++s)if(popcount(unsigned(s))==sz[gs[0]]){
                    p[0].clear();p[1].clear();
                    for(int i=0;i<k;++i)p[((s>>i)&1)^1].push_back(nodes[i]);
                    save(p);
                }
            }else{
                V perm(gs.size());iota(perm.begin(),perm.end(),0);
                const int start=pick(8);
                for(int p=0;p<4&&relax<end;++p){
                    int axis=(start+p*3)%8;
                    sort(nodes.begin(),nodes.end(),[&](int a,int b){return pair{projection(xy[a],axis),a}<pair{projection(xy[b],axis),b};});
                    iota(perm.begin(),perm.end(),0);
                    do{
                        Groups other(gs.size());auto it=nodes.begin();
                        for(int i:perm){auto end0=it+sz[gs[i]];other[i]=V(it,end0);it=end0;}
                        save(move(other));
                    }while(next_permutation(perm.begin(),perm.end())&&relax<end);
                }
            }
            if(proposal.empty())continue;
            ++complex_moves;
            for(int i=0;i<int(gs.size());++i){
                int k=gs[i];g[k]=move(proposal[i]);price[k]=eval(g[k]);for(int u:g[k])own[u]=k;
            }
        }
    }
};
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc==3);
    ifstream in(argv[1]),trace(argv[2]);assert(in&&trace);
    int n,m,q,l,w;
    in>>n>>m>>q>>l>>w;
    assert(1<=n&&n<=800&&1<=m&&m<=n);
    V sizes(m);for(int& x:sizes)in>>x;
    for(int a=0,x;a<n*4;++a)in>>x;
    vector<P> xy(n);for(auto& [x,y]:xy){assert(bool(in>>x>>y));}
    string line;
    while(getline(trace,line)&&line!="!"){}
    assert(line=="!");
    Groups old(m);
    for(int i=0;i<m;++i){
        old[i].resize(sizes[i]);
        for(int& a:old[i])assert(bool(trace>>a));
        for(int j=1,a,b;j<sizes[i];++j){assert(bool(trace>>a>>b));}
    }
    Work work(xy,sizes);
    work.assertPartition(old);
    const int64_t free=work.lower(),fixed=work.cost(old);
    vector<int> old_sections(m);for(int i=0;i<m;++i)old_sections[i]=work.eval(old[i]);
    auto best=old;
    int64_t bestv=fixed;
    auto keep=[&](Groups g){
        int64_t c=work.cost(g);if(c<bestv){bestv=c;best=move(g);}
    };
    for(int i=0;i<24;++i)keep(work.construction(i));
    const auto starting=bestv;
    work.swaps(best,34000,58'000'000);
    const auto after_single=work.cost(best);
    work.repartition(best,min(3200,50*m),112'000'000);
    const auto after_block=work.cost(best);
    work.swaps(best,34000,60'000'000);
    work.assertPartition(best);
    const auto fin=work.cost(best);
    assert(free<=fin&&fin<=after_block&&after_block<=after_single&&after_single<=starting&&starting<=fixed);
    cout<<free<<' '<<fixed<<' '<<starting<<' '<<after_single<<' '<<after_block<<' '<<fin<<' '<<work.attempts<<' '<<work.changes<<' '<<work.complex_moves<<' '<<work.relax<<'\n';
    for(int z:old_sections)cout<<z<<' ';cout<<'\n';
    for(const auto& s:best){for(int a:s)cout<<a<<' ';cout<<'\n';}
}

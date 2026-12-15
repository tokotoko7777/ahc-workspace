#ifndef AHC054_SPLICE
#define AHC054_SPLICE 1
#endif
#ifndef AHC054_EPOCHS
#define AHC054_EPOCHS 30
#endif
#ifndef AHC054_SPLICE_KEEP
#define AHC054_SPLICE_KEEP 12
#endif
#ifndef AHC054_RISK
#define AHC054_RISK 0
#endif
#ifndef AHC054_TIME_SPLICE
#define AHC054_TIME_SPLICE 72
#endif
#ifndef AHC054_SPLICE_STATS
#define AHC054_SPLICE_STATS 0
#endif
#ifndef AHC054_LAYER
#define AHC054_LAYER 0
#endif
#ifndef AHC054_SPLICE_CONFIRM
#define AHC054_SPLICE_CONFIRM 0
#endif
namespace splice54{
using Path=vector<int>;
constexpr int INF=2000;
struct Range{int lo=INF,hi=-1,at=-1;};
Range join(Range a,Range b){return {min(a.lo,b.lo),max(a.hi,b.hi),-1};}
bool permits(Range q,int l,int r){return q.lo>=l&&q.hi<=r;}
struct Span{int a,b,l,r; bool operator==(const Span&)const=default;};
struct Touch{
    vector<int> at,donorAt;
    vector<Range> room;
    vector<vector<Range>> table;
    Touch(const Problem&p,const Path& full,const Path& donor):at(p.n*p.n,-1),room(donor.size()){
        for(int i=0;i<int(full.size());++i)at[full[i]]=i;
        for(int i=0;i<int(donor.size());++i){
            const int v=donor[i];auto &t=room[i];t.at=at[v];
            for(int u:p.adj[v])if(at[u]>=0)t.lo=min(t.lo,at[u]),t.hi=max(t.hi,at[u]);
            if(t.at>=0){t.lo=min(t.lo,t.at);t.hi=max(t.hi,t.at);donorAt.push_back(i);}
        }
        table.push_back(room);
        for(int k=1;(1<<k)<=int(room.size());++k){
            table.emplace_back(room.size()-(1<<k)+1);
            for(int l=0;l<int(table.back().size());++l)table[k][l]=join(table[k-1][l],table[k-1][l+(1<<(k-1))]);
        }
    }
    bool fast(Span s)const {
        const auto[a,b,l,r]=s;
        int m=abs(r-l),u=l<r?1:-1;
        if(a>=b||m<2)return false;
        if(m==2)return permits(room[l+u],a,b)&&room[l+u].at!=a&&room[l+u].at!=b;
        if(!permits(room[l+u],a,b-1)||!permits(room[r-u],a+1,b))return false;
        if(m<=3)return true;
        int f=min(l,r)+2,t=max(l,r)-2,k=bit_width(unsigned(t-f+1))-1;
        return permits(join(table[k][f],table[k][t-(1<<k)+1]),a+1,b-1);
    }
    bool slow(const Problem&p,const Path& donor,Span s)const {
        const auto[a,b,l,r]=s;
        if(a>=b||abs(r-l)<2)return false;
        const int u=l<r?1:-1;
        for(int i=l+u;i!=r;i+=u){
            const int v=donor[i];
            if(at[v]>=0&&(at[v]<=a||at[v]>=b))return false;
            for(int w:p.adj[v])if(at[w]>=0&&(at[w]<=a||at[w]>=b)){
                if(!(i==l+u&&at[w]==a)&&!(i==r-u&&at[w]==b))return false;
            }
        }
        return true;
    }
};
struct Stats{int spans=0,valid=0,created=0,extra=0,used=0,chosen=0,early=0,late=0,stand=0,score=0;};
Stats st;
Path inject(const Path& p,const Path& donor,Span s){
    const auto [a,b,l,r]=s;int u=l<r?1:-1;Path q(p.begin(),p.begin()+a+1);
    for(int i=l+u;i!=r;i+=u)q.push_back(donor[i]);
    q.insert(q.end(),p.begin()+b,p.end());return q;
}
bool induced(const Problem&p,const Path& q){
    vector<int> visited(p.n*p.n,-1);
    if(q.empty()||q.front()!=p.start||q.back()!=p.goal)return false;
    for(int i=0;i<int(q.size());++i){
        int v=q[i];if(visited[v]>=0||!p.empty[v])return false;
        int c=0;for(int x:p.adj[v])if(visited[x]>=0){++c;if(visited[x]!=i-1)return false;}
        if(c!=(i!=0))return false;
        visited[v]=i;
    }
    return true;
}
uint64_t path_hash(const Path&p){
    uint64_t h=1;for(int v:p)h=h*1000000007U+v+1;return h;
}
int gate_field(const Problem&p,const Path&q){
    vector<int> id(p.n*p.n,-1);
    for(int i=0;i<int(q.size());++i)id[q[i]]=i;
    int shadow=q.size(),g=0;
    for(int d:{1,p.n,-1,-p.n})for(int v=p.goal+d,prev=p.goal;
        0<=v&&v<int(id.size())&&abs(v/p.n-prev/p.n)+abs(v%p.n-prev%p.n)==1;prev=v,v+=d){
        if(id[v]<0)break;
        shadow=min(shadow,id[v]);
    }
    for(int v=0;v<int(id.size());++v)if(id[v]<0){
        int a=INF,b=-1;
        for(int u:p.adj[v])if(id[u]>=0)a=min(a,id[u]),b=max(b,id[u]);
        if(b-a>=max(12,int(q.size()/8)))g+=b-a;
    }
    return min(g,35000)/4+shadow*8+int(q.size())*7;
}
struct Family{Path q;int rnk,k,d;uint64_t signature;int type=0;};
struct Trial{
    int rank,i,j;Span span;
    auto key()const{return tuple(rank,i,j,span.a,span.b,span.l,span.r);}
};
vector<Family> combine(const Problem& p,const Path& longest,const vector<Path>& input,Clock::time_point end,bool fast=true){
    vector<Path> basis{longest};
    unordered_set<uint64_t> originals;
    for(auto& q:input)originals.insert(path_hash(q));
    originals.insert(path_hash(longest));
    vector<int> ix(input.size());iota(ix.begin(),ix.end(),0);
    stable_sort(ix.begin(),ix.end(),[&](int a,int b){return input[a].size()>input[b].size();});
    vector<vector<char>> sig;
    vector<char> m(p.n*p.n);for(int v:longest)m[v]=1;
    sig.push_back(m);
    for(int i:ix){
        const auto& q=input[i];if(q.size()*100<longest.size()*74||basis.size()>=9)break;
        fill(m.begin(),m.end(),0);for(int v:q)m[v]=1;
        bool good=true;
        for(const auto&s:sig){int dif=0;for(int j=0;j<int(m.size());++j)dif+=m[j]!=s[j];
            if(dif*8<int(longest.size())){good=false;break;}}
        if(good){sig.push_back(m);basis.push_back(q);}
    }
    vector<Trial> offers;
    for(int i=0;i<int(basis.size())&&Clock::now()<end;++i)for(int j=0;j<int(basis.size())&&Clock::now()<end;++j){
        if(i==j)continue;
        const auto& full=basis[i];const auto& donor=basis[j];Touch t(p,full,donor);
        int K=t.donorAt.size();
        for(int k=0;k<K;++k)for(int h=k+1;h<min(K,k+19);++h){
            int l=t.donorAt[k],r=t.donorAt[h],a=t.room[l].at,b=t.room[r].at;
            if(a>b)swap(a,b),swap(l,r);
            const int gone=b-a,in=abs(r-l),delta=in-gone,sz=int(full.size())+delta;
            if(gone<8||in<6||sz*100<int(longest.size())*73||abs(delta)<3
                ||(a==0&&b+1==int(full.size())))continue;
            ++st.spans;Span s{a,b,l,r};
            if(!(fast?t.fast(s):t.slow(p,donor,s)))continue;
            ++st.valid;
            const int rank=3*delta+2*min(in,gone)+((a*3+b*5+j*53)%91);
            offers.push_back({rank,i,j,s});
        }
    }
    int keep=min<int>(offers.size(),144);
    partial_sort(offers.begin(),offers.begin()+keep,offers.end(),[](const auto&a,const auto&b){return a.key()>b.key();});
    vector<Family> family;
    for(int i=0;i<keep&&Clock::now()<end;++i){
        const auto& z=offers[i];auto q=inject(basis[z.i],basis[z.j],z.span);auto h=path_hash(q);
        if(!originals.insert(h).second)continue;
        assert(induced(p,q));++st.created;
        int rank=gate_field(p,q)+2*z.rank;
        family.push_back({move(q),rank,z.span.a,z.span.b-z.span.a,h});
    }
    stable_sort(family.begin(),family.end(),[](auto&a,auto&b){return a.rnk>b.rnk;});
    vector<Family> win;vector<vector<char>> fs;
    for(auto& a:family){
        fill(m.begin(),m.end(),0);for(int v:a.q)m[v]=1;
        bool help=true;
        for(const auto&u:fs){
            int delta=0;for(int j=0;j<int(m.size());++j)delta+=m[j]!=u[j];
            if(delta*18<int(longest.size())){help=false;break;}
        }
        if(!help)continue;
        fs.push_back(m);win.push_back(move(a));
        if(win.size()>=AHC054_SPLICE_KEEP)break;
    }
    return win;
}
}

namespace residual54{
using namespace splice54;
struct Search{
    static constexpr int MAX=42*42;
    const Problem& p;
    int w,n;
    int16_t initial[MAX],mask[MAX],dd[MAX],q[MAX];
    int pad[MAX],rev[MAX];
    mt19937 rng{645192};
    explicit Search(const Problem& p):p(p),w(p.n+2),n(w*w){
        fill_n(initial,n,-2);
        for(int v=0;v<p.n*p.n;++v){pad[v]=(v/p.n+1)*w+v%p.n+1;rev[pad[v]]=v;if(p.empty[v])initial[pad[v]]=-1;}
    }
    void bfs(int g){
        memcpy(dd,mask,n*sizeof(*dd));dd[g]=0;q[0]=g;int back=1;
        for(int k=0;k<back;++k){
            const int x=q[k],d=dd[x]+1;
#define AHC054_RES(v) if(dd[v]==-1){dd[v]=d;q[back++]=v;}
            AHC054_RES(x-w) AHC054_RES(x+w) AHC054_RES(x-1) AHC054_RES(x+1)
#undef AHC054_RES
        }
    }
    Path grow(const Path& path,int a,int b,int style,Clock::time_point end) {
        const bool reverse=style&1;
        const int dest=pad[path[reverse?a:b]];
        int pos=pad[path[reverse?b:a]],old=-1;
        const array<int,4> delta={-w,w,-1,1};
        memcpy(mask,initial,n*sizeof(*mask));
        for(int j=0;j<int(path.size());++j)if(j<a||j>b){
            int v=pad[path[j]];mask[v]=-2;for(int d:delta)mask[v+d]=-2;
        }
        mask[pos]=mask[dest]=-1;
        Path route{rev[pos]};
        while(pos!=dest){
            if((route.size()&15)==0&&Clock::now()>=end)return {};
            int opt[4],sz=0;
            for(int d:delta)if(mask[pos+d]==-1)opt[sz++]=pos+d;
            if(find(opt,opt+sz,dest)!=opt+sz){route.push_back(rev[dest]);pos=dest;break;}
            mask[pos]=-2;
            for(int k=0;k<sz;++k)mask[opt[k]]=-2;
            bfs(dest);
            int best=-1,key=INT_MIN;
            for(int k=0;k<sz;++k){
                const int v=opt[k];int shortest=INT_MAX,c=0;
                for(int d:delta)if(dd[v+d]>=0){++c;shortest=min(shortest,int(dd[v+d]));}
                if(!c)continue;
                int z=(style%4<2?8:14)*shortest-18*c
                    +(style%3==1?28:-6)*(v-pos==pos-old)+int(rng()%87);
                if(z>key)key=z,best=v;
            }
            if(best<0)return {};
            old=pos;pos=best;route.push_back(rev[pos]);mask[pos]=-1;
        }
        if(reverse)ranges::reverse(route);
        assert(route.front()==path[a]&&route.back()==path[b]);return route;
    }
};
vector<Family> find_paths(const Problem& p,const Path& base,const vector<Path>& input,Clock::time_point end){
    vector<const Path*> sources{&base};
    vector<const Path*> order;
    for(const auto& q:input)if(q.size()>=base.size()*0.84)order.push_back(&q);
    stable_sort(order.begin(),order.end(),[](auto*x,auto*y){return x->size()>y->size();});
    unordered_set<uint64_t> seen{path_hash(base)};
    for(const auto *q:order)if(seen.insert(path_hash(*q)).second){
        sources.push_back(q);if(sources.size()==4)break;
    }
    Search S(p);
    for(const auto& q:input)seen.insert(path_hash(q));
    struct Pair{int i,j,score;};
    vector<vector<Pair>> choices;
    for(const auto* p0:sources){
        int s=p0->size();
        vector<Pair> b;
        if(s<15){choices.push_back({});continue;}
        for(int i=0;i+10<s;i+=max(1,s/70))for(int k:{12,24,37,59,85,129,179,235,350}){
            int j=i+k+(i%7);if(j>=s)continue;
            const int dx=abs((*p0)[i]%p.n-(*p0)[j]%p.n),dy=abs((*p0)[i]/p.n-(*p0)[j]/p.n);
            const int near=dx+dy;
            if(near<3)continue;
            int val=6*min(j-i,180)-5*near+int(S.rng()%440);
            if(i>int(s*0.8))val-=140;
            b.push_back({i,j,val});
        }
        stable_sort(b.begin(),b.end(),[](auto&a,auto&b){return a.score>b.score;});
        choices.push_back(move(b));
    }
    vector<Family> found;
    for(int trial=0;trial<100&&Clock::now()<end;++trial){
        int r=trial%sources.size();auto &tot=choices[r];
        if(tot.empty())continue;
        int i=(trial/sources.size()*7)%max(1,min(int(tot.size()),75));
        const auto [a,b,y]=tot[i];const auto& src=*sources[r];++st.extra;
        auto q=S.grow(src,a,b,trial,end);
        if(q.empty())continue;
        const auto route=inject(src,q,{a,b,0,int(q.size())-1});
        if(route.size()*100<base.size()*76)continue;
        auto h=path_hash(route);
        if(!seen.insert(h).second)continue;
        assert(induced(p,route));
        int rank=gate_field(p,route)+2*y+int(q.size())*5;
        found.push_back({route,rank,a,b-a,h,1});
    }
    stable_sort(found.begin(),found.end(),[](auto&a,auto&b){return a.rnk>b.rnk;});
    if(found.size()>AHC054_SPLICE_KEEP)found.resize(AHC054_SPLICE_KEEP);
    return found;
}
}

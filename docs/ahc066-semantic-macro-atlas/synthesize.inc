struct ProductSynthesis {
    const World& w;
    vector<array<int,4>> pred;
    vector<uint8_t> pred_count;
    vector<uint32_t> seen;
    vector<uint8_t> depth;
    vector<uint32_t> previous;
    uint32_t epoch=0;
    long long nodes=0,queries=0,found=0;
    explicit ProductSynthesis(const World& ww):w(ww),pred(w.V),pred_count(w.V),
        seen(size_t(w.V)*w.V),depth(size_t(w.V)*w.V),previous(size_t(w.V)*w.V){
        for(int i=0;i<w.V;++i)for(int a=0;a<3;++a){
            const int v=w.base[i][a];
            assert(pred_count[v]<4);
            pred[v][pred_count[v]++]=i;
        }
    }
    vector<int16_t> reverse_distance(int target)const{
        vector<int16_t> d(w.V,-1);
        array<int,1600> q;
        int head=0,tail=1;
        q[0]=target;d[target]=0;
        while(head<tail){
            const int v=q[head++];
            for(int j=0;j<pred_count[v];++j){
                int u=pred[v][j];
                if(d[u]<0){d[u]=d[v]+1;q[tail++]=u;}
            }
        }
        return d;
    }
    string solve(int a,int u,int b,int v,int maxdepth,int cap,Clock::time_point end) {
        ++queries;
        if(((u-a)&3)!=((v-b)&3))return {};
        const int state=a*w.V+b,dest=u*w.V+v;
        if(state==dest)return {};
        const auto x=reverse_distance(u),y=reverse_distance(v);
        if(max(x[a],y[b])>maxdepth)return {};
        ++epoch;
        struct Item {int f,h,id,d;};
        auto comparator=[](Item a,Item b){return tuple(a.f,a.h,a.id)>tuple(b.f,b.h,b.id);};
        priority_queue<Item,vector<Item>,decltype(comparator)> q(comparator);
        const int h=max(x[a],y[b]);
        q.push({h,h,state,0});seen[state]=epoch;depth[state]=0;
        int n=0;
        while(!q.empty()&&n<cap){
            if((n&63)==0&&Clock::now()>=end)break;
            const auto e=q.top();q.pop();
            if(depth[e.id]!=e.d)continue;
            ++n;++nodes;
            if(e.id==dest){
                string out;
                for(int s=dest;s!=state;s=previous[s]>>2)out+=CH[previous[s]&3];
                reverse(out.begin(),out.end());++found;return out;
            }
            if(e.d==maxdepth)continue;
            const int i=e.id/w.V,j=e.id%w.V;
            for(int d=0;d<3;++d){
                const int r=w.base[i][d],s=w.base[j][d],state=r*w.V+s,k=e.d+1,x0=max(x[r],y[s]);
                if(k+x0>maxdepth||(seen[state]==epoch&&depth[state]<=k))continue;
                seen[state]=epoch;depth[state]=k;previous[state]=(e.id<<2)|d;
                q.push({k+x0,x0,state,k});
            }
        }
        return {};
    }
};
vector<string> pair_synthesis(ProductSynthesis& p,const PoseTape& t,Clock::time_point end,uint32_t& seed){
    struct Entry{int i,j,n;};
    unordered_map<int,vector<Entry>> buckets;
    const int n=t.lit.size();
    for(int i=0;i<n;++i){
        const int pose=t.pose[i],d=pose%4,ax=pose/4%t.w.n,ay=pose/4/t.w.n;
        for(int j=i;j<min(i+17,n)&&t.lit[j]!='S';++j){
            if(j-i<5)continue;
            const int v=t.pose[j+1],x=v/4%t.w.n-ax,y=v/4/t.w.n-ay;
            const int fw=d==0?x:d==1?y:d==2?-x:-y;
            const int sideways=d==0?y:d==1?-x:d==2?-y:x;
            if(abs(fw)+abs(sideways)<=2)continue;
            const int key=(fw+20)*164+(sideways+20)*4+((v-pose)&3);
            auto& q=buckets[key];
            if(q.size()<10)q.push_back({i,j+1,j-i+1});
        }
    }
    vector<tuple<int,int,int,int,int>> pairs;
    for(auto& [_,bucket]:buckets)if(bucket.size()>1){
        int best=0;tuple<int,int,int,int,int> item;
        for(int i=0;i<int(bucket.size());++i)for(int j=0;j<i;++j){
            auto a=bucket[i],b=bucket[j];
            if(a.i<b.j&&b.i<a.j)continue;
            if(t.pose[a.i]==t.pose[b.i])continue;
            if(t.lit.compare(a.i,a.n,t.lit,b.i,b.n)==0)continue;
            const int merit=2*min(a.n,b.n)+min(3,abs(a.n-b.n));
            if(merit>best)best=merit,item={-merit,a.i,a.j,b.i,b.j};
        }
        if(best)pairs.push_back(item);
    }
    sort(pairs.begin(),pairs.end());
    vector<string> out;
    int tries=0;
    for(auto [_,a,u,b,v]:pairs){
        if(Clock::now()>=end||tries++>=26)break;
        const int len=max(u-a,v-b);
        string word=p.solve(t.pose[a],t.pose[u],t.pose[b],t.pose[v],min(22,len),4800,end);
        if(word.size()>=2)out.push_back(move(word));
    }
    // Also vary the access point from which the paired phrase starts or ends.
    if(out.size()>18)out.resize(18);
    return out;
}

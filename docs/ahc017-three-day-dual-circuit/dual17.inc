struct DualDayIndex {
    std::vector<std::pair<int,int>> faces;
    std::vector<std::vector<std::pair<int,int>>> adj;
    std::vector<int> seen,queue;
    int stamp=0;
    void build(const std::vector<Edge>& e,const std::vector<std::pair<int,int>>& xy){
        const int n=xy.size(),m=e.size();
        std::vector<std::vector<int>> outgoing(n);
        auto to=[&](int z){return (z&1)?e[z>>1].a:e[z>>1].b;};
        auto from=[&](int z){return to(z^1);};
        for(int i=0;i<2*m;++i)outgoing[from(i)].push_back(i);
        std::vector<int> next(2*m),face(2*m,-1);
        for(int v=0;v<n;++v){
            auto& a=outgoing[v];
            auto half=[](int x,int y){return y>0||(y==0&&x>0);};
            auto polar=[&](int i,int j){
                const auto [cx,cy]=xy[v];
                const auto [px,py]=xy[to(i)];
                const auto [qx,qy]=xy[to(j)];
                auto x=px-cx,y=py-cy,u=qx-cx,w=qy-cy;
                if(half(x,y)!=half(u,w))return half(x,y)>half(u,w);
                const int area=x*w-y*u;
                if(area)return area>0;
                // No overlaps in a valid straight-line embedding.
                return i<j;
            };
            std::sort(a.begin(),a.end(),polar);
            for(int i=0;i<int(a.size());++i)next[a[i]^1]=a[(i+int(a.size())-1)%a.size()];
        }
        int count=0;
        for(int k=0;k<2*m;++k)if(face[k]<0){
            int u=k;
            do{
                assert(face[u]<0);
                face[u]=count;u=next[u];
            }while(u!=k);
            ++count;
        }
        if(count!=m-n+2)return; // Use the original primal predicate on an invalid embedding.
        faces.resize(m);adj.resize(count);seen.resize(count);queue.resize(count);
        for(int i=0;i<m;++i){
            const int a=face[2*i],b=face[2*i+1];
            faces[i]={a,b};
            adj[a].emplace_back(b,i);adj[b].emplace_back(a,i);
        }
    }
    bool can_add(const std::vector<int>& visible,int d,int id){
        const auto [s,t]=faces[id];
        if(s==t)return false;
        ++stamp;seen[s]=stamp;queue[0]=s;int last=1;
        for(int j=0;j<last;++j)for(auto [v,e]:adj[queue[j]])
            if(e!=id&&visible[e]==d&&seen[v]!=stamp){
                if(v==t)return false;
                seen[v]=stamp;queue[last++]=v;
            }
        return true;
    }
};

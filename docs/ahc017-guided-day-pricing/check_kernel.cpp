#define AHC017_NO_MAIN
#include "candidate.cpp"
#include <set>
#include <queue>
int main(){
    std::mt19937 rand(170267);
    int accepted=0,rejected=0,connected=0,overlap=0,checked=0;
    for(int q=0;q<150;++q){
        Roads r;
        r.n=10+rand()%64;r.d=5+rand()%6;r.k=1000;
        std::set<std::pair<int,int>> seen;
        auto add=[&](int a,int b){
            if(a>b)std::swap(a,b);
            if(a!=b&&seen.emplace(a,b).second)r.e.push_back({a,b,1+int(rand()%16)});
        };
        for(int i=0;i<r.n;++i)add(i,(i+1)%r.n);
        for(int i=0;i<r.n*3;++i)add(rand()%r.n,rand()%r.n);
        r.m=r.e.size();Graph g(r);
        std::vector<int> dates(r.m);
        for(int& x:dates)x=rand()%r.d;
        Distances kernel(g,dates);
        auto ref=[&](int source,int d){
            std::vector<int> dist(r.n,INF_D);
            std::priority_queue<std::pair<int,int>,std::vector<std::pair<int,int>>,std::greater<>> heap;
            std::vector<std::vector<std::pair<int,int>>> arcs(r.n);
            for(int i=0;i<r.m;++i)if(dates[i]!=d){
                const auto e=r.e[i];arcs[e.a].emplace_back(e.b,e.w);arcs[e.b].emplace_back(e.a,e.w);
            }
            dist[source]=0;heap.emplace(0,source);
            while(!heap.empty()){
                auto [du,u]=heap.top();heap.pop();
                if(du!=dist[u])continue;
                for(auto [v,w]:arcs[u])if(du+w<dist[v]){dist[v]=du+w;heap.emplace(du+w,v);}
            }
            return dist;
        };
        int source=rand()%r.n;std::vector<Tree> trees(r.d);
        bool ok=true;
        for(int i=0;i<r.d;++i)ok&=kernel.initialize(trees[i],source,i);
        if(!ok)continue;
        for(int i=0;i<360;++i){
            int a=rand()%r.d,b=rand()%r.d;if(a==b)continue;
            int nn=1+rand()%3;
            std::vector<int> x,y;
            for(int id=0;id<r.m;++id){if(dates[id]==a)x.push_back(id);if(dates[id]==b)y.push_back(id);}
            if(std::min(x.size(),y.size())<size_t(nn))continue;
            std::shuffle(x.begin(),x.end(),rand);std::shuffle(y.begin(),y.end(),rand);
            for(int j=0;j<nn;++j){dates[x[j]]=b;dates[y[j]]=a;}
            Patch P[2];UpdateStats u;bool both=true;
            for(int j=0;j<2;++j){
                int d=j?b:a;
                auto& open=j?y:x;auto& close=j?x:y;
                auto& tr=trees[d];auto& p=P[j];
                bundle17::update(kernel,tr,d,open.data(),nn,close.data(),nn,p,u);
                auto expected=ref(source,d);
                bool target=std::find(expected.begin(),expected.end(),INF_D)==expected.end();
                assert(target==p.connected);both&=target;
                connected+=target;++checked;
                I64 sum=0;
                for(int v=0;v<r.n;++v){
                    assert(bundle17::view_dist(tr,p,v)==expected[v]);sum+=expected[v];
                    int e=bundle17::view_edge(tr,p,v);
                    if(v==source){assert(e==-1);continue;}
                    if(!target&&expected[v]==INF_D){assert(e==-1);continue;}
                    assert(e>=0&&dates[e]!=d);
                    auto t=r.e[e];assert((t.a==v||t.b==v)&&expected[t.a^t.b^v]+t.w==expected[v]);
                }
                assert(p.sum==sum);
                if(nn>=2){
                    int vs[3],n=0;
                    for(int k=0;k<nn;++k){auto e=g.e[close[k]];
                        if(tr.parent[e.a]==close[k])vs[n++]=e.a;
                        else if(tr.parent[e.b]==close[k])vs[n++]=e.b;
                    }
                    for(int j=0;j<n;++j)for(int k=j+1;k<n;++k)overlap+=tr.tin[vs[j]]<=tr.tin[vs[k]]&&tr.tin[vs[k]]<tr.tout[vs[j]];
                }
            }
            if(both&&rand()%3==0){
                ++accepted;kernel.commit(trees[a],P[0]);kernel.commit(trees[b],P[1]);
            }else{
                ++rejected;
                for(int j=0;j<nn;++j){dates[x[j]]=a;dates[y[j]]=b;}
                for(int d:{a,b}){auto rr=ref(source,d);assert(std::equal(rr.begin(),rr.end(),trees[d].dist));}
            }
        }
    }
    assert(checked>50000&&overlap>200&&connected<checked);
    std::cout<<"Independent full rebuild exact for "<<checked<<" day edits, "<<connected<<" connected, "<<overlap
       <<" nested invalidated intervals, "<<accepted<<" commits, "<<rejected<<" rollbacks.\n";
}

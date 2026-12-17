#include <random>
#define AHC045_UNIT
#include "incumbent.cpp"
#include "../library/integer-distance-axis-domain.hpp"
namespace multi_hub045 {
using G=std::vector<std::vector<int>>;
using Pos=std::array<int,2>;
using Turtle=std::vector<Pos>;
struct Target{int x,a,b;float merit;int owner;};
struct Window{std::vector<int> v;double value=0;};
int dist(const Turtle& t,int u,int v){
    auto p=t[u],q=t[v];return ahc045_axis::isqrt(ahc045_axis::sq(p[0]-q[0])+ahc045_axis::sq(p[1]-q[1]));
}
static Edges mst(const Turtle& t,const std::vector<int>& v){
    std::vector<std::tuple<int,int,int>> e;
    for(int a:v)for(int b:v)if(a<b)e.emplace_back(dist(t,a,b),a,b);
    std::sort(e.begin(),e.end());
    std::vector<int> p(v.size(),-1);
    auto root=[&](int x){while(p[x]>=0&&p[p[x]]>=0)x=p[x]=p[p[x]];return p[x]<0?x:p[x];};
    Edges result;
    for(auto [z,a,b]:e){
        int i=root(std::find(v.begin(),v.end(),a)-v.begin());
        int j=root(std::find(v.begin(),v.end(),b)-v.begin());
        if(i!=j){p[i]=j;result.emplace_back(a,b);}
    }
    return result;
}
struct Cuts{
    std::array<int,15> id{};
    int n=0;
    std::array<std::vector<std::pair<int,int>>,15> adj;
    int code(int a,int b)const{return std::min(a,b)*800+std::max(a,b);}
    int index(int v)const{return std::find(id.begin(),id.begin()+n,v)-id.begin();}
    Cuts(const std::vector<int>& v,const Edges& e){
        n=v.size();std::copy(v.begin(),v.end(),id.begin());
        for(auto [a,b]:e){
            int i=index(a),j=index(b),k=code(a,b);
            adj[i].emplace_back(j,k);adj[j].emplace_back(i,k);
        }
    }
    // 0 no witness, 1 edge xa is earlier, 2 edge xb earlier.
    int decide(const Target& t)const{
        int u=index(t.x),a=index(t.a),b=index(t.b);
        if(std::max({u,a,b})>=n)return 0;
        const int ea=code(t.x,t.a),eb=code(t.x,t.b);
        bool close_a=false,close_b=false;
        for(auto [x,f]:adj[u]){close_a|=x==a;close_b|=x==b;}
        if(close_a==close_b)return 0;
        const int goal=close_a?b:a,watch=close_a?ea:eb;
        bool found=false;
        auto search=[&](auto self,int v,int p,bool has)->bool{
            if(v==goal){found=has;return true;}
            for(auto [r,e]:adj[v])if(r!=p&&self(self,r,v,has||e==watch))return true;
            return false;
        };
        search(search,u,-1,false);
        return found?(close_a?1:2):0;
    }
};
static int study(){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Model m;
    if(!(std::cin>>m.n>>m.m>>m.budget>>m.limit>>m.width))return 1;
    m.sizes.resize(m.m);m.pos.resize(m.n);
    for(int& v:m.sizes)std::cin>>v;
    for(auto& a:m.pos)std::cin>>a.lx>>a.rx>>a.ly>>a.ry;
    m.measure();
    auto group=m.groups();
    const int n=m.n,L=m.limit;auto start=certified_mst::Clock::now();
    std::vector<int> owner(n),count(n);
    for(int h=0;h<m.m;++h)for(int v:group[h])owner[v]=h;
    G baseline;
    constexpr int cap=64;
    auto oldstat=iq045::plan<4>(m,group,cap,count,start,start+std::chrono::seconds(4),
                [&](const auto& w){baseline.push_back(w);});
    if(baseline.empty())return 2;
    const int N=baseline.size();
    std::mt19937 rng(524871725);
    std::vector<Turtle> panel(8,Turtle(n));
    for(auto& row:panel)for(int i=0;i<n;++i){
        auto b=m.pos[i];
        row[i]={std::uniform_int_distribution<int>(b.lx,b.rx)(rng),std::uniform_int_distribution<int>(b.ly,b.ry)(rng)};
    }
    std::vector<Target> tasks;
    std::map<std::pair<int,int>,std::vector<int>> buckets;
    for(int x=0;x<n;++x){
        int a=-1;
        float inside=1e20f;
        auto pref=[&](int u){auto b=m.pos[u];return m.length(x,u)+.25f*(b.rx-b.lx+b.ry-b.ly);};
        for(int u:group[owner[x]])if(u!=x&&pref(u)<inside)inside=pref(a=u);
        if(a<0)continue;
        std::array<std::pair<float,int>,3> outside;
        outside.fill({1e20f,-1});
        for(int u=0;u<n;++u)if(owner[u]!=owner[x]&&group[owner[u]].size()>=2){
            std::pair g{pref(u),u};
            if(g>=outside.back())continue;
            int j=2;
            while(j>0&&g<outside[j-1]){outside[j]=outside[j-1];--j;}
            outside[j]=g;
        }
        for(auto [_,b]:outside)if(b>=0){
            int ea=m.edge(x,a),eb=m.edge(x,b);
            if(m.upper[ea]<m.lower[eb]||m.upper[eb]<m.lower[ea])continue;
            int wins=0,total=0;
            for(auto& z:panel){
                const int d=dist(z,x,a)-dist(z,x,b);
                total+=std::abs(d);wins+=d<0||(d==0&&ea<eb);
            }
            if(wins==0||wins==8)continue;
            const float w=1+total*(wins*(8-wins))/512.0f;
            const int k=tasks.size();
            tasks.push_back({x,std::min(a,b),std::max(a,b),w,owner[x]});
            buckets[std::minmax(a,b)].push_back(k);
        }
    }
    std::vector<Window> packed;
    if(L>=4)for(auto& [hub,list]:buckets){
        if(list.size()<2)continue;
        std::stable_sort(list.begin(),list.end(),[&](int a,int b){return tasks[a].merit>tasks[b].merit;});
        if(list.size()>14)list.resize(14);
        std::vector<int> current{hub.first,hub.second},active;
        double previous=0;
        for(int depth=2;depth<L;++depth){
            double best=-1;int who=-1;
            for(int i:list){
                const auto t=tasks[i];
                if(std::find(current.begin(),current.end(),t.x)!=current.end())continue;
                auto v=current;v.push_back(t.x);
                double value=0;
                for(auto& x:panel){
                    Cuts cut(v,mst(x,v));
                    if(cut.decide(t))value+=t.merit;
                    for(int y:active)if(cut.decide(tasks[y]))value+=tasks[y].merit;
                }
                if(value>best){best=value;who=i;}
            }
            if(who<0||best<=previous)break;
            active.push_back(who);
            current.push_back(tasks[who].x);
            previous=best;
        }
        if(current.size()<4)continue;
        std::sort(current.begin(),current.end());
        packed.push_back({move(current),previous});
    }
    std::stable_sort(packed.begin(),packed.end(),[](const Window& a,const Window& b){return a.value>b.value;});
    G boosted;
    std::vector<int> seen(n);
    for(const auto& w:packed){
        // Distinct physical centers first; no artificial random ranking.
        int overlap=0;for(int u:w.v)overlap+=seen[u]>0;
        if(overlap>int(w.v.size())/2)continue;
        boosted.push_back(w.v);
        for(int u:w.v)++seen[u];
        if(int(boosted.size())>=N/3)break;
    }
    const int inserted=boosted.size();
    for(const auto& c:baseline){
        if(std::find(boosted.begin(),boosted.end(),c)==boosted.end())boosted.push_back(c);
        if(int(boosted.size())>=N)break;
    }
    G volume=baseline;
    for(int i=0;i<N;++i)if(volume[i].size()>boosted[i].size())volume[i].resize(boosted[i].size());
    const auto put=[&](std::string name,const G& a){
        std::cout<<name<<' '<<a.size()<<'\n';
        for(auto& v:a){std::cout<<v.size();for(int u:v)std::cout<<' '<<u;std::cout<<'\n';}
    };
    std::cout<<"TASKS "<<tasks.size()<<' '<<buckets.size()<<' '<<packed.size()<<' '<<inserted<<'\n';
    for(auto t:tasks)std::cout<<t.x<<' '<<t.a<<' '<<t.b<<' '<<t.merit<<' '<<t.owner<<'\n';
    put("old",baseline);put("volume",volume);put("packed",boosted);
    return 0;
}
}
int main(){return multi_hub045::study();}

#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "calendar_tape_projection.hpp"
#include "calendar_separator_graft.hpp"
using namespace std;
using namespace calendar_tape_projection;
constexpr int N=401,Q=102;
using Project=Projection<N,Q>;
using Graft=calendar_separator_graft::Graft<N,Q>;
using Dates=Graft::Dates;
using Bits=Graft::Set;
using Mask=Graft::Mask;
using Graph=array<vector<int>,N>;
static Mask bit(int q){return Graft::B(q);}
static int low(Mask a){return Graft::ls(a);}
struct Recipe{int separator=-1;Bits cells;int count=0;};
struct Inspect{
    const vector<Crop>& stock;
    array<vector<pair<int,int>>,Q> jobs;
    int n=0,t=0,h=0,w=0;
    explicit Inspect(const vector<Crop>& source,int hh,int ww,int period):stock(source),n(hh*ww),t(period),h(hh),w(ww){
        for(int j=0;j<int(stock.size());++j)jobs[stock[j].d].emplace_back(stock[j].s,j);
        for(auto &g:jobs)sort(g.begin(),g.end());
    }
    int score(const Dates& dates)const{
        int slots[Q][Q]{},value=0;
        for(int v=0;v<n;++v){
            int p=1;
            for(Mask b=dates[v]&~bit(1);b;b&=b-1){
                const int q=low(b);
                if(q-p>=2)++slots[q-1][p];
                p=q;
            }
        }
        for(int d=2;d<=t;++d){
            int free=0;size_t head=0;const auto& candidates=jobs[d];
            for(int s=1;s<d;++s){
                free+=slots[d][s];
                while(head<candidates.size()&&candidates[head].first==s){
                    if(free){--free;value+=d-s+1;}
                    ++head;
                }
            }
        }
        return value;
    }
    vector<Event> emit(const Dates& dates,int target)const{
        array<vector<pair<int,int>>,Q> slots;
        for(int v=0;v<n;++v){
            int p=1;
            for(Mask b=dates[v]&~bit(1);b;b&=b-1){
                const int q=low(b);
                if(q-p>=2)slots[q-1].emplace_back(p,v);
                p=q;
            }
        }
        int total=0;vector<Event> ans;
        for(int d=2;d<=t;++d){
            sort(slots[d].begin(),slots[d].end());
            size_t first=0;
            for(const auto [s,j]:jobs[d]){
                if(first==slots[d].size())break;
                if(slots[d][first].first>s)continue;
                const auto [p,v]=slots[d][first++];
                total+=d-s+1;ans.push_back({j,v,p});
            }
        }
        assert(total==target);return ans;
    }
    void file(const string& path,const Dates& day,int score)const{
        const auto solution=emit(day,score);
        ofstream f(path);if(!f)exit(4);
        f<<solution.size()<<'\n';for(auto a:solution)f<<a.id+1<<' '<<a.v/w<<' '<<a.v%w<<' '<<a.p<<'\n';
    }
};
vector<Recipe> enumerateRegions(const Graph& graph,int root){
    vector<Recipe> recipes;
    for(int cut=0;cut<root;++cut){
        Bits seen;seen[cut]=true;
        auto flood=[&](int start){
            int q[N],tail=1;q[0]=start;seen[start]=true;
            Bits area;area[start]=true;
            for(int i=0;i<tail;++i)for(int v:graph[q[i]])if(!seen[v]){
                seen[v]=area[v]=true;q[tail++]=v;
            }
            return area;
        };
        flood(root);
        for(int v=0;v<root;++v)if(!seen[v]){
            const auto area=flood(v);const int count=area.count();
            if(4<=count&&count<=180){
                assert(Graft::validSeparator(graph,area,cut,root));
                recipes.push_back({cut,area,count});
            }
        }
    }
    sort(recipes.begin(),recipes.end(),[](const Recipe& a,const Recipe& b){
        return pair(a.count,-a.separator)>pair(b.count,-b.separator);
    });
    if(recipes.size()>128)recipes.resize(128);
    return recipes;
}
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    if(argc!=4)return 2;
    int t,h,w,entrance;
    if(!(cin>>t>>h>>w>>entrance)||t<2||t+1>=Q||h*w>=N)return 2;
    const int n=h*w;entrance*=w;
    vector<vector<int>> g(n);
    auto add=[&](int a,int b){g[a].push_back(b);g[b].push_back(a);};
    for(int i=0;i+1<h;++i){
        string line;cin>>line;if(int(line.size())!=w)return 2;
        for(int j=0;j<w;++j)if(line[j]=='0')add(i*w+j,(i+1)*w+j);
    }
    if(w>1)for(int i=0;i<h;++i){
        string line;cin>>line;if(int(line.size())!=w-1)return 2;
        for(int j=0;j+1<w;++j)if(line[j]=='0')add(i*w+j,i*w+j+1);
    }
    int k;if(!(cin>>k)||k<0)return 2;
    vector<Crop> stock(k);for(auto& a:stock)cin>>a.s>>a.d;
    Inspect eval(stock,h,w,t);
    array<Project,2> base;
    Graph ed;
    int exact[2]{},project[2]{};
    for(int i=0;i<2;++i){
        ifstream f(argv[i+1]);int m;if(!(f>>m)||m<0||m>k)return 2;
        vector<Event> tape;
        for(int z=0;z<m;++z){
            int j,r,c,p;if(!(f>>j>>r>>c>>p)||j<1||j>k||r<0||r>=h||c<0||c>=w)return 2;
            tape.push_back({j-1,r*w+c,p});exact[i]+=stock[j-1].d-stock[j-1].s+1;
        }
        if(!base[i].construct(g,n,entrance,t,stock,tape))return 3;
        project[i]=eval.score(base[i].day);assert(project[i]>=exact[i]);
        if(!i)ed=base[0].adj;
    }
    const int anchor=project[1]>project[0]?1:0;
    const auto spatial=enumerateRegions(ed,n);
    const int start=project[anchor];
    int theoryStrict=start,theoryRepair=start,verifyStrict=0,verifyRepair=0,successStrict=0,successRepair=0,repairOpen=0;
    int repairSeparator=-1,repairCount=0,repairDirection=-1;
    Dates bestStrict=base[anchor].day,bestRepair=bestStrict,trial;
    for(const auto& r:spatial)for(int dst=0;dst<2;++dst){
        const auto fixed=Graft::mix(ed,base[dst].day,base[1-dst].day,t,r.cells,r.separator,n,true,trial);
        assert(fixed.valid);++verifyRepair;repairOpen+=fixed.extraCells;
        const int after=eval.score(trial);
        if(after>theoryRepair){theoryRepair=after;bestRepair=trial;repairSeparator=r.separator;repairCount=r.count;repairDirection=dst;}
        successRepair+=after>start;
        if(!fixed.repairs){
            ++verifyStrict;successStrict+=after>start;
            if(after>theoryStrict){theoryStrict=after;bestStrict=trial;}
        }
    }
    Dates best=bestRepair;
    int score=theoryRepair,combined=0;
    // After the best one-domain proposal, allow at most two more verified
    // grafts of a region from either original donor. Each pass uses true
    // whole-stock scoring after modifying the incumbent.
    for(int step=0;step<2;++step){
        int value=score;Dates chosen{};
        for(const auto& r:spatial)for(int alternative=0;alternative<2;++alternative){
            const auto ok=Graft::mix(ed,best,base[alternative].day,t,r.cells,r.separator,n,true,trial);
            assert(ok.valid);
            const int v=eval.score(trial);
            if(v>value)value=v,chosen=trial;
        }
        if(value==score)break;
        ++combined;best=chosen;score=value;
    }
    string dir(argv[3]);
    eval.file(dir+"/projection.txt",base[anchor].day,start);
    eval.file(dir+"/strict.txt",bestStrict,theoryStrict);
    eval.file(dir+"/repair.txt",bestRepair,theoryRepair);
    eval.file(dir+"/combined.txt",best,score);
    cerr<<"old0="<<exact[0]<<" old1="<<exact[1]<<" projection0="<<project[0]<<" projection1="<<project[1]
        <<" regions="<<spatial.size()<<" strict_checks="<<verifyStrict<<" repair_checks="<<verifyRepair
        <<" strict_wins="<<successStrict<<" repair_wins="<<successRepair<<" attempted_repair_open="<<repairOpen
        <<" strict="<<theoryStrict<<" repair="<<theoryRepair<<" combined="<<score<<" further_splices="<<combined
        <<" best_separator="<<repairSeparator<<" best_fields="<<repairCount<<" best_direction="<<repairDirection<<'\n';
}

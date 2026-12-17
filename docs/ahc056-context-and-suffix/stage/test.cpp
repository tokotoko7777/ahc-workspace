#define CONTEXT56_EXTERNAL_MAIN
#include "engine.cpp"
using namespace context56;
static vector<int> brute_close(const Model& m, vector<pair<int,int>> extra){
    const int n=m.col.size();
    vector<int> who(n);iota(who.begin(),who.end(),0);
    auto combine=[&](int i,int j){
        int a=who[i],b=who[j];if(a==b)return false;
        for(auto& v:who)if(v==b)v=a;
        return true;
    };
    for(auto [i,j]:m.must)combine(i,j);
    for(auto [i,j]:extra)combine(i,j);
    for(;;){
        bool changed=false;
        for(int i=0;i<n;++i)for(int j=0;j<i;++j)
            if(m.col[i]==m.col[j]&&who[i]==who[j]){
                const auto a=m.signature[i],b=m.signature[j];
                if(a.dir!=b.dir||(a.imm>=0&&b.imm>=0&&a.imm!=b.imm))return {};
                if(a.sym>=0&&b.sym>=0)changed|=combine(a.sym,b.sym);
            }
        if(!changed)return who;
    }
}
static bool witness(const Model& m,const vector<int>& dye){
    if(dye.size()!=m.col.size())return false;
    for(auto [a,b]:m.must)if(dye[a]!=dye[b])return false;
    for(int i=0;i<int(dye.size());++i)for(int j=0;j<i;++j)if(m.col[i]==m.col[j]&&dye[i]==dye[j]){
        const auto a=m.signature[i],b=m.signature[j];
        if(a.dir!=b.dir||(a.imm>=0&&b.imm>=0&&a.imm!=b.imm))return false;
        if(a.sym>=0&&b.sym>=0&&dye[a.sym]!=dye[b.sym])return false;
    }
    return true;
}
static bool brute_color(const Model& m,int d) {
    vector<int> col(m.col.size(),-1);
    auto visit=[&](auto&& self,int i,int used)->bool{
        if(i==int(col.size()))return witness(m,col);
        for(int k=0;k<min(d,used+1);++k){
            col[i]=k;
            if(self(self,i+1,max(used,k+1)))return true;
        }
        return false;
    };
    return visit(visit,0,0);
}
static bool exact_graph(const Clash& g,int lim) {
    vector<int> col(g.root.size(),-1),order(col.size());iota(order.begin(),order.end(),0);
    sort(order.begin(),order.end(),[&](int x,int y){return g.edge[x].size()>g.edge[y].size();});
    auto visit=[&](auto&& self,int i,int used)->bool{
        if(i==int(col.size()))return true;
        const int x=order[i];
        for(int k=0;k<min(lim,used+1);++k){
            if(ranges::any_of(g.edge[x],[&](int y){return col[y]==k;}))continue;
            col[x]=k;
            if(self(self,i+1,max(used,k+1)))return true;
            col[x]=-1;
        }
        return false;
    };
    return visit(visit,0,0);
}
static bool exhaustive(Closure& a,int lim,set<vector<int>>& visited){
    vector<int> key(a.n);
    for(int i=0;i<a.n;++i)key[i]=a.find(i);
    if(!visited.insert(key).second)return false;
    bool b=false;
    if(a.lower()<=lim){Clash g(a);b=exact_graph(g,lim);}
    if(b)return true;
    for(int q=0;q<a.cols;++q)for(int x=0;x<a.n;++x){
        if(a.find(x)!=x||a.at(x,q).dir<0)continue;
        for(int y=0;y<x;++y){
            if(a.find(y)!=y||a.at(y,q).dir<0)continue;
            const auto mark=a.checkpoint();
            const bool ok=a.unite(x,y)&&exhaustive(a,lim,visited);
            a.restore(mark);
            if(ok)return true;
        }
    }
    return false;
}
static void compare(const Model& m,const Closure& a,const vector<int>& b) {
    assert(b.size()==m.col.size());
    vector<set<int>> load(m.cols);
    for(int i=0;i<int(b.size());++i){
        load[m.col[i]].insert(b[i]);assert(a.at(a.find(i),m.col[i]).dir>=0);
        for(int j=0;j<i;++j)assert((b[i]==b[j])==(a.find(i)==a.find(j)));
    }
    for(int q=0;q<m.cols;++q)assert(int(load[q].size())==a.load[q]);
    for(int x=0;x<a.n;++x)if(a.find(x)==x){
        vector<int> old(a.cols);a.each(x,[&](int q){++old[q];return true;});
        for(int q=0;q<a.cols;++q)assert(old[q]==(a.at(x,q).dir>=0));
    }
}
int main(){
    mt19937 rng(803511429);
    Counts cnt;
    int candidates=0, invalid=0, unknown=0, feasible=0, unfeasible=0, witnesses=0, graph_miss=0;
    for(int ti=0;ti<1600;++ti){
        Model m;m.cols=1+rng()%4;m.palette=1+rng()%4;
        vector<pair<int,int>> key;for(int q=0;q<m.cols;++q)for(int c=0;c<m.palette;++c)key.emplace_back(q,c);
        shuffle(key.begin(),key.end(),rng);
        const int n=1+rng()%min(8,int(key.size()));
        for(int i=0;i<n;++i){
            m.col.push_back(key[i].first);m.oldSym.push_back(key[i].second);
            m.signature.push_back({int(rng()%3),int(rng()%4)-1,int(rng()%(n+1))-1});
            unknown+=m.signature.back().imm<0||m.signature.back().sym<0;
        }
        for(int z=0;z<8;++z){int i=rng()%n,j=rng()%n;if(i!=j&&m.oldSym[i]==m.oldSym[j])m.must.emplace_back(i,j);}
        assert(witness(m,m.oldSym));
        Closure a(m,cnt);
        compare(m,a,brute_close(m,{}));
        for(int round=0;round<16;++round){
            const auto beforePar=a.par,beforeSize=a.sz,beforeLoad=a.load;
            const auto beforeTable=a.tab;const auto beforeMask=a.active;
            const auto mark=a.checkpoint();
            vector<pair<int,int>> pairs;
            for(int z=0;z<4;++z){
                const int i=rng()%n,j=rng()%n;
                pairs.emplace_back(i,j);
                const auto b=brute_close(m,pairs);
                ++candidates;
                assert(a.unite(i,j)==!b.empty());
                if(b.empty()){++invalid;break;}
                compare(m,a,b);
                const Clash g(a);const auto col=color_fast(a,g,m.palette,round,Clock::time_point::max());
                if(!col.empty()){++witnesses;assert(witness(m,col));}
                else graph_miss+=exact_graph(g,m.palette);
            }
            a.restore(mark);
            assert(a.par==beforePar&&a.sz==beforeSize&&a.load==beforeLoad&&a.tab==beforeTable&&a.active==beforeMask);
        }
        for(int d=1;d<=3;++d){
            set<vector<int>> visited;
            const bool z=brute_color(m,d);
            assert(z==exhaustive(a,d,visited));
            if(z)++feasible;else ++unfeasible;
            assert(!z||static_lower(m)<=d);
        }
    }
    // No pair of old colour names can merge globally; each column can merge
    // its own equal-direction pair, so local remapping fits 2 instead of 3.
    Model ex;ex.cols=3;ex.palette=3;
    int dir[3][3]={{0,0,1},{0,1,0},{1,0,0}};
    for(int q=0;q<3;++q)for(int c=0;c<3;++c){
        ex.col.push_back(q);ex.oldSym.push_back(c);ex.signature.push_back({dir[q][c],-1,-1});
    }
    for(int x=0;x<3;++x)for(int y=0;y<x;++y){
        auto newSym=ex.oldSym;
        for(auto& a:newSym)if(a==x)a=y;
        assert(!witness(ex,newSym));
    }
    Closure ax(ex,cnt);
    for(auto [a,b]:vector<pair<int,int>>{{0,1},{3,5},{7,8}})
        assert(ax.unite(a,b));
    assert(witness(ex,color_fast(ax,Clash(ax),2,0,Clock::time_point::max())));
    // 65+ columns cross the bitset boundary; an atomic conflict must roll back
    // every active bit including those copied before the conflicting column.
    Model w;w.cols=130;w.palette=2;
    w.col={129,65,0,129,65,64};w.oldSym={0,0,0,1,1,1};
    w.signature={{0,-1,-1},{0,-1,-1},{1,-1,-1},{1,-1,-1},{0,-1,-1},{0,-1,-1}};
    w.must={{0,1},{0,2},{3,4},{3,5}};
    Closure aw(w,cnt);const auto mask=aw.active;const auto table=aw.tab;const auto load=aw.load;
    assert(!aw.unite(0,3)&&aw.active==mask&&aw.tab==table&&aw.load==load);
    cout<<"random=1600 exhaustive=4800 feasible="<<feasible<<" infeasible="<<unfeasible
        <<" proposals="<<candidates<<" contradictions="<<invalid<<" wildcard_rows="<<unknown
        <<" valid_coloring_witnesses="<<witnesses<<" greedy_misses="<<graph_miss<<" fixed_regressions=2\n";
}

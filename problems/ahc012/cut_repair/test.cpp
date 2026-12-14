#pragma GCC optimize("O3")
#define AHC012_NO_MAIN
#include "exchange.cpp"

Stats brute(const Input& g,const vector<Cut>& layout){
    vector<array<long long,4>> lines;
    for(auto x:layout)lines.push_back(endpoints(x));
    vector<Bits> ids;
    for(int i=0;i<g.n;++i){
        Bits b{0,0};
        for(int j=0;j<int(layout.size());++j){
            auto [x,y,u,v]=lines[j];
            long long c=(u-x)*(g.pt[i].y-y)-(v-y)*(g.pt[i].x-x);
            const auto q=layout[j];
            if(!c || (c<0)!=(q.a*g.pt[i].x+q.b*g.pt[i].y>q.c))
                throw runtime_error("cross product disagreement");
            if(c<0)b=toggled(b,j);
        }
        ids.push_back(b);
    }
    sort(ids.begin(),ids.end(),[](Bits a,Bits b){return a.a!=b.a?a.a<b.a:a.b<b.b;});
    Stats h;
    for(int i=0;i<int(ids.size());){
        int j=i+1;while(j<int(ids.size())&&ids[i]==ids[j])++j;
        h.add(g.demand,j-i);i=j;
    }
    return h;
}
int main(){
    auto gp=make_unique<Input>();Input& g=*gp;
    mt19937 rng(518035812);
    auto same=[](Stats a,Stats b){
        if(a.served!=b.served||!equal(a.f+1,a.f+11,b.f+1))throw runtime_error("histogram disagreement");
    };
    int moves=0,sweeps=0;
    for(int rep=0;rep<130;++rep){
        g.k=100;g.n=24+rng()%44;g.total=0;
        for(int d=1;d<=10;++d){g.demand[d]=1+rng()%15;g.total+=g.demand[d];}
        for(int j=0;j<g.n;++j)g.pt[j]={int(rng()%19999)-9999,int(rng()%19999)-9999};
        g.prep();
        Grid grid;int dim=3+rng()%4;grid.init(g,dim,rng);
        for(int t=0;t<50;++t){
            int d=rng()%2,j=rng()%dim;
            int old=grid.boundary[d][j];
            int lo=j?grid.boundary[d][j-1]+1:-10000;
            int hi=j+1<dim?grid.boundary[d][j+1]-1:10000;
            int v=lo+rng()%(hi-lo+1);
            if(v==old)continue;
            const auto before=grid.h;grid.move_cut(g,d,j,v);same(grid.h,brute(g,grid.cuts()));++moves;
            if(t%3==0){grid.move_cut(g,d,j,old);same(grid.h,before);}
        }
        auto layout=grid.cuts();
        layout.push_back({64,1,137});
        layout.push_back({-1,16,85});
        Clusters p;p.build(g,layout);
        same(p.stats(g.demand),brute(g,layout));
        Finder f;
        for(int z=0;z<4;++z){
            const int j=rng()%layout.size();
            auto base=layout;base.erase(base.begin()+j);
            int group[P],leader[P];
            auto collapsed=p.erase(j,g.demand,leader,group);
            same(collapsed,brute(g,base));
            for(int i=0;i<g.n;++i)f.point[i]=leader[p.point_group[i]];
            for(auto [a,b]:{pair{1,0},pair{0,1},pair{32,-1},pair{1,8}}) {
                Direction d;d.init(g,a,b);
                auto q=f.sweep(g,d,p,group,collapsed);
                Stats top=collapsed;
                base.push_back({a,b,0});
                for(int i=0;i+1<g.n;++i)if(d.order[i].val<d.order[i+1].val){
                    base.back().c=d.order[i].val;
                    auto real=brute(g,base);
                    if(real.served>top.served)top=real;
                }
                same(q.h,top);
                if(q.split){base.back().c=q.c;same(q.h,brute(g,base));}
                base.pop_back();++sweeps;
            }
        }
    }
    cout<<"axis moves: "<<moves<<"; exact remove+all thresholds: "<<sweeps<<'\n';
}

#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "../src/full-load-screen.hpp"
using namespace std;
using namespace relay72;

bool literal_path(const Board&b,const State&rest,int from,const Moves& jumps){
    vector<vector<int>> z(rest.size());
    for(int p=0;p<b.cells;++p)for(int i=0;i<rest[p].h;++i)z[p].push_back(rest[p].a[i]);
    assert(z[from].empty());for(int i=0;i<8;++i)z[from].push_back(0);
    for(auto a:jumps){
        if(a.k!=0||a.len!=1||int(z[a.v].size())!=8)return false;
        const int y=a.v/b.n+dy[a.dir],x=a.v%b.n+dx[a.dir];
        if(y<0||y>=b.n||x<0||x>=b.n)return false;
        const int w=y*b.n+x;
        if(!b.open[w]||!z[w].empty())return false;
        while(!z[a.v].empty()){z[w].push_back(z[a.v].back());z[a.v].pop_back();}
        if(b.nest[w]==0)z[w].clear();
    }
    for(int p=0;p<b.cells;++p){
        if(z[p].size()!=size_t(rest[p].h))return false;
        for(int i=0;i<rest[p].h;++i)if(rest[p].a[i]!=z[p][i])return false;
    }
    return true;
}
int main(){
    mt19937 rnd(666212072u);
    int cases=0,total=0,yes=0,no=0,occupied=0;
    for(int r=0;r<200;++r){
        const int N=4+r%4;
        vector<string> g(N,string(N,'.'));
        g[0][0]='A';
        vector<int> where;
        for(int p=1;p<N*N;++p){
            if(rnd()%6==0)g[p/N][p%N]='#';
            else where.push_back(p);
        }
        if(where.size()<9)continue;
        shuffle(where.begin(),where.end(),rnd);
        vector<int> chosen(where.begin(),where.begin()+8);
        for(int x:chosen)g[x/N][x%N]='a';
        for(int q=8;q<int(where.size());++q)if(rnd()%3!=0){
            g[where[q]/N][where[q]%N]='b'+rnd()%3;
        }
        const Board b(N,4,g);
        auto rest=b.initial;
        for(int d:chosen)rest[d].h=0;
        const auto f=full_load::precheck(b,rest,0,8);
        const auto not_full=full_load::precheck(b,rest,0,7);
        Work w;
        for(int p=1;p<b.cells;++p)if(b.open[p]){
            assert(not_full.possibly(p));
            ++total;
            if(rest[p].h){
                assert(!f.possibly(p));++occupied;continue;
            }
            State start=rest;
            for(int j=0;j<8;++j)start[p].add(0);
            auto path=packet(b,start,rest,p,0,8,{},w).any;
            assert(path.found()==f.possibly(p));
            if(f.possibly(p)){
                assert(path.len==f.distance[p]&&literal_path(b,rest,p,path.path));
                ++yes;
            }else ++no;
        }
        ++cases;
    }
    assert(yes&&no&&occupied);
    cout<<"full-8 screen: "<<cases<<" random boards, "<<total<<" candidate floors, "<<yes
        <<" exact reachable, "<<no<<" exact unreachable, "<<occupied
        <<" occupancy-impossible; same shortest lengths with lower-level literal replay\n";
}

#define AHC031_TEST
#include "candidate.cpp"
using namespace std;
using templates31::capacity;
using P=pair<int,int>;
array<set<P>,2> grid(const vector<Box>& b,int h,int w){
    array<set<P>,2> z;vector<vector<int>> p(h,vector<int>(w));
    for(auto [a,l,c,r]:b){
        assert(0<=a&&a<c&&c<=h&&0<=l&&l<r&&r<=w);
        for(int x=a;x<c;++x)for(int y=l;y<r;++y)++p[x][y];
        for(int y=l;y<r;++y){if(a)z[0].insert({a,y});if(c<h)z[0].insert({c,y});}
        for(int x=a;x<c;++x){if(l)z[1].insert({l,x});if(r<w)z[1].insert({r,x});}
    }
    for(auto& r:p)for(int v:r)assert(v==1);
    return z;
}
int delta(const array<set<P>,2>& a,const array<set<P>,2>& b){
    int v=0;for(int i=0;i<2;++i){
        for(auto x:a[i])v+=!b[i].count(x);
        for(auto x:b[i])v+=!a[i].count(x);
    }return v;
}
Score deficit(const vector<int>& a,const vector<Box>& b){
    Score s=0;for(int i=0;i<int(a.size());++i)s+=100LL*max(0,a[i]-capacity(b[i]));return s;
}
int main(){
    mt19937 rng(42318032);int pathchecks=0,edgechecks=0,columnchecks=0;Score gain=0;
    for(int test=0;test<320;++test){
        Solver s; s.w=10+rng()%6;s.h=10+rng()%8;s.d=3+rng()%2;s.n=5+rng()%2;
        s.area.assign(s.d,vector<int>(s.n));vector<vector<Box>> b;
        for(auto& a:s.area)for(int& u:a)u=1+rng()%58;
        templates31::Pool pool(s);
        for(int m=0;m<6;++m){
            vector<int> peak(s.n),sum{0};
            for(int& x:peak){x=1+rng()%40;sum.push_back(sum.back()+x);}
            vector<Box> q(s.n);templates31::guillotine(q,{0,0,s.H(),s.w},peak,sum,0,s.n,m%4,0);
            int index=pool.add(q);if(index==int(b.size()))b.push_back(q);
        }
        vector<array<set<P>,2>> walls;
        for(auto& r:b)walls.push_back(grid(r,s.H(),s.w));
        for(int i=0;i<int(b.size());++i)for(int j=0;j<int(b.size());++j){
            assert(delta(walls[i],walls[j])==pool.trans[i][j]);++edgechecks;
        }
        vector<vector<Score>> unary(s.d,vector<Score>(b.size(),1LL<<50));
        for(int j=0;j<int(b.size());++j){
            vector<int> p(s.n);iota(p.begin(),p.end(),0);
            do {
                vector<Box> q(s.n);for(int i=0;i<s.n;++i)q[i]=b[j][p[i]];
                for(int d=0;d<s.d;++d)unary[d][j]=min(unary[d][j],deficit(s.area[d],q));
            }while(next_permutation(p.begin(),p.end()));
            for(int d=0;d<s.d;++d)assert(unary[d][j]==pool.t[j].u[d]);
        }
        Score brute=1LL<<50;
        auto dfs=[&](auto&& self,int d,int prev,Score cost)->void{
            if(d==s.d){brute=min(brute,cost);return;}
            for(int j=0;j<int(b.size());++j)self(self,d+1,j,cost+unary[d][j]+(prev<0?0:delta(walls[prev],walls[j])));
        };
        dfs(dfs,0,-1,1);auto [score,p]=pool.solve();assert(score==brute);++pathchecks;
        auto q=pool.reconstruct(p);Score v=1;
        for(int d=0;d<s.d;++d){
            assert(pool.t[p[d]].u[d]==deficit(s.area[d],q[d]));
            v+=deficit(s.area[d],q[d]);if(d)v+=delta(grid(q[d-1],s.H(),s.w),grid(q[d],s.H(),s.w));
        }assert(score==v);
        // Exercise varying width, overlapping opposite columns and actual exact
        // costs including partial overlap on the original y cut between samples.
        auto r=regimes::split(s,vector<int>{2,s.n},regimes::requirements(s,{2,s.n}));
        for(auto& x:r)x.x=regimes::get_x(vector<int>{3+int(rng()%(s.w-5)),1}),x.x[2]=s.w;
        auto layout=regimes::make(s,{2,s.n},r);
        // Independently enumerate the four-day cross product of observed
        // complete cut rows for column 0; include all cost categories.
        auto init=regimes::score(s,layout);
        regimes::Best trial;trial.p=layout;trial.c=init;
        Score brute_col=init.value();vector<columns31::Cut> ys;
        for(auto& q:layout.rows)ys.push_back(columns31::get(q,0,2));
        auto db=[&](auto&& self,int d)->void{
            if(d==s.d){
                auto boxes=regimes::boxes(s,layout);Score value=1;
                for(int d=0;d<s.d;++d){
                    value+=deficit(s.area[d],boxes[d]);
                    if(d)value+=delta(grid(boxes[d-1],s.H(),s.w),grid(boxes[d],s.H(),s.w));
                }brute_col=min(value,brute_col);return;
            }
            for(auto& yy:ys){layout.rows[d].y[0]=yy[0];self(self,d+1);}
        };
        db(db,0);
        columns31::update(s,trial,0,1,regimes::Clock::now()+chrono::seconds(1));
        assert(trial.c.value()==brute_col);++columnchecks;gain+=init.value()-brute_col;
    }
    cout<<"Template schedule exhaustive "<<pathchecks<<", independent edge pairs "<<edgechecks
        <<", exhaustive column row schedule "<<columnchecks<<", aggregate attained gain "<<gain<<'\n';
}

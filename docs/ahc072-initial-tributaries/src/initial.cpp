#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "packet.hpp"
using namespace std;
using namespace relay72;
constexpr int slots=24;
struct Cluster {
    int color=-1,home=-1,point=-1;
    int rank=INT_MIN;
    array<vector<int>,2> branch;
    vector<int> arena;
};
using Mat=vector<vector<int>>;
Mat distance_floor(const Board& b){
    Mat dd(b.cells,vector<int>(b.cells,inf));
    for(int s=0;s<b.cells;++s)if(b.open[s]){
        vector<int> q{s};auto&d=dd[s];d[s]=0;
        for(size_t h=0;h<q.size();++h){
            int p=q[h];for(auto& ray:b.at[p])if(ray[1]>=0&&d[ray[1]]==inf){
                d[ray[1]]=d[p]+1;q.push_back(ray[1]);
            }
        }
    }
    return dd;
}
bool belongs(const Cluster& c,int v){
    for(const auto& w:c.branch)if(find(w.begin(),w.end(),v)!=w.end())return true;
    return false;
}
vector<int> all_sites(const Cluster& c){
    auto q=c.branch[0];q.insert(q.end(),c.branch[1].begin(),c.branch[1].end());sort(q.begin(),q.end());return q;
}
void alternate_points(const Board&b,const Mat&dd,Cluster& best){
    if(best.color<0)return;
    const int n=best.branch[0].size()+best.branch[1].size();
    auto site=all_sites(best);
    vector<tuple<int,int,int>> cand;
    for(int p=0;p<b.cells;++p)if(b.open[p]&&b.nest[p]<0&&b.initial[p].h+n<=8&&!belongs(best,p)){
        if(dd[best.point][p]>4||dd[p][best.home]<2)continue;
        int cost=0;for(int v:site)cost+=dd[v][p]+dd[p][best.home]-dd[v][best.home];
        cand.emplace_back(cost,dd[best.point][p],p);
    }
    sort(cand.begin(),cand.end());best.arena.push_back(best.point);
    for(auto [a,z,p]:cand)if(p!=best.point){
        best.arena.push_back(p);if(best.arena.size()==12)break;
    }
}
Cluster choose(const Board& b,const Mat&dd){
    vector<vector<int>> sources(b.K);vector<int> home(b.K,-1);
    for(int p=0;p<b.cells;++p){
        if(b.nest[p]>=0)home[b.nest[p]]=p;
        if(b.initial[p].h)sources[b.initial[p].top()].push_back(p);
    }
    Cluster best;
    for(int p=0;p<b.cells;++p)if(b.open[p]&&b.nest[p]<0){
        for(int c=0;c<b.K;++c)if(home[c]>=0&&sources[c].size()>=6&&dd[p][home[c]]>=4&&dd[p][home[c]]<inf){
            const int end=home[c],tail=dd[p][end];
            array<vector<tuple<int,int,int>>,4> sites;
            for(int v:sources[c])if(v!=p&&dd[p][v]>=2&&dd[v][end]>=tail){
                const int detour=dd[p][v]+tail-dd[v][end];
                int first=-1;
                for(int d=0;d<4;++d){
                    const int q=b.at[p][d][1];
                    if(q>=0&&dd[q][v]==dd[p][v]-1){first=d;break;}
                }
                if(first>=0)sites[first].emplace_back(4*detour+dd[p][v],dd[p][v],v);
            }
            for(auto& s:sites)sort(s.begin(),s.end());
            for(int a=0;a<4;++a)for(int z=a+1;z<4;++z){
                if(sites[a].size()<3||sites[z].size()<3)continue;
                int A=min(4,int(sites[a].size())),Z=min(4,int(sites[z].size()));
                if(A+Z+b.initial[p].h>8){
                    if(A==4 && (Z!=4 || sites[a][3]>sites[z][3]))--A;
                    else --Z;
                }
                const int nn=A+Z;
                assert(A>=3&&Z>=3&&nn+b.initial[p].h<=8);
                int det=0,route=0;
                Cluster v{c,end,p,0,{},{}};
                for(int side=0;side<2;++side)for(int i=0;i<(side?Z:A);++i){
                    auto [cost,dist,x]=sites[side?z:a][i];
                    route+=dist;det+=(cost-dist)/4;
                    v.branch[side].push_back(x);
                }
                v.rank=5*tail+2*(nn-6)-(2*det+route)/nn;
                if(tie(v.rank,v.branch,v.point)>tie(best.rank,best.branch,best.point))best=std::move(v);
            }
        }
    }
    alternate_points(b,dd,best);
    return best;
}
using Order=vector<int>;
using Options=vector<pair<int,Order>>;
Options orders(const Mat&dd,Order q,int target){
    Options out;sort(q.begin(),q.end());
    do{
        int v=dd[q.back()][target];
        for(int i=1;i<int(q.size());++i)v+=dd[q[i-1]][q[i]];
        out.emplace_back(v,q);
    }while(next_permutation(q.begin(),q.end()));
    sort(out.begin(),out.end());return out;
}
struct Tape{array<Order,2> orders;int point;};
vector<Tape> branch_tape(const Cluster& c,const Mat& dd){
    auto a=orders(dd,c.branch[0],c.point),b=orders(dd,c.branch[1],c.point);
    vector<tuple<int,int,int>> ord;
    for(int i=0;i<int(a.size());++i)for(int j=0;j<int(b.size());++j){
        // Balance the ranking for a common fixed merge and separate home trips.
        int p=a[i].second.back(),q=b[j].second.back();
        const int hint=2*(a[i].first+b[j].first)-dd[p][c.point]-dd[q][c.point]+dd[p][c.home]+dd[q][c.home];
        ord.emplace_back(hint,i,j);
    }
    sort(ord.begin(),ord.end());
    vector<Tape> tape;
    for(int n=0;n<min(slots,int(ord.size()));++n){
        auto [cost,i,j]=ord[n];
        tape.push_back({{a[i].second,b[j].second},c.arena[n%c.arena.size()]});
    }
    return tape;
}
State boundary_target(const Board&b,const Cluster&x){
    auto s=b.initial;
    if(x.color>=0)for(int p:all_sites(x)){
        assert(s[p].h==1&&s[p].top()==x.color);s[p].h=0;
    }
    return s;
}
struct Detail{int joins=0,join_step=-1,first_end=-1,location=-1,legs=0;Work work;};
struct Result{bool ok=false;Moves seq;Detail d;};
bool leg(const Board& b,State& q,Moves& p,Detail& info,int from,int to,int amount,int avoid=-1){
    if(from==to||q[from].h<amount||q[to].h+amount>8)return false;
    Tower carried;
    auto g=q;
    int retain=q[from].h-amount;
    for(int j=retain;j<q[from].h;++j)carried.add(q[from].a[j]);
    g[from].h=retain;trim(g[from],b.nest[from]);
    for(int j=carried.h-1;j>=0;--j)g[to].add(carried.a[j]);
    trim(g[to],b.nest[to]);
    auto r=packet(b,q,g,from,to,amount,Boost{-1,0,-1,avoid},info.work).any;
    ++info.legs;
    if(!r.found())return false;
    assert(replay(b,q,r.path)&&q==g);
    p.insert(p.end(),r.path.begin(),r.path.end());return true;
}
bool gather(const Board& b,State&q,Moves&p,Detail& w,const Order&s,int color,int avoid=-1){
    assert(!s.empty());
    assert(q[s.front()].h==1&&q[s.front()].top()==color);
    for(int i=1;i<int(s.size());++i){
        assert(q[s[i]].h==1&&q[s[i]].top()==color);
        if(!leg(b,q,p,w,s[i-1],s[i],i,avoid))return false;
        for(int x=0;x<=i;++x)assert(q[s[i]].a[q[s[i]].h-1-x]==color);
    }
    return true;
}
bool equal_after_merge(const Board&b,const State&q,const Cluster&c,int p,int moved){
    // Prove the complete ordered tower includes exactly the original base
    // followed by the two pure packets. No mutating underfoot leftovers.
    Tower want=b.initial[p];for(int i=0;i<moved;++i)want.add(c.color);
    if(q[p]!=want)return false;
    for(int x=0;x<b.cells;++x)if(x!=p){
        if(belongs(c,x)){if(q[x].h)return false;}
        else if(q[x]!=b.initial[x])return false;
    }
    return true;
}
Result chain(const Board&b,const Cluster& c,const Order& q,const State& key){
    State s=b.initial;Result a;
    if(!gather(b,s,a.seq,a.d,q,c.color))return a;
    if(!leg(b,s,a.seq,a.d,q.back(),c.home,q.size()))return a;
    assert(s==key);a.ok=true;return a;
}
Result split(const Board&b,const Cluster& c,const Tape& q,int point,const State& key){
    State s=b.initial;Result a;
    a.d.location=point;
    const auto&A=q.orders[0];const auto&B=q.orders[1];
    const int aN=A.size(),bN=B.size();
    if(!gather(b,s,a.seq,a.d,A,c.color))return a;
    const int xa=(point>=0?point:c.home);
    if(!leg(b,s,a.seq,a.d,A.back(),xa,aN))return a;
    a.d.first_end=a.seq.size();
    auto afterA=b.initial;
    for(int x:A)afterA[x].h=0;
    if(point>=0)for(int i=0;i<aN;++i)afterA[point].add(c.color);
    assert(s==afterA);
    if(!gather(b,s,a.seq,a.d,B,c.color,point))return a;
    if(!leg(b,s,a.seq,a.d,B.back(),xa,bN,point))return a;
    if(point>=0){
        if(!equal_after_merge(b,s,c,point,aN+bN))return a;
        a.d.joins=1;a.d.join_step=a.seq.size();
        if(!leg(b,s,a.seq,a.d,point,c.home,aN+bN))return a;
    }
    assert(s==key);a.ok=true;return a;
}
// Same byte-for-byte suffix across all feasible prefixes in one case.
// Complete only single original slimes; support piles never get picked up.
Moves complete(const Board&b,const Mat& dd,State q){
    Moves p;
    vector<int> home(b.K,-1);
    for(int i=0;i<b.cells;++i)if(b.nest[i]>=0)home[b.nest[i]]=i;
    for(int i=0;i<b.cells;++i)if(q[i].h){
        int at=i,color=q[i].top(),end=home[color];
        assert(q[i].h==1&&end>=0);
        while(q[at].h&&at!=end){
            int d=0;while(d<4&&(b.at[at][d][1]<0||dd[b.at[at][d][1]][end]!=dd[at][end]-1))++d;
            assert(d<4);
            Jump z{at,q[at].h-1,d,1};
            int next=b.dst(z);assert(jump(b,q,z));p.push_back(z);at=next;
            if(at==end)break;
        }
    }
    assert(!remaining(q));
    return p;
}
Result separate_legal_prefix(const Board&b,const Mat&dd,const Cluster&c,const State&key){
    if(c.color<0)return {true,{},{}};
    auto s=key;
    for(int v:all_sites(c))s[v]=b.initial[v];
    vector<int> site=all_sites(c);
    Moves out;
    // Only the selected initial slimes are delivered; all others act as a
    // literal stationary background even when stepped on during this fallback.
    for(int v:site){
        int x=v;
        while(x!=c.home){
            int d=0;while(d<4&&(b.at[x][d][1]<0||dd[b.at[x][d][1]][c.home]!=dd[x][c.home]-1))++d;
            assert(d<4 && s[x].top()==c.color);
            Jump a{x,s[x].h-1,d,1};x=b.dst(a);assert(jump(b,s,a));out.push_back(a);
        }
    }
    assert(s==key);return {true,std::move(out),{}};
}
struct Collection {
    int count=0,valid=0,length=0,selected=-1;
    Work w;
    long long cpu_us=0;
    Result r;
    void offer(Result a,int j,std::clock_t t){
        ++count;cpu_us+=(clock()-t)*1000000LL/CLOCKS_PER_SEC;
        w.graph+=a.d.work.graph;w.states+=a.d.work.states;w.edges+=a.d.work.edges;
        if(!a.ok)return;
        ++valid;
        if(int(a.seq.size())<length){r=std::move(a);length=r.seq.size();selected=j;}
    }
};
struct Test{array<Collection,4> arm;State end;Moves suffix;int fallback;};
Test study(const Board&b,const Mat&dd,const Cluster&c){
    Test data;data.end=boundary_target(b,c);
    auto fb=separate_legal_prefix(b,dd,c,data.end);
    data.fallback=fb.seq.size();
    for(auto& r:data.arm){r.r=fb;r.length=fb.seq.size();}
    data.suffix=complete(b,dd,data.end);
    if(c.color<0)return data;
    auto l=orders(dd,all_sites(c),c.home);
    for(int j=0;j<min(slots,int(l.size()));++j){
        auto t=clock();
        auto r=chain(b,c,l[j].second,data.end);data.arm[0].offer(std::move(r),j,t);
    }
    auto x=branch_tape(c,dd);
    for(int j=0;j<int(x.size());++j)for(int a=1;a<4;++a){
        int point=a==1?-1:a==2?c.point:x[j].point;
        auto t=clock();
        auto r=split(b,c,x[j],point,data.end);data.arm[a].offer(std::move(r),j,t);
    }
    return data;
}
int main(int argc,char**argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    if(argc!=3)return 2;
    ifstream f(argv[1]);const auto b=readBoard(f);
    auto begin=clock();
    auto dd=distance_floor(b);auto c=choose(b,dd);
    auto data=study(b,dd,c);
    cout<<"INFO "<<c.color<<' '<<c.home<<' '<<c.point<<' '<<c.rank<<' '<<c.branch[0].size()<<' '<<c.branch[1].size()
        <<' '<<c.arena.size()<<' '<<data.suffix.size()<<' '<<data.fallback<<' '<<(clock()-begin)*1000000LL/CLOCKS_PER_SEC<<'\n';
    for(int i=0;i<2;++i){cout<<"BRANCH "<<i;for(int v:c.branch[i])cout<<' '<<v;cout<<'\n';}
    for(int arm=0;arm<4;++arm){
        const auto&a=data.arm[arm];const auto& r=a.r;
        auto run=r.seq;run.insert(run.end(),data.suffix.begin(),data.suffix.end());
        auto test=b.initial;assert(replay(b,test,r.seq)&&test==data.end);
        assert(replay(b,test,data.suffix)&&!remaining(test));
        ofstream serial(string(argv[2])+"."+to_string(arm));
        write(b,run,serial);
        cout<<"ARM "<<arm<<' '<<a.length<<' '<<run.size()<<' '<<a.count<<' '<<a.valid<<' '<<a.selected<<' '
            <<r.d.location<<' '<<r.d.first_end<<' '<<r.d.join_step<<' '<<r.d.joins<<' '
            <<a.w.graph<<' '<<a.w.states<<' '<<a.w.edges<<' '<<a.cpu_us<<'\n';
    }
    return 0;
}

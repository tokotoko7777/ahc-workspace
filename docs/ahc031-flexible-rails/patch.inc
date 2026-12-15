#ifndef AHC031_PATCH
#define AHC031_PATCH 1
#endif
namespace railspatch31{
using Clock=regimes::Clock;
using V=vector<int>;
using templates31::Walls;
struct Rail{
    int x,r,y,h;
    V ids,cuts,reward,anchors;
    int initial;
    int w()const{return r-x;}
};
struct Stat{int trials=0,kept=0,full=0,changed_days=0,counts=0,relabels=0;Score gain=0,resort_gain=0;};
Stat stats;
int score_day(const Solver&s,int d,const vector<Box>& b){
    int c=0;for(int i=0;i<s.n;++i)c+=100*max(0,s.area[d][i]-templates31::capacity(b[i]));
    return c;
}
Score relabel(const Solver&s,int d,vector<Box>&b){
    int old=score_day(s,d,b);
    stable_sort(b.begin(),b.end(),[](Box a,Box b){return templates31::capacity(a)<templates31::capacity(b);});
    int now=score_day(s,d,b);assert(now<=old);return old-now;
}
vector<Rail> scan(const Solver&s,int d,const vector<Box>&b,const Walls*previous,const Walls*next){
    V ids(s.n);iota(ids.begin(),ids.end(),0);
    sort(ids.begin(),ids.end(),[&](int i,int j){Box q=b[i],z=b[j];return tie(q.b,q.d,q.a,q.c)<tie(z.b,z.d,z.a,z.c);});
    vector<Rail> rails;
    for(int i=0;i<s.n;){
        const int l=i;auto x=b[ids[i++]];
        int tail=x.c,r=x.d;
        while(i<s.n&&b[ids[i]].b==x.b&&b[ids[i]].d==r&&b[ids[i]].a==tail)tail=b[ids[i++]].c;
        Rail rail{x.b,r,x.a,tail-x.a,V(ids.begin()+l,ids.begin()+i),{},V(tail-x.a+1),{},0};
        for(int j=l;j+1<i;++j)rail.cuts.push_back(b[ids[j]].c-x.a);
        for(auto ws:{previous,next})if(ws)for(auto [y,u,v]:(*ws)[0])if(y>x.a&&y<tail)
            rail.reward[y-x.a]+=2*max(0,min(r,v)-max(x.b,u));
        for(int j=1;j<rail.h;++j)if(rail.reward[j])rail.anchors.push_back(j);
        rail.initial=rails31::unary(rails31::values(s.area[d],rail.ids),rail.cuts,rail.w(),rail.h,rail.reward,(previous!=nullptr)+(next!=nullptr));
        rails.push_back(std::move(rail));
    }
    return rails;
}
bool feasible(const Rail& r,const V& labels){return !labels.empty()&&int(labels.size())<=r.h;}
pair<int,V> place(const V& a,const V& ids,const Rail& r,int degree,bool exact){
    V v=rails31::values(a,ids);
    if(exact||rails31::height_sum(a,ids,r.w())>r.h){
        ++stats.full;
        return rails31::exact(v,r.w(),r.h,r.reward,degree);
    }
    auto cuts=rails31::anchored(v,r.w(),r.h,r.reward,r.anchors,degree);
    int c=rails31::unary(v,cuts,r.w(),r.h,r.reward,degree);
    return {c,std::move(cuts)};
}
void put(vector<Box>& b,const Rail& r,const V& ids,const V& cuts){
    for(int j=0,y=0;j<int(ids.size());++j){
        int e=j<int(cuts.size())?cuts[j]:r.h;
        b[ids[j]]={r.y+y,r.x,r.y+e,r.r};y=e;
    }
}
int lower(const V& a,const V& ids,const Rail& r,int degree){
    // This lower bound remains valid for partial-width overlaps: max reward
    // for one cut is 2 * width * degree.
    return rails31::floorloss(r.h,a,ids,r.w())-degree*r.w()*int(ids.size()-1);
}
bool patch_day(const Solver& s,int d,vector<vector<Box>>&b,vector<Walls>& walls,int tries,Clock::time_point end,rails31::Rng& rng,bool flexible=true){
    auto ptr=[&](int t)->const Walls*{return 0<=t&&t<s.d?&walls[t]:nullptr;};
    const auto *previous=ptr(d-1),*next=ptr(d+1);const int degree=(previous!=nullptr)+(next!=nullptr);
    const auto&a=s.area[d];
    auto R=scan(s,d,b[d],previous,next);
    int rn=R.size();bool took=false;
    struct Move{int i,j,delta;V x,y,c,k;};
    for(int pass=0;pass<2&&Clock::now()<end;++pass){
        Move best{-1,-1,0,{},{},{},{}};
        auto trial=[&](int i,int j,V x,V y,bool force_full){
            Rail &A=R[i],&B=R[j>=0?j:i];
            if(!feasible(A,x)||(j>=0&&!feasible(B,y)))return;
            int lower0=lower(a,x,A,degree),lower1=j>=0?lower(a,y,B,degree):0;
            int before=A.initial+(j>=0?B.initial:0);
            if(lower0+lower1>=before+best.delta)return;
            auto c=place(a,x,A,degree,force_full);
            if(c.first+lower1>=before+best.delta)return;
            pair<int,V> v;
            if(j>=0)v=place(a,y,B,degree,force_full);
            const int delta=c.first+v.first-before;
            if(delta<best.delta)best=Move{i,j,delta,std::move(x),std::move(y),std::move(c.second),std::move(v.second)};
            ++stats.trials;
        };
        for(int i=0;i<rn&&Clock::now()<end;++i)if(R[i].ids.size()>1){
            trial(i,-1,R[i].ids,{},true);
            if(pass==0){auto rev=R[i].ids;reverse(rev.begin(),rev.end());trial(i,-1,std::move(rev),{},false);}
        }
        if(flexible&&rn>1)for(int t=0;t<tries&&Clock::now()<end;++t){
            int i=rng.next(rn),j=rng.next(rn-1);if(j>=i)++j;
            V x=R[i].ids,y=R[j].ids;
            int u=rng.next(x.size()),v=rng.next(y.size());
            int mode=rng.next(5);
            if(mode<2&&x.size()>1){
                y.insert(y.begin()+v+(mode==0),x[u]);x.erase(x.begin()+u);
            }else if(mode==2&&y.size()>1){
                x.insert(x.begin()+u+1,y[v]);y.erase(y.begin()+v);
            }else swap(x[u],y[v]);
            if(t%6==0){stable_sort(x.begin(),x.end());stable_sort(y.begin(),y.end());}
            trial(i,j,std::move(x),std::move(y),t%6==2);
        }
        if(best.i<0)break;
        // Verify every selected change including cut union at fixed neighbor boundaries.
        const int i=best.i,j=best.j;
        auto w0=walls[d];
        int before=score_day(s,d,b[d]);
        auto transition=[&](const Walls&e){int q=0;for(auto t:{previous,next})if(t)q+=templates31::length(*t)+templates31::length(e)-2*templates31::overlap(*t,e);return q;};
        before+=transition(w0);
        put(b[d],R[i],best.x,best.c);
        if(j>=0){
            if(best.x.size()!=R[i].ids.size())++stats.counts;
            put(b[d],R[j],best.y,best.k);
        }
        const int nowarea=score_day(s,d,b[d]);
        auto w1=templates31::walls(b[d],s.H(),s.w);
        int delta=nowarea+transition(w1)-before;
        assert(delta==best.delta&&delta<0);
        walls[d]=std::move(w1);
        stats.gain-=delta;++stats.kept;took=true;
        auto bonus=relabel(s,d,b[d]);stats.gain+=bonus;stats.resort_gain+=bonus;stats.relabels+=bonus>0;
        R=scan(s,d,b[d],previous,next);rn=R.size();
    }
    stats.changed_days+=took;return took;
}
void transpose(vector<vector<Box>>& b){for(auto& q:b)for(auto&x:q){swap(x.a,x.b);swap(x.c,x.d);}}
void search(const Solver&s,vector<vector<Box>>&b,Score&value,Clock::time_point end,bool flex=true){
    stats=Stat{};
    for(int t=0;t<s.d;++t){auto g=relabel(s,t,b[t]);stats.resort_gain+=g;stats.gain+=g;stats.relabels+=g>0;}
    rails31::Rng rng;
    for(int pass=0;pass<8&&Clock::now()+chrono::milliseconds(4)<end;++pass){
        if(pass&1)transpose(b);
        vector<Walls> w;for(const auto &q:b)w.push_back(templates31::walls(q,s.H(),s.w));
        int good=0;
        for(int j=0;j<s.d&&Clock::now()+chrono::milliseconds(2)<end;++j){
            int d=(pass&2)?j:s.d-1-j;
            good+=patch_day(s,d,b,w,pass<2?42:26,end-chrono::milliseconds(1),rng,flex);
        }
        if(pass&1)transpose(b);
        if(pass>=1&&good==0)break;
    }
    value-=stats.gain;
#ifdef AHC031_RAIL_STATS
    cerr<<"PATCH "<<stats.trials<<' '<<stats.kept<<' '<<stats.counts<<' '<<stats.changed_days<<' '<<stats.full<<' '<<stats.gain<<' '<<stats.resort_gain<<' '<<value<<'\n';
#endif
}
}

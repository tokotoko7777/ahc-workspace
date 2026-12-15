namespace railpath31{
using Clock=regimes::Clock;
using railspatch31::Rail;
using V=vector<int>;
using templates31::Walls;
using Key=array<int,4>;
Key key(const Rail&a){return {a.x,a.r,a.y,a.h};}
struct Variant{array<V,2> id,cut;int area,external;};
struct Stats{int layouts=0,windows=0,kept=0,counts=0,days=0,reused=0,states=0;Score gain=0;};
Stats stats;
int dist(const Variant&a,const Variant&b,const array<const Rail*,2>& r){
    int v=0;for(int j=0;j<2;++j)v+=rails31::wall_cost(r[j]->w(),a.cut[j],b.cut[j]);return v;
}
int outside(const Rail&r, const V&c, const Walls* edge){
    if(!edge)return 0;
    int z=int(c.size())*r.w();
    for(int y:c){
        y+=r.y;
        auto a=lower_bound((*edge)[0].begin(),(*edge)[0].end(),templates31::Edge{y,-1,-1});
        for(;a!=(*edge)[0].end()&&a->c==y;++a)z-=2*max(0,min(r.r,a->r)-max(r.x,a->l));
    }
    return z;
}
int score(const Solver&s,const vector<vector<Box>>& b){
    int z=1;Walls p;
    for(int t=0;t<s.d;++t){
        const auto w=templates31::walls(b[t],s.H(),s.w);
        if(t)z+=templates31::length(w)+templates31::length(p)-2*templates31::overlap(w,p);
        z+=railspatch31::score_day(s,t,b[t]);p=w;
    }
    return z;
}
bool offer(const Solver&s,vector<vector<Box>>&b,const vector<Walls>&walls,
           const vector<map<Key,Rail>>& traces,int l,int h,Key one,Key two,rails31::Rng&rng,
           Clock::time_point stop,bool allow_reuse,bool allow_transfer){
    const int D=h-l;
    assert(D>=2);
    const array<const Rail*,2> initial={&traces[l].at(one),&traces[l].at(two)};
    vector<vector<Variant>> v(D);
    const auto *before=l?&walls[l-1]:nullptr,*after=h<s.d?&walls[h]:nullptr;
    for(int i=0;i<D;++i){
        if(Clock::now()>=stop)return false;
        const int d=l+i;
        const array<const Rail*,2> rails={&traces[d].at(one),&traces[d].at(two)};
        const V& demand=s.area[d];int degree=(d>0)+(d+1<s.d);
        auto add=[&](array<V,2> labels,array<V,2> cuts,bool optimal_label){
            assert(!labels[0].empty()&&!labels[1].empty());
            if(optimal_label){
                V id=labels[0];id.insert(id.end(),labels[1].begin(),labels[1].end());sort(id.begin(),id.end());
                vector<tuple<int,int,int>> loc;
                for(int j=0;j<2;++j){
                    labels[j].resize(cuts[j].size()+1);
                    for(int k=0,y=0;k<int(labels[j].size());++k){
                        int e=k<int(cuts[j].size())?cuts[j][k]:rails[j]->h;
                        loc.emplace_back((e-y)*rails[j]->w(),j,k);y=e;
                    }
                }
                assert(loc.size()==id.size());
                sort(loc.begin(),loc.end());
                for(int p=0;p<int(id.size());++p){auto [_,j,k]=loc[p];labels[j][k]=id[p];}
            }
            if(!railspatch31::feasible(*rails[0],labels[0])||!railspatch31::feasible(*rails[1],labels[1]))return;
            int area=rails31::penalty(rails31::values(demand,labels[0]),cuts[0],rails[0]->w(),rails[0]->h)
                    +rails31::penalty(rails31::values(demand,labels[1]),cuts[1],rails[1]->w(),rails[1]->h);
            int a=0;
            for(int j=0;j<2;++j){
                if(i==0)a+=outside(*rails[j],cuts[j],before);
                if(i==D-1)a+=outside(*rails[j],cuts[j],after);
            }
            for(int j=0;j<int(v[i].size());++j)if(v[i][j].cut==cuts){
                if(v[i][j].area<=area)return;
                if(j!=0){v[i][j]={std::move(labels),std::move(cuts),area,a};return;}
                for(int k=1;k<int(v[i].size());++k)if(v[i][k].cut==cuts){v[i][k]={std::move(labels),std::move(cuts),area,a};return;}
                // Entry zero retains original label IDs so the current
                // complete path has its own exact reference cost.
                break;
            }
            v[i].push_back({std::move(labels),std::move(cuts),area,a});
        };
        array<V,2> old={rails[0]->ids,rails[1]->ids},c0={rails[0]->cuts,rails[1]->cuts};
        add(old,c0,false);
        if(allow_reuse){
            add(old,c0,true);
            for(int j=l;j<h;++j)if(j!=d){
                const auto&a=traces[j].at(one);const auto&b=traces[j].at(two);
                if(a.ids.size()+b.ids.size()!=old[0].size()+old[1].size())continue;
                add(old,{a.cuts,b.cuts},true);
            }
        }
        if(allow_transfer)for(int t=0;t<18&&Clock::now()<stop;++t){
            auto a=old;int p=rng.next(2),q=1-p;
            int x=rng.next(a[p].size()),y=rng.next(a[q].size());
            if(t%4!=0&&a[p].size()>=2){
                a[q].insert(a[q].begin()+y+int(rng.next(2)),a[p][x]);
                a[p].erase(a[p].begin()+x);
            }else swap(a[p][x],a[q][y]);
            if(t%5==1){sort(a[0].begin(),a[0].end());sort(a[1].begin(),a[1].end());}
            if(!railspatch31::feasible(*rails[0],a[0])||!railspatch31::feasible(*rails[1],a[1]))continue;
            if(v[i].size()>=12)break;
            int low=rails31::floorloss(rails[0]->h,demand,a[0],rails[0]->w())
                +rails31::floorloss(rails[1]->h,demand,a[1],rails[1]->w());
            auto maxdiff=[&](){int val=0;for(int j=0;j<2;++j)val+=degree*rails[j]->w()*int(a[j].size()+old[j].size()-2);return val;};
            if(low>v[i][0].area+maxdiff())continue;
            array<V,2> cuts;
            for(int j=0;j<2;++j)cuts[j]=railspatch31::place(demand,a[j],*rails[j],degree,false).second;
            add(std::move(a),std::move(cuts),true);
        }
    }
    int old=0;
    V prev;
    vector<V> parent(D);
    for(int i=0;i<D;++i){
        int M=v[i].size();stats.states+=M;
        V q(M);parent[i].resize(M);
        old+=v[i][0].area+v[i][0].external;
        if(i)old+=dist(v[i][0],v[i-1][0],initial);
        for(int j=0;j<M;++j){
            int cost=0,k=0;
            if(i){
                cost=INT_MAX;
                for(int t=0;t<int(prev.size());++t){
                    int a=prev[t]+dist(v[i-1][t],v[i][j],initial);
                    if(a<cost)cost=a,k=t;
                }
            }
            q[j]=cost+v[i][j].area+v[i][j].external;
            parent[i][j]=k;
        }
        prev.swap(q);
    }
    ++stats.windows;
    int j=min_element(prev.begin(),prev.end())-prev.begin(),gain=old-prev[j];
    if(!gain)return false;
    assert(gain>0);
    const int whole=score(s,b);
    for(int i=D-1;i>=0;--i){
        const auto&a=v[i][j];
        if(j){
            ++stats.days;
            stats.counts+=a.cut[0].size()!=v[i][0].cut[0].size();
            if(i&&a.cut==v[i-1][parent[i][j]].cut)++stats.reused;
            for(int k=0;k<2;++k)railspatch31::put(b[l+i],*initial[k],a.id[k],a.cut[k]);
        }
        j=parent[i][j];
    }
    assert(whole-score(s,b)==gain);
    for(int i=l;i<h;++i)gain+=railspatch31::relabel(s,i,b[i]);
    stats.gain+=gain;++stats.kept;return true;
}
void search(const Solver&s,vector<vector<Box>>& b,Score& incumbent,Clock::time_point stop,bool reuse,bool transfer){
    rails31::Rng rng;
    for(int axis=0;axis<2&&Clock::now()+chrono::milliseconds(6)<stop;++axis){
        if(axis)railspatch31::transpose(b);
        vector<Walls> walls;
        vector<map<Key,Rail>> lanes(s.d);
        auto all=[&](){
           walls.clear();for(const auto &q:b)walls.push_back(templates31::walls(q,s.H(),s.w));
           for(int i=0;i<s.d;++i){
               lanes[i].clear();
               auto r=railspatch31::scan(s,i,b[i],i?&walls[i-1]:nullptr,i+1<s.d?&walls[i+1]:nullptr);
               for(auto &q:r)lanes[i].emplace(key(q),std::move(q));
           }
        };
        all();
        for(int t=0;t<max(12,min(60,s.d*3))&&Clock::now()+chrono::milliseconds(3)<stop;++t){
            int d=(t*7+axis*3)%max(1,s.d-1);
            vector<Key> m;
            for(auto&[k,r]:lanes[d])if(lanes[d+1].contains(k))m.push_back(k);
            if(m.size()<2)continue;
            int i=rng.next(m.size()),j=rng.next(m.size()-1);if(j>=i)++j;
            const Key a=m[i],q=m[j];
            auto test=[&](int c){return lanes[c].contains(a)&&lanes[c].contains(q);};
            int lo=d,hi=d+2;
            int count=2+t%7;
            while(lo>0&&hi-lo<count&&test(lo-1))--lo;
            while(hi<s.d&&hi-lo<count&&test(hi))++hi;
            if(offer(s,b,walls,lanes,lo,hi,a,q,rng,stop-chrono::milliseconds(2),reuse,transfer))all();
        }
        if(axis)railspatch31::transpose(b);
    }
    incumbent-=stats.gain;
#ifdef AHC031_RAIL_STATS
    cerr<<"PATH "<<stats.windows<<' '<<stats.kept<<' '<<stats.counts<<' '<<stats.days<<' '<<stats.reused<<' '<<stats.states<<' '<<stats.gain<<' '<<incumbent<<'\n';
#endif
}
}

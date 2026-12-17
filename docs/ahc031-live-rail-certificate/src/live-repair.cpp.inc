namespace live_rail_cert {
namespace fe=fixed_rail_envelope;
using Clock=regimes::Clock;
using Rail=railspatch31::Rail;
using Sol=vector<vector<Box>>;
using R=templates31::Walls;
using V=vector<int>;
struct View{Sol boxes;vector<R> walls;};
struct Job{int dir,day;Rail a,b;int debt;};
struct Replace{long long gain=0;vector<pair<int,Box>> output;};
struct Stat{
    long long masks=0, cert=0, pairs=0, full_jobs=0, changed=0, gain=0, us=0, before=0;
    uint64_t fingerprint=0;
};
Stat book;
int patch_debt(const Solver& s,int d,const View&v,const Rail&a,const Rail&b){
    int z=0;
    for(const auto* r:{&a,&b})for(int id:r->ids)
        z+=100*max(0,s.area[d][id]-templates31::capacity(v.boxes[d][id]));
    return z;
}
Replace offer(const Solver& s,const View&v,const Job&j,Clock::time_point limit){
    const auto&a=j.a;const auto&b=j.b;
    const int d=j.day,H=a.h,degree=(d>0)+(d+1<s.d),L=a.w(),R=b.w();
    V ids=a.ids;ids.insert(ids.end(),b.ids.begin(),b.ids.end());
    sort(ids.begin(),ids.end(),[&](int x,int y){
        const auto l=v.boxes[d][x],r=v.boxes[d][y];
        return pair{l.a+l.c,x}<pair{r.a+r.c,y};
    });
    const auto val=rails31::values(s.area[d],ids);
    V aw[2];
    long long before=j.debt;
    int side=0;
    for(auto r:{&a,&b}){
        auto &w=aw[side++];
        w.assign(H+1,0);
        before+=1LL*degree*r->w()*int(r->cuts.size());
        for(int h:{d-1,d+1})if(0<=h&&h<s.d)for(auto e:v.walls[h][0])
            if(r->y<e.c&&e.c<r->y+H)
                w[e.c-r->y]+=2*max(0,min(r->r,e.r)-max(r->x,e.l));
        for(int y:r->cuts)before-=w[y];
    }
    // For constructing a zero-overlap certificate the lower envelope is
    // not needed. Keep all exact mask counts and only compute the upper.
    rail_subset::Strip two[]={rail_subset::Strip(val,L),rail_subset::Strip(val,R)};
    const unsigned all=(1u<<ids.size())-1;
    pair<long long,unsigned> best{before,0};
    bool exhausted=true;
    for(unsigned mask=1;mask<all;++mask){
        if((mask&63u)==1u&&Clock::now()>=limit){exhausted=false;break;}
        int k0=popcount(mask),k1=popcount(all^mask);
        if(k0>H||k1>H)continue;
        ++book.masks;
        int q=100*(two[0].loss(mask,H)+two[1].loss(all^mask,H));
        if(q>=j.debt)continue;
        long long upper=q+1LL*degree*(L*(k0-1)+R*(k1-1));
        if(upper>=before)continue;
        ++book.cert;best=min(best,pair{upper,mask});
    }
    book.full_jobs+=exhausted;
    Replace ans;
    if(!best.second)return ans;
    long long cost=0;
    int area=0;
    for(int p=0;p<2;++p){
        const auto&rail=p?b:a;
        V ix;
        for(int i=0;i<int(ids.size());++i)if(p==!(best.second>>i&1u))ix.push_back(ids[i]);
        auto demand=rails31::values(s.area[d],ix);
        auto len=fe::minimum_shortfall_lengths(demand,rail.w(),H);
        int y=0;
        for(int i=0;i<int(ix.size());++i){
            area+=100*max(0,demand[i]-rail.w()*len[i]);
            Box q{rail.y+y,rail.x,rail.y+y+len[i],rail.r};
            y+=len[i];
            if(y<H)cost+=degree*rail.w()-aw[p][y];
            if(j.dir){swap(q.a,q.b);swap(q.c,q.d);}
            ans.output.emplace_back(ix[i],q);
        }
        assert(y==H);
    }
    cost+=area;
    assert(cost<=best.first&&best.first<before&&area<j.debt);
    ans.gain=before-cost;
    return ans;
}
uint64_t hash_boxes(const Sol&b){
    uint64_t h=0xc8d55bce222f2e67ULL;
    for(auto&v:b)for(auto [a,b,c,d]:v)for(unsigned z:{unsigned(a),unsigned(b),unsigned(c),unsigned(d)})
        h=(h^z)*0x100000001b3ULL;
    return h;
}
void search(const Solver&s,Sol& current,Score&actual,Clock::time_point outer,bool commit,bool diag){
    book={};
    const auto start=Clock::now(),limit=outer-chrono::milliseconds(4);
    if(diag){
        book.before=railpath31::score(s,current);
        book.fingerprint=hash_boxes(current);
    }
    if(start+chrono::milliseconds(2)>=limit)return;
    vector<int> debt(s.d);
    bool shortage=false;
    for(int d=0;d<s.d;++d){debt[d]=railspatch31::score_day(s,d,current[d]);shortage|=debt[d]>0;}
    if(!shortage)return;
    array<View,2> views{View{current,{}},View{current,{}}};
    railspatch31::transpose(views[1].boxes);
    vector<Job> list;
    for(int a=0;a<2;++a){
        auto&v=views[a];
        if(Clock::now()>=limit)break;
        for(auto& b:v.boxes)v.walls.push_back(templates31::walls(b,s.w,s.w));
        for(int d=0;d<s.d&&Clock::now()<limit;++d)if(debt[d]){
            auto x=railspatch31::scan(s,d,v.boxes[d],nullptr,nullptr);
            for(const auto&u:x)for(const auto&w:x)if(u.r==w.x&&u.h==w.h&&u.y==w.y&&u.ids.size()+w.ids.size()<=12){
                int debt=patch_debt(s,d,v,u,w);
                if(debt>0)list.push_back({a,d,u,w,debt});
            }
        }
    }
    stable_sort(list.begin(),list.end(),[](const auto&a,const auto&b){return a.debt>b.debt;});
    if(list.size()>32)list.resize(32);
    vector<Replace> best(s.d);
    for(const auto&j:list)if(Clock::now()<limit){
        ++book.pairs;
        auto q=offer(s,views[j.dir],j,limit);
        if(q.gain>best[j.day].gain)best[j.day]=std::move(q);
    } else break;
    long long total[2]={};
    for(int d=0;d<s.d;++d)total[d%2]+=best[d].gain;
    int use=total[1]>total[0];
    book.gain=total[use];
    if(!book.gain){
        book.us=chrono::duration_cast<chrono::microseconds>(Clock::now()-start).count();
        return;
    }
    Sol next=current;
    for(int d=use;d<s.d;d+=2)if(best[d].gain){
        for(auto [i,b]:best[d].output)next[d][i]=b;
        assert(railspatch31::score_day(s,d,next[d])<debt[d]);
        ++book.changed;
    }
    if(diag)assert(railpath31::score(s,next)+book.gain==book.before);
    if(commit){current=std::move(next);actual-=book.gain;}
    book.us=chrono::duration_cast<chrono::microseconds>(Clock::now()-start).count();
}
}

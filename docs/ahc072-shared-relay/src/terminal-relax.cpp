#pragma GCC optimize("O3")
#define main relay_probe_included_entry
#include "probe.cpp"
#undef main
// Non-scoring observer only. Preserve position, outside towers, and the
// multiset of surviving colors. Permit an alternate final tower order.
// No proxy answer is written or passed to an official checker.
Query relaxed(const Board& b,const State& e,State f,const Run& r,Boost x,Query q,
              bool &alt,Work& work){
    const int n=r.amount,h=e[r.v].h-n;if(h<0)return q;
    Tower base=e[r.w],old=f[r.w];
    if(r.v==r.w){base.h=h;trim(base,b.nest[r.v]);}
    if(base.h+n>8)return q;
    for(int ori=0;ori<2;++ori){
        auto t=base;
        for(int j=0;j<n;++j)t.add(e[r.v].a[h+(ori?n-1-j:j)]);
        trim(t,b.nest[r.w]);
        if(t==old||t.h!=old.h||!std::is_permutation(t.a.begin(),t.a.begin()+t.h,old.a.begin(),old.a.begin()+old.h))continue;
        alt=true;f[r.w]=t;auto a=packet(b,e,f,r.v,r.w,n,x,work);
        if(a.any.len<q.any.len)q.any=std::move(a.any);
        if(a.boost.len<q.boost.len)q.boost=std::move(a.boost);
    }
    return q;
}
int main(int argc,char**argv){
    if(argc!=3)return 2;
    std::ifstream in(argv[1]),answer(argv[2]);auto b=readBoard(in);auto m=readMoves(b,answer);
    auto old=snapshots(b,b.initial,m);
    auto scope=windows(b,service_runs(b,m,old));
    cout<<"windows,anchors,used_strict,used_relax,alt_offer,base_shorter,boost_shorter,"
        "strict0,strict1,strict2,strict3,relaxed0,relaxed1,relaxed2,relaxed3,max_raw_strict,max_raw_relaxed\n";
    Work work;int good=0,stb=0,lob=0,altN=0,baseN=0,boostN=0,ms=0,ml=0;array<int,4> sx{},lx{};
    for(const auto& t:scope){
        array<Route,3> base,lo;Stats stats;
        for(int i=0;i<3;++i){
            const auto&r=t[i];auto strict=packet(b,old[r.l],old[r.r],r.v,r.w,r.amount,{},work);
            base[i]=strict.any;bool alternate=false;
            lo[i]=relaxed(b,old[r.l],old[r.r],r,{},std::move(strict),alternate,work).any;
            baseN+=lo[i].len<base[i].len;
        }
        for(const auto&a:anchors(b,m,old,t,stats)){
            auto c=build_routes(b,old,t,a,base,stats);if(!c.ready)continue;
            ++good;int d0=0,d1=0,rs=0,rl=0;
            for(int i=0;i<3;++i){
                const auto& r=t[i];auto e=old[r.l],f=old[r.r];
                assert(apply_offset(e,old[t[0].l],a)&&apply_offset(f,old[t[0].l],a));
                bool alt=false;
                auto v=relaxed(b,e,f,r,{a.station,a.h,a.donor},c.alt[i],alt,work);
                altN+=alt;
                stb+=c.alt[i].boost.found();lob+=v.boost.found();
                boostN+=v.boost.len<c.alt[i].boost.len;
                const int db=base[i].len-c.alt[i].boost.len,dl=lo[i].len-v.boost.len;
                if(db>0){++d0;rs+=db;}
                if(dl>0){++d1;rl+=dl;}
            }
            ++sx[d0];++lx[d1];ms=max(ms,rs);ml=max(ml,rl);
        }
    }
    cout<<scope.size()<<','<<good<<','<<stb<<','<<lob<<','<<altN<<','<<baseN<<','<<boostN;
    for(int j:sx)cout<<','<<j;
    for(int j:lx)cout<<','<<j;
    cout<<','<<ms<<','<<ml<<'\n';
}

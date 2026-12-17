#pragma GCC optimize("O3")
#define main relay_probe_included_entry
#include "probe.cpp"
#undef main
int main(int argc,char**argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    if(argc!=3)return 2;
    ifstream in(argv[1]),answer(argv[2]);auto b=readBoard(in);auto m=readMoves(b,answer);
    auto old=snapshots(b,b.initial,m);
    const auto scope=windows(b,service_runs(b,m,old));
    cout<<"window,old_l,old_r,old_leg0,old_leg1,old_leg2,exact0,exact1,exact2,"
        "potential,offered,valid,benefit0,benefit1,benefit2,benefit3,"
        "capacity_blocked_services,boost_paths,max_raw_gain,total_edges\n";
    int idx=0;
    for(const auto&t:scope){
        Stats stats;
        array<Route,3> base;
        for(int i=0;i<3;++i)base[i]=packet(b,old[t[i].l],old[t[i].r],t[i].v,t[i].w,t[i].amount,{},stats.work).any;
        array<int,4> ways{};int clipped=0,raw=0,boost=0;
        for(const auto&a:anchors(b,m,old,t,stats)){
            auto c=build_routes(b,old,t,a,base,stats);
            if(!c.ready)continue;
            int benef=0,save=0;
            for(int i=0;i<3;++i){
                const auto& p=c.alt[i].boost;
                clipped+=t[i].amount+a.h+1>8;
                boost+=p.found();
                if(p.found()&&base[i].len>p.len){++benef;save+=base[i].len-p.len;}
            }
            ++ways[benef];raw=max(raw,save);
        }
        cout<<++idx<<','<<t[0].l<<','<<t[2].r;
        for(auto g:t)cout<<','<<g.r-g.l;
        for(auto g:base)cout<<','<<g.len;
        cout<<','<<stats.potential<<','<<stats.offered<<','<<stats.valid;
        for(int n:ways)cout<<','<<n;
        cout<<','<<clipped<<','<<boost<<','<<raw<<','<<stats.work.edges<<'\n';
    }
}

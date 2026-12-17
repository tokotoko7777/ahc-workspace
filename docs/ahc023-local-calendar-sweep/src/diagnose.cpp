#pragma GCC optimize("O3")
#define main evaluated_local_calendar_main
#include "probe.cpp"
#undef main
int main(int argc,char** argv){
    if(argc!=3)return 2;
    ifstream f(argv[1]),g(argv[2]);Board b(f);Schedule s(b,g);
    auto [all,core]=propose(s);
    cout<<"index,left,right,cell0,cell1,cell2,headroom,mutable_installs,types,nominal_stock,phase_masks_rejected,"
        "base_window,exact_gain,unconstrained_gain,exact_cutoff,relaxed_cutoff,exact_steps,relaxed_steps\n";
    for(int i=0;i<core;++i){
        auto j=all[i];auto q=assemble(s,j);
        int supply=0,total=0,bad=0;
        for(auto&k:q.stock)supply+=k.ids.size();
        for(auto&u:q.released)for(auto x:u)total+=b.c[x.k].value();
        for(auto& ph:q.reach)for(int a:ph)bad+=a<0;
        auto strict=solve(b,q,7);
        // Remove only accessibility, leaving compressed inventory, finite
        // horizons, crop occupancy and external frozen intervals intact.
        // No proxy plan is ever executed or written.
        for(auto& ph:q.reach)ph.fill(7);
        auto relaxed=solve(b,q,7);
        assert(!strict.report.finished||!relaxed.report.finished||strict.gain<=relaxed.gain);
        cout<<i+1<<','<<j.l<<','<<j.r<<','<<j.site[0]<<','<<j.site[1]<<','<<j.site[2]<<','<<j.headroom<<','<<j.inside
           <<','<<q.stock.size()-1<<','<<supply<<','<<bad<<','<<total<<','<<strict.gain<<','<<relaxed.gain<<','
           <<!strict.report.finished<<','<<!relaxed.report.finished<<','<<strict.report.work.transitions<<','
           <<relaxed.report.work.transitions<<'\n';
    }
}

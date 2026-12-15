#pragma GCC optimize("O3")
#include "engine.hpp"
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    World w;w.read(cin);
    int old=INT_MAX,res=INT_MAX,graphs=0,wins=0,valid=0;
    uint32_t x=2256681;
    for(int f:{4,7,10,3,6,w.n-1,5,2}){
        Nav a(w,string(f,'F'));
        a.refine(rn(x),250,Clock::time_point::max());
        const auto at=a.best;
        if((at&EXMASK)<=C(w.T))old=min(old,int(at>>EC));
        a.task_beam(26,0,Clock::time_point::max());
        if((a.best&EXMASK)<=C(w.T)){
            Sol s;a.eval(a.order,&s);assert(!s.cmd.empty());
            res=min(res,int(s.cmd.size()));++valid;
        }
        wins+=a.best<at;
        ++graphs;
    }
    assert(res<=old);
    cout<<graphs<<','<<wins<<','<<valid<<','<<old<<','<<res<<'\n';
}

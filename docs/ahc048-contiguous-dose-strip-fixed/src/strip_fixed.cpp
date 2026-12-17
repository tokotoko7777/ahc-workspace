#define AHC048_UNIT
#include "../run/early_solver.cpp"
#include "strip48.hpp"
#include <fstream>
using namespace std;
static void print_to(const string& path,const dose48::Plate&p){
    ofstream out(path);
    assert(out);
    auto* prev=cout.rdbuf(out.rdbuf());p.print();cout.rdbuf(prev);
}
int main(int argc,char**argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc==2);
    dose48::Plate p;
    if(!(cin>>p.N>>p.K>>p.H>>p.T>>p.D))return 1;
    p.tube.resize(p.K);p.target.resize(p.H);
    for(auto& c:p.tube)for(auto& x:c)cin>>x;
    for(auto& c:p.target)for(auto& x:c)cin>>x;
    long long best=LLONG_MAX;dose48::Plate old;
    for(int q=2;q<=10;++q){
        if(!dose48::arrangement(p.N,(p.K+(p.N-1)/q-1)/((p.N-1)/q)))continue;
        auto z=p;
        auto score=z.solve(q,dose48::Clock::time_point::max());
        if(score<best){best=score;old=move(z);}
    }
    assert(best<LLONG_MAX);
    const auto active=count_if(old.count.begin(),old.count.end(),[](int u){return u>0;});
    const auto ba=strip48::size_of(old,false),bd=strip48::size_of(old,true),bm=strip48::size_of(old,true,true);
    assert(ba.pours==old.pours&&bd.pours+active==old.pours);
    auto a=old,b=old,c=old,d=old,e=old;
    strip48::emit(a,ba,false,false);strip48::emit(b,bd,true,false);strip48::emit(c,bd,true,true);
    strip48::emit_moving(d,bm,false);strip48::emit_moving(e,bm,true);
    assert(d.ops.size()==e.ops.size()&&d.ops.size()<=b.ops.size()&&d.ops.size()<=old.ops.size());
    if(active)assert(d.ops.size()<b.ops.size()&&d.ops.size()<old.ops.size());
    // New geometry can have more ops than old for some sequences. Check T before emitting each arm.
    const auto show=[&](string mode,const dose48::Plate& src){
        if(int(src.ops.size())>p.T){cout<<mode<<" overbudget "<<src.ops.size()<<'\n';return;}
        print_to(string(argv[1])+'.'+mode+".out",src);
        cout<<mode<<' '<<src.pours<<' '<<src.ops.size()<<' '<<active<<' '<<ba.mixed<<' '<<old.q<<' '
            <<best+1LL*p.D*(src.pours-old.pours)<<'\n';
    };
    show("old",old);show("reserve",a);show("direct",b);show("compact",c);show("moving",d);show("movingcompact",e);
}

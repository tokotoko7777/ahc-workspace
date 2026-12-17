#include "residue48.hpp"
int main(int argc,char** argv) {
    using namespace residue48;
    ios::sync_with_stdio(false);cin.tie(nullptr);assert(argc==2);
    Plate p;if(!(cin>>p.N>>p.K>>p.H>>p.T>>p.D))return 1;
    p.tube.resize(p.K);p.target.resize(p.H);
    for(auto& v:p.tube)for(auto& j:v)cin>>j;
    for(auto& v:p.target)for(auto& j:v)cin>>j;
    if(p.K<8||p.T<16000){cout<<"no_fraction\n";return 0;}
    auto orig=dose48::plan(p,dose48::Clock::time_point::max());
    if(orig.first==LLONG_MAX){cout<<"no_fraction\n";return 0;}
    p=move(orig.second);const auto base=inspect(p);
    assert(orig.first==base.score&&base.b.need==p.pours&&base.b.ops==int(p.ops.size())&&base.b.active==p.used);
    const string prefix=argv[1];
    emit(p,base,prefix,"base");
    auto a=p,b=p;Metric u,v;
    const auto y=polish(a,true,u),z=polish(b,false,v);
    emit(a,y,prefix,"error");emit(b,z,prefix,"cost");
    cout<<"q "<<p.q<<" K "<<p.K<<" T "<<p.T<<" D "<<p.D<<" H "<<p.H<<'\n';
    auto note=[](const char* name,const Metric&k){
        cout<<"metrics "<<name<<" pairs "<<k.pairs<<" accepted "<<k.accepted<<" edits "<<k.actions
            <<" saved "<<k.paidSaved<<" err_rises "<<k.errors_go_up
            <<" arcs "<<k.arcs<<" dominated "<<k.merged<<" pre_refill_reject "<<k.rejected<<'\n';
    };
    note("error",u);note("cost",v);
}

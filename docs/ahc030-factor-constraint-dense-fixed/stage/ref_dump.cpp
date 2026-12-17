#define AHC030_TEST
#include "formal_baseline.cpp"
#include "factor.inc"
#include "dense.inc"
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc==3);int when=atoi(argv[1]),which=atoi(argv[2]);
    Solver s;s.read();int D;cin>>D;
    assert(when>=1&&when<=D);
    const auto inf=Clock::time_point::max();
    for(int i=1;i<=when;++i){int a,b;cin>>a>>b;assert(a>=0&&a<s.L&&s.observed[a]<0);s.observed[a]=b;s.propagate(inf);}
    int k=0;
    for(const auto& c:terminal::separate(s))if(c.var.size()>=2){
        if(k++!=which)continue;
        auto g=factor30::make(s,c);
        auto x=dense30::solve<true>(g,{4096,900000,inf});
        assert(x.complete&&x.count>0&&x.exact_certain);
        cout<<setprecision(17)<<x.count<<'\n'<<x.possible.to_string()<<'\n'<<x.certain.to_string()<<'\n';
        cout<<g.v.size();
        for(const auto& v:g.v)cout<<' '<<v.field;
        cout<<'\n';
        for(int i=0;i<int(g.v.size());++i){
            const auto& v=g.v[i];
            vector<double> mass(s.shapes[v.field].pos.size(),-1.);
            for(int j=0;j<int(v.atoms.size());++j){
                const auto& t=v.atoms[j];const double y=x.mass[i][j]/t.site.size();
                for(int p:t.site)mass[p]=y;
            }
            cout<<v.field<<' '<<mass.size();
            for(double r:mass)cout<<' '<<r;
            cout<<'\n';
        }
        return 0;
    }
    return 2;
}

#define AHC030_TEST
#include "formal_baseline.cpp"
#include "factor.inc"
#include "dense.inc"
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc==3);int when=atoi(argv[1]),which=atoi(argv[2]);
    Solver s;s.read();int D;cin>>D;assert(when>=1&&when<=D);
    const auto inf=Clock::time_point::max();
    for(int i=1;i<=when;++i){int a,b;cin>>a>>b;assert(a>=0&&a<s.L&&s.observed[a]<0);s.observed[a]=b;s.propagate(inf);}
    int k=0;
    for(const auto& c:terminal::separate(s))if(c.var.size()>=2){
        if(k++!=which)continue;
        const auto g=factor30::make(s,c);
        const auto x=dense30::solve(g,{4096,900000,inf});
        assert(x.complete&&x.count>0);
        signatures30::Weight a(s.m),b(s.m);
        for(int i=0;i<int(g.v.size());++i){
            const auto& v=g.v[i];a[v.field].assign(s.shapes[v.field].pos.size(),0.);
            for(int j=0;j<int(v.atoms.size());++j){
                const auto& z=v.atoms[j];
                const double w=x.mass[i][j]/(x.count*z.site.size());
                for(int p:z.site)a[v.field][p]=w;
            }
        }
        factor30::Mask must,may;
        for(int i=0;i<s.L;++i){must[i]=s.lower[i]>0;may[i]=s.upper[i]>0;}
        const int plain=s.next_dig();
        const int uniform=signatures30::next(s,b,must,may);
        const int weighted=signatures30::next(s,a,must,may);
        const int uniform_model=signatures30::next(s,b,x.certain,x.possible);
        const int weighted_model=signatures30::next(s,a,x.certain,x.possible);
        cout<<plain<<'\t'<<uniform<<'\t'<<weighted<<'\t'<<uniform_model<<'\t'<<weighted_model<<'\n';
        return 0;
    }
    return 2;
}

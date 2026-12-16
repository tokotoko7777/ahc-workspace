#define AHC030_TEST 1
#include "frontier-arm.cpp"
int main(){
    std::mt19937 r(5517081);
    const auto stop=Clock::now()+std::chrono::seconds(45);
    int checks=0,modeled=0;
    for(int i=0;i<2500;++i){
        Solver s; s.L=36;s.n=6;s.m=2+r()%7;s.eps=.12;
        s.observed.fill(-1);
        s.shapes.resize(s.m);
        std::array<int,Limit> actual{};
        for(int j=0;j<s.m;++j){
            auto& sh=s.shapes[j];const int count=2+r()%3,n=1+r()%6;sh.active_count=count;s.total+=n;
            for(int k=0;k<count;++k){
                Placement p;
                while(int(p.cells.size())<n){
                    const int c=r()%s.L;
                    if(p.mask[c])continue;
                    p.mask[c]=1;p.cells.push_back(c);++sh.cover[c];
                    if(k==0)++actual[c];
                }
                sh.pos.push_back(std::move(p));
            }
        }
        for(int j=0;j<9;++j){const int c=r()%s.L;s.observed[c]=actual[c];}
        s.propagate(stop);
        for(const auto& comp:terminal::separate(s)){
            const auto g=frontier30::make(s,comp,stop,100000);
            const auto old=signatures30::meet(s,comp,stop,100000);
            assert(old.complete&&g);
            assert(g->total==old.count);++modeled;
            for(int k=0;k<4;++k){
                int q=int(r()%(s.L+1))-1,t=int(r()%(s.L+1))-1;
                const auto a=frontier30::paired(s,*g,q,t);
                const auto b=project30::pairedDist(s,old,q,t);
                project30::P pa{},pb{};
                bool ok=signatures30::placements(old,[&](const terminal::Assignment& ass){
                    int x=0,y=0;
                    for(int i=0;i<int(old.vars.size());++i){
                        const auto& p=s.shapes[old.vars[i]].pos[ass[i]];
                        x+=q>=0&&p.mask[q];y+=t>=0&&p.mask[t];
                    }
                    ++pa[x];if(!y)++pb[x];return true;
                },stop);
                assert(ok);
                for(int j=0;j<21;++j){
                    assert(abs(a.all[j]-pa[j]/old.count)<2.e-12);
                    assert(abs(a.none[j]-pb[j]/old.count)<2.e-12);
                    assert(abs(a.all[j]-b.all[j])<2.e-12);
                    assert(abs(a.none[j]-b.none[j])<2.e-12);
                }
                ++checks;
            }
        }
    }
    Solver s; s.L=100;s.n=10;s.m=20;s.eps=.11;s.total=40;s.observed.fill(-1);s.shapes.resize(s.m);
    terminal::Component comp;
    for(int f=0;f<s.m;++f){
        comp.var.push_back(f);auto& sh=s.shapes[f];
        for(int k=0;k<2;++k){
            const int loc=k==0?f:(f+1)%20;
            const int target=k==0?21:22;
            for(int j=0;j<11;++j){
                Placement p;p.mask[loc]=p.mask[target]=1;p.cells={loc,target};
                sh.pos.push_back(p);sh.cover[loc]++;sh.cover[target]++;sh.active_count++;
            }
        }
        s.observed[f]=1;
        comp.cons.push_back({f,1,(1u<<f)|(1u<<((f+19)%20))});
    }
    assert(!frontier30::make(s,comp,stop,1));
    auto g=frontier30::make(s,comp,stop,100000);
    assert(g&&g->width<=3&&g->edge_count<120);
    assert(abs(g->total/(2*pow(11.,20))-1)<1.e-14);
    const auto p=frontier30::paired(s,*g,21,22);
    assert(abs(p.all[0]-.5)<1.e-12&&abs(p.all[20]-.5)<1.e-12&&abs(p.none[20]-.5)<1.e-12);
    // Independent nuisance cannot increase expected quadratic support gain.
    for(int i=0;i<32000;++i){
        project30::P a{},b{},z{};
        double su=0.,suv=0.;
        const int n=2+r()%8,m=2+r()%8;
        for(int j=0;j<n;++j){
            int x=1+r()%100,y=r()%(x+1);
            a[j]=x;b[j]=y;su+=x;
        }
        for(int j=0;j<m;++j){z[j]=1+r()%100;suv+=z[j];}
        for(int j=0;j<n;++j){a[j]/=su;b[j]/=su;}
        for(int j=0;j<m;++j)z[j]/=suv;
        const auto av=project30::times(a,n-1,z,m-1),bv=project30::times(b,n-1,z,m-1);
        assert(project30::gain(av,bv,n+m-2,1)<=project30::gain(a,b,n-1,1)+1.e-12);
    }
    std::cout<<modeled<<" layout DAGs / "<<checks<<" projections / "<<g->edge_count<<" edges for 2*11^20 / 32000 nuisance bounds\n";
}

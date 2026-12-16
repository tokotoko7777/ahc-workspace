#define AHC030_TEST 1
#include "frontier-arm.cpp"
int main(int argc,char** argv){
    assert(argc==3);
    const bool front=std::string(argv[1])=="new", ring=std::string(argv[2])=="ring";
    const auto beg=Clock::now(), stop=beg+std::chrono::seconds(45);
    unsigned long long hash=14335431024793ull;int nodes=0,probes=0;
    for(int k=0;k<16;++k){
        Solver s;s.n=10;s.L=100;s.m=20;s.eps=.08;s.shapes.resize(s.m);s.total=40;s.observed.fill(-1);
        terminal::Component cp;
        for(int f=0;f<s.m;++f){
            cp.var.push_back(f);auto& sh=s.shapes[f];
            for(int b=0;b<2;++b){
                int a=ring?(b?f:(f+1)%s.m):(b?0:f+3);
                int c=30+(f+3*b+3*k)%16;
                for(int j=0;j<1+(k+b)%2;++j){
                    Placement p;p.cells={a,c};p.mask[a]=p.mask[c]=true;sh.pos.push_back(p);
                    sh.active_count++;sh.cover[a]++;sh.cover[c]++;
                }
            }
            if(ring){s.observed[f]=1;cp.cons.push_back({f,1,(1u<<f)|(1u<<((f+19)%20))});}
        }
        if(!ring){s.observed[0]=s.m/2;cp.cons.push_back({0,s.m/2,(1u<<s.m)-1});}
        std::shared_ptr<frontier30::Graph> gr;
        signatures30::Exact exact;
        if(front){gr=frontier30::make(s,cp,stop,2000000);assert(gr);nodes+=gr->edge_count;}
        else{exact=signatures30::meet(s,cp,stop,2000000);assert(exact.complete);nodes+=exact.nodes;}
        const double mass=front?gr->total:exact.count;
        hash^=std::rotl(uint64_t(llround(mass)),k);
        for(int i=0;i<32;++i){
            int x=30+(i%16),t=30+((i+k)%16);
            const auto v=front?frontier30::paired(s,*gr,x,t):project30::pairedDist(s,exact,x,t);
            for(int j=0;j<=s.m;++j){
                hash=std::rotl(hash,7)^uint64_t(llround(v.all[j]*1.e12));
                hash=std::rotl(hash,7)^uint64_t(llround(v.none[j]*1.e12));
            }
            ++probes;
        }
    }
    std::cout<<argv[1]<<' '<<argv[2]<<' '<<probes<<' '<<hex<<hash<<dec<<' '<<nodes<<' '
             <<std::chrono::duration<double,std::milli>(Clock::now()-beg).count()<<'\n';
}

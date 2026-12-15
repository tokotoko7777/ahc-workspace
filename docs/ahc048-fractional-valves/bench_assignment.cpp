#define AHC048_UNIT
#include "candidate.cpp"
#include <fstream>
int main(int argc,char** argv){
    using namespace terminal48;
    long long ns[2]{},states=0,arcs=0;int tested=0;
    for(int f=1;f<argc;++f){
        std::ifstream in(argv[f]);int N,K,H,T,D;in>>N>>K>>H>>T>>D;
        std::vector<Color> tube(K),target(H);
        for(auto& c:tube)for(double& x:c)in>>x;
        for(auto& c:target)for(double& x:c)in>>x;
        Engine eng(N,H,T,D,tube,target);
        const auto p=eng.run({4,.65,6.},0,Clock::now()+std::chrono::seconds(2));assert(p);
        Layout t(N,H,p->cells);assert(collect(*p,t,tube));
        for(int l=0;l<H;l+=48){
            int w=std::min(48,H-l);Matrix a(w,w);
            for(int i=0;i<w;++i)for(int j=0;j<w;++j)if(allowed(t,l+i,t.job[l+j])){
                a(i,j)=difference(t.stages[t.job[l+j]],target[l+i]);++arcs;
            }
            states+=w*w;
            double z[2]{};
            for(int i=0;i<2;++i){
                int m=(i+f+l/48)&1;
                auto b=a;Matching h(w,w);
                const auto now=Clock::now();b.prepare(m+1);
                const bool ok=h.solve(b,now+std::chrono::seconds(5));assert(ok);
                ns[m]+=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-now).count();
                z[m]=h.score(b);
            }
            assert(std::abs(z[0]-z[1])<1e-10);++tested;
        }
    }
    std::cout<<"Same fixed windows "<<tested<<", legal arcs "<<arcs<<" / "<<states
             <<", dense ns "<<ns[0]<<", sparse ns "<<ns[1]<<"\n";
}

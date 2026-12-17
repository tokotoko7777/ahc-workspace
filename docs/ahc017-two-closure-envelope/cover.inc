
namespace cover17 {
using Cert=ahc::shortest_pair_cover<MAXV,6>;
using Mask=Cert::Mask;
struct Measure {
    I64 prep_us=0,eval_us=0;
    int endpoints=0,root_work=0,root_all=0,query=0,query_all=0,no_open=0,complete=0;
};
inline Measure measure;
template<int M,int D>
static bool score(Distances& sys,std::vector<int>& x,const std::array<int,D>& days,
    const std::array<int,M>& e,TP stop,envelope17::Kernel& k,
    const std::array<int,M*(M-1)/2>& masks,
    std::array<std::array<I64,M*(M-1)/2>,D>& out,I64 inf,int style,bool use_cover){
    const auto& g=sys.g;
    constexpr int P=M*(M-1)/2;
    int old[M];for(int i=0;i<M;i++){old[i]=x[e[i]];x[e[i]]=-1;}
    bool done=true;
    out={};
    envelope17::SingleBank singles(M);
    std::array<std::array<int,MAXV>,2*M> endpoint;
    int p[MAXV];
    for(int d=0;d<D&&done;d++){
        const int day=days[d];
        Cert cert;std::array<Mask,P> roots;Mask all;
        measure.root_all+=g.n;measure.query_all+=g.n*P;
        auto tt=SearchClock::now();
        if(use_cover){
            int used[2*M],count=0;
            auto distance=[&](int u)->std::span<const int>{
                int j=0;while(j<count&&used[j]!=u)++j;
                if(j==count){
                    used[count++]=u;
                    sys.compute(u,day,endpoint[j].data(),p);
                    ++measure.endpoints;
                }
                return {endpoint[j].data(),std::size_t(g.n)};
            };
            for(int i=0;i<M;i++){
                const auto a=g.e[e[i]];
                const auto u=distance(a.a);const auto v=distance(a.b);
                cert.add(i,u,v,a.w);
            }
            auto best=cert.choose(M);all=best.second;
            for(int i=0;i<P;i++)roots[i]=cert.roots(best.first,masks[i]);
        }else{
            for(int v=0;v<g.n;v++)all.set(v);
            for(auto& a:roots)a=all;
        }
        measure.prep_us+=repair17::micros(tt);tt=SearchClock::now();
        Tree t;
        for(int v=0;v<g.n;v++)if(all.test(v)){
            if((measure.root_work&7)==0&&SearchClock::now()>=stop){done=false;break;}
            unsigned need=0;
            for(int j=0;j<P;j++)if(roots[j].test(v)&&out[d][j]<inf)need|=masks[j];
            if(!need)continue;
            ++measure.root_work;
            if(!sys.initialize(t,v,day)){done=false;break;}
            for(int i=0;i<M;i++)if((need>>i)&1u){
                if(style)k.single(sys,t,x,day,e[i],singles.p[i]);
                else{auto& p=singles.p[i];p.active=false;p.ok=true;p.count=0;p.sum=t.sum;}
            }
            for(int i=0;i<P;i++)if(roots[i].test(v)&&out[d][i]<inf){
                unsigned m=masks[i];
                const int a=std::countr_zero(m),b=std::countr_zero(m&(m-1));
                const auto z=k.evaluate(sys,t,x,day,e[a],e[b],singles.p[a],singles.p[b],style,
                    use_cover?&roots[i]:nullptr);
                ++measure.query;
                if(z.connected)out[d][i]+=z.total-t.sum;
                else out[d][i]=inf;
            }
        }
        measure.eval_us+=repair17::micros(tt);
    }
    for(int i=0;i<M;i++)x[e[i]]=old[i];
    measure.complete+=done;
    return done;
}
static void print(){
    const auto& p=measure;
    std::cerr<<"cover_us="<<p.prep_us<<" covered_eval_us="<<p.eval_us<<" cover_endpoints="<<p.endpoints
        <<" cover_roots="<<p.root_work<<" cover_full_roots="<<p.root_all<<" cover_q="<<p.query
        <<" cover_full_q="<<p.query_all<<" cover_complete="<<p.complete<<' ';
}
}

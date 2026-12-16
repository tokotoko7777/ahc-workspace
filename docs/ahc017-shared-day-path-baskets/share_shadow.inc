#ifndef AHC017_SHARE_SHADOW
#define AHC017_SHARE_SHADOW 0
#endif
#ifndef AHC017_SHARE_SHADOW_RATE
#define AHC017_SHARE_SHADOW_RATE 1097
#endif
namespace sharetrace17 {
struct Tally{
    int sets=0,windows=0,valid=0,cut=0,one=0,two=0,compound=0,
        none_to_joint=0,need_multi=0,more_than_two=0,collocated=0,negative=0,positive=0,zero=0,
        exclusive=0,join_helps=0,barrier=0;
    I64 one_sum=0,two_sum=0,joint_sum=0,synergy=0,conflict=0,tail_gain=0;
};
struct Metrics{std::array<Tally,3> method{};} stat;
struct Run{
    SearchRng rng{0xc55fd52483efa67dull};
    void observe(const Roads& r,const Graph& g,const Sites& sites,std::vector<Tree>& tree,Distances& sys,
                 const sparse17::Price& guide,std::vector<int>& x,const std::vector<int>& load,
                 const bundle17::Bucket& index,const Proposal& p,TP stop){
        for(int gen=0;gen<3;++gen){
            auto& m=stat.method[gen];++m.sets;
            const auto w=share17::choose(r,g,sites,tree,x,load,index,guide,p,rng,gen);
            if(!w.q)continue;
            ++m.windows;
            share17::WindowTransaction tx(w,x);
            UpdateStats ops;
            share17::LocalCost cost{sys,sites,w,tree,tx,ops,stop,!AHC017_FIXED_PROPOSALS,false};
            auto t=cost.init();
            bool aborted=false;
            for(int d=0;d<w.q&&!aborted;++d){
                for(unsigned b=0;b<=w.full();++b){
                    auto& node=t[d][b];
                    if(!w.valid(d,b)){node.known=true;node.exact=share17::INF;continue;}
                    if(node.known){++m.valid;continue;}
                    auto v=cost.value(d,b);
                    if(!v){aborted=true;break;}
                    node.known=true;node.exact=*v;
                    if(*v<share17::INF)++m.valid;else ++m.cut;
                }
            }
            if(aborted)continue;
            const auto a=share17::best_fill(w,t,1,false,false);
            const auto b=share17::best_fill(w,t,2,false,false);
            const auto c=share17::best_fill(w,t,w.n,false,false);
            assert(c.value<=b.value&&b.value<=a.value&&a.value<=0);
            m.one+=a.value<0;m.two+=b.value<0;m.compound+=c.value<0;
            m.none_to_joint+=a.value==0&&c.value<0;
            m.barrier+=b.value==0&&c.value<0;
            m.need_multi+=c.value<a.value;
            m.more_than_two+=c.value<b.value;
            m.one_sum-=a.value;m.two_sum-=b.value;m.joint_sum-=c.value;m.tail_gain+=b.value-c.value;
            if(c.value<0){
                for(int d=0;d<w.q;++d)if(__builtin_popcount(c.group[d])>=2&&(c.group[d]&~unsigned(w.old[d]))){
                    ++m.collocated;break;
                }
            }
            auto safe_table=t;
            for(int d=0;d<w.q;++d){
                const int was=__builtin_popcount(unsigned(w.old[d]));
                for(unsigned k=0;k<=w.full();++k){
                    if(__builtin_popcount(k)>std::max(1,was))safe_table[d][k]={share17::INF,share17::INF,true};
                }
                const I64 z=t[d][0].exact;
                assert(z<share17::INF);
                for(int a=0;a<w.n;++a)for(int b=a+1;b<w.n;++b){
                    const I64 x=t[d][1u<<a].exact,y=t[d][1u<<b].exact,xy=t[d][(1u<<a)|(1u<<b)].exact;
                    if(x>=share17::INF||y>=share17::INF||xy>=share17::INF)continue;
                    const I64 score=xy-x-y+z;
                    if(score<0){++m.negative;m.synergy-=score;}
                    else if(score){++m.positive;m.conflict+=score;}
                    else ++m.zero;
                }
            }
            const auto not_new_same=share17::best_fill(w,safe_table,w.n,false,false);
            ++m.exclusive;m.join_helps+=not_new_same.value>c.value;
        }
    }
};
}

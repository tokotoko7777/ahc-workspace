
#define AHC063_TEST
#include "candidate.cpp"
#include <fstream>
int main(int argc,char** argv) {
    if(argc!=4)return 2;
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    Problem p;
    if(!p.read())return 2;
    std::ifstream source(argv[1]);
    std::string old;char c;
    auto s=p.initial;
    while(source>>c){
        int d=c=='U'?0:c=='D'?1:c=='L'?2:3;
        if(!p.apply(s,d))return 3;
        old+=c;
    }
    int mode=std::atoi(argv[2]);int ms=std::atoi(argv[3]);
    const int warm=p.score(s,old.size());
    Problem::CompactSearch engine(p,warm,old);
    RNG rng{83915227u^43759127u},patch{83915227u^67920121u};
    const auto start=Clock::now();
    const auto cap=start+std::chrono::milliseconds(ms);
    if(mode==0){
        for(int j=0;j<50&&Clock::now()<cap;++j){
            auto starts=engine.pivots(engine.best,true);
            if(j%4&&!starts.empty())
                engine.beam(j%3==2?25:48,5,9,cap,rng,&starts[int(starts.size())-1-j%starts.size()]);
            else engine.beam(j%3==2?25:48,5,9,cap,rng);
        }
    } else if(mode==1){
        const auto d=std::min(cap,start+std::chrono::milliseconds(ms*4/5));
        engine.inventory_priority(patch,d);
    } else {
        const auto d=std::min(cap,start+std::chrono::milliseconds(mode==2?0:ms/3));
        if(mode!=2)engine.inventory_priority(patch,d);
        engine.retro(patch,30,mode==2?0:2,std::max(12,ms/9),cap);
    }
    for(char d:engine.best)std::cout<<d<<'\n';
    std::cerr<<"Cost = "<<engine.incumbent<<'\n';
    std::cerr<<"retro "<<warm<<' '<<engine.rollbacks<<' '<<engine.crossed<<' '<<engine.force_correct<<' '
             <<engine.replay_probes<<' '<<engine.replay_kept<<' '<<engine.rollback_kept<<' '<<engine.passes<<'\n';
}


#define AHC063_TEST
#define FIXED_WORK
#include "candidate.cpp"
#include <fstream>
int main(int argc,char** argv){
    if(argc!=3)return 2;
    Problem p;if(!p.read())return 3;
    std::ifstream in(argv[1]);
    std::string old;char c;auto s=p.initial;
    while(in>>c){
        const int d=c=='U'?0:c=='D'?1:c=='L'?2:3;
        if(!p.apply(s,d))return 4;
        old+=c;
    }
    int val=p.score(s,old.size());
    RNG rng{83915227u^67920121u};
    const int n=std::atoi(argv[2]);
    long long steps=0,skips=0,hits=0,board=0,joins=0,open=0,open_win=0,open_joins=0;
    const auto t=Clock::now();
    std::string best;
    for(int i=0;i<n;++i){
        Problem::CompactSearch engine(p,val,old);
        RNG random=rng;
        engine.inventory_priority(random,Clock::now()+std::chrono::seconds(20));
        if(!i)best=engine.best;
        else if(best!=engine.best)std::abort();
        steps+=engine.sync_steps;skips+=engine.sync_skipped;hits+=engine.sync_hits;board+=engine.sync_board;joins+=engine.replay_probes;
        open+=engine.open_trials;open_win+=engine.open_wins;open_joins+=engine.open_joins;
    }
    for(char d:best)std::cout<<d<<'\n';
    std::cerr << "fixed " << std::chrono::duration<double,std::milli>(Clock::now()-t).count() << ' '
              << steps << ' ' << skips << ' ' << hits << ' ' << board << ' ' << joins << ' ' << open << ' ' << open_win << ' ' << open_joins << '\n';
}

#define CONTEXT56_EXTERNAL_MAIN
#include "engine.cpp"
#include "load_program.inc"
#include "corridor.inc"
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);assert(argc>=3);
    Problem p;p.read();
    const Program x=load_program(p,argv[1]);
    const auto tr=context56::capture(p,x);assert(tr.ok);
    const auto old=corridor56::legs(p,tr);
    const string arm=argv[2];
    const int rep=argc>=4?atoi(argv[3]):4;
    WildCompile w(p.t);
    Program best=x;
    int raw=INT_MAX,tries=0,preference=0;
    for(int i=0;i<rep;++i){
        corridor56::Pool pool(p,old);pool.make_trees(4,i);pool.add_core_short(2,i);
        const auto ref=corridor56::plan(pool,1+i%3,i);
        vector<corridor56::Walk> y;
        if(arm=="trunk")y=ref.walks;
        else if(arm=="trunk-short")y=corridor56::plan(pool,0,i).walks;
        else if(arm=="trunk-matched") {
            for(int k=0;k<int(ref.walks.size());++k)y.push_back(pool.random_equal(k,corridor56::len(ref.walks[k]),i));
        } else if(arm=="trunk-incumbent"){y=old;}
        else {
            assert(arm=="trunk-old-reroute");
            p.reroute(pool.dist,380320+i,true);
            y.clear();
            for(int k=0,start=0;k<p.k-1;++k){
                const int stop=start+pool.dist[k][p.stops[k]];
                corridor56::Walk u(p.positions.begin()+start,p.positions.begin()+stop);
                u.push_back(p.stops[k+1]);y.push_back(move(u));start=stop;
            }
        }
        corridor56::put_path(p,y);
        const int ng=p.positions.size();
        vector<int> act(p.n*p.n*20);
        int longLegs=0,nonShort=0;
        for(int j=0;j<int(y.size());++j){
            const int extra=corridor56::len(y[j])-corridor56::len(old[j]);
            nonShort+=extra>0;longLegs+=extra>=4;
            for(int a:corridor56::features(y[j],p.n))++act[a];
        }
        int rawCandidate=INT_MAX,rawRules=INT_MAX,rawC=0,rawQ=0;
        const int offsets[]={0,-2,2,-4,4};
        for(int d:offsets){
            const int q=max(2,x.Q+d);
            auto r=w.compile(p,q,2,nullptr);
            ++tries;
            const auto rr=context56::capture(p,r);assert(rr.ok&&int(rr.step.size())==ng);
            for(int j=0;j<ng;++j)assert(rr.step[j].v==p.positions[j]&&rr.step[j].d==p.dirs[j]);
            if(r.cost()<rawCandidate||(r.cost()==rawCandidate&&int(r.rules.size())<rawRules)){
                rawCandidate=r.cost();rawRules=r.rules.size();rawC=r.C;rawQ=r.Q;
            }
            if(r.cost()<best.cost()){best=move(r);++preference;}
        }
        raw=min(raw,rawCandidate);
        const int ez=count_if(act.begin(),act.begin()+p.n*p.n*4,[](int k){return k>0;});
        const int tz=count_if(act.begin()+p.n*p.n*4,act.end(),[](int k){return k>0;});
        cerr<<"option:"<<ng<<','<<nonShort<<','<<longLegs<<','<<ez<<','<<tz<<','<<rawCandidate<<','<<rawRules<<','<<rawC<<','<<rawQ<<' ';
    }
    cerr<<"corridor "<<arm<<" tries "<<tries<<" raw "<<raw<<" best "<<best.cost()<<" changed "<<preference<<'\n';
    p.print(best);
}

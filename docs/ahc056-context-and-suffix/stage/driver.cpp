#define CONTEXT56_EXTERNAL_MAIN
#include "engine.cpp"
static Program load_program(const Problem& p,const string& path) {
    ifstream f(path);assert(f);
    Program x;int M;f>>x.C>>x.Q>>M;
    assert(x.C>0&&x.Q>0&&0<=M&&M<=p.t);
    x.initial.resize(p.adj.size());
    for(auto& c:x.initial)f>>c;
    x.rules.resize(M);
    for(auto& r:x.rules){
        char d;f>>r.c>>r.q>>r.a>>r.s>>d;assert(f);
        const size_t i=string_view("UDLRS").find(d);
        assert(i<5);r.d=int(i);
    }
    string tail;f>>tail;assert(!f);
    return x;
}
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc>=3);
    Problem p;p.read();const Program x=load_program(p,argv[1]);
    const auto base=context56::capture(p,x);assert(base.ok);
    const string mode=argv[2];const int count=argc>3?atoi(argv[3]):2048;
    const auto begin=chrono::steady_clock::now(),inf=Clock::time_point::max();
    Program best=x;
    if(mode=="global"){
        Stats056 d;
        for(int j=0;j<4;++j){
            auto c=fixed_sweep(p,x,false,j,max(1,count/4),inf,d);
            if(c.cost()<best.cost())best=move(c);
        }
        std::cerr<<"global "<<x.C<<' '<<x.Q<<' '<<best.C<<' '<<best.Q<<" attempts "<<d.candidates<<" accepts "<<d.accepted<<" scans "<<d.scans<<'\n';
    } else {
        const bool axis=mode.starts_with("state"),nomerge=mode.ends_with("coloring");
        context56::SearchInfo d;
        best=context56::search(p,x,axis,nomerge,count,8,d,inf);
        const auto s=d.count;
        std::cerr<<"local "<<mode<<' '<<x.C<<' '<<x.Q<<' '<<best.C<<' '<<best.Q
                <<" tokens "<<d.tokens<<" lower "<<d.lo<<" loads "<<d.raw<<' '<<d.must_max
                <<" mandatory "<<d.mandatory<<" tests "<<s.tests<<" fails "<<s.fails<<" unions "<<s.unions
                <<" accepts "<<s.retained<<" forced "<<s.forced<<" slots "<<s.slots<<" graph "<<s.graphs
                <<" dyes "<<s.colorings<<" verifies "<<s.verify<<" stalls "<<d.stalls<<'\n';
    }
    const auto after=Clock::now();
    const auto final=context56::capture(p,best);
    assert(final.ok&&final.step.size()==base.step.size());
    for(size_t j=0;j<base.step.size();++j)assert(base.step[j].v==final.step[j].v&&base.step[j].d==final.step[j].d);
    if(mode!="global"){
        assert(context56::same(base,final,mode.starts_with("state")));
    }
    cerr<<"work_us "<<chrono::duration_cast<chrono::microseconds>(after-begin).count()<<'\n';
    p.print(best);
}

#define CONTEXT56_EXTERNAL_MAIN
#include "pulse_engine.cpp"
#include "load_program.inc"
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc>=3);Problem p;p.read();
    const Program x=load_program(p,argv[1]);
    const auto tr=context56::capture(p,x);assert(tr.ok);
    p.positions.clear();p.dirs.clear();
    for(auto t:tr.step){p.positions.push_back(t.v);p.dirs.push_back(t.d);}
    const string arm=argv[2];
    const bool choose=arm=="pulse";
    const int range=argc>=4?atoi(argv[3]):3;
    Program best=x;
    AliasReverse work(p.t);WildCompile stock(p.t);
    int tests=0,win=0,tieCount=0,lose=0,triggerCount=0,missingSlots=0;
    auto inspect=[&](const Program& y) {
        const auto t=context56::capture(p,y);assert(t.ok&&t.step.size()==tr.step.size());
        for(size_t j=0;j<t.step.size();++j)assert(t.step[j].v==tr.step[j].v&&t.step[j].d==tr.step[j].d);
    };
    for(int k=-range;k<=range;++k){
        const int q=x.Q+k;
        if(q<2||q+1>=x.cost())continue;
        vector<AliasTrigger> trigger;
        auto control=work.compile(p,q,2,nullptr,INT_MAX,0,-1,8,&trigger);
        inspect(control);
        if(control.cost()<best.cost())best=control;
        triggerCount+=trigger.size();
        const int n=tr.step.size();
        for(int band=0;band<4;++band){
            AliasTrigger seen{-1,-1,INT_MIN,INT_MAX};
            for(auto z:trigger)if(z.i*4/n==band)
                if(z.gain>seen.gain||(z.gain==seen.gain&&tie(z.peak,z.i)<tie(seen.peak,seen.i)))seen=z;
            if(seen.i<0){++missingSlots;continue;}
            Program y;
            if(choose){
                const auto old=work.aliasAdded;
                y=work.compile(p,q,2,nullptr,INT_MAX,0,2,8,nullptr,seen.i,seen.q);
                assert(work.aliasAdded==old+1);
            }else{
                constexpr int options[]={0,1,3,4};
                y=stock.compile(p,q,options[band],nullptr);
            }
            inspect(y);
            ++tests;win+=y.C<control.C;tieCount+=y.C==control.C;lose+=y.C>control.C;
            if(y.cost()<best.cost())best=move(y);
        }
    }
    cerr<<"pulse "<<arm<<" raw "<<triggerCount<<" absent "<<missingSlots<<" tests "<<tests
        <<" wins "<<win<<" ties "<<tieCount<<" losses "<<lose
        <<" submitted "<<work.aliasAdded<<" old "<<x.cost()<<" cost "<<best.cost()<<'\n';
    p.print(best);
}

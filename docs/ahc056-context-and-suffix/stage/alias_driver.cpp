#define CONTEXT56_EXTERNAL_MAIN
#include "alias_engine.cpp"
#include "load_program.inc"
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc>=3);
    Problem p;p.read();
    const Program x=load_program(p,argv[1]);
    const auto tr=context56::capture(p,x);assert(tr.ok);
    p.positions.clear();p.dirs.clear();
    for(auto t:tr.step){p.positions.push_back(t.v);p.dirs.push_back(t.d);}
    const string name=argv[2];const int range=min(8,argc>3?atoi(argv[3]):4);
    assert(0<=range);
    const bool cap=name.find("cap-")!=string::npos;
    const int mode=name.ends_with("control")?0:name.ends_with("shadow")?-1:1;
    const int depth=name.ends_with("10")?10:name.ends_with("8")?8:6;
    AliasReverse work(p.t);WildCompile old(p.t);
    Program best=x;
    int unchanged=0,improvedQ=0,broken=0;
    for(int d=-range;d<=range;++d) {
        const int q=x.Q+d;
        if(q<2||q+1>=x.cost())continue;
        const int max_c=cap?x.cost()-q-1:INT_MAX;
        const int guard=cap?3:0;
        auto old_same=old.compile(p,q,2,nullptr,max_c,guard);
        auto y=work.compile(p,q,2,nullptr,max_c,guard,mode,depth);
        auto equal=[](Program& a,Program& b) {
            if(a.C!=b.C||a.Q!=b.Q||a.initial!=b.initial||a.rules.size()!=b.rules.size())return false;
            for(int i=0;i<int(a.rules.size());++i){
                const auto x=a.rules[i],y=b.rules[i];
                if(tie(x.c,x.q,x.a,x.s,x.d)!=tie(y.c,y.q,y.a,y.s,y.d))return false;
            }
            return true;
        };
        const bool same=equal(y,old_same);
        if(mode<=0)assert(same);
        if(same)++unchanged;
        improvedQ+=y.cost()<old_same.cost();
        if(y.C>=INT_MAX/4){++broken;continue;}
        const auto test=context56::capture(p,y);
        assert(test.ok&&test.step.size()==tr.step.size());
        for(size_t j=0;j<tr.step.size();++j)assert(tr.step[j].d==test.step[j].d&&tr.step[j].v==test.step[j].v);
        cerr<<"q_ref:"<<q<<','<<min(99999,old_same.C)<<','<<y.C<<' ';
        if(y.cost()<best.cost())best=move(y);
    }
    cerr<<"alias "<<name<<" before "<<x.C<<' '<<x.Q<<" after "<<best.C<<' '<<best.Q
        <<" fixed_work "<<work.attempts<<" unchanged "<<unchanged<<" q_improves "<<improvedQ<<" cap_failures "<<broken
        <<" misses "<<work.aliasMissing<<" eligible "<<work.aliasEligible<<" projected "<<work.aliasCompared
        <<" profitable "<<work.aliasWitness<<" predicted "<<work.aliasPredicted
        <<" added "<<work.aliasAdded<<" nonrecent "<<work.aliasUse<<'\n';
    p.print(best);
}

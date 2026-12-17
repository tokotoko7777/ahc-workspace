#define CONTEXT56_EXTERNAL_MAIN
#include "engine.cpp"
#include "load_program.inc"
#include "anchor.inc"
#include "resize.inc"
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);assert(argc>=3);
    Problem p;p.read();const Program x=load_program(p,argv[1]);
    const auto tr=context56::capture(p,x);assert(tr.ok);
    const string arm=argv[2];
    const int count=argc>3?atoi(argv[3]):7;
    const int n=tr.step.size(),cost=x.cost()-1;
    Program best=x;
    vector<int> Q;
    for(int q=1;q<cost;++q)Q.push_back(q);
    sort(Q.begin(),Q.end(),[&](int i,int j){
        const int a=i*(cost-i),b=j*(cost-j);
        if(a!=b)return a>b;
        return abs(i-x.Q)<abs(j-x.Q);
    });
    Q.resize(min(count,int(Q.size())));
    const auto until=Clock::time_point::max();
    int trials=0,success=0,fail=0;
    for(int q:Q){
        const int c=cost-q;
        int original=0;
        for(int i=0;i<n;++i)if(tr.step[i].c>=c||tr.step[i].q>=q)original=i+1;
        const auto t=anchor56::reorder(tr,x.C,x.Q,c,q);
        assert(t.first<=original);
        int maxRows=0,smallFail=n;
        for(int j=0;j<3;++j)for(int v=0;v<4;++v){
            const bool remap=arm!="resize-unmapped";
            const auto& src=remap?t.trace:tr;
            const int first=remap?t.first:original;
            const int seam=arm=="resize-empty"?n:first+(n-first)*j/10;
            auto z=anchor56::construct(p,src,c,q,seam,v,until);
            ++trials;
            if(z.start<0){
                ++fail;maxRows=max(maxRows,z.failedRows);smallFail=min(smallFail,z.failAt);continue;
            }
            ++success;assert(anchor56::verify(p,src,z,seam));
            if(z.code.cost()<best.cost())best=move(z.code);
        }
        cerr<<"shape:"<<c<<','<<q<<",from:"<<original<<",renamed:"<<t.first<<",n:"<<n
            <<",failrows:"<<maxRows<<",failure_time:"<<smallFail<<' ';
    }
    // Independent sanity on each real trace: deliberately add a truly read
    // extra colour only to the first rule. Force it back out, holding the rest.
    Program inflated=x;
    const auto v=tr.step[0];
    const auto row=find_if(x.rules.begin(),x.rules.end(),[&](Rule r){return r.q==v.q&&r.c==v.c;});
    assert(row!=x.rules.end()&&int(x.rules.size())+1<=p.t);
    auto rr=*row;rr.c=x.C;inflated.initial[v.v]=x.C;inflated.rules.push_back(rr);++inflated.C;
    const auto td=context56::capture(p,inflated);assert(td.ok);
    assert(td.step[0].c==x.C);
    for(int i=1;i<n;++i)assert(td.step[i]==tr.step[i]);
    auto undo=anchor56::construct(p,td,x.C,x.Q,1,0,until);
    assert(undo.start>=0&&anchor56::verify(p,td,undo,1)&&undo.code.cost()<=x.cost());
    cerr<<"resize "<<arm<<" before "<<x.C<<' '<<x.Q<<" after "<<best.C<<' '<<best.Q<<" attempts "<<trials
        <<" legal "<<success<<" failed "<<fail<<" forced_real_recovery 1\n";
    p.print(best);
}

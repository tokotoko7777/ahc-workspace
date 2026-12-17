from pathlib import Path
import sys
s=Path(__file__).with_name('v4.cpp').read_text()
def sub(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
sub('#ifndef EPS_ALIAS\n#define EPS_ALIAS 0','#ifndef EPS_ALIAS\n#define EPS_ALIAS 1')
sub('    Prob forecast(int p) {','''    // The 48 coefficient particles all see the same best raw cell(s)
    // within any category, including all saturated own cells (value zero).
    Prob grouped_forecast(int p) {
        Prob forecast{};
        std::array<int,5> top{-1,-1,-1,-1,-1};
        std::array<Mask,5> ties{};
        for(int a:choices[p]){
            const int category=type(s,p,a);
            const int v=category<4?V[a]:0;
            if(v>top[category])top[category]=v,ties[category]=bit(a);
            else if(v==top[category])ties[category]|=bit(a);
        }
        double uniform=0;
        for(int k=0;k<profiles;++k){
            const auto& param=profile(p,k);
            double best=-1;
            Mask win=0;
            for(int i=0;i<5;i++)if(ties[i]){
                const double val=i==4?0.:top[i]*param[i];
                if(val>best)best=val,win=ties[i];
                else if(val==best)win|=ties[i];
            }
            const int n=pop(win);
            best_value[p][k]=best;best_count[p][k]=n;
            const double e=param[4];
            uniform+=weights[p][k]*e/choices[p].size();
            const double extra=weights[p][k]*(1-e)/n;
            for(;win;)forecast[pull(win)]+=extra;
        }
        for(int a:choices[p])forecast[a]+=uniform;
        return forecast;
    }
    Prob forecast(int p) {
        if(M>2)return grouped_forecast(p);
        return original_forecast(p);
    }
    Prob original_forecast(int p) {''')
sub('        Mask occupied=0,unclaimed=all,one=0,full=0;', '''        Mask occupied=0,unclaimed=all,one=0,full=0;
        // A move may add a cell adjacent to the original component, but cannot
        // split a component by itself. A transfer away invalidates the proof.
        mutable unsigned whole=0;''')
sub('    static Mask connected(const Compact& b,int p){','''    static Mask connected(const Compact& b,int p){
        if(b.whole&(1u<<p))return b.mine[p];
        Mask group=uncached(b,p);
        if(group==b.mine[p])b.whole|=1u<<p;
        return group;
    }
    static Mask uncached(const Compact& b,int p){''')
sub('                if(o<8)b.mine[o]^=q,b.score[o]-=V[a];','''                if(o<8){
                    b.mine[o]^=q;b.score[o]-=V[a];
                    b.whole&=~(1u<<o);
                }''')
sub('                    if(EPS_ALIAS && same_evidence(observations,x,y)){','                    if(M>2&&EPS_ALIAS && same_evidence(observations,x,y)){')
Path(sys.argv[1]).write_text(s)

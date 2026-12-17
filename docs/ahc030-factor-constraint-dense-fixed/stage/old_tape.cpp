#define AHC030_TEST
#include "formal_baseline.cpp"
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Solver s;s.read();
    const int mode=argc>1?atoi(argv[1]):0;
    const auto inf=Clock::time_point::max();
    if(!mode){s.solve(true,inf);return 0;}
    // A second cheap policy produces a different legal public tape. This is
    // not a score candidate: vary field domains by querying their frontier.
    for(int t=0;t<s.L;++t){
        s.propagate(inf);
        int pick=-1;
        double best=-1;
        for(int i=0;i<s.L;++i)if(s.observed[i]<0&&s.lower[i]<s.upper[i]){
            double w=0.;
            for(auto& x:s.shapes){
                const double y=double(x.cover[i])/x.active_count;
                w+=y*(1-y)*(s.lower[i]==0?1.25:1.);
            }
            if(mode==1)w*=s.upper[i]-s.lower[i]<=2?1.3:1.0;
            if(w>best){pick=i;best=w;}
        }
        if(pick<0)break;
        s.dig(pick);
    }
    s.finish_scan();
}

#pragma GCC optimize("O3")
#define AHC047_TEST
#include "incumbent.cpp"
#include "all_start_affine.hpp"
using namespace std;

struct Item {
    int duration;
    vector<pair<string,int>> words;
    string label;
    vector<double> row;
};
int main(int argc,char** argv) {
    assert(argc>=3 && argc%2==1);
    vector<Item> work;
    for(int i=1;i<argc;i+=2) {
        ifstream in(argv[i]),model(argv[i+1]);
        Item r;
        int n,m;in>>n>>m>>r.duration;
        assert(m==12);
        r.words.resize(n);
        for(auto& [s,w]:r.words)in>>s>>w;
        double x;char c;
        for(int j=0;j<m;++j) {
            model>>c;r.label+=c;
            for(int k=0;k<m;++k){model>>x;r.row.push_back(.01*x);}
        }
        assert(bool(in)&&bool(model));
        work.push_back(std::move(r));
    }
    vector<vector<double>> old(work.size(),vector<double>(12)),fresh=old;
    vector<double> old_one(work.size()),new_one=old_one;
    double duration[3]={},maxerr=0.;
    const int reps=3;
    for(int rep=0;rep<reps;++rep)for(int j=0;j<3;++j) {
        const int mode=(j+rep)%3;
        const auto start=Clock::now();
        for(int g=0;g<int(work.size());++g) {
            const auto& p=work[g];
            if(mode==0) {
                fill(old[g].begin(),old[g].end(),0.);
                for(auto& [s,w]:p.words)for(int i=0;i<12;++i)
                    old[g][i]+=w*markov_pattern_probability(p.label,p.row,i,p.duration,s);
            } else if(mode==1) {
                fill(fresh[g].begin(),fresh[g].end(),0.);
                for(auto& [s,w]:p.words) {
                    auto hit=affine_hits::all_starts(p.label,p.row,p.duration,s);
                    for(int i=0;i<12;++i)fresh[g][i]+=w*hit[i];
                }
                new_one[g]=fresh[g][0];
            } else {
                old_one[g]=0.;
                for(auto& [s,w]:p.words) old_one[g]+=w*markov_pattern_probability(p.label,p.row,0,p.duration,s);
            }
        }
        duration[mode]+=chrono::duration<double>(Clock::now()-start).count();
    }
    for(int g=0;g<int(work.size());++g) {
        assert(abs(old_one[g]-old[g][0])<1e-9&&abs(old_one[g]-new_one[g])<.00004);
        for(int i=0;i<12;++i) {
            maxerr=max(maxerr,abs(fresh[g][i]-old[g][i]));
            assert(abs(fresh[g][i]-old[g][i])<.00004);
        }
    }
    cout<<setprecision(14)<<"real outputs="<<work.size()<<" repeats="<<reps<<" legacy12="<<duration[0]
        <<" affine12="<<duration[1]<<" original1="<<duration[2]<<" max_score_error="<<maxerr<<'\n';
}

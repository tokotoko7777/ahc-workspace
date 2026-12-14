#define AHC027_UNIT
#include "splice.cpp"
using namespace sweep;

// Immutable official starting tape; build one history of legal-edge proposals.
// Each scorer sees the identical history, including the same rejected coverage.
int main(int argc,char** argv){
    if(argc<3||argc%2==0)return 1;
    long long sum_full_ns=0,sum_delta_ns=0,all=0,valid=0;
    constexpr int count=18000;
    for(int k=1;k<argc;k+=2){
        ifstream in(argv[k]),out(argv[k+1]);
        Grid g;if(!g.load(in))return 1;
        string line;out>>line;
        const string dir="UDLR";
        vector<int> r{0};
        for(char c:line){
            auto d=dir.find(c);
            assert(d!=dir.npos);
            auto v=g.nx[r.back()][d];assert(v>=0);
            r.push_back(v);
        }
        assert(r.back()==0);
        Seam seam(g.d);
        const auto value=seam.refresh(r);
        Proc proc(g);proc.index(seam,r.size()-1);
        mt19937 rng(270615);
        vector<Edit> edits;
        edits.reserve(count);
        Edit e;
        for(int t=0;int(edits.size())<count;++t){
            if(t%3==0){
                if(random_edit(g,r,seam,e,rng,false))edits.push_back(e);
            }else{
                auto [gap,off]=proc.choose(rng);
                if(proc.old_midpoint(r,gap,off,e))edits.push_back(e);
            }
        }
        vector<optional<I>> delta(count),full(count);
        auto run_delta=[&](){
            for(int i=0;i<count;++i){
                const auto& e=edits[i];
                delta[i]=seam.trial(value,e.a,e.b,e.mid);
            }
        };
        auto run_full=[&](){
            CyclicVisitEnergy ref(g.m);
            vector<int> change;change.reserve(r.size()+30);
            for(int i=0;i<count;++i){
                change=r;edits[i].apply(change);
                const auto x=ref.numerator(span(change).first(change.size()-1),g.d);
                full[i]=x?optional<I>(*x):nullopt;
            }
        };
        auto measure=[&](auto fn){
            const auto a=Clock::now();fn();
            return chrono::duration_cast<chrono::nanoseconds>(Clock::now()-a).count();
        };
        long long a=0,b=0;
        if(k%4==1){a=measure(run_delta);b=measure(run_full);}
        else{b=measure(run_full);a=measure(run_delta);}
        assert(delta==full);
        const int good=count_if(delta.begin(),delta.end(),[](auto x){return bool(x);});
        all+=count;valid+=good;sum_full_ns+=b;sum_delta_ns+=a;
        cout<<"CASE "<<(k+1)/2<<" "<<g.n<<" "<<line.size()<<" "<<count<<" "<<good<<" "
            <<b<<" "<<a<<"\n";
    }
    cout<<"TOTAL "<<all<<" "<<valid<<" "<<sum_full_ns<<" "<<sum_delta_ns<<"\n";
}

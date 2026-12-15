#define AHC031_TEST
#include "candidate.cpp"
// Diagnostic only: model the deficits after one fixed column is assigned
// greedily. No assertion about the moving region's packing or actual cost.
struct Result {long long deficit=0;int exact=0;};
Result shortage(const Solver& s,int w,const vector<int>& heights){
    vector<int> h=heights;sort(h.begin(),h.end());
    Result z;
    for(const auto& a:s.area){
        uint64_t available=(1ULL<<s.n)-1;
        int cavity=s.w*s.H()-w*s.H();
        int r=accumulate(a.begin(),a.end(),0),u=0;
        for(int y:h){
            const int cap=y*w;
            const int cut=upper_bound(a.begin(),a.end(),cap)-a.begin();
            const uint64_t possible=available&((1ULL<<cut)-1);
            const int i=possible?(bit_width(possible)-1):countr_zero(available);
            available^=1ULL<<i;u+=max(0,a[i]-cap);
            r-=a[i];
        }
        const int loss=u+max(0,r-cavity);
        z.deficit+=loss;z.exact+=!loss;
    }
    return z;
}
int main(int argc,char** argv){
    cout<<"file,D,N,minimum_slack,cut,rooms,one_day_deficit,refitted_deficit,one_day_zero,refitted_zero\n";
    for(int x=1;x<argc;++x){
        ifstream f(argv[x]);Solver s;
        if(!(f>>s.w>>s.d>>s.n))return 1;
        s.area.assign(s.d,vector<int>(s.n));
        int slack=s.w*s.H();
        for(auto& d:s.area){for(int& v:d)f>>v;slack=min(slack,s.w*s.H()-accumulate(d.begin(),d.end(),0));}
        for(int w:{s.w/4,s.w/3}){
            const int k=clamp(s.n*(w*2)/s.w,2,s.n-2);
            vector<int> best;
            Result z{1LL<<60,0};
            for(const auto& a:s.area){
                int tot=accumulate(a.begin(),a.end(),0),target=w*s.H();
                vector<int> ids=spine31::balance(a,k,target,tot-(s.w-w)*s.H(),target);
                vector<int> r;for(int i:ids)r.push_back(a[i]);
                vector<int> h(k);
                regimes::deficiency(r,0,k,w,s.H(),h.data());
                const auto v=shortage(s,w,h);
                if(pair(v.deficit,-v.exact)<pair(z.deficit,-z.exact)){z=v;best=std::move(h);}
            }
            const auto old=z;mt19937 rng(94351u+w*231+s.n*431);
            for(int it=0;it<1800;++it){
                int i=rng()%k,j=rng()%k; if(i==j||best[i]<=1)continue;
                int d=min(best[i]-1,1+int(rng()%(it<900?32:7)));
                best[i]-=d;best[j]+=d;
                const auto p=shortage(s,w,best);
                if(pair(p.deficit,-p.exact)<=pair(z.deficit,-z.exact))z=p;
                else best[i]+=d,best[j]-=d;
            }
            cout<<filesystem::path(argv[x]).stem().string()<<','<<s.d<<','<<s.n<<','<<slack<<','<<w<<','<<k<<','
                <<old.deficit<<','<<z.deficit<<','<<old.exact<<','<<z.exact<<'\n';
        }
    }
}

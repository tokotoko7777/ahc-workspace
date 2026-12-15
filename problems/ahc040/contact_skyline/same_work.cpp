#pragma GCC optimize("O3")
#define AHC040_TEST 1
#include "study.cpp"
namespace older {
#include "incumbent.cpp"
}

int main(int argc,char** argv){
    if(argc!=3)return 2;
    const string mode=argv[1];const int jobs=atoi(argv[2]);
    mt19937 rng(490041);
    uint64_t h=1469598103934665603ULL,rects=0;
    auto add=[&](int v){h^=uint64_t(v+499);h*=1099511628211ULL;};
    for(int k=0;k<jobs;k++){
        const int n=30+rng()%71,t=rng()%400;
        Dims U(n);vector<older::Dim> V(n);
        for(int i=0;i<n;i++){U[i]={10000+int(rng()%90001),10000+int(rng()%90001)};V[i]={U[i][0],U[i][1]};}
        vector<Move> q;
        if(mode!="fast"){
            for(auto a:older::mixed(V,t))q.push_back({a.rect,a.rot,a.dir,a.anchor});
        }
        if(mode!="old"){
            auto tr=fast_mixed(U,t);
            if(mode=="check")assert(q==tr);
            q=move(tr);
        }
        for(auto a:q){add(a.rect);add(a.rot);add(a.dir);add(a.anchor);++rects;}
    }
    cout<<jobs<<" layouts "<<rects<<" placements "<<hex<<h<<'\n';
}

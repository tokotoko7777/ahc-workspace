#define AHC045_UNIT
#include "../src/fast.cpp"
#include <fstream>
#include <random>
using std::vector;
using iq045::Clock;
using iq045::Tape;
using iq045::G;
template<int Policy> 
auto work(const Model& m,const G& parents,Tape& t){
    vector<int> freq(m.n);
    const auto start=Clock::now();
    auto s=iq045::plan<Policy>(m,parents,iq045::budget(m),freq,start,Clock::time_point::max(),
        [](const auto&){},&t);
    assert(s.centers==m.n&&s.queried==iq045::budget(m));
    return std::array<int,3>{s.prep,s.select,int(std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count())};
}
int main(){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    { // Quantization/tie stress, comparing *all* ranks in K-prefix.
        std::mt19937 r(519239);
        for(int t=0;t<50000;++t){
            int n=1+r()%160,k=1+r()%std::min(28,n),a=int(r()%(n+1))-1;
            vector<float> d(n);
            for(float& z:d)z=t%4==0?float(r()%7):t%4==1?float(r())/2114:t%4==2?(r()%2?+0.0f:-0.0f):float(r()%501)/17;
            vector<int> ids(n),fast(k);std::iota(ids.begin(),ids.end(),0);
            iq045::nearest<28>(n,a,k,[&](int x){return d[x];},fast.data());
            std::shuffle(ids.begin(),ids.end(),r);
            std::sort(ids.begin(),ids.end(),[&](int x,int y){
                return std::pair{x==a?-1.0f:d[x],x}<std::pair{y==a?-1.0f:d[y],y};
            });
            ids.resize(k);assert(ids==fast);
        }
        std::cerr<<"50,000 stable packed prefixes + all-zero ties checked.\n";
    }
    int trial=0;
    std::cout<<"file,rep,l,cap,candidates,first,prior_prep,prior_select,prior_total,new_prep,new_select,new_total\n";
    std::string path;
    while(std::cin>>path){
        std::ifstream fin(path);
        Model m;
        fin>>m.n>>m.m>>m.budget>>m.limit>>m.width;
        m.sizes.resize(m.m);m.pos.resize(m.n);
        for(int& x:m.sizes)fin>>x;
        for(auto& p:m.pos)fin>>p.lx>>p.rx>>p.ly>>p.ry;
        assert(fin.good());m.measure();auto parents=m.groups();
        for(int rep=0;rep<2;++rep){
            Tape x,y;
            std::array<int,3> old,now;
            if((trial+rep)%2==0)old=work<0>(m,parents,x),now=work<1>(m,parents,y);
            else now=work<1>(m,parents,y),old=work<0>(m,parents,x);
            assert(x.ranks==y.ranks&&x.all==y.all&&x.selected==y.selected);
            std::cout<<path<<','<<rep<<','<<m.limit<<','<<x.selected.size()<<','<<x.all.size()<<','<<((trial+rep)%2?"new":"prior");
            for(auto a:{old,now})for(auto v:a)std::cout<<','<<v;
            std::cout<<std::endl;
        }
        ++trial;
    }
}

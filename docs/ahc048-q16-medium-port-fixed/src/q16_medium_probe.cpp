// Fixed-only commands. This file is appended to q16_medium48.inc for tests, never to the contest solver.
#include <fstream>
#include <stdexcept>
#include <string>

namespace {
using namespace q16medium48;
struct In{
    int n,K,H,T,D;
    std::vector<P> tube,goal;
};
int decimal(const std::string& s){
    const auto split=s.find('.');
    const auto a=s.substr(0,split),b=split==std::string::npos?std::string{}:s.substr(split+1);
    need(!a.empty()&&b.size()<=5,"decimal");
    int x=0,y=0;
    for(char c:a){need('0'<=c&&c<='9',"decimal-int");x=x*10+(c-'0');}
    for(char c:b){need('0'<=c&&c<='9',"decimal-frac");y=y*10+(c-'0');}
    for(std::size_t j=b.size();j<5;++j)y*=10;
    x=x*100000+y;need(0<=x&&x<=100000,"decimal-range");return x;
}
In input(std::istream& in){
    In a{};
    need(bool(in>>a.n>>a.K>>a.H>>a.T>>a.D)&&a.n==N&&1<=a.K&&a.K<=20&&1<=a.H&&a.H<=HK,
         "fixture-input");
    a.tube.resize(a.K);a.goal.resize(a.H);
    for(auto* c:{&a.tube,&a.goal})for(auto& x:*c)for(int& v:x){
        std::string s;need(bool(in>>s),"fixture-coord");v=decimal(s);
    }
    std::string s;need(!(in>>s),"fixture-extra-input");
    return a;
}
std::vector<Recipe> read_tape(std::istream& w,const In& a){
    int q,k,h,t,d;
    need(bool(w>>q>>k>>h>>t>>d)&&q==Q&&k==a.K&&h==a.H&&t==a.T&&d==a.D,"tape-header");
    std::vector<Recipe> tape;tape.reserve(h);
    for(int i=0;i<h;++i){
        char tag;need(bool(w>>tag),"tape-tag");
        if(tag=='P'){
            int c;
            need(bool(w>>c)&&0<=c&&c<k,"tape-pure");
            tape.push_back(make_recipe(a.tube,{{c,Q}}));
        }else{
            need(tag=='M',"tape-mixed");
            Recipe z;
            int total=0;
            for(int c=0;c<k;++c){
                int v;
                need(bool(w>>v)&&0<=v&&v<=Q,"tape-weight");
                total+=v;
                if(!v)continue;
                need(z.n<3,"tape-support");
                const int j=2*z.n++;z.term[j]=c;z.term[j+1]=v;
                for(int p=0;p<3;++p)z.p[p]+=v*a.tube[c][p];
            }
            need(total==Q&&z.n>=2,"tape-volume");
            tape.push_back(z);
        }
    }
    std::string x;need(!(w>>x),"tape-extra");return tape;
}
void print_tape(std::ostream& o,const In& a,const std::vector<Recipe>& t){
    o<<Q<<' '<<a.K<<' '<<a.H<<' '<<a.T<<' '<<a.D<<'\n';
    for(auto x:t)if(x.n==1)o<<"P "<<x.col(0)<<'\n';
    else{
        std::array<int,20> w{};
        for(int j=0;j<x.n;++j)w[x.col(j)]=x.w(j);
        o<<'M';for(int c=0;c<a.K;++c)o<<' '<<w[c];o<<'\n';
    }
}
void fixed_report(const Pick& a){
    need(a.ready,"fixed-not-ready");
    std::cerr<<"{\"score\":"<<a.cost<<",\"done\":"<<a.done
        <<",\"P\":"<<a.stock.P<<",\"B_need\":"<<a.stock.B<<",\"V\":"<<a.stock.V
        <<",\"O\":"<<a.stock.O<<",\"left\":"<<a.stock.left<<",\"pure\":"<<a.stock.pure
        <<",\"mesh\":"<<a.mesh<<",\"unique\":"<<a.unique<<",\"recipe_hash\":"<<a.rhash
        <<",\"physical_hash\":"<<a.bhash<<"}\n";
}
constexpr bool constexpr_probe(){
    Watch judge{Clock::time_point::max(),false};
    const std::vector<P> t={{0,0,0},{16000,0,0},{0,16000,0},{0,0,0}};
    KD kd(t,judge);
    if(kd.mesh!=514)return false;
    for(P x:std::array<P,4>{{{3000,5000,0},{0,0,0},{11111,2222,14},{16000,16000,0}}}){
        const auto a=kd.closest(x),b=kd.scan(x);
        if(a.p!=b.p||a.term!=b.term||a.n!=b.n)return false;
    }
    if(kd.closest({0,0,0}).col(0)!=0)return false;
    return true;
}
static_assert(constexpr_probe());
constexpr bool exact_pressure(){
    Watch w{Clock::time_point::max(),false};
    for(bool pure:{false,true}){
        std::vector<P> tube;std::vector<Recipe> tape;std::vector<P> goal;
        for(int i=0;i<20;++i)tube.push_back({16*(25+i),16*(41+3*i%89),16*(10+7*i%91)});
        for(int i=0;i<20;i+=2)tape.push_back(make_recipe(tube,{{i,1},{i+1,15}}));
        if(pure)for(int i=0;i<20;++i)tape.push_back(make_recipe(tube,{{i,16}}));
        tape.push_back(make_recipe(tube,{{1,2},{3,2},{5,12}}));
        for(auto r:tape)goal.push_back({r.p[0]/16,r.p[1]/16,r.p[2]/16});
        Pick a;finish(a,20,14000,37,goal,tape,w);
        need(a.ready&&a.cost==445&&a.stock.P==23&&a.stock.left==192&&
             a.stock.V==23+20*pure&&a.stock.O==83+40*pure,"unit-peak");
        need(choose(a,2,446)&&!choose(a,1,446)&&!choose(a,2,445),"unit-fallback-selection");
    }
    for(I v:{79,80,81}){
        Round z;z.add(v*v);
        need(z.bounds()==std::pair<I,I>{v>=80,v>=80},"unit-round-half-up");
    }
    return true;
}
static_assert(exact_pressure());
int unit(){
    const std::vector<P> x={{0,0,0},{16000,0,0},{0,16000,0},{0,0,16000},
                            {12000,12000,12000},{0,0,0}};
    Watch w{Clock::time_point::max(),false};
    KD k(x,w);
    need(k.mesh==2331,"unit-mesh");
    for(unsigned t=0;t<48;++t){
        P g={int(4001*t%16001),int(8783*t%17000),int(6661*t%15727)};
        const auto a=k.closest(g),b=k.scan(g);
        need(a.p==b.p&&a.term==b.term&&a.n==b.n,"unit-KD");
    }
    const auto p=k.closest(x[0]);need(p.n==1&&p.col(0)==0&&p.w(0)==Q,"unit-tie");
    const auto t=k.closest({3000,5000,0});
    need(t.p==P{48000,80000,0},"unit-exact-target");
    need(exact_pressure(),"unit-constexpr-pressure");
    Watch partial{Clock::time_point::max(),false,4096};
    const auto fail=solve(6,14000,17,x,x,partial);
    need(!fail.ready&&fail.board.ops.empty()&&fail.cost==INF&&
         fail.charge>=4096&&!choose(fail,2,1234),"unit-deterministic-abort");
    need(!eligible(20,20,1000,13999)&&eligible(20,15,1000,14000)&&
         eligible(20,20,1000,23999)&&!eligible(20,20,1000,24000)&&
         !eligible(20,14,1000,17000)&&!eligible(20,6,1000,16006),"unit-scope");
    std::cout<<"unit OK: 48 exact KD, C++ pressure 23, pure all20, round-half-up, cancellation, scope\n";
    return 0;
}
} // namespace

int main(int argc,char** argv){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    try{
        if(argc==2&&std::string_view(argv[1])=="--unit")return unit();
        need(argc==3&&(std::string_view(argv[1])=="--forced-tape"||
                       std::string_view(argv[1])=="--nearest-save"),"fixed-probe-usage");
        const auto a=input(std::cin);
        Watch w{Clock::time_point::max(),false};
        if(std::string_view(argv[1])=="--forced-tape"){
            std::ifstream f(argv[2]);need(bool(f),"forced-tape-open");
            const auto t=read_tape(f,a);
            Pick b;b.done=a.H;finish(b,a.K,a.T,a.D,a.goal,t,w);
            fixed_report(b);b.board.print(std::cout);
        }else{
            std::vector<Recipe> t;
            const auto b=solve(a.K,a.T,a.D,a.tube,a.goal,w,&t,4);
            if(!b.ready)throw Stop{b.stop};
            std::ofstream o(argv[2]);need(bool(o),"output-tape-open");
            print_tape(o,a,t);
            fixed_report(b);b.board.print(std::cout);
        }
    }catch(const Stop& e){
        std::cerr<<"fixed probe rejected: "<<e.why<<'\n';return 1;
    }
}

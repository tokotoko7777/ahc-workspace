#define AHC052_EDIT_LIBRARY_ONLY
#include "final_solver.cpp"
#include <iomanip>
#include <fstream>

static Solution load(const char* path){
    std::ifstream f(path);Solution s;
    for(auto& row:s.keys)for(int& d:row) {
        char c;f>>c;d=std::string(Symbol).find(c);assert(f&&0<=d&&d<5);
    }
    for(int k;f>>k;)s.route.push_back(k);
    return s;
}
template<bool Naive> auto experiment(const Problem& p,const Solution& s,const int n){
    trace_edit::Trace t(p,s);
    assert(!t.missing);
    trace_edit::Meter m;
    trace_edit::Random r{0xdeedbeef179641bcULL};
    Solution best=s;
    uint64_t signature=0;
    auto start=Clock::now();
    for(int i=0;i<n;++i) {
        trace_edit::anneal_one<Naive>(t,best,r,m,1.61-1.35*i/n);
        signature=(signature^std::uint64_t(t.length+2000*t.missing))*0x100000001b3ULL ^ r.word;
    }
    const double sec=std::chrono::duration<double>(Clock::now()-start).count();
    return std::tuple{signature,t.route,best.route,m,sec};
}
int main(int argc,char** argv) {
    assert(argc==4);
    std::ifstream from(argv[1]);
    auto* old=std::cin.rdbuf(from.rdbuf());
    Problem p;
    assert(p.read());
    std::cin.rdbuf(old);
    const auto s=load(argv[2]);
    const int n=std::stoi(argv[3]);
    auto [s0,r0,b0,m0,t0]=experiment<true>(p,s,n);
    auto [s1,r1,b1,m1,t1]=experiment<false>(p,s,n);
    assert(s0==s1&&r0==r1&&b0==b1&&m0.accepted==m1.accepted);
    std::cout<<std::setprecision(8)<<"work="<<n<<" accepted="<<m1.accepted
             <<" start="<<s.route.size()<<" best="<<b1.size()
             <<" suffix_replayed="<<m1.shortsteps<<" full_suffix="<<m1.fullsuffix
             <<" complete="<<t0<<" incremental="<<t1<<" signature="<<s1<<"\n";
}

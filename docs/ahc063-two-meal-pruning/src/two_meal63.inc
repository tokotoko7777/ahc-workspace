// AHC063 fixed two-meal selection diagnostic. Append to the unchanged own official source
// after defining AHC063_TEST. Research only: uses a previously frozen legal solution.
#include <fstream>
#include <map>
#include <set>
#include <stdexcept>
#include <tuple>
namespace two_meal63 {
using S=Problem::FState;
using E=Problem::CompactSearch;
using R=E::Route;
constexpr int K=3, SUFFIX_WIDTH=9;
bool equivalent(const S& a, const S& b) {
    if (a.k!=b.k || a.food!=b.food) return false;
    for (int i=0;i<a.k;++i) if (a.at(i)!=b.at(i) || a.col[i]!=b.col[i]) return false;
    return true;
}
std::string ascii(std::string p) {
    for (char& d:p) d=Problem::letters[static_cast<unsigned char>(d)];
    return p;
}
std::vector<R> catalog(E& e,const S& st,int rot) {
    std::vector<R> v,w;
    e.target(st,rot,20,7,v,false,true);
    if(v.empty())e.target(st,rot,18,6,v,true,true);
    e.target(st,(rot+2)&3,14,6,w,false,true,true);
    if(w.empty())e.target(st,(rot+2)&3,12,3,w,true,true,true);
    for(R& r:w) v.push_back(std::move(r));
    for(R& r:v) {
        S verify=st;
        for(std::size_t i=0;i<r.op.size();++i) {
            if(!e.apply(verify,r.op[i]) || verify.k!=st.k+(i+1==r.op.size()))
                throw std::runtime_error("catalog is not exactly one no-cut meal");
        }
        if(verify.time!=r.s.time || !equivalent(r.s,verify))
            throw std::runtime_error("catalog transition mismatch");
        r.q=e.rank(r.s,rot)+32.*r.s.e;
    }
    auto key=[&e](const R& r){return std::tuple(r.q,r.s.time,e.seal(r.s),r.op);};
    std::sort(v.begin(),v.end(),[&](const R&a,const R&b){return key(a)<key(b);});
    std::vector<R> dst;
    for(R& a:v) {
        if(std::none_of(dst.begin(),dst.end(),[&](const R& b){return equivalent(a.s,b.s);}))
            dst.push_back(std::move(a));
    }
    return dst;
}
struct Pair{S s;std::string p;int parent;double rank;};
struct Run{int cost;std::string out;long long states=0,children=0,repairs=0;};
Run finish(const Problem& p,const S& s,const std::string& prefix, uint32_t seed) {
    E e(p,0,{});
    e.incumbent=e.cost(s);
    e.best=ascii(prefix);
    if(s.k<p.m) {
        const E::Pivot v{s,prefix};
        RNG rng{seed};
        // No wall cut: the same protected mixed-beam routine in every arm/rank.
        e.beam(SUFFIX_WIDTH,5,9,Clock::time_point::max(),rng,&v);
    }
    return {e.incumbent,std::move(e.best),e.states,e.children,e.repairs};
}
void write_out(const char* path,const std::string& out) {
    std::ofstream f(path);
    if(!f) throw std::runtime_error("unable to write output");
    for(char d:out)f<<d<<'\n';
}
}
int main(int argc,char**argv) {
    using namespace two_meal63;
    std::ios::sync_with_stdio(false); std::cin.tie(nullptr);
    if(argc!=4) return 2;
    Problem p; if(!p.read()) return 2;
    std::ifstream fs(argv[1]);
    if(!fs) return 2;
    std::string old;
    for(char d;fs>>d;) {
        if(std::string("UDLR").find(d)==std::string::npos)return 2;
        old+=d;
    }
    E e(p,0,{});
    auto plan=e.timeline(old);
    const int old_cost=e.cost(plan.final);
    Run result[2]{{old_cost,old},{old_cost,old}};
    std::map<int,int> tasks;
    const int mid=(p.m+5)/2;
    for(auto [lo,hi]:std::array<std::pair<int,int>,2>{{{6,mid},{mid,plan.final.k}}}) {
        for(int f=lo;f<std::min(hi,int(plan.final.k));++f) {
            if(plan.final.col[f]!=p.goal[f]){tasks.emplace(f-1,f);break;}
        }
    }
    std::cout<<"{\"old\":"<<old_cost<<",\"windows\":[";
    int wi=0;
    for(auto [k,focus]:tasks) {
        if(wi++)std::cout<<',';
        const S& st=plan.meal[k].s;
        if(st.k!=k || st.time>=plan.path.size())throw std::runtime_error("frozen pivot mismatch");
        const std::string prefix=plan.path.substr(0,st.time);
        const int rot=(k+p.n)&3;
        const long long q0=e.states;
        const auto first=catalog(e,st,rot);
        const long long q1=e.states;
        std::vector<Pair> all;
        std::array<int,256> cnt{};
        std::vector<bool> eligible(first.size(),false);
        for(std::size_t i=0,j=0;i<first.size()&&j<K;++i){
            if(cnt[first[i].s.head()]>=2)continue;
            ++cnt[first[i].s.head()];++j;eligible[i]=true;
        }
        for(std::size_t i=0;i<first.size();++i) {
            const auto second=catalog(e,first[i].s,rot);
            for(const auto& r:second) {
                if(r.s.k!=k+2)throw std::runtime_error("pair length");
                all.push_back({r.s,first[i].op+r.op,int(i),r.q});
            }
        }
        std::sort(all.begin(),all.end(),[&](const Pair& a,const Pair& b) {
            auto key=[&](const Pair&r){return std::tuple(r.rank,r.s.time,e.seal(r.s),r.p,r.parent);};
            return key(a)<key(b);
        });
        auto pick=[&](bool late,int cap) {
            std::vector<int> v;
            std::array<int,256> times{};
            for(int i=0;i<int(all.size())&&int(v.size())<cap;++i) {
                const auto& a=all[i];
                if((!late && !eligible[a.parent]) || times[a.s.head()]>=2)continue;
                if(std::any_of(v.begin(),v.end(),[&](int j){return equivalent(a.s,all[j].s);}))continue;
                v.push_back(i);++times[a.s.head()];
            }
            return v;
        };
        auto early=pick(false,K),late=pick(true,K);
        const auto cap=std::min(early.size(),late.size());early.resize(cap);late.resize(cap);
        const long long q2=e.states;
        // One fixed continuation computation per distinct selected trace. Both arms access
        // exactly cap distinct physical states from the exact same two-meal generation tree.
        std::set<int> requested(early.begin(),early.end());requested.insert(late.begin(),late.end());
        std::map<int,Run> runs;
        const uint32_t seed=83915227u^(421613u*uint32_t(k));
        for(const int idx:requested) {
            const auto& pair=all[idx];
            int match=-1;
            for(const auto& [j,_]:runs) {
                if(all[j].p==pair.p && equivalent(all[j].s,pair.s)){match=j; break;}
            }
            runs.emplace(idx,match<0?finish(p,pair.s,prefix+pair.p,seed):runs.at(match));
        }
        std::cout<<"{\"pivot\":"<<k<<",\"focus\":"<<focus<<",\"turn\":"<<st.time
                 <<",\"first\":"<<first.size()<<",\"first_early\":"<<std::count(eligible.begin(),eligible.end(),true)
                 <<",\"leaves\":"<<all.size()<<",\"leaves_early\":"
                 <<std::count_if(all.begin(),all.end(),[&](const Pair&a){return eligible[a.parent];})
                 <<",\"queue_first\":"<<q1-q0<<",\"queue_second\":"<<q2-q1<<",\"K\":"<<cap
                 <<",\"selected_union\":"<<requested.size()<<",\"arms\":[";
        for(int arm=0;arm<2;++arm) {
            if(arm)std::cout<<',';
            const auto& is=(arm?late:early);
            long long work=0,children=0,repairs=0;int gain=0,newparent=0,distinct=0,min_e=1000;
            int best_local=old_cost;
            for(int i:is){
                work+=runs.at(i).states; children+=runs.at(i).children; repairs+=runs.at(i).repairs;
                min_e=std::min(min_e,int(all[i].s.e));
                best_local=std::min(best_local,runs.at(i).cost);
                gain+=runs.at(i).cost<old_cost;
                newparent+=!eligible[all[i].parent];
                distinct+=std::none_of(early.begin(),early.end(),[&](int j){return equivalent(all[i].s,all[j].s);});
                if(runs.at(i).cost<result[arm].cost)result[arm]=runs.at(i);
            }
            std::cout<<"{\"cost\":"<<best_local<<",\"queue_suffix\":"<<work<<",\"children_suffix\":"<<children
                     <<",\"repairs_suffix\":"<<repairs<<",\"improving_leaves\":"<<gain
                     <<",\"new_parents\":"<<newparent<<",\"distinct_from_early\":"<<distinct
                     <<",\"min_two_error\":"<<(is.empty()?-1:min_e)<<",\"continuations\":[";
            for(std::size_t j=0;j<is.size();++j) {
                if(j)std::cout<<',';
                const int i=is[j]; const auto& a=all[i]; const auto& r=runs.at(i);
                std::cout<<'['<<i<<','<<a.parent<<','<<first[a.parent].s.head()<<','
                    <<a.s.head()<<','<<int(a.s.e)<<','<<a.s.time<<','<<r.cost<<','<<r.states<<']';
            }
            std::cout<<"]}";
        }
        std::cout<<"]}";
    }
    std::cout<<"],\"early\":"<<result[0].cost<<",\"late\":"<<result[1].cost<<"}\n";
    write_out(argv[2],result[0].out);write_out(argv[3],result[1].out);
}

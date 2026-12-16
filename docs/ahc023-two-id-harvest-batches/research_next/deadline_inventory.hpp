#pragma once
// https://github.com/tokotoko7777/ahc-workspace
// Evaluation oracle for fixed room schedules. It does not check spatial legality.
#include <array>
#include <cassert>
#include <cstdint>
#include <span>
#include <utility>
namespace ahc_inventory {
struct Slot { int planted,harvest; };
struct Crop { int deadline,harvest; };
class Evaluator {
public:
    static constexpr int T=100;
    using Day=std::array<int,T+1>;
    struct Value { int failed=0,area=0; bool valid() const{return failed==0;} };
private:
    std::array<Day,T+1> supply{},need{};
    std::array<Value,T+1> cached{};
    std::array<bool,T+1> dirty{};
    Value val{};
    Value day(int d) const {
        // Sweep eligible crop deadlines downward, creating a stack of deadline
        // buckets. Its top is the smallest available actual deadline. Whole
        // multiplicities are processed at once.
        std::array<std::pair<int,int>,T+1> available;
        int n=0; Value ret;
        for(int p=d-1;p>=1;--p){
            if(supply[d][p])available[n++]={p,supply[d][p]};
            int q=need[d][p];
            while(q&&n){
                auto& [s,k]=available[n-1];
                const int m=q<k?q:k;
                q-=m;k-=m;ret.area+=m*(d-s+1);
                if(!k)--n;
            }
            ret.failed+=q;
        }
        return ret;
    }
public:
    explicit Evaluator(std::span<const Crop> crops){
        for(auto [s,d]:crops){assert(1<=s&&s<d&&d<=T);++supply[d][s];}
    }
    void apply(std::span<const Slot> plan,int sign){
        assert(sign==-1||sign==1);
        for(auto [p,d]:plan){
            assert(1<=p&&p<d&&d<=T);
            need[d][p]+=sign;assert(need[d][p]>=0);dirty[d]=true;
        }
    }
    Value inspect() {
        for(int d=2;d<=T;++d)if(dirty[d]){
            const auto q=day(d);
            val.area+=q.area-cached[d].area;
            val.failed+=q.failed-cached[d].failed;
            dirty[d]=false;cached[d]=q;
        }
        return val;
    }
};
}

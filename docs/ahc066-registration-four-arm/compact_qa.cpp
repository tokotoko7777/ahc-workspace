#pragma GCC optimize("O3")
#include "compact_registration.hpp"
#include "independent_oracle.hpp"

namespace c=compact_reg;
using regmove::demand;

void compare(const m::Job& q,std::string_view w,const c::Run& a,std::optional<int> pin={}){
    auto f=q;
    if(pin)f.install={*pin};
    const auto independent=independent::shortest(f,w);
    const auto dense=m::visit(f,w,m::Limits{2000000,8});
    demand(independent.has_value()==(a.status==m::Status::optimal)&&dense.status==a.status,
           "compressed / raw BFS / dense reachability differs");
    if(independent){
        demand(a.keys.size()==independent->size()&&a.keys.size()==dense.keys.size(),"compressed exact-E minimum differs");
        demand(independent::pass(f,w,a.keys,independent::replay(f,a.keys)),"compressed candidate failed independent physical replay");
    }
}
void matched(const std::array<c::Run,4>& r){
    for(const auto& a:r)
        demand(a.scanned==r[0].scanned&&a.attempts==r[0].attempts&&a.attempts==6U*a.scanned,
               "four arms did not visit the common mask");
}
m::Job corridor(int x){
    const m::Board b{2,14,{}};
    return {b,b.pose(0,0,m::E),b.pose(0,x,m::E),b.pose(0,x+1,m::E),x+3,
            {b.pose(0,0,m::E),b.pose(0,1,m::E)},1};
}
std::array<c::Run,4> four(const m::Job& q,std::string w,std::string v,int pin) {
    const c::Common z(q,w,v);
    demand(z.stop_reason().empty(),"unexpected common limitation");
    const std::array<c::Run,4> a{z.solve(0,pin),z.solve(0),z.solve(1,pin),z.solve(1)};
    matched(a);
    compare(q,w,a[0],pin);compare(q,w,a[1]);compare(q,v,a[2],pin);compare(q,v,a[3]);
    return a;
}
int main(){
    try {
        const auto q=corridor(6);
        const auto aa=four(q,"FFFFF","FFF",q.board.pose(0,1,m::E));
        const auto ro=independent::replay(q,aa[1].keys),rn=independent::replay(q,aa[3].keys);
        demand(aa[1].keys.size()==11&&aa[3].keys.size()==9&&aa[1].keys.find('S')==8&&
               aa[3].keys.find('S')==6&&rn.e==ro.e&&rn.e==9,"positive witness");
        const auto q2=corridor(10);
        const auto bb=four(q2,"FFFFF","FFF",q2.board.pose(0,1,m::E));
        demand(bb[0].keys.size()==15&&bb[1].keys.size()==11&&bb[3].keys.size()==11,"strong old relocates and ties");
        const std::string bad="MFFFMSPFS";
        const auto rb=independent::replay(q,bad);
        demand(rb.pose==rn.pose&&rb.e==rn.e&&bad.size()==aa[3].keys.size()&&
               !independent::pass(q,"FFF",bad,rb),"first S broken despite endpoint and E");
        const m::Board b{1,2,{}};
        const m::Job escape={b,b.pose(0,0,m::E),b.pose(0,0,m::E),b.pose(0,1,m::E),3,{b.pose(0,0,m::E)},1};
        const c::Common ec(escape,"F","");
        demand(ec.stop_reason().empty()&&ec.allowed_counts()==std::array<std::size_t,2>{1,0},"intersection would erase new-only site");
        const auto ee=four(escape,"F","",escape.start);
        demand(ee[0].status==m::Status::impossible&&ee[1].status==m::Status::impossible&&
               ee[2].keys=="MMSFS"&&ee[3].keys=="MMSFS","escape path must survive common-site union");

        const c::Common guard(q,"FFFFF","FFF",c::Limit{96,12,72});
        demand(guard.stop_reason()=="common_state_or_slot_cap"&&guard.solve(0).status==m::Status::bounded&&
               guard.solve(1).status==m::Status::bounded&&guard.solve(0).scanned==0,"resource cap not no-path");
        auto too=q;too.basics=97;
        const c::Common energy(too,"FFFFF","FFF");
        demand(energy.stop_reason()=="exact_E_cap"&&energy.solve(0).status==m::Status::bounded,"energy cap");
        const std::array<m::Board,3> boards={m::Board{1,3,{}},m::Board{2,2,{{2,3}}},
                                            m::Board{2,3,{{1,2},{3,4}}}};
        const std::array<std::pair<std::string,std::string>,3> dictionaries={
            std::pair{"","F"},std::pair{"F","LF"},std::pair{"FF","RFL"}
        };
        std::size_t n=0,possible=0;
        for(std::size_t i=0;i<boards.size();++i){
            const auto& b0=boards[i];
            const int p=b0.pose(0,1,m::E);
            const int z=i==0?b0.pose(0,2,m::E):b0.pose(1,1,m::S);
            for(const auto phases:{1U,2U,3U})for(int site_options:{1,2})for(int energy_cap=3;energy_cap<=8;++energy_cap){
                m::Job l{b0,b0.pose(0,0,m::E),p,z,energy_cap,{},phases};
                if(site_options==1)l.install={l.start,p};
                else for(int k=0;k<b0.count();++k)l.install.insert(k);
                const auto r=four(l,dictionaries[i].first,dictionaries[i].second,l.start);
                n+=4;
                for(const auto& a:r)possible+=static_cast<std::size_t>(a.status==m::Status::optimal);
            }
        }
        demand(n==432,"four-arm artificial roster changed");
        std::cout<<"same-prefix E: 8->6 at E6; full 11/9->9/9; strong old pinned 15/13->relocated 11/13 ties new\n";
        std::cout<<"common union keeps new-only empty-registration route; first-S reorder rejected; both caps fail closed\n";
        std::cout<<"four-arm dense/raw-BFS/physical comparisons "<<n<<", feasible "<<possible<<", impossible "<<n-possible<<"\n";
        std::cout<<"positive equal state/edge slots "<<aa[1].scanned<<" / "<<aa[1].attempts<<" per arm\n";
    } catch(const std::exception& err) {std::cerr<<err.what()<<'\n';return 1;}
}


#pragma GCC optimize("O3")
#include "compact_registration.hpp"
#include <iostream>

const char* label(regmove::Status s) {
    if(s==regmove::Status::optimal)return "optimal";
    if(s==regmove::Status::impossible)return "impossible";
    return "bounded";
}
int main(){
    using namespace regmove;
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    try {
        int h,w,wall_count,B,initial,pick,drop,phase,pin;
        std::string old,now;
        demand(static_cast<bool>(std::cin>>h>>w>>wall_count>>B>>initial>>pick>>drop>>phase>>pin>>old>>now),"internal schema");
        demand(h>=1&&h<=20&&w>=1&&w<=20&&wall_count>=0&&wall_count<=800&&phase>=0&&phase<=1,"internal schema bounds");
        Board b{h,w,{}};
        for(int i=0;i<wall_count;++i) {
            int a,z;
            demand(static_cast<bool>(std::cin>>a>>z)&&a>=0&&a<z&&z<h*w,"internal wall schema");
            b.walls.emplace(a,z);
        }
        demand(pin>=0&&pin<b.count(),"pin out of range");
        std::set<int> positions;
        for(int p=0;p<b.count();++p)positions.insert(p);
        if(old=="-")old.clear();
        if(now=="-")now.clear();
        const compact_reg::Common solver(Job{b,initial,pick,drop,B,std::move(positions),1U<<static_cast<unsigned>(phase)},old,now);
        std::cout<<"{\"stop\":\""<<solver.stop_reason()<<"\",\"states\":"<<solver.layout_size()
                 <<",\"map_slots_per_arm\":"<<solver.map_slots()
                 <<",\"sites\":["<<solver.allowed_counts()[0]<<","<<solver.allowed_counts()[1]<<"],\"arms\":{";
        const std::array<std::string,4> name{"old_fixed","old_moved","new_fixed","new_moved"};
        for(std::size_t i=0;i<name.size();++i){
            const auto j=solver.solve(i/2,i%2==0?std::optional<int>{pin}:std::nullopt);
            if(i)std::cout<<",";
            std::cout<<'"'<<name[i]<<"\":{\"status\":\""<<label(j.status)<<"\",\"private_prefix\":\""<<j.keys
                     <<"\",\"scanned\":"<<j.scanned<<",\"slots\":"<<j.attempts<<",\"feasible\":"<<j.feasible
                     <<",\"updates\":"<<j.updates<<",\"P\":"<<j.plays<<"}";
        }
        std::cout<<"}}\n";
    } catch(const std::exception& x) {std::cerr<<x.what()<<'\n';return 2;}
}


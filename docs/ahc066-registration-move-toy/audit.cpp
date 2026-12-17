#pragma GCC optimize("O3")
#include "registration_window.hpp"
#include <deque>
#include <iostream>
#include <optional>

namespace m=regmove;

namespace independent {
using Pose=std::tuple<int,int,int>;
Pose decode(const m::Board& b,int p) { return {p/4/b.w,p/4%b.w,p%4}; }
int encode(const m::Board& b,Pose p) {
    const auto [r,c,d]=p;
    return (r*b.w+c)*4+d;
}
Pose step(const m::Board& b,Pose a,char op) {
    auto [r,c,d]=a;
    if (op=='R') return {r,c,d==3?0:d+1};
    if (op=='L') return {r,c,d==0?3:d-1};
    m::demand(op=='F',"independent only F/L/R");
    int y=r,x=c;
    switch(d) {
        case m::E: ++x; break;
        case m::S: ++y; break;
        case m::W: --x; break;
        case m::N: --y; break;
        default: throw std::logic_error("independent invalid direction");
    }
    if (!(0<=y&&y<b.h&&0<=x&&x<b.w)) return a;
    int from=r*b.w+c,to=y*b.w+x;
    if(from>to) std::swap(from,to);
    return b.walls.contains({from,to})?a:Pose{y,x,d};
}

struct Path {
    Pose pose;
    int done=0,stage=0,mode=0,prog=0; // mode=0 clear, 1 mid-recording, 2 installed
    std::string tape;
    auto key() const { return std::tuple{pose,done,stage,mode,prog}; }
};
// Raw-button BFS: each registration key, including each M, costs one edge.
std::optional<std::string> shortest(const m::Job& job,std::string_view word) {
    const auto a=decode(job.board,job.pickup),b=decode(job.board,job.drop);
    const Path first{decode(job.board,job.start),0,0,0,0,{}};
    std::deque<Path> open{first};
    std::set<decltype(first.key())> visited{first.key()};
    const auto append=[&](Path next,char button) {
        if (next.done<=job.basics&&visited.insert(next.key()).second) {
            next.tape.push_back(button);
            open.push_back(std::move(next));
        }
    };
    while(!open.empty()) {
        const auto x=open.front(); open.pop_front();
        if (x.stage==2) {
            if(x.mode==2&&x.done==job.basics&&x.pose==b) return x.tape;
            continue;
        }
        if(x.mode==1) {
            auto y=x;
            if(static_cast<std::size_t>(x.prog)==word.size()) {
                y.mode=2; y.prog=0; append(std::move(y),'M');
            } else {
                const char button=word[static_cast<std::size_t>(x.prog)];
                ++y.prog; ++y.done; y.pose=step(job.board,y.pose,button);
                append(std::move(y),button);
            }
            continue;
        }
        for(const char button : std::string_view("FLR")) {
            auto y=x; ++y.done; y.pose=step(job.board,y.pose,button); append(std::move(y),button);
        }
        if (x.pose==(x.stage==0?a:b)) {
            auto y=x; ++y.done; ++y.stage; append(std::move(y),'S');
        }
        if(x.mode==0&&((job.install_stages>>static_cast<unsigned>(x.stage))&1U)&&
           job.install.contains(encode(job.board,x.pose))) {
            auto y=x; y.mode=1; append(std::move(y),'M');
        }
        if(x.mode==2&&!word.empty()) {
            auto y=x;
            for(const char button : word) { ++y.done; y.pose=step(job.board,y.pose,button); }
            append(std::move(y),'P');
        }
    }
    return {};
}

struct Read {
    Pose pose;
    int e=0,first_swap_e=-1;
    int registration_site=-1,registration_stage=-1,reg_count=0;
    bool cut=false,unclosed=false,delivered=false;
    std::string macro;
    std::vector<std::tuple<Pose,int,int>> swaps;
};
Read replay(const m::Job& q,std::string_view program) {
    Read out;
    out.pose=decode(q.board,q.start);
    int held=-1,ball=q.pickup/4;
    std::optional<std::string> rec;
    const auto basic=[&](std::string_view seq) {
        for(const char op : seq) {
            if (out.e==q.basics) { out.cut=true; return; }
            ++out.e;
            if(op=='S') {
                const int site=encode(q.board,out.pose)/4;
                const int before=held;
                held=ball==site?0:-1;
                if(held==0)ball=-1;
                if(before==0)ball=site;
                if (out.swaps.empty()) out.first_swap_e=out.e;
                out.swaps.emplace_back(out.pose,before,held);
            } else out.pose=step(q.board,out.pose,op);
            if(rec)rec->push_back(op);
        }
    };
    for(const char c : program) {
        if(c=='M') {
            if(rec) { out.macro=*rec; rec.reset(); ++out.reg_count; }
            else { out.registration_site=encode(q.board,out.pose); out.registration_stage=static_cast<int>(out.swaps.size()); rec.emplace(); }
        } else if(c=='P') basic(out.macro);
        else basic(std::string_view(&c,1));
        if(out.cut)break;
    }
    out.unclosed=rec.has_value();
    out.delivered=ball==q.drop/4&&held==-1;
    return out;
}
bool pass(const m::Job& q,std::string_view word,std::string_view tape,const Read& out) {
    const std::vector<std::tuple<Pose,int,int>> expected{
        {decode(q.board,q.pickup),-1,0},{decode(q.board,q.drop),0,-1}
    };
    return !out.cut&&!out.unclosed&&out.delivered&&out.e==q.basics&&out.reg_count==1&&out.macro==word&&
           out.registration_stage>=0&&out.registration_stage<2&&
           ((q.install_stages>>static_cast<unsigned>(out.registration_stage))&1U)&&
           q.install.contains(out.registration_site)&&out.pose==decode(q.board,q.drop)&&out.swaps==expected&&
           !tape.empty()&&tape.back()=='S';
}
} // namespace independent

void validated(const m::Job& q,std::string_view w,const m::Answer& a) {
    const auto raw=independent::shortest(q,w);
    m::demand(a.status!=m::Status::bounded,"unexpected work clipping");
    m::demand(raw.has_value()==(a.status==m::Status::optimal),"DP/independent BFS reachability differs");
    if (raw) {
        m::demand(a.keys.size()==raw->size(),"DP and raw BFS differ in exact-E key count");
        m::demand(independent::pass(q,w,a.keys,independent::replay(q,a.keys)),"DP sequence fails physical check");
        m::demand(independent::pass(q,w,*raw,independent::replay(q,*raw)),"raw BFS sequence fails physical check");
    }
}
void paired(const m::Answer& old,const m::Answer& short_arm) {
    m::demand(old.slots==short_arm.slots&&old.states==short_arm.states&&
              old.map_slots==short_arm.map_slots&&old.slots==6*old.states,"unmatched fixed work");
}
bool adopt(const m::Job& q,std::string_view w,std::string_view old,std::string_view short_w,std::string_view proposed) {
    const auto base=independent::replay(q,old);
    const auto alt=independent::replay(q,proposed);
    return proposed.size()<old.size()&&independent::pass(q,w,old,base)&&
           independent::pass(q,short_w,proposed,alt);
}
m::Job corridor(int target) {
    const m::Board b{2,14,{}};
    const int a=b.pose(0,0,m::E),p=b.pose(0,target,m::E),z=b.pose(0,target+1,m::E);
    return m::Job{b,a,p,z,target+3,{a,b.pose(0,1,m::E)},1};
}
struct Table {
    m::Answer old_pin,new_pin,old_free,new_free;
};
Table run_both(const m::Job& open) {
    auto pinned=open;
    pinned.install={open.board.pose(0,1,m::E)};
    Table t{m::visit(pinned,"FFFFF"),m::visit(pinned,"FFF"),
            m::visit(open,"FFFFF"),m::visit(open,"FFF")};
    paired(t.old_pin,t.new_pin);paired(t.old_free,t.new_free);
    validated(pinned,"FFFFF",t.old_pin);validated(pinned,"FFF",t.new_pin);
    validated(open,"FFFFF",t.old_free);validated(open,"FFF",t.new_free);
    return t;
}
void hand_witnesses() {
    const auto q=corridor(6);
    const auto t=run_both(q);
    m::demand(t.old_pin.keys.size()==11&&t.new_pin.keys.size()==11&&
              t.old_free.keys.size()==11&&t.new_free.keys.size()==9,"positive four-arm totals");
    const auto o=independent::replay(q,t.old_free.keys),f=independent::replay(q,t.new_free.keys);
    m::demand(t.old_free.keys.find('S')==8&&t.new_free.keys.find('S')==6&&
              o.first_swap_e==7&&f.first_swap_e==7&&o.e==f.e&&f.e==9&&
              f.registration_site==q.board.pose(0,0,m::E),"positive same pre-S E / changed site");
    m::demand(adopt(q,"FFFFF",t.old_free.keys,"FFF",t.new_free.keys),"positive not preferred");

    const auto q2=corridor(10);
    const auto t2=run_both(q2);
    const auto neg_pin=independent::replay(q2,t2.old_pin.keys),
               neg_old=independent::replay(q2,t2.old_free.keys),
               neg_new=independent::replay(q2,t2.new_free.keys);
    m::demand(t2.old_pin.keys.size()==15&&t2.old_free.keys.size()==11&&t2.new_free.keys.size()==11&&
              neg_pin.registration_site!=neg_old.registration_site&&neg_new.e==neg_old.e&&neg_new.e==13&&
              !adopt(q2,"FFFFF",t2.old_free.keys,"FFF",t2.new_free.keys),"strong matched old rejects apparent gain");
    const std::string bad="MFFFMSPFS";
    const auto wrong=independent::replay(q,bad);
    m::demand(bad.size()==t.new_free.keys.size()&&wrong.e==f.e&&wrong.pose==f.pose&&!wrong.delivered&&
              !independent::pass(q,"FFF",bad,wrong)&&!adopt(q,"FFFFF",t.old_free.keys,"FFF",bad),
              "S order destroyed with same whole E/A/pose");
    m::demand(std::get<0>(wrong.swaps.at(0))==independent::Pose{0,3,m::E},"exact erroneous pickup");
    std::cout<<"positive: same pre-first-S basics 6, old/new keys 8/6; whole window 11/9 -> 9/9\n";
    std::cout<<"positive paired slots="<<t.old_free.slots<<", map slots="<<t.old_free.map_slots
             <<", mathematical execution E unchanged; incumbent fixed site "
             <<independent::replay(q,t.old_pin.keys).registration_site<<" -> new site "<<f.registration_site<<'\n';
    std::cout<<"strong control negative: old pinned 15/13 -> old relocated 11/13 = new 11/13; reject tie\n";
    std::cout<<"bad S: A/E=9/9 and final pose match, first S at (0,3,E), not (0,6,E); rejected\n";
}
void boundary_tests() {
    const m::Board a{1,5,{}};
    const m::Job after{a,a.pose(0,0,m::E),a.pose(0,1,m::E),a.pose(0,4,m::E),6,
                       {a.pose(0,0,m::E),a.pose(0,1,m::E),a.pose(0,2,m::E)},2};
    const auto ao=m::visit(after,"FF"),av=m::visit(after,"F");
    paired(ao,av);validated(after,"FF",ao);validated(after,"F",av);
    m::demand(independent::replay(after,ao.keys).registration_stage==1&&
              independent::replay(after,av.keys).registration_stage==1,"post-pickup phase isolated");

    const m::Board b{1,2,{}};
    const m::Job empty{b,b.pose(0,0,m::E),b.pose(0,0,m::E),b.pose(0,1,m::E),3,{b.pose(0,0,m::E)},1};
    const auto eo=m::visit(empty,"F"),ev=m::visit(empty,"");
    paired(eo,ev); validated(empty,"F",eo); validated(empty,"",ev);
    m::demand(eo.status==m::Status::impossible&&ev.keys=="MMSFS","empty registration layer order");

    const m::Job hitting{b,b.pose(0,0,m::E),b.pose(0,1,m::E),b.pose(0,0,m::W),7,{b.pose(0,0,m::E)},1};
    const auto bo=m::visit(hitting,"FF"),bv=m::visit(hitting,"F");
    paired(bo,bv); validated(hitting,"FF",bo); validated(hitting,"F",bv);
    m::demand(bo.status==m::Status::optimal&&independent::replay(hitting,bo.keys).first_swap_e==3,
              "blocked F basic count retained");
    auto tight=corridor(6);
    m::Limits limits; limits.max_slots=1;
    const auto stopped=m::visit(tight,"FFF",limits);
    m::demand(stopped.status==m::Status::bounded&&stopped.keys.empty()&&stopped.slots==0,
              "work bound not accepted as an infeasibility proof");

    tight.install.clear();
    const auto infeasible=m::visit(tight,"FFF");
    validated(tight,"FFF",infeasible);
    m::demand(infeasible.status==m::Status::impossible,"no registration site should be infeasible");
    std::cout<<"phase-after, empty registration, counted blocked F, could not start under work bound: passed\n";
}

void exhaustive() {
    const std::array<m::Board,3> boards={m::Board{1,3,{}},m::Board{2,2,{{2,3}}},
                                        m::Board{2,3,{{1,2},{3,4}}}};
    const std::array<std::pair<std::string,std::string>,3> dictionaries={
        std::pair{"","F"},std::pair{"F","LF"},std::pair{"FF","RFL"}
    };
    std::size_t n=0,possible=0,impossible=0;
    for(std::size_t i=0;i<boards.size();++i) {
        const auto& b=boards[i];
        const int p=b.pose(0,1,m::E);
        const int z=i==0?b.pose(0,2,m::E):b.pose(1,1,m::S);
        for (const unsigned phases : {1U,2U,3U}) for (const int sites : {1,2}) for(int cap=3;cap<=8;++cap) {
            m::Job q{b,b.pose(0,0,m::E),p,z,cap,{},phases};
            if(sites==1)q.install={q.start,p};
            else for(int id=0;id<b.count();++id) q.install.insert(id);
            const auto x=m::visit(q,dictionaries[i].first),y=m::visit(q,dictionaries[i].second);
            paired(x,y);
            validated(q,dictionaries[i].first,x);validated(q,dictionaries[i].second,y);
            n+=2;
            possible+=static_cast<std::size_t>(x.status==m::Status::optimal)+static_cast<std::size_t>(y.status==m::Status::optimal);
            impossible+=static_cast<std::size_t>(x.status==m::Status::impossible)+static_cast<std::size_t>(y.status==m::Status::impossible);
        }
    }
    m::demand(n==216&&n==possible+impossible,"small oracle roster incomplete");
    std::cout<<"fixed oracle comparisons "<<n<<", feasible "<<possible<<", infeasible "<<impossible<<'\n';
}
int main() {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    try {
        hand_witnesses();boundary_tests();exhaustive();
        std::cout<<"Artificial C++23 only; no existing-case reads, scoring, timing, or solver integration.\n";
    } catch(const std::exception& x) {
        std::cerr<<"failed: "<<x.what()<<'\n';
        return 1;
    }
}


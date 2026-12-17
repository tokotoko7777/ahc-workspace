#pragma once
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


// Analysis-only clock; deliberately not part of the real solver.
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cassert>
#include <cstdint>
#include <algorithm>
#include <vector>
struct ReplayClock48{
    using Native=std::chrono::steady_clock;
    using duration=Native::duration;
    using time_point=Native::time_point;
    struct State{
        char mode=0;const char* path=nullptr;std::vector<std::int64_t> t;std::size_t pos=0,extra=0,anchors=0;
        duration offset{};
        State(){
            const char* record=std::getenv("AHC_CLOCK_RECORD");
            const char* replay=std::getenv("AHC_CLOCK_REPLAY");
            assert(!(record&&replay));
            if(record){mode='W';path=record;t.reserve(1<<18);}
            if(replay){
                mode='R';path=replay;
                auto* f=std::fopen(path,"rb");assert(f);
                std::int64_t x=0;
                while(std::fread(&x,sizeof(x),1,f)==1)t.push_back(x);
                assert(!t.empty()&&std::ferror(f)==0&&std::feof(f));std::fclose(f);
                assert(std::is_sorted(t.begin(),t.end()));
            }
        }
        ~State(){
            if(mode=='W'){
                auto* f=std::fopen(path,"wb");assert(f);
                assert(std::fwrite(t.data(),sizeof(t.front()),t.size(),f)==t.size());std::fclose(f);
            }
            if(mode)
                std::fprintf(stderr,"CLOCKCHECK mode %c positions %zu reads %zu extra %zu anchors %zu\n",mode,t.size(),pos,extra,anchors);
        }
    };
    static State& state(){static State s;return s;}
    static int cap(){
        const char* p=std::getenv("AHC_CLOCK_POLICY_CAP");
        if(!p)return 0;
        const int v=std::atoi(p);assert(v==523||v==546);
        assert(state().mode);return v;
    }
    static void anchor(time_point goal){
        auto& s=state();assert(s.mode);++s.anchors;
        if(s.mode=='W'){
            assert(!s.t.empty());
            // Preserve monotonicity; never give terminal work extra logical time.
            const auto target=std::max(goal,time_point(duration(s.t.back())));
            s.offset=target-Native::now();
        }else{
            assert(s.pos<s.t.size());
            assert(time_point(duration(s.t[s.pos]))>=goal);
        }
    }
    static time_point now(){
        auto& s=state();
        if(s.mode=='R'){
            if(s.pos<s.t.size())return time_point(duration(s.t[s.pos++]));
            ++s.extra;return time_point(duration(s.t.back()));
        }
        const auto t=Native::now()+s.offset;
        if(s.mode=='W'){
            assert(s.t.empty()||s.t.back()<=t.time_since_epoch().count());
            s.t.push_back(t.time_since_epoch().count());++s.pos;
        }
        return t;
    }
};

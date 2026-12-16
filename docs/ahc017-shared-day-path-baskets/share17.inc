#ifndef AHC017_SHARE
#define AHC017_SHARE 0
#endif
#ifndef AHC017_SHARE_RATE
#define AHC017_SHARE_RATE 147
#endif
#ifndef AHC017_SHARE_BUDGET
#define AHC017_SHARE_BUDGET 16
#endif
#ifndef AHC017_SHARE_MOVE
#define AHC017_SHARE_MOVE 4
#endif
#ifndef AHC017_SHARE_LAZY
#define AHC017_SHARE_LAZY 1
#endif
#ifndef AHC017_SHARE_PICK
#define AHC017_SHARE_PICK 0
#endif
#ifndef AHC017_SHARE_M
#define AHC017_SHARE_M 4
#endif
#ifndef AHC017_SHARE_D
#define AHC017_SHARE_D 3
#endif
namespace share17 {
static constexpr I64 INF=I64(1)<<59;
struct Journal {
    int trigger=0,proposal=0,no_menu=0,commits=0,used_multiple=0,retimed=0,same_day_pair=0,no_safe=0,
        actual_day_costs=0,closed=0,root_calls=0,rounds=0,provable=0,cap=0,expired=0,direct=0,lower_improved=0,
        chosen_baseline=0,staged_kept=0,day_rebuild=0;
    I64 gain=0;
} profile;
struct Window {
    int n=0,q=0;
    std::array<int,4> edge{},date{},old{},room{},allowed{};
    unsigned full()const{return (1u<<n)-1;}
    bool valid(int d,unsigned mask)const{
        return !(mask&~unsigned(allowed[d]))&&__builtin_popcount(mask)<=room[d];
    }
};
struct Plan {
    std::array<unsigned,4> group{};
    I64 value=INF;
    int moves=0;
};
struct Node {
    I64 base=-INF,exact=INF;
    bool known=false;
};
using Table=std::array<std::array<Node,16>,4>;
Plan best_fill(const Window& w,const Table& t,int cap,bool optimistic,bool use_monotone){
    constexpr int count=5*16;
    std::array<I64,count> dp{},next{};
    std::array<std::array<int,count>,4> track{};
    dp.fill(INF);dp[0]=0;
    for(int d=0;d<w.q;++d){
        next.fill(INF);track[d].fill(-1);
        std::array<I64,16> row{};
        for(unsigned k=0;k<=w.full();++k){
            const auto& v=t[d][k];
            if(v.known){row[k]=v.exact;continue;}
            if(!optimistic){row[k]=INF;continue;}
            auto lower=v.base;
            if(use_monotone){
                for(unsigned sub=k;;sub=(sub-1)&k){
                    const auto& old=t[d][sub];
                    if(old.known)lower=std::max(lower,old.exact);
                    if(!sub)break;
                }
            }
            row[k]=lower;
        }
        for(unsigned mask=0;mask<=w.full();++mask){
            const unsigned a=w.full()^mask;
            for(int k=0;k<=cap;++k){
                const int id=mask*5+k;if(dp[id]>=INF)continue;
                for(unsigned sub=a;;sub=(sub-1)&a){
                    const int moves=k+__builtin_popcount(sub&~unsigned(w.old[d]));
                    const int i=(mask|sub)*5+moves;
                    if(moves<=cap&&row[sub]<INF){
                        const I64 score=dp[id]+row[sub];
                        if(score<next[i]){next[i]=score;track[d][i]=sub;}
                    }
                    if(!sub)break;
                }
            }
        }
        dp=next;
    }
    int move_count=-1;I64 best=INF;
    for(int c=0;c<=cap;++c){
        const I64 q=dp[w.full()*5+c];
        if(q<best){best=q;move_count=c;}
    }
    Plan out;
    if(move_count<0)return out;
    out.value=best;out.moves=move_count;
    unsigned mask=w.full();
    for(int d=w.q;d--;){
        auto use=track[d][mask*5+move_count];assert(use>=0);
        out.group[d]=use;mask^=use;
        move_count-=__builtin_popcount(unsigned(use)&~unsigned(w.old[d]));
    }
    assert(!mask&&!move_count);
    return out;
}
template<class Evaluate> Plan refine(const Window& w,Table& t,int move_cap,int budget,
                                     bool use_monotone,Evaluate evaluate){
    for(int d=0;d<w.q;++d)for(unsigned k=0;k<=w.full();++k)if(!w.valid(d,k))t[d][k]={INF,INF,true};
    if(!use_monotone){
        for(int d=0;d<w.q;++d)for(unsigned k=0;k<=w.full();++k){
            auto& v=t[d][k];if(v.known)continue;
            if(__builtin_popcount(k^unsigned(w.old[d]))>2*move_cap)continue;
            auto z=evaluate(d,k);if(!z){++profile.expired;return {};}
            assert(*z>=v.base);
            v.exact=*z;v.known=true;
        }
        ++profile.provable;
        return best_fill(w,t,move_cap,false,false);
    }
    for(int step=0;;++step){
        ++profile.rounds;
        const auto trial=best_fill(w,t,move_cap,true,true);
        // The original plan is known exact, viable, with value 0.
        if(trial.value>=0){++profile.provable;return trial;}
        int choice=-1;
        std::tuple<int,int,I64> priority{};
        for(int j=0;j<w.q;++j){
            const auto k=trial.group[j];const auto& cell=t[j][k];
            if(cell.known)continue;
            // Closures are the most likely to raise an optimistic estimate.
            const auto p=std::tuple(__builtin_popcount(k&~unsigned(w.old[j])),
                __builtin_popcount(k^unsigned(w.old[j])),-cell.base);
            if(choice<0||p>priority){choice=j;priority=p;}
        }
        if(choice<0){++profile.provable;return trial;}
        if(step>=budget){++profile.cap;return best_fill(w,t,move_cap,false,true);}
        const auto mask=trial.group[choice];
        auto z=evaluate(choice,mask);
        if(!z){++profile.expired;return {};}
        assert(*z>=t[choice][mask].base);
        auto& cell=t[choice][mask];
        if(*z>cell.base)++profile.lower_improved;
        cell.exact=*z;cell.known=true;
    }
}
}

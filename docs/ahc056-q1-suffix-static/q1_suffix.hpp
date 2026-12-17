#ifndef AHC056_Q1_SUFFIX_STATIC_HPP
#define AHC056_Q1_SUFFIX_STATIC_HPP
#include <algorithm>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ahc056_q1 {
using Symbol=std::uint8_t;
using Word=std::vector<Symbol>;
inline constexpr Symbol direction_alphabet=5; // programme digit order U,D,L,R,S
inline constexpr Symbol sentinel=0;
inline constexpr Symbol separator=1;
inline constexpr Symbol first_direction=2;

struct Work {
    std::uint64_t moves=0,nonempty_cells=0,text_symbols=0,suffix_doubling_rounds=0;
    std::uint64_t lcp_in_word_comparisons=0,distinct_nonempty_suffixes=0,duplicate_nonempty_suffixes=0;
};
struct Rule {
    int colour_written;
    Symbol direction;
    bool operator==(const Rule&)const=default;
};
struct Program {
    int colour_count=1;
    std::vector<int> initial;
    std::vector<Rule> rules;  // rules[c], fixed state 0 -> 0. Empty when the whole trace is empty.
    bool operator==(const Program&)const=default;
};
struct Result {
    bool exact_count=false,interrupted=false;
    int minimum_colours=-1;
    Work work;
    std::optional<Program> program;
};
struct Options {
    bool materialize=false;
    // The exact count is still returned if it exceeds this upper limit.
    int largest_colours_to_materialize=std::numeric_limits<int>::max();
};
struct NoStop {
    constexpr bool operator()() const noexcept{return false;}
};

namespace detail {
struct Stopped {};
template<class Stop> void check(Stop& stop) { if(stop()) throw Stopped{}; }
template<class Stop> void tick(std::size_t i,Stop& stop) { if((i&1023U)==0) check(stop); }
inline void guard(bool ok,const char* message) {
    if(!ok)throw std::logic_error(message);
}
struct Flat {
    std::vector<Symbol> text;
    std::vector<int> local_remaining; // excludes the separator and everything after it
    std::vector<int> first;           // -1 for empty cell words
};

template<class Stop>
Flat flatten(const std::vector<Word>& words,Work& work,Stop& stop) {
    Flat x;
    constexpr std::uint64_t max_index=std::uint64_t(INT_MAX)/2;
    if(words.size()>max_index)throw std::invalid_argument("too many cell words");
    std::size_t vi=0;
    for(const auto& w:words){
        tick(vi++,stop);
        if(w.size()>max_index-work.moves)throw std::invalid_argument("too many moves");
        work.moves+=w.size();
        work.nonempty_cells+=!w.empty();
        if(work.moves+work.nonempty_cells+1>max_index)throw std::invalid_argument("flat index limit");
    }
    work.text_symbols=work.moves+work.nonempty_cells+1;
    x.text.reserve(std::size_t(work.text_symbols));
    x.local_remaining.reserve(std::size_t(work.text_symbols));
    x.first.resize(words.size(),-1);
    for(std::size_t v=0;v<words.size();++v){
        tick(v,stop);
        const auto& w=words[v];
        if(w.empty())continue;
        x.first[v]=int(x.text.size());
        for(std::size_t j=0;j<w.size();++j){
            tick(x.text.size(),stop);
            if(w[j]>=direction_alphabet)throw std::invalid_argument("direction symbol out of alphabet");
            x.text.push_back(Symbol(first_direction+w[j]));
            x.local_remaining.push_back(int(w.size()-j));
        }
        x.text.push_back(separator);
        x.local_remaining.push_back(0);
    }
    x.text.push_back(sentinel);
    x.local_remaining.push_back(0);
    return x;
}

template<class Stop>
std::vector<int> suffix_array(const Flat& a,Work& work,Stop& stop) {
    const auto& t=a.text;
    const int n=int(t.size()); // flatten guarantees 1 <= n <= INT_MAX/2
    std::vector<int> order(n),class_of(n),shifted(n),next_class(n),bins(std::max(n,7));
    for(int i=0;i<n;++i){
        tick(i,stop);
        ++bins[t[i]];
    }
    for(int i=1;i<7;++i)bins[i]+=bins[i-1];
    for(int i=n-1;i>=0;--i){
        tick(i,stop);
        order[--bins[t[i]]]=i;
    }
    int classes=1;
    class_of[order[0]]=0;
    for(int i=1;i<n;++i){
        tick(i,stop);
        classes+=t[order[i-1]]!=t[order[i]];
        class_of[order[i]]=classes-1;
    }
    for(int length=1;length<n&&classes<n;){
        check(stop);
        ++work.suffix_doubling_rounds;
        std::fill(bins.begin(),bins.begin()+classes,0);
        for(int i=0;i<n;++i){
            tick(i,stop);
            int p=order[i]-length;
            if(p<0)p+=n;
            shifted[i]=p;
            ++bins[class_of[p]];
        }
        for(int c=1;c<classes;++c){
            tick(c,stop);
            bins[c]+=bins[c-1];
        }
        for(int i=n-1;i>=0;--i){
            tick(i,stop);
            int p=shifted[i];
            order[--bins[class_of[p]]]=p;
        }
        int kinds=1;
        next_class[order[0]]=0;
        for(int i=1;i<n;++i){
            tick(i,stop);
            int p=order[i-1],q=order[i];
            int u=p+length,v=q+length;
            if(u>=n)u-=n;
            if(v>=n)v-=n;
            if(class_of[p]!=class_of[q]||class_of[u]!=class_of[v])++kinds;
            next_class[q]=kinds-1;
        }
        class_of.swap(next_class);
        classes=kinds;
        if(length>n/2)break; // last processed length is enough to distinguish all rotations
        length*=2;
    }
    guard(classes==n,"suffix ranks not unique after unique terminator");
    return order;
}

template<class Stop>
std::vector<int> bounded_lcp(const Flat& a,const std::vector<int>& sa,Work& work,Stop& stop) {
    const int n=int(a.text.size());
    std::vector<int> inverse(n),lcp(n);
    for(int r=0;r<n;++r){
        tick(r,stop);
        inverse[sa[r]]=r;
    }
    int carry=0;
    for(int j=0;j<n;++j){
        tick(j,stop);
        int rank=inverse[j];
        if(!rank){
            guard(!carry,"carried LCP at first suffix");
            continue;
        }
        int i=sa[rank-1];
        // If carry > 0, the raw SA predecessor lies in a block sharing these direction bytes;
        // neither text span can have reached its local end. See DESIGN.md.
        int limit=std::min(a.local_remaining[i],a.local_remaining[j]);
        guard(carry<=limit,"bounded LCP inherited across a word end");
        while(carry<limit){
            tick(work.lcp_in_word_comparisons,stop);
            ++work.lcp_in_word_comparisons;
            if(a.text[i+carry]!=a.text[j+carry])break;
            ++carry;
        }
        lcp[rank]=carry;
        if(carry)--carry;
    }
    return lcp;
}

struct Group {int sa_begin;int shared_with_previous;};

template<class Stop>
std::vector<Group> group_finite_suffixes(const Flat& a,const std::vector<int>& sa,
                                       const std::vector<int>& lcp,Work& work,Stop& stop) {
    const int st=int(sa.size()-std::size_t(work.moves));
    std::vector<Group> groups;
    groups.reserve(std::size_t(work.moves));
    if(st)guard(a.local_remaining[sa[st-1]]==0,"separator suffix not before real words");
    for(int r=st;r<int(sa.size());++r){
        tick(r,stop);
        int length=a.local_remaining[sa[r]];
        guard(length>0,"separator suffix between real words");
        if(r==st||a.local_remaining[sa[r-1]]!=length||lcp[r]!=length)
            groups.push_back({r,lcp[r]});
    }
    work.distinct_nonempty_suffixes=groups.size();
    work.duplicate_nonempty_suffixes=work.moves-groups.size();
    return groups;
}

inline bool extends_next(const Flat& a,const std::vector<int>& sa,
                         const std::vector<Group>& group,int g) {
    if(g+1==int(group.size()))return false;
    const int n=a.local_remaining[sa[group[g].sa_begin]];
    const int m=a.local_remaining[sa[group[g+1].sa_begin]];
    return n<m&&group[g+1].shared_with_previous==n;
}
} // namespace detail

template<class Stop=NoStop>
Result exact_endpoint(const std::vector<Word>& words,const Options& opt={},Stop stop={}) {
    Result r;
    try {
        using namespace detail;
        check(stop);
        Flat a=flatten(words,r.work,stop);
        if(!r.work.moves){
            r.exact_count=true;
            r.minimum_colours=1;
            if(opt.materialize&&opt.largest_colours_to_materialize>=1){
                // build off to the side; no parent reference is ever mutated
                check(stop);
                Program p;
                p.initial.assign(words.size(),0);
                r.program=std::move(p);
            }
            return r;
        }
        auto sa=suffix_array(a,r.work,stop);
        std::vector<Group> groups;
        {
            auto lcp=bounded_lcp(a,sa,r.work,stop);
            groups=group_finite_suffixes(a,sa,lcp,r.work,stop);
        }
        int leaves=0;
        for(int g=0;g<int(groups.size());++g){
            tick(g,stop);
            leaves+=!extends_next(a,sa,groups,g);
        }
        guard(leaves>=1,"missing maximal nonempty suffix");
        r.minimum_colours=leaves;
        r.exact_count=true;
        if(!opt.materialize||leaves>opt.largest_colours_to_materialize)return r;

        std::vector<int> by_position(sa.size(),-1),representatives;
        representatives.reserve(leaves);
        int palette=-1;
        for(int g=int(groups.size())-1;g>=0;--g){
            tick(g,stop);
            if(!extends_next(a,sa,groups,g)){
                palette=int(representatives.size());
                representatives.push_back(sa[groups[g].sa_begin]);
            }
            guard(palette>=0,"prefix missing a maximal extension");
            int end=g+1==int(groups.size())?int(sa.size()):groups[g+1].sa_begin;
            for(int q=groups[g].sa_begin;q<end;++q){
                tick(q,stop);
                by_position[sa[q]]=palette;
            }
        }
        guard(int(representatives.size())==leaves,"palette size");
        Program out;
        out.colour_count=leaves;
        out.initial.reserve(words.size());
        for(std::size_t v=0;v<words.size();++v){
            tick(v,stop);
            out.initial.push_back(a.first[v]<0?0:by_position[a.first[v]]);
            guard(out.initial.back()>=0,"unmapped initial word");
        }
        out.rules.reserve(leaves);
        for(std::size_t c=0;c<representatives.size();++c){
            tick(c,stop);
            int pos=representatives[c];
            int written=a.local_remaining[pos]>1?by_position[pos+1]:0;
            guard(written>=0&&written<leaves,"unmapped finite successor suffix");
            out.rules.push_back({written,Symbol(a.text[pos]-first_direction)});
        }
        check(stop);
        r.program=std::move(out);
    } catch(const detail::Stopped&) {
        r.interrupted=true;
    }
    return r;
}
} // namespace ahc056_q1
#endif

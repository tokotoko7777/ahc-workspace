#pragma GCC optimize("O3")
#include <algorithm>
#include <iostream>
#include <numeric>
#include <random>
#include <set>
#include <stdexcept>
#include <string_view>
#include <vector>
#include "q1_suffix.hpp"

namespace q=ahc056_q1;
using Words=std::vector<q::Word>;
void expect(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}

int naive_small(const Words& words){
    std::set<q::Word> tails;
    for(const auto& w:words)
        for(size_t i=0;i<w.size();++i)tails.emplace(w.begin()+i,w.end());
    int num=0;
    for(const auto& a:tails){
        bool prefix=false;
        for(const auto& b:tails)
            if(b.size()>a.size()&&std::equal(a.begin(),a.end(),b.begin())){
                prefix=true;break;
            }
        num+=!prefix;
    }
    return std::max(1,num);
}
void replay_local(const q::Program& p,const Words& words) {
    expect(p.initial.size()==words.size(),"initial board length");
    for(size_t k=0;k<words.size();++k){
        int c=p.initial[k];
        expect(c>=0&&c<p.colour_count,"initial colour");
        for(auto d:words[k]){
            expect(c>=0&&c<int(p.rules.size()),"undefined replay");
            const auto rule=p.rules[c];
            expect(rule.direction==d,"wrong local replay letter");
            c=rule.colour_written;
            expect(c>=0&&c<p.colour_count,"written colour");
        }
    }
}
void verify_tiny(const Words& words){
    const int want=naive_small(words);
    auto got=q::exact_endpoint(words,q::Options{true});
    expect(got.exact_count&&got.minimum_colours==want&&got.program.has_value(),"count/materialization");
    replay_local(*got.program,words);
    auto silent=q::exact_endpoint(words,q::Options{false});
    expect(silent.exact_count&&silent.minimum_colours==want&&!silent.program,"count-only exactness");
    auto blocked=q::exact_endpoint(words,q::Options{true,want-1});
    expect(blocked.exact_count&&blocked.minimum_colours==want&&!blocked.program,"palette cutoff exactness");

    q::NoStop stop;
    q::Work work;
    auto flat=q::detail::flatten(words,work,stop);
    auto fast=q::detail::suffix_array(flat,work,stop);
    std::vector<int> slow(fast.size());
    std::iota(slow.begin(),slow.end(),0);
    std::sort(slow.begin(),slow.end(),[&](int i,int j){
        return std::lexicographical_compare(flat.text.begin()+i,flat.text.end(),flat.text.begin()+j,flat.text.end());
    });
    expect(slow==fast,"raw suffix array disagrees with tiny reference");
    auto lcp=q::detail::bounded_lcp(flat,fast,work,stop);
    for(size_t j=1;j<fast.size();++j){
        int u=fast[j-1],v=fast[j],h=0;
        while(h<std::min(flat.local_remaining[u],flat.local_remaining[v])&&flat.text[u+h]==flat.text[v+h])++h;
        expect(h==lcp[j],"word-bound LCP disagrees with tiny reference");
    }
    expect(work.lcp_in_word_comparisons<=2*work.text_symbols,"amortized LCP bound");
}
int main(int argc,char** argv){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    bool long_check=argc==2&&std::string_view(argv[1])=="--with-linear-work-fixture";
    expect(argc==1||long_check,"argument");
    for(const Words& w:std::vector<Words>{
            {},{{},{}},{{0}},{{0,1}},{{0,1},{0,1},{0,1,4},{}},
            {{3},{3,2,3},{3,2},{2,3},{}},{{4,3},{3},{2}},{{2,3},{3},{2}},
            {{0,0,0,0},{0,0,0},{0},{},{0,0,0,1}},
            {{0,1,0,1},{1,0},{},{0,1}},{{4,4,4,4},{},{4,4,4,4},{4,4}}})
        verify_tiny(w);
    std::vector<q::Word> pool={{}};
    for(int n=1;n<=3;++n)for(int bit=0;bit<(1<<n);++bit){
        q::Word w;
        for(int j=0;j<n;++j)w.push_back(q::Symbol((bit>>j)&1));
        pool.push_back(w);
    }
    int count=0;
    for(const auto& a:pool)for(const auto& b:pool)for(const auto& c:pool){
        verify_tiny({a,b,c});
        ++count;
    }
    std::minstd_rand rng(5644057); // synthetic words, not official seed candidates
    for(int z=0;z<1000;++z){
        Words w(rng()%12);
        for(auto& v:w){
            v.resize(rng()%10);
            for(auto& c:v)c=q::Symbol(rng()%q::direction_alphabet);
        }
        verify_tiny(w);
    }
    Words w={{0,1,1,3},{3,0},{4}};
    int checkpoints=0;
    auto full=q::exact_endpoint(w,q::Options{true},[&]{++checkpoints;return false;});
    expect(full.exact_count&&full.program&&checkpoints>1,"baseline completed");
    auto before=q::exact_endpoint(w,q::Options{true},[]{return true;});
    expect(before.interrupted&&!before.exact_count&&!before.program,"cancel before count");
    int tries=0;
    auto after=q::exact_endpoint(w,q::Options{true},[&]{return ++tries==checkpoints;});
    expect(after.interrupted&&after.exact_count&&!after.program&&after.minimum_colours==full.minimum_colours,
           "cancel after exact count but before output commit");
    bool bad_symbol_rejected=false;
    try{q::exact_endpoint(Words{{0,5}});}
    catch(const std::invalid_argument&){bad_symbol_rejected=true;}
    expect(bad_symbol_rejected,"invalid direction");
    if(long_check){
        Words rows(256);
        for(size_t i=0;i<rows.size();++i)
            for(int j=0;j<384-int(i%31);++j)rows[i].push_back(q::Symbol(j%2));
        auto linear=q::exact_endpoint(rows,q::Options{true});
        expect(linear.exact_count&&linear.minimum_colours==2&&linear.program,"alternating grammar stress");
        replay_local(*linear.program,rows);
        expect(linear.work.lcp_in_word_comparisons<=2*linear.work.text_symbols,"linear comparisons");
    }
    std::cout<<"word-triples "<<count<<" random tiny 1000; brackets and replay OK\n";
}

#pragma GCC optimize("O3")
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
#include "q1_suffix.hpp"
namespace q=ahc056_q1;
int main() {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    const std::string_view dirs="UDLRS";
    int n=0;
    if(!(std::cin>>n)||n<0||n>20000)throw std::runtime_error("synthetic batch size only");
    while(n--){
        q::Word word;std::vector<q::Word> cells;
        for(int i=0;i<4;++i){
            std::string s;if(!(std::cin>>s)||s.size()>4)throw std::runtime_error("only 2x2 short words");
            word.clear();
            if(s!="-")for(char d:s){
                const auto a=dirs.find(d);
                if(a==std::string_view::npos)throw std::runtime_error("letter");
                word.push_back(q::Symbol(a));
            }
            cells.push_back(word);
        }
        auto r=q::exact_endpoint(cells,q::Options{true});
        if(!r.exact_count||!r.program||r.program->initial.size()!=4)
            throw std::runtime_error("kernel failed");
        std::cout<<r.minimum_colours<<' '<<r.program->rules.size()<<' '
                 <<r.work.text_symbols<<' '<<r.work.lcp_in_word_comparisons;
        for(int c:r.program->initial)std::cout<<' '<<c;
        for(auto rule:r.program->rules)std::cout<<' '<<rule.colour_written<<' '<<int(rule.direction);
        std::cout<<'\n';
    }
}

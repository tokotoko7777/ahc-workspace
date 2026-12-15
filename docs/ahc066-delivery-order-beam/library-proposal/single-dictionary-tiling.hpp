#ifndef AHC_SINGLE_DICTIONARY_TILING_HPP
#define AHC_SINGLE_DICTIONARY_TILING_HPP
#include <cassert>
#include <string>
#include <string_view>

namespace ahc {
// Replace nonoverlapping exact word occurrences by one token.
// Only the previously installed fixed dictionary is used. The caller
// is responsible for whether using token has the intended contextual effects.
inline std::string single_dictionary_tiling(std::string_view raw,std::string_view word,char token){
    assert(raw.find(token)==std::string_view::npos);
    std::string out;
    for(std::size_t i=0;i<raw.size();){
        if(word.size()>=2&&raw.substr(i,word.size())==word){
            out.push_back(token);
            i+=word.size();
        }else out.push_back(raw[i++]);
    }
    return out;
}
}
#endif

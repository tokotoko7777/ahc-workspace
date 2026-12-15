#pragma GCC optimize("O3")
#include "equal-stack-gaps.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
#include <vector>

int main(){
    std::mt19937 random(590059);
    long long total=0;
    int examples=0;
    for(int test=0;test<1200;++test){
        int pairs=1+random()%32,n=pairs*2;
        std::vector<int> stack,word(n+1),first(pairs+1),match(n+1);
        int opened=0;
        for(int j=1;j<=n;++j){
            if(stack.empty()||(opened<pairs&&(random()&1))){
                stack.push_back(++opened);word[j]=opened;first[opened]=j;
            }else{
                word[j]=stack.back();stack.pop_back();
                int a=first[word[j]];
                match[a]=j;match[j]=a;
            }
        }
        // Case 0 unapplied; case r>0 deletes the full pair with label r,
        // preserving all intervening operations and the original indices.
        for(int r=0;r<=pairs;++r){
            std::vector<std::vector<int>> reference(n+1);
            std::vector<int> valid{0};
            for(int j=1;j<=n;++j)if(word[j]!=r){
                if(!stack.empty()&&stack.back()==word[j])stack.pop_back();
                else stack.push_back(word[j]);
                reference[j]=stack;valid.push_back(j);
            }
            assert(stack.empty());
            auto jump=[&](int g){
                int t=g+1;
                while(t<=n&&word[t]==r)++t;
                return t>n?0:match[t];
            };
            for(int from:valid){
                std::vector<int> visits(n+1);
                int count=ahc_proposal::for_each_equal_stack_gap(from,jump,[&](int v){
                    assert(++visits.at(v)==1);
                });
                int expected=0;
                for(int v:valid){
                    bool same=reference[v]==reference[from];
                    assert(visits[v]==int(same));
                    expected+=same;
                }
                assert(count==expected);++total;
            }
            ++examples;
        }
    }
    std::cout<<"balanced_words=1200 retained_or_deleted="<<examples<<" gap_queries="<<total<<"\n";
}

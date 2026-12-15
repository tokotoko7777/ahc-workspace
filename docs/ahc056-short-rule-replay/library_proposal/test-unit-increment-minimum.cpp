#include "unit-increment-minimum.hpp"
#include <algorithm>
#include <iostream>
#include <random>
int main(){
    std::mt19937 gen(123656047);
    int checks=0;
    for(int n=1;n<=120;++n){
        UnitIncrementMinimum fast(n);std::vector<int> slow(n,0);
        for(int i=0;i<4096;++i){
            const int arg=std::min_element(slow.begin(),slow.end())-slow.begin();
            assert(fast.minimum()==slow[arg]&&fast.argmin()==arg);
            const int next=i%4==0?arg:gen()%n;
            assert(fast.get(next)==slow[next]&&fast.increment(next)==slow[next]++);
            ++checks;
        }
    }
    std::cout<<checks<<" minimum-column checks\n";
}

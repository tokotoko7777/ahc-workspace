#pragma GCC optimize("O3")
#include "monotone_stock_scan.hpp"
#include <iostream>
int main(){
    // Four S values, but plantable slots at P=2 and P=4 only.
    const int stock[8]={0,1,1,1,1};
    const std::uint16_t slots[8]={0,0,1,0,1};
    monotone_stock::Scan<8> x;
    x.load(5,stock);
    std::cout<<x.value(5,stock,slots,2)<<"\n";
}

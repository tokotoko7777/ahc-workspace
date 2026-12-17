#include <iomanip>
#include <iostream>
#include "../library/truncated_order_exp.hpp"
int main(){
    ahc::truncated_order_exp m(40,40./8);
    // 40 independent Exp(1) variables capped by rejection at 5.
    std::cout<<std::setprecision(8)<<"top gap "<<m.mean[39]-m.mean[38]<<'\n';
    std::cout<<"top covariance "<<m.covariance[38][39]<<'\n';
}

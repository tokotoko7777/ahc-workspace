#include "../library/small_assignment.hpp"
#include <cassert>
int main(){
    int a[3][3]={{1,0,2},{2,1,0},{0,2,1}};
    auto t=ahc_small_assignment::solve(3,[&](int i,int j){return a[i][j];});
    assert(t.value==0 && t.match[0]==1 && t.match[1]==2 && t.match[2]==0);
}

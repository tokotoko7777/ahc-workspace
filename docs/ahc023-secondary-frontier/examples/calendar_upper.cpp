#include "../library/calendar_upper.hpp"
#include <cassert>
int main(){
    using namespace ahc_calendar_upper;
    const std::vector<Crop> c{{1,3},{3,6},{4,6}};
    const Upper u(6,c);
    // Pick [1,3] and [4,6] rather than letting two crops overlap at 3.
    assert(u.relaxed(1,6)==6&&u.relaxed(3,6)==4);
}

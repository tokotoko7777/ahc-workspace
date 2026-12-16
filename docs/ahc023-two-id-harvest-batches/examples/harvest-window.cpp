#include "../library/harvest_subset.hpp"
#include "../library/harvest_stagger.hpp"
#include <cassert>
int main(){
    using namespace ahc_harvest;
    // Cell 1 is behind Cell 0. They can be harvested on the same day.
    std::vector<Stage> dates(2);
    dates[0].eligible=3;dates[0].cap=2;dates[0].value[1]=7;dates[0].value[2]=12;
    dates[0].require[1]=1;
    dates[1].eligible=3;dates[1].cap=1;dates[1].value[1]=4;
    dates[1].require[1]=1;
    auto p=schedule(dates,2,3,[]{return false;});
    assert(p.value==12&&p.today[0]==3);
    // If a later planting needs Cell 0 to be already open before day 1,
    // its harvest must have been done in day 0. These scores are per mask.
    std::vector<StaggerDay> days(2);
    for(auto& d:days){d.eligible=3;d.value.fill(-1);d.value[0]=0;}
    days[0].value[1]=5;days[1].value[2]=7;days[1].value[3]=20;
    auto q=stagger(days,2,3,0,1,[]{return false;});
    assert(q.value==12&&q.today[0]==1&&q.today[1]==2);
}

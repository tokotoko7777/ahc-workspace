#define AHC023_GATE_TEST_ONLY
#include "candidate.cpp"
using namespace std;
using namespace gate_lns;

int main(){
    mt19937_64 r(830026435451);
    uint64_t hash=0,total=0;
    constexpr int m=5700,last=100;
    double elapsed=0;
    for(int group=0;group<12;++group){
        vector<Crop> crop;
        vector<int> owner;
        for(int c=0;c<m;++c){
            int len=2+r()%22,d=len+r()%(last+1-len);
            crop.push_back({d-len+1,d});owner.push_back(r()%4==0?-1:r()%400);
        }
        CalendarPicker picker(last,crop);
        vector<pair<Phases,Phases>> plans(100);
        for(auto& [up,down]:plans)for(int d=1;d<=last;++d){
            if(r()%7==0)up.plant.set(d);
            if(r()%6==0)up.harvest.set(d);
            if(r()%15==0)down.plant.set(d);
            if(r()%13==0)down.harvest.set(d);
        }
        auto start=Clock::now();
        for(int i=0;i<2000;++i){
            auto [up,down]=plans[i%plans.size()];
            auto [score,plan]=picker.solve(1,last,up,down,owner,i%400);
            total+=score;
            for(auto x:plan)hash=hash*3298534883309ULL+(x.id*257+x.p);
        }
        elapsed+=chrono::duration<double>(Clock::now()-start).count();
    }
    cout<<"queries=24000 total="<<total<<" hash="<<hash<<" seconds="<<elapsed<<'\n';
}

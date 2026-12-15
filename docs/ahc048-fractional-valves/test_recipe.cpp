#define AHC048_UNIT
#include "candidate.cpp"
#include <random>
using namespace split_reserve;
using std::vector;
int main(){
    const auto stop=Clock::now()+std::chrono::seconds(60);
    std::mt19937 rng(1593671105);
    int transcripts=0,seen=0;
    double largest=0.;
    for(int c=0;c<420;++c){
        constexpr int n=4,H=50,W=4;
        unsigned cap=2;
        vector<Color> tube(10);
        for(auto& q:tube)for(double& x:q)x=(rng()%1000)/1000.;
        vector<int> m(n*W/2);
        vector<Color> want(H);
        Plan p;p.cells=cap;
        for(int i=0;i<H;++i){
            int w=rng()%m.size(),cell=(w/(n/cap))*n+(w%(n/cap))*cap;
            if(m[w]==0||m[w]<cap&&rng()%4!=0){
                ++m[w];p.events.push_back({1,cell,-1,int(rng()%tube.size())});++p.pours;
            }
            p.events.push_back({2,cell,-1,-1});--m[w];
            for(double& x:want[i])x=(rng()%1000)/1000.;
        }
        refit48::Model a(H,p.events.size());assert(refit48::prepare(p,n,H,tube,a,stop));
        for(int try_=0;try_<6;++try_) {
            auto q=p;int i=rng()%p.events.size();
            if(p.events[i].type!=1)continue;
            int old=p.events[i].tube,next=rng()%tube.size();
            q.events[i].tube=next;
            refit48::Model b(H,p.events.size());assert(refit48::prepare(q,n,H,tube,b,stop));
            auto pred=a.made;refit48::apply(a.influence[i],pred,refit48::algebra(tube[next],tube[old]));
            for(int j=0;j<H;++j)for(int d=0;d<3;++d)largest=std::max(largest,std::abs(pred[j][d]-b.made[j][d]));
            assert(largest<5e-10);++seen;
        }
        terminal48::Layout t(n,H,cap);
        assert(terminal48::collect(p,t,tube));p.sum_error=terminal48::error(t,want);
        p.absolute=terminal48::cost(2300,p.pours,H,p.sum_error);
        refit48::Stat stat;auto q=refit48::improve(p,n,H,2300,tube,want,2,stop,stat);
        assert(q.pours==p.pours&&q.absolute<=p.absolute);
        terminal48::Layout z(n,H,cap);assert(terminal48::collect(q,z,tube));
        assert(terminal48::cost(2300,q.pours,H,terminal48::error(z,want))==q.absolute);
        remove48::Stat drop;auto r=remove48::prune(q,n,H,2300,tube,want,stop,drop);
        assert(r.pours<=q.pours&&r.absolute<=q.absolute);
        terminal48::Layout final(n,H,cap);assert(terminal48::collect(r,final,tube));
        assert(terminal48::cost(2300,r.pours,H,terminal48::error(final,want))==r.absolute);
        ++transcripts;
    }
    vector<Color> tube{{.2,0.,0.},{.7,0.,0.},{.4,0.,0.},{.6,0.,0.}};
    vector<Color> want(2,{.5,0.,0.});Plan p;p.cells=2;p.pours=2;p.absolute=1001;
    p.events={{1,0,-1,0},{1,0,-1,1},{2,0},{2,0}};
    refit48::Stat single,pair,nonphysical;
    assert(refit48::improve(p,4,2,100,tube,want,1,stop,single).absolute==1001);
    assert(refit48::improve(p,4,2,100,tube,want,2,stop,pair).absolute==1);
    remove48::Stat drop;
    Plan r=p;r.pours=2;r.absolute=101;r.events={{1,0,-1,0},{1,0,-1,0},{2,0}};
    assert(remove48::prune(r,4,1,100,tube,{{.2,0.,0.}},stop,drop).absolute==1);
    std::cout<<"Random transcript checks "<<transcripts<<" and "<<seen
             <<" pigment replacements, max residual mismatch "<<largest
             <<"; coordinated pair substitution and material omission fixtures passed\n";
}

#define AHC038_RESCHEDULE_TEST
#include "event_reschedule.cpp"
using namespace reschedule;

Group example(mt19937& rng,int n,const vector<int>& length){
    Group g;
    for(;;){
        const int x=rng()%n,y=rng()%n;
        int q=1+rng()%3;
        while(q--){
            const int f=rng()%length.size(),d=rng()%4;
            const int a=x+DR[d]*length[f],b=y+DC[d]*length[f];
            if(0<=a&&a<n&&0<=b&&b<n)g.where[f]=a*n+b;
        }
        assert(configure(g,n,length));
        if(g.mask)return g;
    }
}
int naive(const vector<Group>& q){
    const Group* prev=nullptr;
    array<int,4> v{0,0,0,0};
    for(const auto& g:q)if(g.mask) {
        array<int,4> next;next.fill(BIG);
        for(int j=0;j<g.npose;++j)for(int f=0;f<(prev?prev->npose:1);++f)
            next[j]=min(next[j],v[f]+gap(prev,prev?&prev->pose[f]:nullptr,g,g.pose[j]));
        v=next;prev=&g;
    }
    return *min_element(v.begin(),v.end());
}
int main(){
    mt19937 rng(380116);
    const int N=18,K=10,count=320,edits=2100,samples=8;
    vector<int> lengths(K);iota(lengths.begin(),lengths.end(),1);
    struct Edit {int a,b;Group x,y;};
    long long rerun=0,incremental=0;
    for(int lap=0;lap<samples;++lap){
        vector<Group> start;
        for(int i=0;i<count;++i)start.push_back(example(rng,N,lengths));
        vector<Edit> patches;
        for(int i=0;i<edits;++i){
            const int a=rng()%count;
            const int b=(a+1+(rng()%(count-1)))%count;
            auto x=rng()%4?example(rng,N,lengths):Group{};
            auto y=rng()%4?example(rng,N,lengths):Group{};
            patches.push_back({a,b,x,y});
        }
        vector<int> a,b;
        auto full=[&]{
            auto state=start;
            const auto t=Clock::now();
            for(const auto& p:patches){
                state[p.a]=p.x;state[p.b]=p.y;a.push_back(naive(state));
            }
            rerun+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-t).count();
        };
        auto update=[&]{
            Schedule state(N,lengths,start);
            const auto t=Clock::now();
            for(const auto& p:patches){
                state.install(p.a,p.x,p.b,p.y);b.push_back(state.value());
            }
            incremental+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-t).count();
        };
        if(lap&1){update();full();}else{full();update();}
        assert(a==b);
    }
    cout<<samples*edits<<" identical timings, whole DP "<<rerun*1e-9<<" s, incremental "
        <<incremental*1e-9<<" s\n";
}

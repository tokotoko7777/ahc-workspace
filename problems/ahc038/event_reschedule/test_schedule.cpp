#define AHC038_RESCHEDULE_TEST
#include "event_reschedule.cpp"
#include <deque>

using reschedule::Group;
using reschedule::Schedule;

int exhaustive(int n,const vector<int>& l,const vector<Group>& patterns){
    // Explicit time-expanded BFS over root, all orientations and progress.
    assert(l.size()==2);
    const int K=patterns.size(),S=n*n*16;
    vector<int> dist((K+1)*S,-1),todo;
    auto id=[&](int k,int x,int y,int a,int b){return k*S+(x*n+y)*16+4*a+b;};
    for(int x=0;x<n;++x)for(int y=0;y<n;++y){
        const int z=id(0,x,y,0,0);
        dist[z]=0;todo.push_back(z);
    }
    for(int head=0;head<int(todo.size());++head){
        const int at=todo[head],k=at/S,ori=at%16,p=at%S/16;
        if(k==K)return dist[at];
        for(int mov=-1;mov<4;++mov){
            const int x=p/n+(mov<0?0:DR[mov]),y=p%n+(mov<0?0:DC[mov]);
            if(x<0||x>=n||y<0||y>=n)continue;
            for(int d0=-1;d0<=1;++d0)for(int d1=-1;d1<=1;++d1){
                const int a=(ori/4+d0+4)%4,b=(ori%4+d1+4)%4;
                auto offer=[&](int t){
                    int z=id(t,x,y,a,b);
                    if(dist[z]>=0)return;
                    dist[z]=dist[at]+1;todo.push_back(z);
                };
                offer(k);
                const auto& g=patterns[k];
                bool complete=true;
                for(int f=0;f<2;++f)if(g.where[f]>=0){
                    const int dir=f?b:a,r=x+DR[dir]*l[f],c=y+DC[dir]*l[f];
                    complete &= 0<=r&&r<n&&0<=c&&c<n&&r*n+c==g.where[f];
                }
                if(complete)offer(k+1);
            }
        }
    }
    return reschedule::BIG;
}
Group draw_group(int n,const vector<int>& l,mt19937& rng){
    Group g;
    do {
        const int x=rng()%n,y=rng()%n;
        for(int f=0;f<int(l.size());++f)if(rng()%3){
            const int i=rng()%4,r=x+DR[i]*l[f],c=y+DC[i]*l[f];
            if(0<=r&&r<n&&0<=c&&c<n)g.where[f]=r*n+c;
        }
    }while(all_of(g.where.begin(),g.where.end(),[](int x){return x<0;}));
    return g;
}
int main(){
    mt19937 rng(382233);
    for(int q=0;q<220;++q){
        vector<int> length{1,2};
        vector<Group> groups;
        for(int k=1+rng()%7;k>0;--k)groups.push_back(draw_group(5,length,rng));
        const Schedule route(5,length,groups);
        assert(route.value()==exhaustive(5,length,groups));
        assert(route.value()==route.traceback().first);
    }
    int edits=0;
    for(int q=0;q<120;++q){
        vector<int> length{1,2,3,4,5,6};
        vector<Group> groups;
        for(int k=8+rng()%52;k>0;--k)groups.push_back(draw_group(15,length,rng));
        Schedule route(15,length,groups);
        for(int j=0;j<320;++j){
            auto a=rng()%groups.size(),b=rng()%groups.size();
            if(a==b)continue;
            const auto before_a=route.groups[a],before_b=route.groups[b];
            const int old=route.value();
            auto x=rng()%3?draw_group(15,length,rng):Group{};
            auto y=rng()%3?draw_group(15,length,rng):Group{};
            assert(route.patch(a,x,b,y));
            assert(route.value()==route.traceback().first);
            if(rng()%2){
                route.install(a,before_a,b,before_b);
                assert(route.value()==old&&route.value()==route.traceback().first);
            }
            ++edits;
        }
    }
    station::Board b;
    b.n=7;b.items=2;b.limit=3;b.a.assign(7,string(7,'0'));b.b=b.a;
    b.a[3][4]=b.a[3][5]='1';b.b[4][4]=b.b[3][6]='1';
    stringstream input;
    input<<"7 2 3\n";for(const auto& a:b.a)input<<a<<'\n';for(const auto& a:b.b)input<<a<<'\n';
    Ahc038BeamProblem problem;problem.read(input);
    Answer original;
    original.lengths={1,2};original.initial_root_row=3;original.initial_root_column=3;
    auto& op=original.moves.emplace_back();
    op.advance=3;op.commands={"....P.",".....P","RR..PP"};
    problem.validate_or_throw(original);
    reschedule::Metrics m;
    const auto a=reschedule::retime(b,original,chrono::steady_clock::now()+chrono::milliseconds(15),m,true);
    problem.validate_or_throw(a);
    assert(m.original==3&&m.anchors==3&&a.turns()==2&&m.strict>0);
    cout<<"Explicit BFS agrees with all 220 fixed event sequences.\n";
    cout<<"Incremental min-plus matches linear DP for "<<edits<<" updates (and rollbacks).\n";
    cout<<"Two fingers: fixed groups 3 turns; legal cross-finger regrouping 2 turns.\n";
}

#define PROBE_FAN 64
#define main route_main056
#include "speed.cpp"
#undef main
int main(){
    mt19937 r(5690312);
    int checks=0;long long examined=0,binds=0;
    for(int iter=0;iter<4800;++iter){
        Problem p;p.n=2;int len=6+r()%4;
        for(int i=0;i<len;++i)p.positions.push_back(r()%4),p.dirs.push_back(r()%4);
        int Q=2+r()%4,C=3+r()%3;
        Program a{C,Q,vector<int>(4),{}};
        for(int& c:a.initial)c=int(r()%(C+1))-1;
        vector<int> head(4*Q,-1),open(4*Q,-1),link;
        WildIndex056 m(len+Q*C);++m.epoch;
        for(int c=0;c<C;++c)for(int q=0;q<Q;++q){
            if(r()%5<1)continue;
            int s=r()%Q,dir=r()%4,to=int(r()%(C+1))-1,f=s*4+dir,id=a.rules.size();
            if(to<0){
                if(open[f]>=0)continue;
                open[f]=id;
            }else{
                uint64_t key=(uint64_t(to)*Q+s)*4+dir;
                int j=m.find(key);if(m.stamp[j]==m.epoch)continue;
                m.record(j,key,id);
            }
            link.push_back(head[f]);head[f]=id;a.rules.push_back({c,q,to,s,dir});
        }
        auto brute=[&](auto&& self,int i,int q,int rem,vector<int> board,vector<Rule> rules)->int{
            if(i<0||rem==0)return 0;
            const int v=p.positions[i],d=p.dirs[i],need=board[v];
            int best=0;
            for(int id=0;id<(int)rules.size();++id){
                const auto& x=rules[id];
                if(x.s!=q||x.d!=d||(need>=0&&x.a>=0&&x.a!=need))continue;
                auto b=board;auto copy=rules;
                if(need>=0&&x.a<0){
                    // In this abstraction concrete signatures have priority
                    // over a new binding of a wholly unobserved signature.
                    if(any_of(rules.begin(),rules.end(),[&](auto& a){return a.s==q&&a.d==d&&a.a==need;}))continue;
                    copy[id].a=need;++binds;
                }
                b[v]=x.c;
                best=max(best,1+self(self,i-1,x.q,rem-1,move(b),move(copy)));
            }
            return best;
        };
        ReuseProbe056 test{p,a,m,head,open,link,Q};
        for(int rep=0;rep<4;++rep){
            int i=r()%len,d=1+r()%6,q=r()%Q;
            auto orig=a.initial;
            test.left=100000;
            const auto start=test.nodes;
            int actual=test.advance(i,q,d);assert(a.initial==orig&&test.n_taken==0);
            const auto used=test.nodes-start;
            test.left=100000;
            const auto before=test.nodes;
            assert(test.advanceFast(i,q,d)==actual&&test.nodes-before==used);
            assert(a.initial==orig&&test.n_taken==0);
            assert(actual==brute(brute,i,q,d,orig,a.rules));
            ++checks;
        }
        examined+=test.nodes;
    }
    cout<<checks<<" exact look-behind comparisons; "<<examined<<" recursive states; "<<binds<<" simulated provisional binds\n";
}

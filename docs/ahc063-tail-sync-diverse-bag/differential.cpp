#define AHC063_TEST
#include "candidate.cpp"
#include <random>

int main(){
    std::mt19937 rng(6381413);
    long long states=0,bites=0,food=0,tail=0,paths=0,wrap=0,invalid=0;
    for(int game=0;game<720;++game){
        Problem p;
        p.n=8+rng()%9;p.c=3+rng()%5;p.m=5+(rng()%(p.n*p.n*3/4-4));
        p.goal.assign(5,1);
        for(int i=5;i<p.m;++i)p.goal.push_back(1+rng()%p.c);
        std::vector<int> v;
        for(int i=0;i<p.n*p.n;++i){
            int a=i/p.n,b=i%p.n;
            p.adj[i]={a>0?i-p.n:-1,a+1<p.n?i+p.n:-1,b>0?i-1:-1,b+1<p.n?i+1:-1};
            if(b||a>4)v.push_back(i);
        }
        std::shuffle(v.begin(),v.end(),rng);
        for(int i=5;i<p.m;++i)p.initial.food[v[i-5]]=p.goal[i];
        p.initial.body={p.n*4,p.n*3,p.n*2,p.n,0};p.initial.colors.assign(5,1);
        Problem::CompactSearch run(p,p.score(p.initial,0),"");
        auto expected=p.initial;
        auto state=run.root();
        const auto eq=[&](const auto& s,const State& a){
            assert(s.k==a.body.size()&&s.k==a.colors.size());
            std::uint64_t bh=0,fh=0;int e=0,f=0;
            int pr=0;
            for(int j=0;j<s.k;++j){
                assert(s.col[j]==a.colors[j]&&s.at(j)==a.body[j]);
                bh+=uint64_t(s.at(j)+1)*run.pow[j];
                e+=s.col[j]!=p.goal[j];
                if(pr==j&&s.col[j]==p.goal[j])++pr;
            }
            for(int j=0;j<p.n*p.n;++j){
                assert(s.food[j]==a.food[j]);
                fh^=run.zz[j][s.food[j]];f+=s.food[j]!=0;
            }
            assert(s.bh==bh&&s.fh==fh&&int(s.p)==pr&&int(s.e)==e&&f+s.k==p.m);
            assert(run.cost(s)==p.score(a,s.time));
        };
        eq(state,expected);
        for(int t=0;t<1000;++t){
            int d=rng()%4;
            int len=state.k,old=state.h;
            bool a=p.apply(expected,d),b=run.apply(state,d);
            assert(a==b);
            if(!a)++invalid;
            if(b&&state.k<len)++bites;
            if(b&&state.k>len)++food;
            if(b&&state.at(state.k-1)==state.head())++tail;
            if(b&&old==0)++wrap;
            eq(state,expected);++states;
            if(t%73==0&&state.k<p.m){
                std::vector<Problem::CompactSearch::Route> r;
                run.target(state,t&3,13,7,r,(t/73)%2,true,true);
                for(auto& e:r){
                    auto copy=expected;
                    for(int x:e.op)assert(p.apply(copy,x));
                    eq(e.s,copy);++paths;
                }
            }
        }
    }
    std::cout<<"moves_attempted="<<states<<" illegal_rejections="<<invalid<<" eats="<<food
             <<" bites="<<bites<<" overlapping_tail="<<tail<<" ring_wraps="<<wrap
             <<" exact_macro_replays="<<paths<<'\n';
}

#define AHC061_DIFFERENTIAL
#include "portfolio-solver.cpp"
#include <random>

void initialize(Problem& p,std::mt19937& rng,int m,int U){
    p.N=10;p.M=m;p.T=100;p.U=U;
    p.V.fill(0);p.value_groups.fill(0);
    p.s.owner.fill(-1);p.s.level.fill(0);
    for(int i=0;i<100;++i){
        p.V[i]=10+rng()%10000;
        p.adjacent[i].clear();
        for(auto [dx,dy]:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}}){
            const int x=i/10+dx,y=i%10+dy;
            if(x>=0&&x<10&&y>=0&&y<10)p.adjacent[i].push_back(x*10+y);
        }
    }
    const int scale=std::accumulate(p.V.begin(),p.V.end(),0);
    int count=0;
    for(int a=0;a<100;++a){p.V[a]=std::max(1,int(int64_t(p.V[a])*99900/scale));count+=p.V[a];}
    for(int a=0,missing=100000-count;a<missing;++a)++p.V[a%100];
    assert(std::accumulate(p.V.begin(),p.V.end(),0)==100000);
    for(int j=0;j<m;++j){
        int a;do {a=rng()%100;} while(p.s.owner[a]>=0);
        p.s.piece[j]=a;p.s.owner[a]=j;p.s.level[a]=1;
        for(auto& f:p.mutable_param[j])f={.8,.4,.9,.3,.27};
    }
    p.prepare_groups();
}
int independent_replay(const Problem& p,const Problem::GroundPlan& plan,bool first){
    auto b=p.s;
    auto before=p.land(b);
    int cost=0;
    decltype(b.level) list{};
    const auto play=[&](int a){
        const auto old=b;
        const auto q=p.allowed(b,0);
        assert(std::binary_search(q.begin(),q.end(),a));
        auto req=b.piece;req[0]=a;
        b=p.simulate(b,req);
        if(old.owner[a]!=0){++list[a];}
        ++cost;
    };
    if(first)play(plan.move);
    auto required_owned=plan.planned;
    while(required_owned){
        auto rebuild=required_owned;
        bool work=false;
        for(;rebuild;){
            const int a=p.pull(rebuild);
            if(b.owner[a]==0){
                required_owned^=p.bit(a);work=true;continue;
            }
            const int parent=plan.parent[a];
            if(parent<100&&b.owner[parent]!=0)continue;
            const auto range=p.allowed(b,0);
            if(!std::binary_search(range.begin(),range.end(),a))continue;
            do {play(a);}while(b.owner[a]!=0);
            assert(list[a]==plan.cost[a]);
            required_owned^=p.bit(a);work=true;
        }
        if(!work)std::abort();
    }
    int raw_delta=0;
    for(auto need=plan.planned;need;){
        const auto a=p.pull(need);
        assert(b.owner[a]==0);
        while(b.level[a]<plan.goal[a])play(a);
        assert(b.level[a]==plan.goal[a]);
        raw_delta+=(plan.goal[a]-(p.s.owner[a]==0?p.s.level[a]:0))*p.V[a];
    }
    assert(cost==plan.spent&&cost<=Problem::PORT_BUDGET);
    assert(p.land(b)[0]-before[0]==raw_delta);
    return raw_delta;
}
int main(){
    std::mt19937 rng(88765183);
    Problem p;
    int checked=0,bank=0,chip=0,share=0;
    for(int s=0;s<3600;++s){
        initialize(p,rng,3+s%6,1+(s/6)%5);
        for(int k=0;k<s%70;++k){
            std::array<int,8> a{};
            for(int j=0;j<p.M;++j){
                auto q=p.allowed(p.s,j);a[j]=q[rng()%q.size()];
            }
            p.s=p.simulate(p.s,a);
        }
        std::array<Problem::Prob,8> pr{};
        for(int j=1;j<p.M;++j){
            auto z=p.allowed(p.s,j);
            for(auto a:z)pr[j][a]=1./z.size();
        }
        auto b=p.compact(p.s);
        std::vector<std::pair<double,int>> axes;
        for(int a:p.allowed(p.s,0))axes.push_back({double(p.V[a]),a});
        std::sort(axes.begin(),axes.end(),[](auto a,auto b){return a.first>b.first||(a.first==b.first&&a.second<b.second);});
        for(int type=0;type<2;++type){
            auto ans=p.plan_ground(b,axes,pr,type);
            if(ans.move<0)continue;
            assert(ans.planned&p.bit(ans.move));
            assert(independent_replay(p,ans,true)==independent_replay(p,ans,false));
            std::array<Problem::Greedy,8> none{},simple{};
            for(int j=1;j<p.M;++j)none[j].legal_mask=Problem::all;
            assert(p.follow_ground(b,ans,none)==-1);
            auto mut=simple;
            for(int j=1;j<p.M;++j)mut[j].move=int(rng()%100);
            assert(p.follow_ground(b,ans,mut)==p.follow_ground(b,ans,simple));
            ++checked;
            bank+=b.owner[ans.move]==0;
            chip+=b.owner[ans.move]>0&&b.owner[ans.move]<p.M&&b.level[ans.move]>=2;
            share+=ans.shared_gates>0;
        }
    }
    assert(checked>1500&&bank>50&&chip>5&&share>500);
    std::cout<<"verified chosen first/whole static plan "<<checked<<"; bank "<<bank<<"; level2+ "<<chip<<"; shared connector "<<share<<"\n";
}

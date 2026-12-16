#define AHC023_GATE_TEST_ONLY
#include "engine-quotient.cpp"
bool brute(const std::vector<Crop>& c,const std::vector<Task>& z,const std::vector<std::vector<int>>& g,int t){
    const int n=g.size();std::vector<int> live(n,-1);
    auto reaches=[&](int goal){
        if(live[0]>=0&&goal!=0)return false;
        std::vector<int> q{0};std::vector<char> seen(n);seen[0]=1;
        for(size_t i=0;i<q.size();++i)for(int v:g[q[i]])if(!seen[v]&&(v==goal||live[v]<0)){seen[v]=1;q.push_back(v);}
        return seen[goal]!=0;
    };
    std::vector<int> count(c.size());
    for(auto x:z)if(!x.start||x.start>c[x.crop].start||++count[x.crop]!=1)return false;
    for(int day=1;day<=t;++day)for(bool harvest:{false,true}){
        std::vector<Task> v;
        for(auto x:z)if((harvest?c[x.crop].end:x.start)==day)v.push_back(x);
        auto dfs=[&](auto&& self,unsigned done)->bool{
            if(done==(1u<<v.size())-1)return true;
            for(int j=0;j<int(v.size());++j)if(!(done>>j&1)){
                auto a=v[j];if(live[a.cell]!=(harvest?a.crop:-1)||!reaches(a.cell))continue;
                live[a.cell]=harvest?-1:a.crop;
                if(self(self,done|(1u<<j)))return true;
                live[a.cell]=harvest?a.crop:-1;
            }
            return false;
        };
        if(!dfs(dfs,0))return false;
    }
    return true;
}
bool cert(const std::vector<Crop>& c,const std::vector<Task>& fixed,const std::vector<Task>& jobs,
          const std::vector<std::vector<int>>& g,int t,int allow){
    turn23::Board b(0,t,c,g);b.load(fixed);
    turn23::Ring r{{1,2},{1,2},0,3};
    turn23::State o;turn23::Patch p;turn23::Stats h;
    if(!turn23::atlas(b,r,1,t,fixed,o,p,h,turn23::Clock::now()+std::chrono::seconds(1)))return false;
    auto masks=o.masks;
    for(int i=0;i<2*t;++i)masks[i]&=allow;
    for(auto x:jobs){
        int v=x.cell-1;
        int a=2*(x.start-1),d=2*(c[x.crop].end-1)+1;
        for(int j=x.start;j<=c[x.crop].end;++j)if(o.occupied[v][j]++)return false;
        masks[a]&=o.reach[a][v];masks[d]&=o.reach[d][v];
        int can=0;for(int m=0;m<4;++m)if(!(m&r.side[v]))can|=1<<m;
        for(int q=a+1;q<d;++q)masks[q]&=can;
    }
    return std::none_of(masks.begin(),masks.begin()+2*t,[](int m){return m==0;});
}
int main(){
    const std::vector<std::vector<int>> g={{1,2},{0,3},{0,3},{1,2,4},{3}};
    {
        std::vector<Crop> c{{3,8},{1,5},{4,9},{5,8}};
        std::vector<Task> old{{0,3,3}},a{{1,1,1},{2,2,4}},z=old;
        z.insert(z.end(),a.begin(),a.end());
        assert(brute(c,z,g,9));
        assert(cert(c,old,a,g,9,turn23::ALL));
        assert(!cert(c,old,a,g,9,turn23::ONE_A));assert(!cert(c,old,a,g,9,turn23::ONE_B));
        assert(!cert(c,old,a,g,9,turn23::TWO));
        // The path exists for the first planting and last harvest of the
        // hub job, but is closed when the added leaf job needs to plant.
        old.push_back({3,4,5});z.push_back({3,4,5});
        assert(!brute(c,z,g,9));assert(!cert(c,old,a,g,9,turn23::ALL));
    }
    // Exact for this ring geometry with no other interior edges, not claimed
    // necessary for all larger rings with shortcuts.
    std::mt19937 gen(230217);int valid=0;
    for(int i=0;i<7000;++i){
        std::vector<Crop> c;std::vector<Task> old,a,z;
        for(int v=1;v<5;++v)if(gen()%4){
            int s=1+gen()%4,d=s+gen()%(6-s);
            int k=c.size();c.push_back({s,d});Task q{k,v,s-(int(gen()%s))};
            (v<3?a:old).push_back(q);z.push_back(q);
        }
        bool b=brute(c,z,g,5);
        assert(b==gate_lns::exact_valid(0,5,c,g,z));
        assert(b==cert(c,old,a,g,5,turn23::ALL));valid+=b;
    }
    int handled=0,improving=0;
    for(int n=0;n<3200;++n){
        const int t=8;
        std::vector<Crop> c;std::vector<Task> plan;
        for(int j=0;j<32;++j){
            int p=1+gen()%7,d=p+gen()%(9-p);
            c.push_back({p,d});
            if(gen()%2==0)continue;
            Task x{j,1+int(gen()%4),p-int(gen()%p)};
            plan.push_back(x);
            if(!brute(c,plan,g,t))plan.pop_back();
        }
        assert(brute(c,plan,g,t));
        turn23::Board b(0,t,c,g);b.load(plan);
        turn23::State st;turn23::Patch p;turn23::Ring r{{1,2},{1,2},0,3};turn23::Stats stats;
        int begin=1+gen()%3,end=6+gen()%3;
        assert(turn23::atlas(b,r,begin,end,plan,st,p,stats,turn23::Clock::now()+std::chrono::seconds(2)));
        turn23::preserve(b,r,st,p,plan,stats,turn23::ALL|turn23::OLD,false);
        assert(p.gain()>=0);
        auto next=turn23::apply(plan,p);
        assert(brute(c,next,g,t));
        assert(gate_lns::exact_valid(0,t,c,g,next));
        ++handled;improving+=p.gain()>0;
    }
    std::cout<<"synthetic_examples=7000 legal="<<valid<<" counterexamples=2 stable="<<handled<<" improving="<<improving<<'\n';
}

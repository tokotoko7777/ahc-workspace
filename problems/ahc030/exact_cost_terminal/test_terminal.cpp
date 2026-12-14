#define AHC030_TEST
#include "cost_terminal.cpp"
using namespace terminal;

using Board=array<uint8_t,Limit>;
struct Ref{
    vector<Board> boards;
    vector<vector<uint8_t>> allowed;
    Mask possible,certain;
};
Ref exhaustive(const Solver& s){
    Ref r;
    r.allowed.resize(s.m);
    for(int i=0;i<s.m;++i)r.allowed[i].assign(s.shapes[i].pos.size(),0);
    r.certain.set();
    Board data{};
    vector<int> selected(s.m);
    auto visit=[&](auto& f,int k)->void{
        if(k==s.m){
            for(int i=0;i<s.L;++i)if(s.observed[i]>=0&&s.observed[i]!=data[i])return;
            r.boards.push_back(data);
            Mask m;
            for(int i=0;i<s.L;++i)m[i]=data[i]>0;
            r.possible|=m;r.certain&=m;
            for(int i=0;i<s.m;++i)r.allowed[i][selected[i]]=1;
            return;
        }
        for(int j=0;j<int(s.shapes[k].pos.size());++j)if(s.shapes[k].pos[j].active){
            const auto& p=s.shapes[k].pos[j];
            for(int c:p.cells)++data[c];
            selected[k]=j;
            f(f,k+1);
            for(int c:p.cells)--data[c];
        }
    };
    visit(visit,0);
    assert(!r.boards.empty());
    return r;
}

int ref_plan(const vector<World>& w,unsigned mask,int L,bool guess,array<int,1<<K>& known){
    if(known[mask]>=0)return known[mask];
    const int one=countr_zero(mask);
    bool identical=true;
    for(unsigned a=mask;a;a&=a-1)if(w[countr_zero(a)].support!=w[one].support)identical=false;
    if(identical)return known[mask]=0;
    const int n=popcount(mask);
    int answer=INF;
    if(guess){
        for(unsigned m=mask;m;m&=m-1){
            const auto& z=w[countr_zero(m)].support;
            auto rem=mask;
            for(unsigned a=mask;a;a&=a-1)if(w[countr_zero(a)].support==z)rem&=~(a&(-a));
            answer=min(answer,popcount(rem)+ref_plan(w,rem,L,guess,known));
        }
    }
    for(int c=0;c<L;++c){
        map<int,unsigned> v;
        for(unsigned a=mask;a;a&=a-1)v[w[countr_zero(a)].counts[c]]|=a&(-a);
        if(v.size()==1)continue;
        int cost=n;
        for(auto [resp,m]:v)cost+=ref_plan(w,m,L,guess,known);
        answer=min(answer,cost);
    }
    return known[mask]=answer;
}

int main(){
    mt19937 rng(3100330);
    int boards=0,removed=0,plans=0,partial=0,surveys=0,states=0,query_equal=0;
    for(int test=0;test<1800;++test){
        Solver s;
        s.n=4;s.L=s.n*s.n;s.m=2+rng()%4;
        s.observed.fill(-1);s.shapes.resize(s.m);
        array<int,Limit> actual{};
        for(auto& q:s.shapes){
            const int k=1+rng()%4;
            q.pos.resize(k);q.active_count=k;
            int ans=rng()%k;
            const int area=1+rng()%6;
            for(int j=0;j<k;++j){
                auto& p=q.pos[j];
                while(int(p.cells.size())<area){
                    const int c=rng()%s.L;
                    if(p.mask[c])continue;
                    p.mask[c]=1;p.cells.push_back(c);
                    ++q.cover[c];if(j==ans)++actual[c];
                }
            }
        }
        for(int c=0;c<s.L;++c)if(rng()%3==0)s.observed[c]=actual[c];
        auto z=exhaustive(s);
        boards+=z.boards.size();
        auto comp=separate(s);
        Work w;
        Mask a,b;
        for(auto& c:comp){
            process(s,c,w,Clock::time_point::max(),true);
            assert(c.complete);
            a|=c.certain;b|=c.possible;
        }
        assert(a==z.certain && b==z.possible);
        for(int i=0;i<s.m;++i)for(int j=0;j<int(s.shapes[i].pos.size());++j)
            assert(s.shapes[i].pos[j].active==bool(z.allowed[i][j]));
        removed+=w.eliminated;
        auto pool=assemble(s,comp);
        if(z.boards.size()>K){assert(pool.empty());++partial;continue;}
        vector<Board> y;
        for(auto& p:pool)y.push_back(p.counts);
        sort(y.begin(),y.end());sort(z.boards.begin(),z.boards.end());
        assert(y==z.boards);
        for(int mode=0;mode<2;++mode){
            Planner q(pool,s.L,mode);
            array<int,1<<K> memo;memo.fill(-1);
            const unsigned all=(1u<<pool.size())-1;
            assert(q.solve(all)==ref_plan(pool,all,s.L,mode,memo));
            ++plans;
            for(int sub=1;sub<=int(all);++sub)if((rng()&15)==0){
                assert(q.solve(sub)==ref_plan(pool,sub,s.L,mode,memo));
                ++states;
            }
            if(q.const_sets.size()==1&&pool.size()>1)++query_equal;
            if(mode&&q.const_sets.size()==2){
                auto s0=design(q,all,0,1,s.L,.08,2,Clock::time_point::max());
                if(!s0.cells.empty()){
                    const int k=s0.cells.size();
                    assert(k>=2&&set<int>(s0.cells.begin(),s0.cells.end()).size()==size_t(k));
                    assert(s0.gain>0);++surveys;
                }
            }
        }
    }
    {
        vector<World> w(2);
        for(int c=0;c<16;++c){w[c/8].counts[c]=1;w[c/8].support.set(c);}
        Planner p(w,100,true);
        assert(p.solve(3)==1); // mass 2 * expected cost .5
        const auto q=design(p,3,0,1,100,.03,0,Clock::time_point::max());
        assert(!q.cells.empty()&&q.gain>0);
        for(int i=0;i<2;++i){
            const int k=q.cells.size(),v=q.sums[i];
            const int mu=lround(k*.03+.94*v);
            assert(choose_binary(p,3,0,1,q,mu,.03)==i);
        }
        ++surveys;
    }
    {
        vector<World> w(2);
        for(int i=0;i<2;++i){w[i].counts[i]=1;w[i].support.set(i);}
        Planner p(w,100,true);
        assert(design(p,3,0,1,100,.2,2,Clock::time_point::max()).cells.empty());
    }
    int bin_totals=0;
    for(double mean:{.05,.3,4.,23.,101.})for(double sigma:{.1,.47,3.,5.}){
        double s=0;
        for(int r=0;r<=int(ceil(mean+12*sigma));++r){
            const double v=response(r,mean,sigma);
            assert(v>=0&&v<=1);s+=v;
        }
        assert(abs(s-1.)<1e-11);++bin_totals;
    }
    cout<<"JOINT "<<boards<<" exhaustive_boards "<<removed<<" impossible_placements "<<partial<<" large_pools\n";
    cout<<"PLAN "<<plans<<" generated "<<states<<" extra_states "<<query_equal<<" repeated_support "<<surveys
        <<" profitable_sampled_surveys "<<bin_totals<<" bin_normalizations\n";
}

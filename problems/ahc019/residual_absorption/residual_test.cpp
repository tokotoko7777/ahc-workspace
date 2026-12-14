#define AHC019_NO_MAIN
#include "absorb.cpp"
#include <sstream>
#include <set>

using Views=std::array<std::array<std::array<unsigned,max_d>,2>,2>;

Puzzle make(int d,const Views& v) {
    std::ostringstream data;
    data<<d<<'\n';
    for(int s=0;s<2;++s) for(int dir=0;dir<2;++dir) for(int z=0;z<d;++z) {
        for(int i=0;i<d;++i)data<<(v[s][dir][z]>>i&1);
        data<<'\n';
    }
    std::istringstream input(data.str());
    auto* prev=std::cin.rdbuf(input.rdbuf());
    Puzzle p;
    assert(p.read());std::cin.rdbuf(prev);std::cin.clear();
    return p;
}

Views bits(int d,std::mt19937& rng) {
    Views v{};
    for(int s=0;s<2;++s) for(int dir=0;dir<2;++dir) for(int z=0;z<d;++z)
        v[s][dir][z]=1+rng()%((1<<d)-1);
    return v;
}

// Enumerate every subset of unoccupied allowed edges in this one bipartite slice.
std::set<int> oracle(const Puzzle& p,const Answer& A,int s,int z) {
    std::vector<Point> free;
    unsigned have_x=0,have_y=0;
    for(int x=0;x<p.d;++x) for(int y=0;y<p.d;++y) {
        int i=p.id(x,y,z);
        if(!p.allowed[s][i])continue;
        if(A.b[s][i]) {have_x|=1<<x;have_y|=1<<y;}
        else free.push_back({x,y,z});
    }
    std::set<int> n;
    for(unsigned mask=0;mask<(1u<<free.size());++mask) {
        unsigned fx=have_x,fy=have_y;
        for(unsigned m=mask;m;m&=m-1) {
            auto [x,y,z]=free[std::countr_zero(m)];
            fx|=1<<x;fy|=1<<y;
        }
        if(fx==p.front[s][z]&&fy==p.right[s][z])n.insert(std::popcount(mask));
    }
    return n;
}

int check_volume(Puzzle& p,const Answer& A,const Fill& F) {
    const auto r=interval(p,F,A);
    std::array<std::set<int>,2> whole{{{0},{0}}};
    int slices=0;
    for(int s=0;s<2;++s)for(int z=0;z<p.d;++z) {
        auto counts=oracle(p,A,s,z);
        unsigned free=0;
        for(auto i:p.voxels[s]) free+=p.coord[i][2]==z&&A.b[s][i]==0;
        const unsigned lo=ray_bound(F,s,z);
        assert(counts.size()==free-lo+1 && *counts.begin()==int(lo) && *counts.rbegin()==int(free));
        std::set<int> next;
        for(int a:whole[s])for(int b:counts)next.insert(a+b);
        whole[s]=std::move(next);
        ++slices;
    }
    int best_gap=999, best_cost=999, best_gap_at_cost=999;
    for(int a:whole[0])for(int b:whole[1]) {
        const int cost=std::max(a,b),gap=std::abs(a-b);
        best_gap=std::min(best_gap,gap);
        if(cost<best_cost)best_cost=cost,best_gap_at_cost=gap;
        else if(cost==best_cost)best_gap_at_cost=std::min(best_gap_at_cost,gap);
    }
    assert(best_cost==r.score() && best_gap==r.min_unmatched() && best_gap_at_cost==best_gap);
    auto Z=A;
    const int previous=Z.used;
    auto chosen=finish_balanced(p,F,Z);
    assert(chosen.min_unmatched()==best_gap && Z.used-previous==best_cost);
    Fill after(p);
    for(int s=0;s<2;++s)for(int i:p.voxels[s])if(Z.b[s][i])after.add(s,p.coord[i]);
    assert(after.complete(p.d));
    return slices;
}

int flood_count(const Puzzle& p,const Answer& a,int s,int label) {
    int start=-1,total=0;
    for(int i:p.voxels[s]) if(a.b[s][i]==label) {start=i;++total;}
    assert(start>=0);
    std::vector<bool> seen(p.n);
    std::vector<int> q{start};
    seen[start]=1;
    for(std::size_t j=0;j<q.size();++j)for(int u:p.nei[q[j]])if(u>=0&&!seen[u]&&a.b[s][u]==label){
        seen[u]=1;q.push_back(u);
    }
    assert(int(q.size())==total);
    return total;
}

bool equivalent(const Puzzle& p,const Answer& a,int label) {
    std::array<std::vector<Point>,2> vox;
    for(int s=0;s<2;++s)for(int i:p.voxels[s])if(a.b[s][i]==label)vox[s].push_back(p.coord[i]);
    const auto align=[](std::vector<Point> v){
        Point min=v.front();
        for(auto q:v)for(int k=0;k<3;++k)min[k]=std::min(min[k],q[k]);
        for(auto& q:v)for(int k=0;k<3;++k)q[k]-=min[k];
        std::sort(v.begin(),v.end());
        return v;
    };
    const auto base=align(vox[0]);
    std::array<int,3> axis{0,1,2};
    do{
        int parity=(axis[0]>axis[1])+(axis[0]>axis[2])+(axis[1]>axis[2]);
        for(int mask=0;mask<8;++mask)if((parity+std::popcount(unsigned(mask)))%2==0) {
            auto v=vox[1];
            for(auto& q:v){
                auto old=q;
                for(int k=0;k<3;++k) q[k]=(mask>>k&1?-1:1)*old[axis[k]];
            }
            if(align(v)==base)return true;
        }
    }while(std::next_permutation(axis.begin(),axis.end()));
    return false;
}

int main() {
    int slices=0,growths=0,disjoint=0;
    std::mt19937 rng(342189);
    for(int t=0;t<3700;++t) {
        const int d=t<3200?2:3;
        auto p=make(d,bits(d,rng));
        Answer A(p.n); Fill F(p);
        for(int s=0;s<2;++s) for(int i:p.voxels[s]) if(rng()%3==0) {
            A.b[s][i]=1; A.used=1; F.add(s,p.coord[i]);
        }
        disjoint+=interval(p,F,A).min_unmatched()>0;
        slices+=check_volume(p,A,F);
    }
    for(int t=0;t<1200;++t) {
        auto v=bits(3,rng);
        if(t==0) for(auto& side:v)for(auto& view:side)for(int z=0;z<3;++z)view[z]=7;
        for(int s=0;s<2;++s) {v[s][0][0]|=3;v[s][1][0]|=1;}
        auto p=make(3,v);
        Answer A(p.n);Fill F(p);A.used=1;A.cost=0.5L;
        for(int s=0;s<2;++s)for(int x=0;x<2;++x) {
            int i=p.id(x,0,0);A.b[s][i]=1;F.add(s,p.coord[i]);
        }
        for(int y=1;y<3;++y) for(int z=1;z<3;++z) if(rng()%3==0 && t!=0) {
            int id0=p.id(0,y,z),id1=p.id(1,y,z);
            if(!(p.allowed[0][id0]&&p.allowed[0][id1]&&p.allowed[1][id0]&&p.allowed[1][id1]))continue;
            ++A.used;A.cost+=0.5L;
            for(int s=0;s<2;++s)for(int i:{id0,id1}){A.b[s][i]=A.used;F.add(s,p.coord[i]);}
        }
        auto before=interval(p,F,A); auto start=A.cost;
        Counters cnt;
        auto move=best_growth(p,F,A,Clock::time_point::max(),cnt);
        if(t==0)assert(move.add.size()==25);
        if(move.add.empty())continue;
        apply_growth(p,A,F,move);auto r=interval(p,F,A);
        const int volume=flood_count(p,A,0,move.label);
        assert(flood_count(p,A,1,move.label)==volume);
        assert(equivalent(p,A,move.label));
        assert(volume==int(move.oldsize+move.add.size()));
        assert(r.min_unmatched()<=before.min_unmatched());
        for(int s=0;s<2;++s) {
            assert(r.lo[s]==move.rest.lo[s] && r.hi[s]==move.rest.hi[s]);
        }
        assert(std::abs((start+before.score())-(A.cost+r.score())-move.gain)<1e-12L);
        assert(move.gain>0);
        slices+=check_volume(p,A,F);
        ++growths;
    }
    std::cout<<"PASS "<<slices<<" exhaustive slice intervals, "<<disjoint
             <<" disjoint totals, "<<growths<<" verified growth transactions\n";
}

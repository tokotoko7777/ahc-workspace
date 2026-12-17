#define AHC048_UNIT
#include "../run/early_solver.cpp"
#include "strip_path.hpp"
#include <numeric>
using namespace std;
// Exact nonnegative rational for palette replay. Divide only by bounded
// component area. Overflow is an explicit test failure, never rounding.
struct Q{
    long long num=0,den=1;
    constexpr Q()=default;
    constexpr Q(long long a):num(a){assert(a>=0);}
    Q& operator+=(const Q& x){
        const auto g=std::gcd(den,x.den);
        const __int128 A=(__int128)num*(x.den/g)+(__int128)x.num*(den/g);
        const __int128 B=(__int128)den*(x.den/g);
        assert(A<=LLONG_MAX&&B<=LLONG_MAX);
        num=(long long)A;den=(long long)B;
        const auto h=std::gcd(num,den);num/=h;den/=h;
        return *this;
    }
    Q& operator++(){return *this+=1;}
    Q& operator/=(int z){
        assert(z>0);
        const auto g=std::gcd(num,(long long)z);
        assert(den<=LLONG_MAX/(z/g));
        num/=g;den*=z/g;return *this;
    }
    friend bool operator==(const Q&,const Q&)=default;
    friend bool operator<=(const Q& a,const Q& b){
        return (__int128)a.num*b.den<=(__int128)b.num*a.den;
    }
};
constexpr int KMAX=4;
using Mix=array<Q,KMAX>;
struct Oracle {
    int n,q,collector=0;
    vector<vector<int>> h,v;
    vector<Mix> cell;
    vector<unsigned> seen;
    unsigned stamp=0;
    Oracle(const dose48::Plate& p):n(p.N),q(p.q),h(p.horiz),v(p.vert),cell(n*n),seen(n*n){}
    vector<int> gather(int a){
        assert(0<=a&&a<n*n);
        vector<int> out;out.reserve(80);out.push_back(a);seen[a]=++stamp;
        auto enq=[&](int u){if(seen[u]!=stamp){seen[u]=stamp;out.push_back(u);}};
        for(int i=0;i<int(out.size());++i){
            int u=out[i],r=u/n,c=u%n;
            if(c>0&&!h[r][c-1])enq(u-1);
            if(c+1<n&&!h[r][c])enq(u+1);
            if(r>0&&!v[r-1][c])enq(u-n);
            if(r+1<n&&!v[r][c])enq(u+n);
        }
        return out;
    }
    Mix total(const vector<int>& g)const{
        Mix p{};
        for(int u:g)for(int k=0;k<KMAX;++k)p[k]+=cell[u][k];
        return p;
    }
    void uniform(const vector<int>&g,Mix a){
        for(Q& x:a)x/=int(g.size());
        for(int u:g)cell[u]=a;
    }
    void replay(const dose48::Plate& p){
        int t=0,pours=0;
        Mix inserted{},delivered{};
        for(auto [op,r,c,a,b]:p.ops){
            assert(0<=r&&r<n&&0<=c&&c<n);
            int at=r*n+c;
            if(op==1){
                assert(0<=a&&a<KMAX);
                ++pours;inserted[a]+=q;auto g=gather(at);auto mix=total(g);
                for(int k=0;k<KMAX;++k)if(k!=a)assert(mix[k]==0);
                mix[a]+=q;
                assert(mix[a]<=q*int(g.size()));
                uniform(g,mix);
            }else if(op==2){
                auto g=gather(at);auto now=total(g);
                Mix want{};const auto& recipe=p.recipes[t++];
                if(recipe[0]==255)want[recipe[1]]=q;
                else for(int j=0;j<q;++j)++want[recipe[j]];
                assert(now==want); // exact mass equals 1g, exact dry dispatch follows
                for(int k=0;k<KMAX;++k)delivered[k]+=now[k];
                uniform(g,{});
            }else if(op==4){
                assert(0<=a&&a<n&&0<=b&&b<n&&abs(r-a)+abs(c-b)==1);
                int& wall=r==a?h[r][min(c,b)]:v[min(r,a)][c];
                wall^=1;
                if(!wall){auto g=gather(at);uniform(g,total(g));}
                // Split of a uniformly mixed component preserves per-cell mixture.
            }else assert(false);
        }
        assert(t==p.H&&pours==p.pours);
        vector<int> whole(n*n);iota(whole.begin(),whole.end(),0);
        const auto leftover=total(whole);
        for(int k=0;k<KMAX;++k){
            delivered[k]+=leftover[k];
            assert(delivered[k]==inserted[k]);
        }
        for(int u:gather(collector))assert(cell[u]==Mix{}); // collector dry
    }
    void moving_tail(const dose48::Plate& p,bool compact){
        vector<bool> connected(n*n);
        for(int u:gather(2*n))connected[u]=true;
        for(int k=0;k<KMAX;++k)if(p.count[k]){
            int b=k/p.per,r=compact?3*(b/2)+((b&1)?2:0):p.valve(k),l=p.left(k);
            const int head=p.count[k]%q?p.count[k]%q:q;
            for(int j=0;j<q;++j){
                const int u=r*n+l+j;
                assert(connected[u]==(j<head));
                Mix expected{};if(j>=head)expected[k]=1;
                assert(cell[u]==expected);
            }
        }
    }
};

static void check_tail(Oracle& e,const dose48::Plate& p,const pathdose48::Layout& g){
    vector<bool> outer(e.n*e.n);
    for(int u:e.gather(g.spine))outer[u]=true;
    for(int k=0;k<KMAX;++k)if(p.count[k]){
        const int rem=p.count[k]%p.q,prefix=rem?rem:p.q;
        for(int t=0;t<p.q;++t){
            const int u=g.paths[k][t];
            Mix expected{};
            if(t>=prefix)expected[k]=1;
            assert(outer[u]==(t<prefix)&&e.cell[u]==expected);
        }
    }
}
int main(){
    int total=0,legal=0;
    for(int q=2;q<=10;++q)for(int a=0;a<=q;++a)for(int b=0;b<=q;++b)for(int c=0;c<=q;++c){
        ++total;
        dose48::Plate p;p.N=20;p.K=4;p.H=3;p.T=64000;p.D=500;p.q=q;
        p.per=(p.N-1)/q;p.bands=(p.K+p.per-1)/p.per;
        p.recipes.resize(p.H);
        vector<int> count(p.K),ready(p.K,q);
        bool feasible=true;
        for(int t=0;t<3;++t){
            const int k=array<int,3>{a,b,c}[t];
            if(k>ready[0]){feasible=false;break;}
            if(t==0&&a==0){p.recipes[t][0]=255;p.recipes[t][1]=1;continue;}
            for(int j=0;j<q;++j){int col=j<k?0:t+1;p.recipes[t][j]=col;++count[col];--ready[col];}
            for(int col=0;col<p.K;++col){assert(ready[col]>=0);if(!ready[col])ready[col]=q;}
        }
        if(!feasible)continue;
        ++legal;p.count=count;
        const auto s=strip48::size_of(p,true,true);
        for(int spine:{0,2}){
            auto r=p;
            const auto g=pathdose48::path_layout(p.N,p.K,p.q,spine);
            pathdose48::emit(r,s,g);
            Oracle e(r);e.collector=spine;
            e.replay(r);check_tail(e,r,g);
        }
    }
    cout<<total<<" checked, "<<legal<<" legal, "<<legal*2<<" boards, "<<legal*6<<" dispatches\n";
}

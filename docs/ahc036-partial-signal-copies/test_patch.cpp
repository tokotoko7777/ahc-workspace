#define AHC036_FRONTIER_TEST
#include "route_feedback.cpp"
#include <deque>
#include <random>
using namespace std;
int brute_fixed(const vector<int>&walk,const vector<int>&A,int k,vector<int>&end){
    int L=walk.size();
    end.assign(L,0);
    vector<int> dp(L+1,1000000);
    dp[L]=0;
    for(int i=L-1;i>=0;--i)
        for(int p=0;p+k<=int(A.size());++p) {
            int j=i;
            while(j<L&&find(A.begin()+p,A.begin()+p+k,walk[j])!=A.begin()+p+k){
                ++j;dp[i]=min(dp[i],dp[j]+1);
            }
            if(j>i)end[i]=max(end[i],j);
        }
    return dp[0];
}
int brute_splice(const vector<int>& A,int k,const std::vector<splice::Epoch>&e){
    const int n=e.size();
    vector<int> dp(n+3);
    for(int i=n-2;i>=1;--i) {
        dp[i]=dp[i+1];
        for(int len=2;len<=3&&i+len<=n;++len) {
            vector<int> prev(k),required;
            copy_n(A.begin()+e[i-1].write.a,k,prev.begin());
            for(int j=i;j<i+len;++j)
                required.insert(required.end(),e[j].moves.begin(),e[j].moves.end());
            auto covers=[&](const vector<int>& buf){
                return all_of(required.begin(),required.end(),[&](int u){
                    return find(buf.begin(),buf.end(),u)!=buf.end();
                });
            };
            int cost=2;
            if(covers(prev))cost=0;
            else for(int l=1;l<k&&cost==2;++l)
                for(int a=0;a+l<=int(A.size())&&cost==2;++a)
                    for(int b=0;b+l<=k&&cost==2;++b) {
                        auto cp=prev;
                        copy_n(A.begin()+a,l,cp.begin()+b);
                        if(covers(cp))cost=1;
                    }
            if(cost<2)dp[i]=max(dp[i],len-cost+dp[i+len+1]);
        }
    }
    return dp[1];
}
int main(){
    mt19937 rng(360625);
    int verified=0,spliced=0;
    for(int j=0;j<12000;++j){
        int n=2+rng()%10,k=1+rng()%min(n,8),len=k+rng()%12,W=1+rng()%30;
        vector<int>A(len),walk(W);
        for(auto&u:A)u=rng()%n;
        for(auto&u:walk)u=rng()%n;
        int s=rng()%len,l=1+rng()%(len-s);
        coverage::Delta d(n,walk,k);
        d.prepare(A,s,l);
        for(int change=0;change<3;++change){
            auto a=A;
            for(int i=s;i<s+l;++i)a[i]=rng()%n;
            d.set(a,s,l);
            vector<int>end;
            assert(d.total()==brute_fixed(walk,a,k,end));
            for(int i=0;i<W;++i)assert(d.end(i)==end[i]);
            ++verified;
        }
        int epochs=2+rng()%10;
        Plan p{A,{},epochs};
        vector<splice::Epoch> e;
        vector<int> expected;
        for(int i=0;i<epochs;++i){
            Action a{k,int(rng()%(len-k+1)),0};
            e.push_back({a,(int)p.actions.size(),{}});
            p.actions.push_back(a);
            for(int r=1+rng()%7;r-->0;){
                int v=A[a.a+rng()%k];
                p.actions.push_back({0,v,0});
                e.back().moves.push_back(v);
                expected.push_back(v);
            }
        }
        splice::Ch x;
        int saved=splice::optimize(p,n,k,Clock::time_point::max(),x);
        assert(saved==brute_splice(A,k,e));
        vector<int> buf(k,-1),actual;
        int signals=0;
        for(auto u:p.actions)if(u.length){
            assert(u.length>=1&&u.length<=k&&u.a>=0&&u.a+u.length<=len&&u.b>=0&&u.b+u.length<=k);
            copy_n(A.begin()+u.a,u.length,buf.begin()+u.b);++signals;
        }else{
            assert(find(buf.begin(),buf.end(),u.a)!=buf.end());actual.push_back(u.a);
        }
        assert(actual==expected&&signals==p.signals&&p.signals==epochs-saved);
        spliced+=saved>0;
    }
    cout<<verified<<" fixed-route patches equal exhaustive DP and every per-start endpoint; "
        <<"12000 splice schedules equal exhaustive one-write enumeration; "
        <<spliced<<" strictly better.\n";
}

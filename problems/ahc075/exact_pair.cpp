#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
using i64=long long;
using i128=__int128_t;
constexpr int LIMIT=1<<20;
struct Seg { int l,r; i64 v,a; }; // F(t)=v+a*(t-l), both endpoints included
struct Witness { int x,y; };
i128 floor_div(i128 a, i128 b) { i128 q=a/b; return a%b<0?q-1:q; }
i128 ceil_div(i128 a, i128 b) { return -floor_div(-a,b); }
i64 egcd(i64 a,i64 b,i128& x,i128& y) {
    if(!b){x=1;y=0;return a;}
    i128 X,Y;const i64 d=egcd(b,a%b,X,Y);x=Y;y=X-(a/b)*Y;return d;
}
// x is k+1; y is k+1 minus the weight of the distinguished card.
optional<Witness> intersect(Seg x,Seg y,i64 target,int lim) {
    const i128 u=x.r-x.l,v=y.r-y.l,h=x.l-y.l;
    const i128 d=i128(target)-x.v-y.v;
    const i64 a=x.a,b=y.a;
    if(d<0 || d>i128(a)*u+i128(b)*v) return {};
    if(!a && !b) {
        const i128 X=max<i128>(x.l,i128(y.l)+1),Y=max<i128>(y.l,X-lim);
        if(X>x.r||Y>y.r||Y>=X)return {};
        return Witness{(int)X,(int)Y};
    }
    if(!a) {
        if(d%b)return {};
        const i128 Y=y.l+d/b,X=max<i128>(x.l,Y+1);
        if(X>x.r||X>Y+lim)return {};
        return Witness{(int)X,(int)Y};
    }
    if(!b) {
        if(d%a)return {};
        const i128 X=x.l+d/a,Y=max<i128>(y.l,X-lim);
        if(Y>y.r||Y>=X)return {};
        return Witness{(int)X,(int)Y};
    }
    i128 s,t;const i64 g=egcd(a,b,s,t);
    if(d%g)return {};
    const i128 p=b/g,q=a/g;
    const i128 U=(s*(d/g)%p+p)%p,V=(d-a*U)/b;
    const i128 lo=max({ceil_div(-U,p),ceil_div(V-v,q),ceil_div(1-h-U+V,p+q)});
    const i128 hi=min({floor_div(u-U,p),floor_div(V,q),floor_div(lim-h-U+V,p+q)});
    if(lo>hi)return {};
    return Witness{int(x.l+U+p*lo),int(y.l+V-q*lo)};
}

i64 choose_[61][61];
void init(){for(int i=0;i<=60;++i){choose_[i][0]=choose_[i][i]=1;
    for(int j=1;j<i;++j)choose_[i][j]=choose_[i-1][j-1]+choose_[i-1][j];}}
vector<Seg> count59(int n,int m,int h,int B,int C,int lim){
    const int d=n-m-h,U=1<<m;
    vector<pair<int,i64>> events;
    for(int i=0;i<=h;++i)for(int j=0;j<=d;++j){
        const int z=i*B+j*C;
        if(z>lim)break;
        const i64 w=choose_[h][i]*choose_[d][j];
        events.emplace_back(z,w);
        if(z+U<=lim)events.emplace_back(z+U,-w);
    }
    sort(events.begin(),events.end());
    events.emplace_back(lim+1,0);
    vector<Seg> a{{2-lim,-1,0,0}};
    if(lim<3)a.clear();
    int prev=0;i64 vol=0, slope=0;
    for(size_t i=0;i<events.size();){
        const int x=events[i].first;
        if(x>prev)a.push_back({prev,x-1,vol,slope});
        vol+=slope*(x-prev);prev=x;
        do{slope+=events[i++].second;}while(i<events.size()&&events[i].first==x);
    }
    a.push_back({lim+1,lim+1,vol,0});
    return a;
}

optional<Witness> exact(const vector<Seg>& a,i64 target,int lim,int bestk){
    optional<Witness> best;
    for(auto x:a){
        if(x.r<2)continue;
        if(x.l>bestk+1)break;
        if(x.l<2){x.v+=(2-x.l)*x.a;x.l=2;}
        x.r=min(x.r,bestk+1);
        if(x.l>x.r)continue;
        const i64 end=x.v+(x.r-x.l)*x.a;
        const auto far=lower_bound(a.begin(),a.end(),target-end,
            [](const Seg& z,i64 v){return z.v+(z.r-z.l)*z.a<v;});
        for(auto it=far;it!=a.end();++it){
            const auto y=*it;
            if(y.l>=x.r || x.v+y.v>target)break;
            if(y.r<x.l-lim)continue;
            auto w=intersect(x,y,target,lim);
            if(w&&(!best||w->x<best->x)){
                best=w;bestk=w->x-2;
                if(w->x==2)return best;
            }
        }
    }
    return best;
}

void selftest(){
    mt19937 rng(75403);int cases=0,solved=0;
    for(int z=0;z<160;++z){
        const int lim=2+rng()%38,n=3+rng()%6,m=rng()%min(5,n),h=rng()%(n-m+1);
        const int B=1+rng()%lim,C=1+rng()%lim;
        vector<int> w;
        for(int i=0;i<m;++i)w.push_back(1<<i);
        for(int i=0;i<n-m;++i)w.push_back(i<h?B:C);
        vector<int> prefix(lim+1);
        for(int mask=0;mask<(1<<n);++mask){
            int sum=0;
            for(int i=0;i<n;++i)if(mask>>i&1)sum+=w[i];
            if(sum<=lim)prefix[sum]++;
        }
        partial_sum(prefix.begin(),prefix.end(),prefix.begin());
        auto a=count59(n,m,h,B,C,lim);
        vector<int> kmin((1<<(n+1))+1,lim+1);
        for(int k=1;k<=lim;++k)for(int q=1;q<=lim;++q){
            int d=prefix[k]+(k<q?0:prefix[k-q]);
            kmin[d]=min(kmin[d],k);
        }
        for(int t=1;t<(1<<(n+1));++t){
            const auto ans=exact(a,t,lim,lim);
            ++cases;solved+=ans.has_value();
            if((ans?ans->x-1:lim+1)!=kmin[t] || (ans && (ans->x-ans->y<1||
                ans->x-ans->y>lim||prefix[ans->x-1]+(ans->y<=0?0:prefix[ans->y-1])!=t))) {
                cerr<<n<<' '<<m<<' '<<h<<' '<<B<<' '<<C<<' '<<lim<<' '<<t<<'\n';exit(1);
            }
        }
    }
    cout<<"ok "<<cases<<" queries, "<<solved<<" feasible\n";
}
int main(int argc,char**){
    ios::sync_with_stdio(false);cin.tie(nullptr);init();
    if(argc>1){selftest();return 0;}
    int n;i64 s;if(!(cin>>n>>s))return 0;
    int bestk=LIMIT,w=0,m0=0,h0=0,b0=0,c0=0;
    // Keep a tiny fixed cohort of families for exact diagnostics, not as a replacement solver.
    for(int m:{8,12,14,16,18,20})for(int h:{(59-m)/3,2*(59-m)/3}){
        for(auto [p,q]:initializer_list<pair<int,int>>{{1,2},{2,3},{3,7},{11,23}}){
            const int B=p*max(1,(1<<m)/256),C=q*max(1,(1<<m)/256);
            auto wtn=exact(count59(59,m,h,B,C,LIMIT),s,LIMIT,bestk);
            if(wtn&&(w==0||wtn->x-1<bestk)){
                bestk=wtn->x-1;w=wtn->x-wtn->y;m0=m;h0=h;b0=B;c0=C;
            }
        }
    }
    if(!w) return 3;
    cout<<bestk<<'\n';
    for(int i=0;i<59;i++)cout<<(i<m0?1<<i:i<m0+h0?b0:c0)<<' ';
    cout<<w<<'\n';
}

#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
using i64 = long long;
constexpr int LIM = 1 << 20, N = 60;
i64 choose_[N+1][N+1];
struct Best {
    i64 s, delta = LLONG_MAX;
    int k = LIM, m = 0, h = N, b = 1, c = 1;
    void update(i64 ns, int nk, int nm, int nh, int nb, int nc) {
        if (nk < 1 || nk > LIM) return;
        const i64 d = llabs(ns-s);
        if (tie(d,nk) < tie(delta,k)) { delta=d; k=nk; m=nm; h=nh; b=nb; c=nc; }
    }
};
void family(Best& out, int m, int h, int b, int c) {
    const int u=1<<m, h2=N-m-h;
    // At x=k+1 each shift contributes count*clamp(x-shift,0,u).
    vector<pair<int,i64>> events;
    events.reserve(2*(h+1)*(h2+1));
    for(int i=0;i<=h;++i) for(int j=0;j<=h2;++j){
        const int shift=i*b+j*c;
        if(shift>LIM) break;
        const i64 mult=choose_[h][i]*choose_[h2][j];
        events.emplace_back(shift,mult);
        if(shift+u<=LIM) events.emplace_back(shift+u,-mult);
    }
    sort(events.begin(),events.end());
    events.emplace_back(LIM+1,0);
    i64 val=0,slope=0;
    int prev=0;
    for(size_t i=0;i<events.size();){
        const int x=events[i].first;
        const int l=max(2,prev),r=x;
        if(l<=r){
            const i64 vl=val+slope*(l-prev),vr=val+slope*(r-prev);
            if(slope>0 && vl<=out.s && out.s<=vr){
                const int q=l+int((out.s-vl)/slope);
                out.update(vl+slope*(q-l),q-1,m,h,b,c);
                if(q<r) out.update(vl+slope*(q-l+1),q,m,h,b,c);
                return;
            }
            out.update(vl,l-1,m,h,b,c);
            out.update(vr,r-1,m,h,b,c);
            if(vr>=out.s) return;
        }
        val+=slope*(x-prev); prev=x;
        do{slope+=events[i++].second;}while(i<events.size()&&events[i].first==x);
    }
}
struct Ramp {
    int x;
    i64 v, derivative;
};
vector<Ramp> ramps(int m,int h,int g,int b,int c,int max_x) {
    const int U=1<<m;
    vector<pair<int,i64>> events;
    for(int i=0;i<=h;i++)for(int j=0;j<=g;j++){
        const int x=i*b+j*c;
        if(x>max_x)break;
        const i64 mult=choose_[h][i]*choose_[g][j];
        events.emplace_back(x,mult);
        if(x+U<=max_x)events.emplace_back(x+U,-mult);
    }
    sort(events.begin(),events.end());
    vector<Ramp> a;
    i64 v=0,q=0;
    int prev=0;
    for(size_t z=0;z<events.size();){
        const int x=events[z].first;
        v+=q*(x-prev);prev=x;
        do{q+=events[z++].second;}while(z<events.size()&&events[z].first==x);
        a.push_back({x,v,q});
    }
    return a;
}
i64 cdf_x(const vector<Ramp>& a,int x) {
    if(x<0)return 0;
    auto it=upper_bound(a.begin(),a.end(),x,[](int x,const Ramp& e){return x<e.x;});
    if(it==a.begin())return 0;
    --it;
    return it->v+(x-it->x)*it->derivative;
}
struct Split { int d=0, start=0; i64 error; };
Split trial_split(int n,const Best& a) {
    const int g=n-a.m-a.h, x=a.k+1;
    Split best{0,0,a.delta};
    if(!a.delta)return best;
    for(int kind=0;kind<2;++kind){
        const int w=kind?a.c:a.b;
        if((kind?g:a.h)<2)continue;
        const int D=min(w-1,LIM-w), t=x-w;
        if(D<=0)continue;
        const auto f=ramps(a.m,a.h-(kind?0:2),g-(kind?2:0),a.b,a.c,x);
        const i64 base=cdf_x(f,x)+cdf_x(f,x-2*w);
        const auto score=[&](int d){return base+cdf_x(f,t-d)+cdf_x(f,t+d);};
        assert(llabs(score(0)-a.s)==a.delta);
        vector<int> cut{0,D};
        for(auto e:f){const int k=abs(e.x-t);if(k>0&&k<D)cut.push_back(k);}
        sort(cut.begin(),cut.end()); cut.erase(unique(cut.begin(),cut.end()),cut.end());
        const auto take=[&](int d,i64 s){
            const i64 err=llabs(s-a.s);
            if(err<best.error)best={d,a.m+(kind?a.h:0),err};
        };
        i64 left=score(cut.front());
        for(size_t i=1;i<cut.size();++i){
            const int l=cut[i-1],r=cut[i]; const i64 right=score(r);
            take(r,right);
            if(r-l>1 && ((left<a.s&&a.s<right)||(right<a.s&&a.s<left))){
                const i64 slope=(right-left)/(r-l);
                assert(slope!=0&&(right-left)%(r-l)==0);
                const int d=l+int((a.s-left)/slope);
                take(d,left+(d-l)*slope);
                take(d+1,left+(d+1-l)*slope);
            }
            left=right;
        }
    }
    return best;
}

int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    int n;i64 s;if(!(cin>>n>>s))return 0;
    for(int i=0;i<=N;i++){choose_[i][0]=choose_[i][i]=1;for(int j=1;j<i;j++)choose_[i][j]=choose_[i-1][j-1]+choose_[i-1][j];}
    Best ans{s};
    if(s==1) ans.update(1,1,0,60,2,2);
    if(s==2) ans.update(2,1,1,59,2,2);
    if(s>=3 && s<=(1<<20)) ans.update(s,int(s)-1,20,40,LIM,LIM);
    for(int m : {0, 8, 12, 15, 17, 19, 20}){
        family(ans,m,N-m,1,1);
        family(ans,m,N-m,max(1,(1<<m)/32),1);
    }
#ifndef AHC075_ONE_GROUP
    for(int m : {8,12,14,16,18,20}){
        const int u=1<<m;
        for(int h : {(N-m)/4, (N-m)/2, 3*(N-m)/4}){
            for(auto [p,q] : initializer_list<pair<int,int>>{{1,2},{1,5},{2,3},{3,7},{8,13},{1,19},{11,23}}){
                const int scale=max(1,u/256);
                family(ans,m,h,scale*p,scale*q);
            }
        }
    }
#endif
    cout<<ans.k<<'\n';
#if !defined(AHC075_NO_SPLIT) && !defined(AHC075_ONE_GROUP)
    const Split split=trial_split(N,ans);
#else
    const Split split{0,0,ans.delta};
#endif
    for(int i=0;i<N;i++){
        int w=i<ans.m?1<<i:i<ans.m+ans.h?ans.b:ans.c;
        if(i==split.start)w-=split.d;
        if(i==split.start+1)w+=split.d;
        cout<<(i==0?"":" ")<<w;
    }
    cout<<'\n';
    return 0;
}

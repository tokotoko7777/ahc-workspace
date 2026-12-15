#define AHC031_TEST
#include "regimes.cpp"
using namespace regimes;

int slow_deficit(const vector<int>& a,int l,int r,int width,int height){
    auto step=[&](auto& z,int i,int left)->int{
        if(i==r)return left?INT_MAX/4:0;
        int ans=INT_MAX/4;
        for(int h=1;h<=left-(r-i-1);++h)
            ans=min(ans,max(0,a[i]-h*width)+z(z,i+1,left-h));
        return ans;
    };
    return step(step,l,height);
}

Cost naive(const Solver& s,const Plan& p){
    auto all=boxes(s,p);
    vector<uint8_t> old_h(s.w*s.w),old_v(s.w*s.w);
    Cost result;
    for(int d=0;d<s.d;++d){
        vector<uint8_t> h(s.w*s.w),v(s.w*s.w),occupied(s.w*s.w);
        for(int j=0;j<s.n;++j){
            const auto [y,x,Y,X]=all[d][j];
            assert(0<=y&&y<Y&&Y<=s.w&&0<=x&&x<X&&X<=s.w);
            for(int p=y;p<Y;++p)for(int q=x;q<X;++q){
                assert(!occupied[p*s.w+q]);occupied[p*s.w+q]=1;
            }
            const int a=(Y-y)*(X-x);
            result.area+=100LL*max(0,s.area[d][j]-a);
            for(int p:{y,Y})if(0<p&&p<s.w)for(int q=x;q<X;++q)h[p*s.w+q]=1;
            for(int q:{x,X})if(0<q&&q<s.w)for(int p=y;p<Y;++p)v[p*s.w+q]=1;
        }
        assert(all_of(occupied.begin(),occupied.end(),[](int v){return v==1;}));
        if(d)for(int i=0;i<s.w*s.w;++i){
            result.h+=(h[i]!=old_h[i]);result.v+=(v[i]!=old_v[i]);
        }
        old_h.swap(h);old_v.swap(v);
    }
    return result;
}

void equal(const Cost& a,const Cost& b){
    assert(a.area==b.area&&a.h==b.h&&a.v==b.v&&a.value()==b.value());
}
int main(){
    mt19937 rng(3104064);
    int widths=0,deficits=0,split_dp=0,overlaps=0,alignment=0,forced=0,strictions=0;
    for(int t=0;t<1600;++t){
        Solver s;
        s.w=7+rng()%8;s.d=2+rng()%6;s.n=2+rng()%4;
        s.area.assign(s.d,vector<int>(s.n));
        for(auto& v:s.area){
            int sum=0;
            for(int i=0;i<s.n;++i){
                v[i]=1+rng()%(s.w*s.w-sum-s.n+i+1);
                sum+=v[i];
            }
            sort(v.begin(),v.end());
            int l=rng()%s.n,r=l+1+rng()%(s.n-l);
            const int got=minimum_width(v,l,r,s.w);
            int want=1;
            for(;want<=s.w;++want){
                int h=0;
                for(int p=l;p<r;++p)h+=(v[p]+want-1)/want;
                if(h<=s.w)break;
            }
            assert(got==want);++widths;
            int w=1+rng()%s.w;
            array<int,MAX> hs;
            int x=deficiency(v,l,r,w,s.w,hs.data());
            assert(x==deficiency(v,l,r,w,s.w)&&x==slow_deficit(v,l,r,w,s.w));
            assert(accumulate(hs.begin(),hs.begin()+r-l,0)==s.w);
            int q=0;
            for(int i=l;i<r;++i){assert(hs[i-l]>0);q+=max(0,v[i]-w*hs[i-l]);}
            assert(q==x);++deficits;
        }
        vector<int> ends;
        for(int i=1;i<s.n;++i)if(rng()%2==0)ends.push_back(i);
        ends.push_back(s.n);
        auto r=requirements(s,ends);
        auto z=split(s,ends,r);
        int optimum=100;
        for(int x=0;x<(1<<(s.d-1));++x){
            int l=0,cnt=0;bool okay=true;
            for(int i=0;i<s.d;++i)if(i==s.d-1||((x>>i)&1)){
                int sum=0; ++cnt;
                for(size_t j=0;j<ends.size();++j){
                    int w=0;
                    for(int d=l;d<=i;++d)w=max(w,r[d][j]);
                    sum+=w;
                }
                okay&=sum<=s.w||i==l;
                l=i+1;
            }
            if(okay)optimum=min(optimum,cnt);
        }
        assert(int(z.size())==optimum);++split_dp;
        vector<int> preferred(ends.size(),1);
        preferred.back()+=s.w-preferred.size();
        align_x(s,z,preferred);
        for(const auto& a:z){
            assert(a.l<a.r);
            for(int g=0;g<int(ends.size());++g)assert(a.x[g+1]-a.x[g]>=a.minwidth[g]);
            if(!a.feasible){++forced;assert(a.l+1==a.r);}
        }
        auto p=make(s,ends,z);
        auto q=score(s,p);
        equal(q,naive(s,p));++overlaps;
        for(const auto& a:z)if(a.feasible)
            for(int d=a.l;d<a.r;++d){
                const auto row=boxes(s,p)[d];
                for(int j=0;j<s.n;++j){
                    const auto c=row[j];
                    assert((c.c-c.a)*(c.d-c.b)>=s.area[d][j]);
                }
            }
        align_y(s,p,4,Clock::time_point::max());
        auto u=score(s,p);
        equal(u,naive(s,p));
        assert(u.area==q.area&&u.v==q.v&&u.h<=q.h);
        ++alignment;strictions+=u.h<q.h;
    }
    {
        Solver s;s.w=10;s.n=2;s.d=4;s.area={{30,60},{30,60},{10,85},{10,85}};
        const vector<int> group{1,2};
        auto plan=split(s,group,requirements(s,group));
        assert(plan.size()==2&&plan[0].l==0&&plan[0].r==2&&plan[1].l==2&&plan[1].r==4);
        align_x(s,plan,{4,6});
        auto c=score(s,make(s,group,plan));
        assert(c.area==0&&c.h==0&&c.v==20&&c.value()==21);
    }
    {
        Solver s;s.w=10;s.d=2;s.n=3;s.area={{1,1,1},{1,1,1}};
        Plan p{{2,3},vector<Row>(2),2,0};
        p.rows[0].x[1]=4;p.rows[1].x[1]=6;
        for(auto& r:p.rows){r.x[2]=10;r.y[0]=3;r.y[1]=r.y[2]=10;}
        const auto c=score(s,p);
        equal(c,naive(s,p));
        assert(c.h==2&&c.v==20&&c.area==0);
    }
    cout<<"MATCH "<<widths<<" exact_min_width "<<deficits<<" brute_shortage "<<split_dp<<" all_splits "
        <<overlaps<<" boundary_union "<<alignment<<" aligned "<<strictions<<" improved_h "<<forced<<" forced_day_blocks\n";
    cout<<"FIXTURES: two width regimes with full coverage; partial horizontal-wall overlap 4/6。\n";
}

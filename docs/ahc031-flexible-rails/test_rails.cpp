#define AHC031_TEST
#include "candidate.cpp"
using rails31::V;
int main(int argc,char **argv){
    mt19937 g(73694);
    long long checked=0,shorts=0,axis=0,query=0;double slow=0,fast=0;
    if(argc==1){
        for(int t=0;t<8000;++t){
            int H=2+g()%60,k=1+g()%min(H,16),w=1+g()%80,dg=g()%3;V a(k),r(H+1),A;
            for(int j=0;j<k;++j)a[j]=1+g()%int(H*w*(t%3==0?1.5:0.2)+1);
            for(int z=1;z<H;++z)if(g()%4==0){r[z]=2*g()%(2*dg*w+1);if(r[z])A.push_back(z);}
            auto x=rails31::exact(a,w,H,r,dg),y=rails31::exact(a,w,H,r,dg,true);
            assert(x==y);assert(x.first==rails31::unary(a,x.second,w,H,r,dg));
            ++checked;
        }
        for(int t=0;t<6400;++t){
            int H=18+g()%120,k=1+g()%min(H,14),w=1+g()%80,dg=1+g()%2;V a(k),r(H+1),A,m(k,1);
            for(int j=0;j<H/2;++j)++m[g()%k];
            for(int j=0;j<k;++j)a[j]=w*m[j]-g()%w;
            if(accumulate(m.begin(),m.end(),0)>H)continue;
            for(int z=1;z<H;++z)if(g()%5==0){r[z]=2*g()%(2*dg*w+1);if(r[z])A.push_back(z);}
            auto x=rails31::anchored(a,w,H,r,A,dg);
            auto y=maximize_ordered_cut_reward(H,m,r);
            int val=0;for(int z:x)val+=r[z];
            assert(rails31::penalty(a,x,w,H)==0 && val==y.reward);
            ++shorts;
        }
        for(int t=0;t<1200;++t){
            int W=7+g()%70,H=7+g()%70,k=2+g()%min(W-1,7),a=W/3+g()%(max(1,W/3));
            V x={a,W-a};vector<rails31::Sheet> t0(2),t1(2);
            for(auto&s:t0){s.ids.resize(2);s.cuts.resize(2);}
            Solver s;s.n=k;s.d=2;s.h=H;s.w=W;s.area.assign(2,V(k));
            for(int i=0;i<2;++i){
                auto& p=t0[i];for(int j=0;j<k;++j){p.ids[j<2?(j&1):g()%2].push_back(j);s.area[i][j]=1+g()%(W*H/3);}
                sort(s.area[i].begin(),s.area[i].end());
                for(int j=0;j<2;++j)p.cuts[j]=rails31::cheap_cut(rails31::values(s.area[i],p.ids[j]),x[j],H);
            }
            auto out=rails31::build(s,x,t0,false);
            assert(rails31::sum_layout(s,x,t0)==railpath31::score(s,out));
            auto walls=[&](const auto& b){vector<array<set<pair<int,int>>,2>> p;for(auto &day:b){
                array<set<pair<int,int>>,2> z;
                for(auto [u,l,v,r]:day){
                    for(int x=l;x<r;++x){if(u>0)z[0].emplace(u,x);if(v<H)z[0].emplace(v,x);}
                    for(int y=u;y<v;++y){if(l>0)z[1].emplace(l,y);if(r<W)z[1].emplace(r,y);}
                }
                p.push_back(z);}
                return p;
            };
            int before=railpath31::score(s,out);
            auto w=walls(out);
            int change=0;for(int j=0;j<2;++j)for(int z=0;z<2;++z)for(auto a:w[j][z])change+=!w[j^1][z].contains(a);
            assert(before==1+railspatch31::score_day(s,0,out[0])+railspatch31::score_day(s,1,out[1])+change);
            vector<map<railpath31::Key,railspatch31::Rail>> index(2);
            vector<templates31::Walls> W0;
            for(int d=0;d<2;++d)W0.push_back(templates31::walls(out[d],H,W));
            for(int d=0;d<2;++d){
                auto s0=railspatch31::scan(s,d,out[d],d?&W0[0]:nullptr,d?nullptr:&W0[1]);
                assert(s0.size()==2);
                for(auto &r:s0)index[d].emplace(railpath31::key(r),std::move(r));
            }
            rails31::Rng rr;
            railpath31::offer(s,out,W0,index,0,2,index[0].begin()->first,index[0].rbegin()->first,rr,regimes::Clock::now()+chrono::seconds(1),true,true);
            w=walls(out);change=0;
            for(int j=0;j<2;++j)for(int z=0;z<2;++z)for(auto a:w[j][z])change+=!w[j^1][z].contains(a);
            int now=1+railspatch31::score_day(s,0,out[0])+railspatch31::score_day(s,1,out[1])+change;
            assert(now<=before&&railpath31::score(s,out)==now);
            ++axis;
        }
        cout<<"Dense-to-affine exact, objective and tie path: "<<checked<<"\nSparse anchor vs dense zero-shortage: "<<shorts<<"\nLocal variable-cut pair-patch vs independent unit segments: "<<axis<<"\n";
    } else {
        Solver s;if(!(cin>>s.w>>s.d>>s.n))return 1;
        s.area.assign(s.d,V(s.n));for(auto &a:s.area)for(int &v:a)cin>>v;
        auto baseline=regimes::old_result(s);
        auto output=regimes::boxes(s,baseline.p);
        vector<vector<V>> qs;
        struct Q{V a,r;int w,h,deg;};vector<Q> workload;
        vector<templates31::Walls> w;for(auto&a:output)w.push_back(templates31::walls(a,s.H(),s.w));
        for(int d=0;d<s.d;++d){
            auto rs=railspatch31::scan(s,d,output[d],d?&w[d-1]:nullptr,d+1<s.d?&w[d+1]:nullptr);
            for(auto& z:rs){
                if(z.ids.size()<=2)continue;
                workload.push_back({rails31::values(s.area[d],z.ids),z.reward,z.w(),z.h,(d>0)+(d+1<s.d)});
            }
        }
        for(int rep=0;rep<2;++rep)for(const auto &[a,r,w,h,deg]:workload){
            if(1LL*h*h*a.size()>50000000)continue;
            using C=regimes::Clock;pair<int,V>x,y;
            for(int z=0;z<2;++z){
                bool ref=(rep+z)%2;auto st=C::now();
                auto q=rails31::exact(a,w,h,r,deg,ref);
                auto seconds=chrono::duration<double>(C::now()-st).count();
                if(ref)y=std::move(q),slow+=seconds;else x=std::move(q),fast+=seconds;
            }
            assert(x==y);++query;
        }
        cout<<query<<' '<<setprecision(14)<<slow<<' '<<fast<<"\n";
    }
}

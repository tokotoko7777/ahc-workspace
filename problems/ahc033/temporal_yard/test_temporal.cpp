#define AHC033_TEMPORAL_TEST
#include "temporal.cpp"
#include <random>
#include <iostream>
using namespace temporal;

static Input layout(){
    Input a{};
    a[0]={0,2,3,4,5};a[1]={1,6,7,8,9};a[2]={10,11,12,13,14};
    a[3]={15,16,17,18,19};a[4]={20,21,22,23,24};
    return a;
}
int main(){
    const auto a=layout();
    auto m=idle();
    {
        Sim s(a),x=s,y=s;
        m[0]='D';m[1]='R';assert(s.step(a,m));assert(s.pos[0]==5&&s.pos[1]==6);
        m[1]='U';assert(!x.step(a,m));
        m[1]='.';assert(!y.step(a,m));
    }
    {
        Sim s(a);
        m=idle();m[0]='P';m[1]='P';assert(s.step(a,m));
        assert(s.read[0]==1&&s.cargo[0]<0&&s.held[0]==0);
        Sim x=s,y=s;
        x.cargo[6]=22;m=idle();m[1]='R';assert(!x.step(a,m));
        y.cargo[1]=22;m=idle();m[0]='R';assert(y.step(a,m));
        assert(y.cargo[0]==2&&y.read[0]==2);
        m=idle();m[1]='B';assert(!s.step(a,m));
    }
    Sim s(a);Timeline base;Active order;
    order[0]={"PRRRRQL",0,0};
    assert(base.simulate(a,s,order,true));
    Task following{1,5,4,-1,1,1};
    auto from=approach(base,5,1,0);
    const auto coarse=route(base,from,following,1,6,0,0);
    const auto overlap=route(base,from,following,1,0,6,0);
    assert(coarse.p==6&&coarse.q==12);
    assert(overlap.p==0&&overlap.q==7);
    order[1]={overlap.m,0,1};
    Timeline combined;assert(combined.simulate(a,s,order,true));
    assert(combined.frame[8].sent==2&&combined.frame[8].next[0]==2);
    order[1]={coarse.m,0,1};
    assert(combined.simulate(a,s,order,true));
    assert(combined.frame[13].sent==2&&combined.frame[13].next[0]==2);
    mt19937 rng(335);
    int variants=0,allowed=0,invalid=0;
    for(int sample=0;sample<380;++sample){
        Sim s(a);
        Active prefix;
        for(int t=0;t<H;++t){
            Moves m=idle();
            for(int tries=0;tries<200;++tries){
                for(int j=0;j<N;++j)m[j]=CODE[rng()%5];
                Sim s2=s;
                if(s2.step(a,m)){s=s2;break;}
                if(tries==199){m=idle();assert(s.step(a,m));}
            }
            for(int i=0;i<N;++i)prefix[i].m+=m[i];
        }
        Timeline f;assert(f.simulate(a,Sim(a),prefix,true));
        for(int t=0;t<H;++t)for(int id=0;id<N;++id)for(int u=0;u<C;++u)for(int v:grid.nbor[u])if(v>=0){
            bool pass=true;
            for(int j=0;j<N;++j)if(j!=id){
                pass&=f.frame[t+1].pos[j]!=v;
                pass&=!(f.frame[t].pos[j]==v&&f.frame[t+1].pos[j]==u);
            }
            assert(pass==f.edge(id,t,u,v));++variants;allowed+=pass;invalid+=!pass;
        }
    }
    cout<<"MATCH "<<variants<<" reservations "<<allowed<<" allowed "<<invalid<<" rejected\n"
        <<"two tasks: first release at 5, next release at 12 (whole-task dependency) or 7 (event dependency)\n";
    int test=0;
    for(int i=0;i<36;++i){
        Input x=layout();
        array<int,C> all{};
        for(int k=0;k<C;++k)all[k]=k;
        shuffle(all.begin(),all.end(),rng);
        for(int k=0;k<C;++k)x[k/N][k%N]=all[k];
        const auto [j,p]=old(x);
        auto ts=extract(x,p);
        assert(!ts.empty());
        Counts c;
        auto q=search(x,p,j,bool(i&1),Time::max(),c,1);
        assert(q.length<=j&&c.plans==1);
        Sim s(x);
        for(int t=0;t<q.length;++t){
            Moves m=idle();
            for(int n=0;n<N;++n)if(t<int(q.m[n].size()))m[n]=q.m[n][t];
            assert(s.step(x,m));
        }
        assert(s.sent==C);++test;
    }
    cout<<"ALL "<<test<<" reconstructed full plans pass simulator\n";
}

#pragma GCC optimize("O3")
#include "k6_replay_geometry.hpp"
int main(int argc,char** argv){
    using namespace std;
    using namespace path6;
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc==4);
    ifstream data(argv[1]);int n,k,h,T0,D;
    assert(bool(data>>n>>k>>h>>T0>>D)&&n==N&&k==6);
    ifstream sol(argv[2]);Walls open{};
    for(int i=0;i<N;++i)for(int j=0;j+1<N;++j){
        int w;assert(bool(sol>>w)&&0<=w&&w<=1);
        if(!w){const int a=i*N+j;open[a][a+1]=open[a+1][a]=true;}
    }
    for(int i=0;i+1<N;++i)for(int j=0;j<N;++j){
        int w;assert(bool(sol>>w)&&0<=w&&w<=1);
        if(!w){const int a=i*N+j;open[a][a+N]=open[a+N][a]=true;}
    }
    vector<Op> o;int p=0;
    int t;while(sol>>t){
        int r,c;assert(bool(sol>>r>>c)&&0<=r&&r<N&&0<=c&&c<N);
        if(t==1){
            int k;assert(bool(sol>>k)&&0<=k&&k<6);
            o.push_back({t,r*N+c,k});++p;
        }else if(t==2)o.push_back({t,r*N+c,0});
        else if(t==4){
            int q,a;assert(bool(sol>>q>>a)&&0<=q&&q<N&&0<=a&&a<N);
            o.push_back({t,r*N+c,q*N+a});
        }else assert(false);
    }
    ifstream rx(argv[3]);int h0,q;assert(bool(rx>>h0>>q)&&h0==h&&q==Q);
    vector<W> goal(h);
    for(auto& w:goal){for(int& x:w)assert(bool(rx>>x)&&0<=x&&x<=Q);assert(accumulate(w.begin(),w.end(),0)==Q);}
    string junk;assert(!(rx>>junk));
    Sim s(move(open));s.play(o,goal,T0,(p-h)*Q);
    cout<<h<<' '<<o.size()<<' '<<p<<' '<<(p-h)*Q<<'\n';
}

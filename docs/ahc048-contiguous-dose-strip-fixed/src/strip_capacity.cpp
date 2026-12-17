#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "strip48.hpp"
using namespace std;
// A proof-of-capacity fixture, not a strategy for choosing recipes.
struct CompactPlate{
    int N=0,K=0,H=0,T=0,D=0,q=0,per=0,bands=0,pours=0,used=0;
    vector<vector<int>> horiz,vert;
    vector<array<int,5>> ops;
    vector<array<uint8_t,20>> recipes;
    vector<int> count,ready;
    vector<bool> awake;
    int donor(int j)const{return 5*((j/per)/2)+((j/per)&1?4:0);}
    int valve(int j)const{return 5*((j/per)/2)+((j/per)&1?3:1);}
    int bus(int j)const{return 5*((j/per)/2)+2;}
    int left(int j)const{return 1+q*(j%per);}
    void pour(int r,int c,int k){ops.push_back({1,r,c,k,0});++pours;}
    void edge(int r,int c,int y,int x){ops.push_back({4,r,c,y,x});}
    void serve(){ops.push_back({2,2,0,0,0});}
    void print() const {
        for(const auto& row:horiz)for(int i=0;i<int(row.size());++i)cout<<row[i]<<(i+1==int(row.size())?'\n':' ');
        for(const auto& row:vert)for(int i=0;i<int(row.size());++i)cout<<row[i]<<(i+1==int(row.size())?'\n':' ');
        for(auto [op,r,c,y,x]:ops){
            cout<<op<<' '<<r<<' '<<c;
            if(op==1)cout<<' '<<y;
            if(op==4)cout<<' '<<y<<' '<<x;
            cout<<'\n';
        }
    }
};
int main(int argc,char**argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc==2);
    CompactPlate p;
    if(!(cin>>p.N>>p.K>>p.H>>p.T>>p.D))return 1;
    p.q=stoi(argv[1]);
    assert(1<p.q&&p.q<p.N&&p.q%3==0&&p.K>=3);
    p.per=(p.N-1)/p.q;p.bands=(p.K+p.per-1)/p.per;
    assert(5*((p.bands+1)/2)>p.N); // not physically supported by the original mirror envelope
    p.recipes.resize(p.H);
    for(int t=0;t<p.H;++t){
        array<int,3> ids={t%p.K,(t+1)%p.K,(t+2)%p.K};
        for(int j=0;j<p.q;++j)p.recipes[t][j]=ids[j/(p.q/3)];
    }
    const auto b=strip48::size_of(p,true,true);
    assert(b.ops<=p.T);
    strip48::emit_moving(p,b,true);
    assert(p.used==p.K);
    p.print();
    cerr<<"q="<<p.q<<" bands="<<p.bands<<" tubes="<<p.K<<" mixed="<<b.mixed<<" ops="<<b.ops<<" pours="<<b.pours<<'\n';
}

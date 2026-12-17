#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "strip_path.hpp"
using namespace std;
// A proof-of-capacity fixture, not a strategy for choosing recipes.
struct CompactPlate{
    int N=0,K=0,H=0,T=0,D=0,q=0,per=0,bands=0,pours=0,used=0;
    vector<vector<int>> horiz,vert;
    vector<array<int,5>> ops;
    vector<vector<uint8_t>> recipes;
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
    assert(2<p.q&&p.q<=p.N*(p.N-1)&&p.K>=3);
    const auto layout=pathdose48::choose_layout(p.N,p.K,p.q);
    assert(int(layout.paths.size())==p.K);
    p.recipes.assign(p.H,vector<uint8_t>(p.q));
    for(int t=0;t<p.H;++t){
        const array<int,3> ids={t%p.K,(t+1)%p.K,(t+2)%p.K};
        const int a=p.q/3,b=(p.q+1)/3;
        for(int j=0;j<p.q;++j)p.recipes[t][j]=ids[j<a?0:(j<a+b?1:2)];
    }
    const auto b=strip48::size_of(p,true,true);
    assert(b.ops<=p.T);
    pathdose48::emit(p,b,layout);
    assert(p.used==p.K);
    p.print();
    cerr<<"q="<<p.q<<" spine="<<layout.spine<<" tubes="<<p.K<<" mixed="<<b.mixed<<" ops="<<b.ops<<" pours="<<b.pours<<'\n';
}

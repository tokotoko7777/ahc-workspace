#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "strip_path.hpp"
using namespace std;
// Only translates a frozen weight ledger into a physical program. Does not choose colors.
struct Plan{
    int N=0,K=0,H=0,T=0,D=0,q=95,pours=0,used=0;
    vector<vector<int>> horiz,vert;
    vector<array<int,5>> ops;
    vector<vector<uint8_t>> recipes;
    vector<int> count,ready;
    vector<bool> awake;
    void pour(int r,int c,int k){ops.push_back({1,r,c,k,0});++pours;}
    void edge(int r,int c,int y,int x){ops.push_back({4,r,c,y,x});}
    void print()const{
        for(const auto& v:horiz)for(int i=0;i<int(v.size());++i)cout<<v[i]<<(i+1==int(v.size())?'\n':' ');
        for(const auto& v:vert)for(int i=0;i<int(v.size());++i)cout<<v[i]<<(i+1==int(v.size())?'\n':' ');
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
    assert(argc==3);
    const string mode=argv[1];const bool base=mode=="base";assert(base||mode=="adj");
    Plan p;
    assert(cin>>p.N>>p.K>>p.H>>p.T>>p.D&&p.N==20&&p.K==4&&p.H==1000);
    ifstream f(argv[2]);assert(f);string l;assert(getline(f,l));
    p.recipes.assign(p.H,vector<uint8_t>(p.q));
    for(int i=0;i<p.H;++i){
        assert(getline(f,l));istringstream s(l);
        int j,type,pure;assert(s>>j>>type>>pure&&j==i&&0<=pure&&pure<p.K);
        if(base)for(int c=0;c<p.K;++c)assert(s>>j&&0<j&&j<=19);
        int at=0;
        for(int c=0;c<p.K;++c){
            int v;assert(s>>v&&v>=0);
            v*=base?5:1;assert(at+v<=p.q);
            while(v--)p.recipes[i][at++]=uint8_t(c);
        }
        if(type){
            assert(at==0);p.recipes[i][0]=255;p.recipes[i][1]=uint8_t(pure);
        }else assert(at==p.q);
    }
    assert(!getline(f,l));
    const auto layout=pathdose48::choose_layout(p.N,p.K,p.q);
    assert(int(layout.paths.size())==p.K);
    const auto size=strip48::size_of(p,true,true);
    assert(size.ops<=p.T);
    pathdose48::emit(p,size,layout);
    p.print();
    cerr<<"q="<<p.q<<" ops="<<size.ops<<" pours="<<size.pours<<" mixed="<<size.mixed
        <<" used="<<p.used<<" spine="<<layout.spine<<'\n';
}

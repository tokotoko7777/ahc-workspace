#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
int main(int argc,char** argv){
    if(argc!=3)return 2;
    ifstream in(argv[1]),out(argv[2]);assert(in&&out);
    int n,m,k;in>>n>>m>>k;
    vector<string> grid(n);for(auto& s:grid)in>>s;
    const int N=n*n;
    vector<array<short,4>> gate(N,{-1,-1,-1,-1});
    vector<int> sw(N,-1);
    int d;assert(out>>d);assert(0<=d&&d<=m);
    for(int z=0;z<d;++z){
       int t,i,j,c;assert(out>>t>>i>>j>>c);assert(0<=t&&t<=1&&0<=c&&c<2*k);
       assert(0<=i&&i<n-(t==0)&&0<=j&&j<n-(t==1));
       const int p=i*n+j,q=p+(t==0?n:1),step=(t==0?2:1);
       assert(gate[p][step]==-1);gate[p][step]=gate[q][(step+2)%4]=c;
    }
    int s;assert(out>>s);assert(0<=s&&s<=N);
    for(int z=0;z<s;++z){
       int i,j,c;assert(out>>i>>j>>c);assert(0<=i&&i<n&&0<=j&&j<n&&0<=c&&c<k);
       int p=i*n+j;assert(sw[p]==-1);sw[p]=c;
    }
    string bad;assert(!(out>>bad));
    const int delta[4]={-n,1,n,-1};
    vector<array<int,4>> dst(N,{-1,-1,-1,-1});
    for(int y=0;y<n;++y)for(int x=0;x<n;++x)if(grid[y][x]=='.'){
       int p=y*n+x;
       for(int r=0;r<4;++r){
          if((r==0&&y==0)||(r==1&&x+1==n)||(r==2&&y+1==n)||(r==3&&x==0))continue;
          int q=p+delta[r];
          if(grid[q/n][q%n]=='.')dst[p][r]=q;
       }
    }
    vector<int> distance(N*(1<<k),-1);
    deque<int> q;q.push_back(0);distance[0]=0;
    int ans=0;
    while(!q.empty()){
       int p=q.front();q.pop_front();int z=p%N,v=p/N;
       if(z==N-1){ans=distance[p];break;}
       auto push=[&](int w){if(distance[w]<0)distance[w]=distance[p]+1,q.push_back(w);};
       if(sw[z]>=0)push((v^(1<<sw[z]))*N+z);
       for(int r=0;r<4;++r)if(dst[z][r]>=0){
           int g=gate[z][r];
           if(g<0||((v>>(g/2))&1)==(g&1))push(v*N+dst[z][r]);
       }
    }
    const auto score=ans?llround(1000000.0L*log2(static_cast<long double>(ans)/n)):1;
    cout<<ans<<' '<<score<<'\n';
}

#pragma GCC optimize("O3")
#include <algorithm>
#include <array>
#include <cassert>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
using namespace std;
int main(int argc,char** argv){
    if(argc<2||argc>3)return 1;
    const int cases=argc==3?stoi(argv[2]):2000;
    if(cases<1||cases>2000)return 2;
    ios::sync_with_stdio(false);cin.tie(nullptr);
    const string root=argv[1];
    for(int idx=0;idx<cases;++idx){
        ostringstream name;name<<setw(4)<<setfill('0')<<idx;
        ifstream in(root+"/in/"+name.str()+".txt"),out(root+"/cases/"+name.str()+"/out.txt");
        int T,H,W,row;
        assert(bool(in>>T>>H>>W>>row)&&T==100&&H==20&&W==20&&0<=row&&row<H);
        constexpr int N=400;const int rootnode=row*W;
        array<vector<int>,N> edges;
        auto join=[&](int a,int b){edges[a].push_back(b);edges[b].push_back(a);};
        for(int axis=0;axis<2;++axis)
            for(int y=0;y<H-(axis==0);++y){
                string word;assert(bool(in>>word)&&int(word.size())==W-(axis==1));
                for(size_t x=0;x<word.size();++x){assert(word[x]=='0'||word[x]=='1');
                    if(word[x]=='0')join(y*W+x,y*W+x+(axis==0?W:1));
                }
            }
        int K;assert(bool(in>>K)&&K>0);
        vector<int> limit(K),done(K);
        long long full=0;
        for(int j=0;j<K;++j){assert(bool(in>>limit[j]>>done[j])&&1<=limit[j]&&limit[j]<done[j]&&done[j]<=T);
            full+=done[j]-limit[j]+1;
        }
        struct Check{int id,v;};
        int k;assert(bool(out>>k)&&0<=k&&k<=K);
        vector<uint8_t> used(K);
        array<vector<Check>,101> plant;
        long long area=0;
        for(int i=0;i<k;++i){
            int id,y,x,P;assert(bool(out>>id>>y>>x>>P)&&1<=id&&id<=K&&0<=y&&y<H&&0<=x&&x<W);
            --id;const int v=y*W+x;assert(!used[id]&&1<=P&&P<=limit[id]);used[id]=1;
            plant[P].push_back({id,v});area+=done[id]-limit[id]+1;
        }
        string no;assert(!(out>>no)&&!(in>>no));
        int on[N],dep[N],todo[N];fill_n(on,N,-1);
        for(int d=1;d<=T;++d){
            // Before planting use distances in the open graph. The shortest
            // path to any target has strictly smaller-distance predecessor
            // nodes, so descending target distance is a valid actual order.
            int n=0;fill_n(dep,N,-1);
            if(on[rootnode]<0){todo[n++]=rootnode;dep[rootnode]=0;}
            for(int i=0;i<n;++i)for(int u:edges[todo[i]])
                if(on[u]<0&&dep[u]<0)dep[u]=1+dep[todo[i]],todo[n++]=u;
            auto& a=plant[d];sort(a.begin(),a.end(),[&](auto u,auto v){return dep[u.v]>dep[v.v];});
            for(auto [id,v]:a){assert(dep[v]>=0&&on[v]<0);on[v]=id;}
            // After planting, BFS includes a due crop only by harvesting it
            // from a reached square. Newly cleared plots extend the frontier.
            n=0;fill_n(dep,N,-1);
            // The entrance is just outside this plot. A harvest due here
            // opens the first edge; an immature crop blocks all access.
            if(on[rootnode]<0||done[on[rootnode]]==d){
                on[rootnode]=-1;todo[n++]=rootnode;dep[rootnode]=0;
            }
            for(int i=0;i<n;++i)for(int u:edges[todo[i]])
                if(dep[u]<0&&(on[u]<0||done[on[u]]==d)){
                    on[u]=-1;dep[u]=0;todo[n++]=u;
                }
            for(int id:on)assert(id<0||done[id]>d);
        }
        for(int id:on)assert(id<0);
        cout<<name.str()<<' '<<25*area<<' '<<k<<' '<<full<<char(10);
    }
}

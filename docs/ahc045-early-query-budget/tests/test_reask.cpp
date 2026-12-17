#define AHC045_UNIT
#include "../src/reask.cpp"
#include <random>
using namespace std;
using namespace iq_reask;
int direct(const vector<array<int,2>>& t,unsigned mask){
    vector<tuple<int,int,int>> e;int p[16];
    for(int i=0;i<int(t.size());++i)if(mask>>i&1u){
        p[i]=i;
        for(int j=0;j<i;++j)if(mask>>j&1u){
            int dx=t[i][0]-t[j][0],dy=t[i][1]-t[j][1],v=dx*dx+dy*dy;
            int d=int(sqrt(double(v)));
            assert(d*d<=v&&v<(d+1)*(d+1));
            e.emplace_back(d,j,i);
        }
    }
    sort(e.begin(),e.end());
    int ans=0;
    auto root=[&](int x){while(x!=p[x])x=p[x];return x;};
    for(auto [w,x,y]:e)if(root(x)!=root(y)){ans+=w;p[root(x)]=root(y);}
    return ans;
}
int main(){
    mt19937 r(813342);
    int checked=0,changed=0,panels=0,trees=0;
    for(int i=0;i<600;++i){
        int n=i%80==1?12:6+r()%5;
        int na=3+r()%(n-5),k=3+r()%6;panels+=k;
        G g(2);P s(k,vector<array<int,2>>(n));
        for(int x=0;x<n;++x){
            g[x>=na].push_back(x);
            for(auto& t:s)for(int j:{0,1})t[x][j]=int(r()%(i%6?10001:4));
        }
        auto a=optimum(0,1,g,s);
        unsigned full=(1u<<n)-1,old=(1u<<na)-1,best=old;
        auto eval=[&](unsigned m){
            int sum=0;
            for(auto& t:s){sum+=direct(t,m)+direct(t,m^full);trees+=2;}
            return sum;
        };
        int before=eval(old),low=before;
        for(unsigned m=1;m<full;++m)if(__builtin_popcount(m)==na){
            ++checked;int w=eval(m);
            if(w<low)best=m,low=w;
        }
        assert(a.mask==best&&a.delta==before-low);
        changed+=best!=old;
    }
    cout<<"600 random two-group fixtures; "<<checked<<" splits; "<<panels<<" shared coordinate panels; "<<trees<<" independent Kruskal trees; "<<changed<<" moved. All complete subsets, prices and tie masks match.\n";
}

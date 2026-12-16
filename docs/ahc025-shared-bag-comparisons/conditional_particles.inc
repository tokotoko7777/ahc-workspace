#ifndef H25_POP
#define H25_POP 0
#endif

namespace particle25 {
using namespace std;
using cert::Set;
void isotonic(vector<double>& z,const vector<int>& ids,const Balancer& B) {
    vector<int> at(ids.size());iota(at.begin(),at.end(),0);
    stable_sort(at.begin(),at.end(),[&](int a,int b){return B.rank[ids[a]]<B.rank[ids[b]];});
    struct Block{double sum;int begin,end;};
    vector<Block> blocks;
    for(int i=0;i<(int)at.size();++i){
        blocks.push_back({max(.00001,z[at[i]]),i,i+1});
        while(blocks.size()>=2) {
            auto R=blocks.back(),L=blocks[blocks.size()-2];
            if(L.sum*(R.end-R.begin)<=R.sum*(L.end-L.begin))break;
            blocks.pop_back();blocks.back()={L.sum+R.sum,L.begin,R.end};
        }
    }
    for(auto p:blocks)for(int j=p.begin;j<p.end;++j)z[at[j]]=p.sum/(p.end-p.begin);
}
vector<Set> generate(Set H,Set L,const Balancer& b,const Moments& m,mt19937 rng,int style){
    const auto ids=(H|L).items();const int n=ids.size();
    if(n<5||n>22)return {};
    vector<vector<double>> V(n,vector<double>(n));
    for(int i=0;i<n;++i)for(int j=0;j<=i;++j){
        double p=.5*(m.C[ids[i]][ids[j]]+m.C[ids[j]][ids[i]]);
        for(int k=0;k<j;++k)p-=V[i][k]*V[j][k];
        if(i==j)V[i][j]=sqrt(max(1.e-8,p));
        else V[i][j]=p/V[j][j];
    }
    normal_distribution<double> normal;
    vector<Set> out;
    auto add=[&](Set p){
        if(!p||p==H||p==L||p==(H|L))return;
        if(find(out.begin(),out.end(),p)==out.end())out.push_back(p);
    };
    const int samples=style==1?3:5;
    for(int t=0;t<samples;++t){
        vector<double> e(n),z(n);
        for(int i=0;i<n;++i)e[i]=normal(rng);
        double W=0.;
        for(int i=0;i<n;++i){
            z[i]=b.w[ids[i]];
            const double fac=t%2?.68:.42;
            for(int j=0;j<=i;++j)z[i]+=fac*V[i][j]*e[j];
            z[i]=max(.00001,z[i]); 
        }
        isotonic(z,ids,b);
        for(double x:z)W+=x;
        const double target=W*.5;
        if(n<=16){
            auto subs=[&](int l,int r){
                vector<pair<double,Set>> s{{0.,{}}};
                for(int i=l;i<r;++i){
                    const int k=s.size();
                    for(int j=0;j<k;++j){auto [p,q]=s[j];s.emplace_back(p+z[i],q|Set::one(ids[i]));}
                }
                return s;
            };
            auto P=subs(0,n/2),Q=subs(n/2,n);
            sort(Q.begin(),Q.end());
            vector<pair<double,Set>> near;
            for(auto [w,p]:P){
                int j=lower_bound(Q.begin(),Q.end(),pair(target-w,Set{}))-Q.begin();
                if(j<int(Q.size()))near.emplace_back(abs(w+Q[j].first-target),p|Q[j].second);
                if(j>0)near.emplace_back(abs(w+Q[j-1].first-target),p|Q[j-1].second);
            }
            const int k=min<int>(5,near.size());
            partial_sort(near.begin(),near.begin()+k,near.end());
            for(int j=0;j<k;++j)add(near[j].second);
        }else{
            Set p=H;
            double cur=0.;
            for(int j=0;j<n;++j)if(p.contains(Set::one(ids[j])))cur+=z[j];
            for(int j=0;j<4;++j){
                double best=abs(cur-target);int x=-1,y=-1;
                for(int i=0;i<n;++i)if(p.contains(Set::one(ids[i])))
                  for(int k=0;k<n;++k)if(!p.contains(Set::one(ids[k]))) {
                    const double s=abs(cur-z[i]+z[k]-target);
                    if(s<best)best=s,x=i,y=k;
                  }
                if(x<0)break;
                p=p.cut(Set::one(ids[x]));p.add(ids[y]);cur+=z[y]-z[x];add(p);
            }
        }
    }
    return out;
}
} // namespace particle25

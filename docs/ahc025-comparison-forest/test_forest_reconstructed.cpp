#define AHC025_CERT_TEST
#include "candidate_reconstructed.cpp"
using namespace forest025;
int main(){
    mt19937 rng(455901);
    int trees=0,checked=0,updates=0;
    long long paths=0;
    double err=0.;
    for(int t=0;t<550;++t){
        int n=3+rng()%6,money=n-1+rng()%n;
        vector<int> ids(n),mass(n);iota(ids.begin(),ids.end(),0);
        iota(mass.begin(),mass.end(),1);shuffle(mass.begin(),mass.end(),rng);
        RankGraph g(n);int questions=0;
        const auto tree=topTree(ids,money,g,[&](int i,int j){++questions;return (mass[i]>mass[j])-(mass[i]<mass[j]);});
        assert(questions<=money);
        for(int i=0;i<n;++i)for(int j=0;j<n;++j){
            int q=g.infer(i,j);assert(q==cert::unknown||q==(mass[i]>mass[j])-(mass[i]<mass[j]));
        }
        int ways=0; vector<int> Q=ids; array<double,10> av{},predict{};
        do {
            ++checked;
            bool ok=true;
            for(int i=0;i<n&&ok;++i)for(int j=0;j<n&&ok;++j)
                if(i!=j&&g.infer(i,j)==1&&Q[i]<Q[j])ok=false;
            if(!ok)continue;
            ++ways;
            for(int i=0;i<n;++i)av[i]+=double(Q[i]+1)/(n+1);
        }while(next_permutation(Q.begin(),Q.end()));
        assert(ways>0);
        const int k=tree.best.size();
        for(int i=0;i<k;++i)predict[tree.best[i]]=double(n-i)/(n+1);
        auto re=[&](auto&& re,int id,double parent)->void{
            const int m=tree.population[id];
            const double x=parent*m/(m+1);predict[id]=x;
            for(int child:tree.child[id])re(re,child,x);
        };
        re(re,tree.root,double(n-k+1)/(n+1));
        for(int i=0;i<n;++i){double e=abs(predict[i]-av[i]/ways);err=max(err,e);assert(e<1.e-11);}
        ++trees;
    }
    for(int tc=0;tc<240;++tc){
        int n=2+rng()%24;
        GroupOrder g(n);vector<int>x(n);
        for(int& q:x)q=rng()%180;
        for(int j=0;j<140;++j){
            int a=rng()%n,b=rng()%(n-1);b+=b>=a;
            int s=(x[a]>x[b])-(x[a]<x[b]);g.learn(a,b,s);
            assert(g.infer(a,b)==s);
            if(j>30&&s&&abs(x[a]-x[b])>1&&rng()%3==0){
                if(s<0)swap(a,b);
                g.inside(a,b);
                int p=x[b],q=x[a];
                x[a]=p+1+rng()%(q-p-1);x[b]=p+1+rng()%(q-p-1);++updates;
            }
            for(int a=0;a<n;++a)for(int b=0;b<n;++b){
                int s=g.infer(a,b);
                assert(s==cert::unknown||s==(x[a]>x[b])-(x[a]<x[b]));++paths;
            }
        }
    }
    cout<<trees<<" tree shapes, "<<checked<<" enumerated permutations, expected-rank max error "<<err<<"; "
        <<updates<<" strict interval replacements and "<<paths<<" exact true-sign checks\n";
}

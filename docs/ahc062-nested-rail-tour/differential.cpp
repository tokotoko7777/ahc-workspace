#define AHC062_TEST
#include "solver.cpp"
int main(){
    mt19937 random(62173296);
    const auto later=Clock::now()+chrono::hours(1);
    long long opts=0,stations=0,buffers=0,treaps=0,positives=0;
    auto moment=[](const vector<int>& p,const vector<int>& x){
        long long s=0;for(int i=0;i<int(p.size());++i)s+=1LL*i*x[p[i]];return s;
    };
    auto check=[&](const Problem& p,const pair<long long,vector<int>>& res){
        const auto& [s,v]=res;
        assert(int(v.size())==p.v&&s==moment(v,p.w));
        vector<bool> seen(p.v);
        for(int i=0;i<p.v;++i){
            int a=v[i];assert(a>=0&&a<p.v&&!seen[a]);
            assert(!i||p.adjacent(v[i-1],a));seen[a]=true;
        }
    };
    for(int L:{4,5}){
        vector<Problem::Key> keys;array<int,5> p{0,1,2,3,4};
        do{
            Problem::Key x=0;for(int i=0;i<L;++i)x|=Problem::Key(p[i])<<(4*i);
            keys.push_back(x);
        }while(next_permutation(p.begin(),p.begin()+L));
        Problem s;auto mm=s.matchings(L);
        for(auto a:keys)for(auto b:keys){
            bool alldiff=true;
            for(int j=0;j<L;++j){
                int x=s.lane(a,j),k=0;while(s.lane(b,k)!=x)++k;
                alldiff&=abs(k-j)<=1;
            }
            assert(s.nb_ok(a,b,L)==alldiff);
            assert(alldiff==any_of(mm.begin(),mm.end(),[&](int m){return s.apply(a,m)==b;}));
            ++opts;
        }
    }
    for(int n:{20,24,40,50,60,80,200}){
        Problem p;p.n=n;p.v=n*n;p.w.resize(p.v);
        iota(p.w.begin(),p.w.end(),1);
        for(int i=0;i<2;++i){
            shuffle(p.w.begin(),p.w.end(),random);
            for(int k:{4,5,6,8,10})if((n%k==0||k==6)&&n>3*k){
                for(int f=0;f<(n==200?(k>5?1:2):8);++f){
                    check(p,p.station_path(k,f,8,later));++stations;
                }
            }
            if(n%5==0)for(int f=0;f<8;++f){
                check(p,p.buffer_path(f,i,later));++buffers;
            }
        }
    }
    for(int t=0;t<220;++t){
        int n=4+random()%100;vector<int> w(n),x(n);iota(x.begin(),x.end(),0);
        for(int& z:w)z=int(random()%80001)-40000;
        shuffle(x.begin(),x.end(),random);
        WeightedSequenceTreap a(x,w),b(x,w);
        for(int j=0;j<800;++j){
            array<int,3> c;
            for(int& k:c)k=random()%(n+1);
            sort(c.begin(),c.end());
            auto [l,m,r]=c;
            auto y=x;
            bool yes, want;
            if(j%2){
                reverse(y.begin()+l,y.begin()+r);
                want=moment(y,w)>moment(x,w);
                bool by_split=b.try_reverse(l,r,[](long long d){return d>0;});
                yes=a.reverse_positive(l,r);
                assert(yes==by_split);
            }else{
                bool rx=random()&1,ry=random()&1;
                if(rx)reverse(y.begin()+l,y.begin()+m);
                if(ry)reverse(y.begin()+m,y.begin()+r);
                rotate(y.begin()+l,y.begin()+m,y.begin()+r);
                want=moment(y,w)>moment(x,w);
                yes=a.replace_positive({l,m,r,rx,ry});
                if(yes)b=WeightedSequenceTreap(y,w);
            }
            assert(yes==want);
            if(yes)x=move(y),++positives;
            assert(a.indexed_sum()==moment(x,w)&&a.order()==x&&b.order()==x);
            int u=random()%n;assert(a.rank(x[u])==u&&a.at(u)==x[u]);++treaps;
        }
    }
    cout<<"perm_pairs="<<opts<<" station_paths="<<stations<<" buffered_paths="<<buffers
        <<" weighted_moves="<<treaps<<" improvements="<<positives<<'\n';
}

#ifndef WB_RPATH
#define WB_RPATH 0
#endif
#ifndef WB_RPATH_LOG
#define WB_RPATH_LOG 0
#endif
namespace rulerpath25 {
using namespace std;using cert::Set;using cert::Book;
struct Bound{
    int k=-1000;
    bool hard=false;
    auto operator<=>(const Bound&)const=default;
};
using Matrix=array<array<Bound,8>,8>;
void close(Matrix& t,int D){
    for(int k=0;k<D;++k)for(int i=0;i<D;++i)if(t[i][k].k>-1000)
        for(int j=0;j<D;++j)if(t[k][j].k>-1000){
            auto a=t[i][k],b=t[k][j];
            t[i][j]=max(t[i][j],Bound{a.k+b.k,a.hard||b.hard});
        }
    for(int i=0;i<D;++i)assert(t[i][i].k==0&&!t[i][i].hard);
}
struct Tape{
    struct Entry{int a,c,va,vc;Bound lo;};
    array<vector<Entry>,100> lines;
    array<Matrix,100> direct,path;
    vector<int> active;
    long long asked=0,captured=0,cached=0,checked=0,contrasts=0,
              newPath=0,atLeastTwo=0,primary=0,confirmed=0,directProof=0;
    void append(int r,int a,int c,int threshold,int actual,const vector<int>& versions){
        assert(a!=c&&0<=r&&r<100);
        auto add=[&](int a,int c,int k,bool strict){
            auto& row=lines[r];
            for(auto& e:row)if(e.a==a&&e.c==c&&e.va==versions[a]&&e.vc==versions[c]){
                e.lo=max(e.lo,Bound{k,strict});return;
            }
            row.push_back({a,c,versions[a],versions[c],{k,strict}});++captured;
        };
        if(actual>=0)add(a,c,threshold,actual>0);
        if(actual<=0)add(c,a,-threshold,actual<0);
    }
    void observe(Set x,Set y,int actual,const vector<Set>& group,const vector<int>& version){
        if(!x||!y)return;
        ++asked;
        const int d=group.size();
        for(int a=0;a<d;++a)for(int c=0;c<d;++c)if(a!=c){
            const Set A=group[a],B=group[c];
            const bool sameA=x==A,sameB=y==B;
            if(!sameA&&!sameB)continue;
            if(sameA&&sameB)continue;
            if(sameA){
                if(y.contains(B)){
                    const Set r=y.cut(B);
                    if(r.size()==1&&r.cut(A)==r)r.each([&](int i){append(i,a,c,1,actual,version);});
                }else if(B.contains(y)){
                    const Set r=B.cut(y);
                    if(r.size()==1)r.each([&](int i){append(i,a,c,-1,actual,version);});
                }
            }else if(sameB){
                if(x.contains(A)){
                    const Set r=x.cut(A);
                    if(r.size()==1&&r.cut(B)==r)r.each([&](int i){append(i,a,c,-1,actual,version);});
                }else if(A.contains(x)){
                    const Set r=A.cut(x);
                    if(r.size()==1)r.each([&](int i){append(i,a,c,1,actual,version);});
                }
            }
        }
    }
    template<class Order>
    void build(const vector<int>& version,const vector<Set>& groups,Order& ord,Book& book,int n) {
        const int d=groups.size();
        active.clear();Matrix plain{};
        for(int a=0;a<d;++a)for(int c=0;c<d;++c){
            int z=a==c?0:ord.infer(a,c);
            if(z==cert::unknown)z=book.infer(groups[a],groups[c]);
            if(z==0||z==1)plain[a][c]={0,z==1};
        }
        close(plain,d);
        for(int r=0;r<n;++r)if(!lines[r].empty()){
            auto& log=lines[r];
            erase_if(log,[&](const auto& e){return e.va!=version[e.a]||e.vc!=version[e.c];});
            if(log.empty())continue;
            Matrix base=plain;
            for(const auto& e:log)base[e.a][e.c]=max(base[e.a][e.c],e.lo);
            direct[r]=base;
            close(base,d);path[r]=base;active.push_back(r);++cached;
        }
    }
    // Prove a positive existing transfer x-y also fits under H-L.
    // Both the old T>0 and the final C>0 are independent exact facts.
    pair<int,int> proof(int a,int c,Set x,Set y,Book& book,bool track){
        if(x.size()>2||!x)return {-1,0};
        if(track)++checked;
        for(int r:active){
            const auto z=path[r][a][c];
            if(z.k<x.size())continue;
            bool ok=true,strict=bool(y);
            const Set ref=Set::one(r);
            x.each([&](int i){
                const int s=book.infer(Set::one(i),ref);
                if(s!=0&&s!=-1)ok=false;
                if(s==-1)strict=true;
            });
            if(!ok||z.k==x.size()&&!z.hard&&!strict)continue;
            const auto d=direct[r][a][c];
            if(d.k>x.size()||d.k==x.size()&&(d.hard||strict)){
                if(track)++directProof;
                // Another ruler may prove a genuinely new path. Retain only
                // if no direct comparator across *any* active ruler suffices.
                return {-2,0};
            }
            int first=r,k=z.k;
            // Check direct evidence in other reference coordinates as well.
            for(int s:active)if(s!=r){
                const auto dz=direct[s][a][c];
                if(dz.k<x.size())continue;
                bool all=true,st=bool(y);
                x.each([&](int i){
                    const int z=book.infer(Set::one(i),Set::one(s));
                    if(z!=0&&z!=-1)all=false;
                    st|=z==-1;
                });
                if(all&&(dz.k>x.size()||dz.hard||st)){
                    if(track)++directProof;return {-2,0};
                }
            }
            if(track){++newPath;atLeastTwo+=k>=2;}
            return {first,k};
        }
        return {-1,0};
    }
};
Tape observed;
} // namespace rulerpath25

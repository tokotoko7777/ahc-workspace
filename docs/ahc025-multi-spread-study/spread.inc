// Independent study: exact reverse-sorted D-vector merging before shared25.
namespace spread025 {
using namespace std;
using cert::Set;
using cert::Book;
using Row=vector<Set>;
int cost(int n){int ans=0;for(int i=2;i<=n;++i)ans+=bit_width(unsigned(i-1));return ans;}
template<class T,class Compare>
void insert(vector<T>& list,T point,Compare cmp){
    int l=0,r=list.size();
    while(l<r){
        int m=(l+r)/2;
        if(cmp(point,list[m])<0)r=m;else l=m+1;
    }
    list.insert(list.begin()+l,std::move(point));
}
void start(Balancer& b,Scale& scale,Book& book,const vector<vector<int>>& ordered,cert::Clock::time_point stop,int mode){
    int n=b.n,d=b.d,k=(n+d-1)/d;
    if(!mode||int(ordered.size())!=n||k<2)return;
    const int upper=cost(k)+cost(k-1)+(k-1)*cost(d);
    int budget=scale.queries,dim=0,orient=0,actual=0,implicit=0;
    if(budget<upper+4||cert::Clock::now()>=stop)return;
    auto compare=[&](Set x,Set y){
        auto v=book.infer(x,y);
        if(v!=cert::unknown){++implicit;return v;}
        ++actual;
        return scale.cmp(x.items(),y.items());
    };
    auto diff=[&](const Row& p,const Row& q){
        ++dim;return compare(p.back()|q.front(),q.back()|p.front());
    };
    auto cmp=[&](Set x,Set y){++orient;return compare(x,y);};
    auto blend=[&](const Row& p,const Row& q){
        Row out;out.reserve(d);
        for(int i=0;i<d;++i)insert(out,p[i]|q[d-1-i],cmp);
        return out;
    };
    vector<Row> rows;
    for(int i=n;i>0;i-=d){
        Row row(d);
        for(int j=0;j<min(i,d);++j)row[d-j-1]=Set::one(ordered[i-1-j][0]);
        if(mode==1)rows.push_back(std::move(row));
        else insert(rows,std::move(row),diff);
    }
    if(mode==1){
        Row v=rows[0];
        for(int i=1;i<k;++i)v=blend(v,rows[i]);
        rows.clear();rows.push_back(std::move(v));
    }else{
        while(rows.size()>=2){
            auto u=std::move(rows.back());rows.pop_back();
            auto v=std::move(rows.back());rows.pop_back();
            insert(rows,blend(u,v),diff);
        }
    }
    assert(rows.size()==1&&actual<=upper&&scale.queries==budget-actual);
    if(mode!=3){
        const auto& final=rows.front();
        fill(b.load.begin(),b.load.end(),0.);
        for(int j=0;j<d;++j){
            assert(final[j]);b.group[j]=final[j].items();
            final[j].each([&](int i){b.where[i]=j;b.load[j]+=b.w[i];});
        }
    }
    cerr<<"Spread "<<upper<<' '<<actual<<' '<<implicit<<' '<<dim<<' '<<orient<<' '<<budget<<"\n";
}
}

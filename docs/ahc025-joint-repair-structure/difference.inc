namespace jdiff25{
using namespace std;
using cert::Set;
struct Obs{int q=0,choices=0,merges=0,exactReuse=0,remaining=0;double estimate=0.;} obs;
struct Node{Set hi,lo;};
double est(Node b,const Moments& model){
    return forest025::sumMean(b.hi,model)-forest025::sumMean(b.lo,model);
}
void run(Balancer& b,Scale& scale,cert::Book& book,Moments& model,int initialReserve,cert::Clock::time_point stop){
    assert(b.d==2);
    vector<Node> z;
    for(int i=0;i<b.n;++i)z.push_back({Set::one(i),{}});
    const int tail=min(scale.queries-(b.n-1),max(1,initialReserve));
    auto exact=[&](Node a,Node c){
        const Set left=a.hi|c.lo,right=a.lo|c.hi;
        assert(bool(left)&&bool(right)&&left.cut(right)==left);
        const int s=book.infer(left,right);
        if(s!=cert::unknown){++obs.exactReuse;return s;}
        ++obs.q;return scale.cmp(left.items(),right.items());
    };
    while(z.size()>1){
        const int n=z.size();
        int range=2;
        if constexpr(J25_DIFF==2||J25_DIFF==4){
            const int slack=scale.queries-(n-1)-max(0,tail);
            const bool affordable=J25_DIFF==2 || slack>=2*(n-2);
            if(affordable&&slack>=4&&(J25_DIFF==2||slack>=4*(n-2)))range=min(n,4);
            else if(affordable&&slack>=2)range=min(n,3);
        }
        vector<pair<double,int>> order;
        for(int i=0;i<n;++i)order.emplace_back(est(z[i],model),i);
        partial_sort(order.begin(),order.begin()+range,order.end(),greater<pair<double,int>>{});
        int a=order[0].second,c=order[1].second;
        int s=1;
        if(scale.queries>0&&cert::Clock::now()<stop){
            if(range==2)s=exact(z[a],z[c]);
            else{
                // Exact maximum and runner-up over only this predicted short
                // list. At most five comparisons for width four (three over
                // the final pair's one comparison, covered by the slack).
                ++obs.choices;
                if(exact(z[a],z[c])<0)swap(a,c);
                for(int j=2;j<range;++j){
                    const int x=order[j].second;
                    if(exact(z[x],z[a])>0){c=a;a=x;}
                    else if(exact(z[x],z[c])>0)c=x;
                }
            }
        }
        if(s<0)swap(a,c);
        Node m{z[a].hi|z[c].lo,z[a].lo|z[c].hi};
        assert(m.hi.cut(m.lo)==m.hi&&bool(m.hi)&&bool(m.lo));
        const int first=min(a,c),last=max(a,c);
        swap(z[last],z.back());z.pop_back();z[first]=m;
        ++obs.merges;
    }
    assert(z.size()==1&&z[0].hi.size()+z[0].lo.size()==b.n);
    obs.estimate=est(z[0],model);obs.remaining=scale.queries;
    b.group[0]=z[0].hi.items();b.group[1]=z[0].lo.items();
    for(int j=0;j<2;++j){
        b.load[j]=0.;
        for(int i:b.group[j])b.where[i]=j,b.load[j]+=max(.0001,model.mean[i]);
    }
}
}

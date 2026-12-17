#define AHC030_TEST
#include "live-strong.cpp"
#include "factor.inc"
#include "predict.inc"
#include <ctime>
struct TapeEngine {
    signatures30::Memo m;
    bool skip=false;
    uint64_t proofs=0,calls=0,cached=0,unneeded=0;
    clock_t millis=0;
    explicit TapeEngine(bool s):skip(s){}
    shared_ptr<const signatures30::Exact> one(Solver& s,const terminal::Component& c) {
        const auto t=clock();
        const auto inf=Clock::time_point::max();
        auto calc=[&]()->shared_ptr<const signatures30::Exact>{
            if(!skip||c.var.size()<7||c.cons.size()<2||c.cons.size()>16)return m.get(s,c,inf);
            unsigned vol=1;
            for(auto q:c.cons){
                const int d=min(q.remaining,popcount(q.variables)-q.remaining)+1;
                if(d<=0||vol>4096u/d)return m.get(s,c,inf);
                vol*=d;
            }
            const auto key=signatures30::cache_key(s,c);
            if(m.table.contains(key)){++cached;return m.get(s,c,inf);}
            ++calls;
            const auto g=factor30::make(s,c);
            const auto z=predict30::nodes(g,AHC030_SIGNATURE_NODES,{4096,75000,inf});
            if(!z.known||z.nodes<=AHC030_SIGNATURE_NODES)return m.get(s,c,inf);
            ++proofs;unneeded+=z.nodes;
            auto a=make_shared<signatures30::Exact>();
            a->vars=c.var;a->nodes=AHC030_SIGNATURE_NODES+1;
            if(m.table.size()>=44)m.table.clear();
            m.table.emplace(key,a);return a;
        };
        auto x=calc();millis+=clock()-t;return x;
    }
};
struct Seen {
    int q=-1;
    bool answer=false;
    terminal::Mask support,possible,certain;
    vector<terminal::Component> comps;
    signatures30::Weight weight;
    vector<terminal::Mask> pool;
};
static Seen next(Solver& s,TapeEngine& e){
    const auto inf=Clock::time_point::max();s.propagate(inf);
    Seen o;
    const int lo=accumulate(s.lower.begin(),s.lower.begin()+s.L,0);
    const int hi=accumulate(s.upper.begin(),s.upper.begin()+s.L,0);
    for(int i=0;i<s.L;++i){o.possible[i]=s.upper[i]>0;o.certain[i]=s.lower[i]>0;}
    if(o.possible==o.certain||lo==s.total||hi==s.total){
        o.answer=true;o.support=hi==s.total?o.possible:o.certain;return o;
    }
    o.comps=terminal::separate(s);
    terminal::Work stats;
    o.weight.resize(s.m);
    const auto before=stats.eliminated;
    o.certain.reset();o.possible.reset();
    bool got=false;
    for(auto& c:o.comps){
        auto z=s.m>=AHC030_SIGNATURE_MIN_M?e.one(s,c):nullptr;
        if(z&&z->complete){
            signatures30::hydrate(s,c,*z,stats,inf,true);
            signatures30::probabilities(s,*z,o.weight);
            got|=c.var.size()>1;
        } else terminal::process(s,c,stats,inf,true);
        o.possible|=c.possible;o.certain|=c.certain;
    }
    for(int i=0;i<s.L;++i)if(s.observed[i]>=0)o.possible[i]=o.certain[i]=s.observed[i]>0;
    if(o.possible==o.certain){o.answer=true;o.support=o.certain;return o;}
    for(auto& x:terminal::assemble(s,o.comps))o.pool.push_back(x.support);
    if(stats.eliminated!=before)s.propagate(inf);
    o.q=s.next_dig();
    if(got){const int i=signatures30::next(s,o.weight,o.certain,o.possible);if(i>=0)o.q=i;}
    return o;
}
static void match(const Solver& a,const Solver& b,const Seen& x,const Seen& y){
    assert(a.observed==b.observed&&a.lower==b.lower&&a.upper==b.upper);
    assert(x.q==y.q&&x.answer==y.answer&&x.support==y.support&&x.possible==y.possible&&x.certain==y.certain);
    assert(x.pool==y.pool&&x.weight==y.weight&&x.comps.size()==y.comps.size());
    for(int i=0;i<int(x.comps.size());++i){
        const auto& p=x.comps[i];const auto& q=y.comps[i];
        assert(p.var==q.var&&p.count==q.count&&p.complete==q.complete&&p.possible==q.possible&&p.certain==q.certain&&p.small==q.small);
        assert(p.cons.size()==q.cons.size());for(int j=0;j<int(p.cons.size());++j)
            assert(tie(p.cons[j].cell,p.cons[j].remaining,p.cons[j].variables)==tie(q.cons[j].cell,q.cons[j].remaining,q.cons[j].variables));
    }
    for(int i=0;i<a.m;++i){
        const auto& p=a.shapes[i];const auto& q=b.shapes[i];
        assert(p.active_count==q.active_count&&p.cover==q.cover&&p.pos.size()==q.pos.size());
        for(int j=0;j<int(p.pos.size());++j)assert(p.pos[j].active==q.pos[j].active);
    }
}
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Solver init;init.read();int n;cin>>n;
    vector<pair<int,int>> tape(n);array<int,Limit> visible;visible.fill(-1);
    for(auto& [p,r]:tape){cin>>p>>r;assert(0<=p&&p<init.L&&visible[p]<0);visible[p]=r;}
    const auto inf=Clock::time_point::max();
    for(int mode=0;mode<2;++mode){
        Solver a=init,b=init;
        TapeEngine x(false),y(true);
        const vector<int> sample{1,2,3,4,6,9,13,18,24,31,40,55,75,105};
        int got=0,replayed=0,answer=0,unknown=-1;
        auto observed=[&](int i,int r){
            assert(a.observed[i]<0&&b.observed[i]<0);
            a.observed[i]=b.observed[i]=r;
            a.propagate(inf);b.propagate(inf);
        };
        for(int j=0;j<(mode?18:n);++j){
            if(!mode){
                observed(tape[j].first,tape[j].second);++replayed;
                if(j+1!=n&&!binary_search(sample.begin(),sample.end(),j+1))continue;
            }
            Seen v,w;
            if(j%2==0){v=next(a,x);w=next(b,y);}else{w=next(b,y);v=next(a,x);}
            match(a,b,v,w);++got;
            if(mode){
                if(v.answer){assert(v.support.any());++answer;break;}
                if(v.q<0||visible[v.q]<0){unknown=v.q;break;}
                observed(v.q,visible[v.q]);++replayed;
            }else answer+=v.answer;
        }
        cout<<mode<<'\t'<<got<<'\t'<<replayed<<'\t'<<answer<<'\t'<<unknown<<'\t'
            <<y.calls<<'\t'<<y.cached<<'\t'<<y.proofs<<'\t'<<y.unneeded<<'\t'<<x.millis<<'\t'<<y.millis<<'\n';
    }
}

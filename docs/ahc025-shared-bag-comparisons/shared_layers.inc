#ifndef H25_POLICY
#define H25_POLICY 0
#endif
#ifndef H25_GORDER
#define H25_GORDER 0
#endif
#ifndef H25_LOG
#define H25_LOG 0
#endif
#ifndef H25_FIXED_MAX
#define H25_FIXED_MAX 0
#endif
#ifndef H25_DIRECT_LIMIT
#define H25_DIRECT_LIMIT 5
#endif
#ifndef H25_HASH
#define H25_HASH 1
#endif
#ifndef H25_REFRESH
#define H25_REFRESH 0
#endif
#ifndef H25_LEGACY_RESTART
#define H25_LEGACY_RESTART 1
#endif
#ifndef H25_CALIB
#define H25_CALIB 0
#endif

#ifndef H25_FASTASK
#define H25_FASTASK 0
#endif
#ifndef H25_PAIR
#define H25_PAIR 0
#endif
#ifndef H25_LADDER
#define H25_LADDER 0
#endif

namespace shared25 {
using namespace std;
using cert::Set;
using cert::Book;
using cert::unknown;
using cert::Clock;
using chain025::Partition;
struct Trace {
    int visits=0, good=0, realized=0, asked=0, oriented=0, formed=0, pool=0, hard=0;
    int shared=0, saved=0, predicted=0, testA=0, testB=0, closed=0, blanks=0, trueGood=0, stop=0;
} stat;
struct Node {Set p; double predicted=0.;};
struct Pool {
    int i=-1,j=-1, stale=0, refreshed=0;
    double yield=-1.;
    int bestProofs=0;
    Set all,H,L;
    vector<Node> node;
    vector<uint64_t> above,below;
    uint64_t T=0,F=0,noT=0,noF=0;
    uint64_t known=0;
    void update(int a,int b,Set H1,Set L1) {
        if(i==a&&j==b&&H==H1&&L==L1)return;
        i=a;j=b;H=H1;L=L1;all=H|L;stale=0;yield=-1.;bestProofs=0;
        node.clear();above.clear();below.clear();
        T=F=noT=noF=known=0;
    }
    int size()const{return node.size();}
};
double total(Set s,const Balancer& b){double z=0.;s.each([&](int i){z+=b.w[i];});return z;}
double var(Set s,Set t,const Moments& m){
    double v=m.noise;
    if(s.size()+t.size()<=13){
        s.each([&](int i){s.each([&](int j){v+=m.C[i][j];});t.each([&](int j){v-=2*m.C[i][j];});});
        t.each([&](int i){t.each([&](int j){v+=m.C[i][j];});});
    }else {s.each([&](int i){v+=m.C[i][i];});t.each([&](int i){v+=m.C[i][i];});}
    return max(1.e-7,v);
}
pair<Set,Set> expression(const Pool& p,int k,int which){
    const Set A=p.node[k].p,B=p.all.cut(A);
    if(which==0) return {p.H.cut(A),A.cut(p.H)};
    return {A.cut(p.L),p.L.cut(A)};
}
void mark(Pool& p,int j,int side,int sign,bool share){
    const uint64_t pivot=1ull<<j;
    uint64_t Z=sign>0?(side==0?p.below[j]:p.above[j]):(side==0?p.above[j]:p.below[j]);
    if(!share)Z=pivot;
    if(side==0){
        if(sign>0){assert(!(p.noT&Z));p.T|=Z;}
        else{assert(!(p.T&Z));p.noT|=Z;}
    }else{
        if(sign>0){assert(!(p.noF&Z));p.F|=Z;}
        else{assert(!(p.F&Z));p.noF|=Z;}
    }
}
void create(Pool& p,const Balancer& b,int h,int l,mt19937& rng,bool rich,bool share,const Moments* posterior=nullptr){
    struct C {Set p;double d;};
    vector<C> v;
    struct SHash {size_t operator()(Set s)const{return cert::EdgeHash::mix(s.low^rotl(s.high,23));}};
    unordered_set<Set,SHash> visited;
    if(H25_HASH)visited.reserve(2*b.n);
    const double half=(b.load[h]+b.load[l])*.5;
    const int limit=rich?35:22;
    auto enter=[&](Set q){
        if(!q||q==p.all||q==p.H||q==p.L)return;
        const double s=total(q,b);
        if(s<half)q=p.all.cut(q);
        if(H25_HASH){if(!visited.insert(q).second)return;}
        else if(any_of(v.begin(),v.end(),[&](auto x){return x.p==q;}))return;
        v.push_back({q,abs(s-half)});
    };
    const bool exactDense=H25_DENSE && posterior && p.all.size()>=6 && p.all.size()<=14;
    if(exactDense){
        auto all=H25_DENSE==2?dense25::generate<false>(p.all.items(),b,*posterior):
                               dense25::generate<true>(p.all.items(),b,*posterior);
        auto run=[&](bool risk,int count){
            auto key=[&](auto x){return risk?tuple(x.risk,x.near,x.p):tuple(x.near,x.risk,x.p);};
            const int k=min<int>(count+2,all.size());
            partial_sort(all.begin(),all.begin()+k,all.end(),[&](auto a,auto b){return key(a)<key(b);});
            int taken=0;
            for(int i=0;i<k&&taken<count;++i){
                const auto q=all[i].p;const int j=v.size();enter(q);taken+=int(v.size())>j;
            }
        };
        run(true,limit*3/4);run(false,limit/3+2);
    }
    if(!exactDense){
    const double target=max(.001,(b.load[h]-b.load[l])*.5);
    for(auto x:chain025::stairs(b,h,l,p.H,target,rng,3))enter(x.a);
    for(auto x:chain025::compound(b,h,l,p.H,target,rng))enter(x.a);
    const auto a=p.H.items(),c=p.L.items();
    struct Fragment{int a,b;double w;};
    vector<Fragment> frag;
    for(int i:a){
        if(a.size()>1){enter(p.H.cut(Set::one(i)));frag.push_back({i,-1,b.w[i]});}
        for(int j:c) {
            enter(p.H.cut(Set::one(i))|Set::one(j));
            frag.push_back({i,j,b.w[i]-b.w[j]});
        }
    }
    if(rich){
        for(int j:c)if(c.size()>1){enter(p.H|Set::one(j));frag.push_back({-1,j,-b.w[j]});}
        sort(frag.begin(),frag.end(),[](auto x,auto y){return tie(x.w,x.a,x.b)<tie(y.w,y.a,y.b);});
        const int k=min<int>(30,frag.size());
        for(int i=0;i<k;++i){
            const auto f=frag[i*(frag.size()-1)/max(1,k-1)];
            const int at=lower_bound(frag.begin(),frag.end(),target-f.w,[](auto x,double v){return x.w<v;})-frag.begin();
            for(int j=max(0,at-3);j<min<int>(frag.size(),at+3);++j){
                const auto g=frag[j];
                if(f.a>=0&&f.a==g.a||f.b>=0&&f.b==g.b)continue;
                auto P=p.H;
                for(int x:{f.a,g.a})if(x>=0)P=P.cut(Set::one(x));
                for(int x:{f.b,g.b})if(x>=0)P.add(x);
                enter(P);
            }
        }
        if(p.all.size()<=18){
            auto x=p.all.items();
            auto subsets=[&](int l,int r){
                vector<pair<double,Set>> s{{0.,{}}};
                for(int j=l;j<r;++j){
                    int k=s.size();
                    for(int i=0;i<k;++i){auto [w,y]=s[i];s.emplace_back(w+b.w[x[j]],y|Set::one(x[j]));}
                }
                return s;
            };
            auto A=subsets(0,x.size()/2),B=subsets(x.size()/2,x.size());
            sort(B.begin(),B.end());
            vector<pair<double,Set>> tmp;
            for(auto [z,P]:A){
                int q=lower_bound(B.begin(),B.end(),pair(half-z,Set{}))-B.begin();
                if(q<int(B.size()))tmp.emplace_back(abs(B[q].first+z-half),P|B[q].second);
                if(q>0)tmp.emplace_back(abs(B[q-1].first+z-half),P|B[q-1].second);
            }
            const int k=min<int>(40,tmp.size());
            partial_sort(tmp.begin(),tmp.begin()+k,tmp.end());
            for(int i=0;i<k;++i)enter(tmp[i].second);
        }
    }
    sort(v.begin(),v.end(),[](auto a,auto b){return tie(a.d,a.p)<tie(b.d,b.p);});
    }
    if(H25_POP&&posterior&&share&&p.all.size()<=22){
        auto samples=particle25::generate(p.H,p.L,b,*posterior,rng,H25_POP);
        for(auto x:samples){
            if(total(x,b)<half)x=p.all.cut(x);
            if(x&&x!=p.all&&x!=p.H&&x!=p.L&&none_of(p.node.begin(),p.node.end(),[&](auto y){return y.p==x;})){
                p.node.push_back({x,abs(total(x,b)-half)});
                if(int(p.node.size())>=limit/3)break;
            }
        }
    }
    if constexpr(H25_LADDER){
        // Reserve part of the tape for order-certified neighbors. Directed
        // replacement uses strict item rank, regardless of the noisy means.
        // The exact subsequent DAG is still constructed from item comparisons.
        if(rich&&share&&v.size()>=3&&p.all.size()>=5&&p.all.size()<=24){
            const int chains=H25_LADDER==2?4:3;
            const int depth=H25_LADDER==2?3:2;
            auto absent=[&](Set s) {
                return s&&s!=p.all&&s!=p.H&&s!=p.L&&
                    none_of(p.node.begin(),p.node.end(),[&](auto x){return x.p==s;});
            };
            for(int j=0;j<min<int>(chains,v.size());++j){
                const auto anchor=v[j].p;
                if(!absent(anchor))continue;
                p.node.push_back({anchor,abs(total(anchor,b)-half)});
                for(int sign:{1,-1}){
                    Set active=anchor;
                    for(int k=0;k<depth&&int(p.node.size())<limit*2/3;++k){
                        auto a=active.items(), c=p.all.cut(active).items();
                        Set best{};double price=1.e50;
                        const double w=total(active,b);
                        for(int ai:a)for(int ci:c){
                            if(sign*(b.rank[ci]-b.rank[ai])<=0)continue;
                            const double score=abs(w+b.w[ci]-b.w[ai]-half);
                            if(score>price)continue;
                            const Set trial=active.cut(Set::one(ai))|Set::one(ci);
                            if(!absent(trial))continue;
                            if(score<price||trial<best){price=score;best=trial;}
                        }
                        if(!best)break;
                        p.node.push_back({best,price});active=best;
                    }
                }
            }
        }
    }
    vector<C> rejected;
    for(auto x:v){
        if((H25_POP||H25_LADDER)&&any_of(p.node.begin(),p.node.end(),[&](auto a){return a.p==x.p;}))continue;
        if(int(p.node.size())>=limit)break;
        if(int(p.node.size())>=limit*2/3&&p.all.size()>10&&
           any_of(p.node.begin(),p.node.end(),[&](auto a){return a.p.cut(x.p).size()+x.p.cut(a.p).size()<=1;})){
            rejected.push_back(x);continue;
        }
        p.node.push_back({x.p,x.d});
    }
    for(auto x:rejected)if(int(p.node.size())<limit)p.node.push_back({x.p,x.d});
    const int n=p.size();
    p.above.resize(n);p.below.resize(n);
    for(int i=0;i<n;++i)p.above[i]=p.below[i]=1ull<<i;
    if(share){
        for(int i=0;i<n;++i)for(int j=i+1;j<n;++j){
            if(chain025::strictly_heavier(p.node[i].p,p.node[j].p,b.rank)){
                p.below[i]|=1ull<<j;p.above[j]|=1ull<<i;
            }else if(chain025::strictly_heavier(p.node[j].p,p.node[i].p,b.rank)){
                p.above[i]|=1ull<<j;p.below[j]|=1ull<<i;
            }
        }
        for(int k=0;k<n;++k)for(int i=0;i<n;++i)if(p.above[i]>>k&1u)p.above[i]|=p.above[k];
        for(int i=0;i<n;++i)for(int j=0;j<n;++j)if(p.above[j]>>i&1u)p.below[i]|=1ull<<j;
    }
    stat.pool+=p.size();++stat.formed;
}
struct Price{
    double merit[64]{}, probT[64]{},probF[64]{}, compareJitter[64]{};
};
Price price(Pool& p,const Balancer& b,const Moments& model,const cert::PositiveParts& parts){
    Price q;
    const auto n=p.size();
    for(int j=0;j<n;++j){
        const auto bit=1ull<<j;
        if((p.noT|p.noF)&bit)continue;
        auto [t1,t2]=expression(p,j,0);
        auto [r1,r2]=expression(p,j,1);
        const double t=total(t1,b)-total(t2,b),r=total(r1,b)-total(r2,b);
        const double st=sqrt(var(t1,t2,model)),sr=sqrt(var(r1,r2,model));
        const int k=p.T&bit?1:unknown,l=p.F&bit?1:unknown;
        q.merit[j]=parts.get(t,st,k,1)*parts.get(r,sr,l,1);
        q.probT[j]=.5+.5*tanh(.79*t/st);
        q.probF[j]=.5+.5*tanh(.79*r/sr);
        q.compareJitter[j]=min(st*st,sr*sr);
    }
    return q;
}
pair<int,int> bestAsk(const Pool& p,Price& pr){
    const int n=p.size();
    const uint64_t active=((1ull<<n)-1)&~(p.noT|p.noF);
    double best=-1.;
    pair<int,int> choose{-1,-1};
    auto value=[&](uint64_t t,uint64_t f,uint64_t omit){
        double v=0.,second=0.;
        uint64_t l=active&~omit;
        for(auto m=l;m;m&=m-1){
            const int j=countr_zero(m),missing=2-int(t>>j&1)-int(f>>j&1);
            const double x=pr.merit[j]*(missing==0?1.:missing==1?.55:.14);
            if(x>v){second=v;v=x;}
            else second=max(second,x);
        }
        return v+.10*second;
    };
    const double initial=value(p.T,p.F,0);
    for(auto m=active;m;m&=m-1){
        const int j=countr_zero(m); const uint64_t bit=1ull<<j;
        for(int side=0;side<2;++side){
            if((side==0?p.T:p.F)&bit)continue;
            const uint64_t yes=side==0?p.below[j]:p.above[j];
            const uint64_t no=side==0?p.above[j]:p.below[j];
            const double v0=value(p.T,p.F,no);
            const double v1=side==0?value(p.T|yes,p.F,0):value(p.T,p.F|yes,0);
            const double prob=side==0?pr.probT[j]:pr.probF[j];
            const double direct=pr.merit[j]*(.08+.12*prob);
            const double s=prob*v1+(1-prob)*v0-initial+direct;
            if(s>best){best=s;choose={j,side};}
        }
    }
    return choose;
}
pair<int,int> bestAskFast(const Pool& p,const Price& q) {
    const auto n=p.size();
    const uint64_t active=((1ull<<n)-1)&~(p.noT|p.noF);
    array<int,64> orig{},idx{};
    int m=0;
    for(auto z=active;z;z&=z-1)orig[m++]=countr_zero(z);
    sort(orig.begin(),orig.begin()+m,[&](int a,int b){
        if(q.merit[a]!=q.merit[b])return q.merit[a]>q.merit[b];
        return a<b;
    });
    for(int i=0;i<m;++i)idx[orig[i]]=i;
    const uint64_t all=(1ull<<m)-1;
    auto translate=[&](uint64_t z){
        uint64_t r=0;
        for(z&=active;z;z&=z-1)r|=1ull<<idx[countr_zero(z)];
        return r;
    };
    const uint64_t T=translate(p.T),F=translate(p.F),single=T^F,both=T&F;
    auto value=[&](uint64_t one,uint64_t two,uint64_t omit){
        const array<uint64_t,3> M{(all&~(one|two|omit)),one&~omit,two&~omit};
        constexpr array<double,3> strength{.14,.55,1.};
        double top=0.,second=0.;
        for(int k=0;k<3;++k){
            for(uint64_t b=M[k];b;){
                const double v=q.merit[orig[countr_zero(b)]]*strength[k];
                if(v>top){second=top;top=v;}else second=max(second,v);
                b&=b-1;if(!b)break;
                const double w=q.merit[orig[countr_zero(b)]]*strength[k];
                if(w>top){second=top;top=w;}else second=max(second,w);
                break;
            }
        }
        return top+.10*second;
    };
    const double initial=value(single,both,0);
    double best=-1.;
    pair<int,int> choose{-1,-1};
    for(auto b=active;b;b&=b-1){
        const int j=countr_zero(b);
        const uint64_t bit=1ull<<idx[j];
        const uint64_t A=translate(p.above[j]),B=translate(p.below[j]);
        for(int side=0;side<2;++side){
            uint64_t from=side?F:T,other=side?T:F;
            if(from&bit)continue;
            const uint64_t yes=side?A:B,no=side?B:A;
            from|=yes;
            const double v0=value(single,both,no),v1=value(from^other,from&other,0);
            const double prob=side?q.probF[j]:q.probT[j];
            const double direct=q.merit[j]*(.08+.12*prob);
            const double s=prob*v1+(1-prob)*v0-initial+direct;
            if(s>best){best=s;choose={j,side};}
        }
    }
    return choose;
}
@INSERT_LOOKAHEAD@
void signedInstall(Balancer& b,int h,int l,Set A,Set B,Set P,Set Q){
    const Set x=A.cut(P), y=P.cut(A);
    cert::trace(h,l,x,y);
    ++cert::stats.legacyMoves; ++stat.realized;
    cert::stats.compound+=x.size()+y.size()>2;
    assert(A&&B&&P&&Q);
    double dt=0.;
    x.each([&](int i){b.where[i]=l;dt+=b.w[i];});
    y.each([&](int i){b.where[i]=h;dt-=b.w[i];});
    b.group[h]=P.items();b.group[l]=Q.items();
    b.load[h]-=dt;b.load[l]+=dt;
    ++b.version[h];++b.version[l];
}
void run(Balancer& b,Scale& scale,Book& book,mt19937& rng,Clock::time_point stop){
    auto& model=*scale.model;
    forest025::GroupOrder order(b.d);
    int go_hits=0,go_asks=0,go_front=0, schedule=0, cachedSchedule=0;
    vector<Pool> pairs(b.d*b.d);
    consistent25::Projector projector;
    auto sync=[&]{
        if constexpr(H25_PROJECT)projector.project(model,book,stop,H25_PROJECT);
        for(int i=0;i<b.n;++i)b.w[i]=max(.0001,model.mean[i]+(H25_PROJECT?projector.trend[i]-projector.lastRaw[i]:0.));
        fill(b.load.begin(),b.load.end(),0.);
        for(int i=0;i<b.n;++i)b.load[b.where[i]]+=b.w[i];
    };
    cert::PositiveParts parts;
    auto ask=[&](Set x,Set y){
        const int z=book.infer(x,y);if(z!=unknown)return pair(z,false);
        if(scale.queries<=0)return pair(unknown,false);
        if constexpr(H25_PROJECT){
            const double prior=consistent25::Projector::sum(x,model.mean)-consistent25::Projector::sum(y,model.mean);
            const double v=total(x,b)-total(y,b);
            const int q=scale.cmp(x.items(),y.items());
            if(q){
                auto& t=projector.stat;++t.eval;t.old+=prior*q>0.;t.repaired+=v*q>0.;t.cross+=(prior>0.)!=(v>0.);
            }
            return pair(q,true);
        }
        return pair(scale.cmp(x.items(),y.items()),true);
    };
    const bool rich=H25_POLICY!=1&&(H25_POLICY!=4||b.d>=3);
    const bool share=H25_POLICY!=3&&H25_POLICY!=4;
    const int total=scale.queries;
    int lastA=-1,lastB=-1,prev=-1;
    for(int it=0;it<4*total+40&&scale.queries>=(H25_POLICY==1?2:1)&&Clock::now()<stop;++it){
        if(H25_FIXED_MAX&&stat.visits>=H25_FIXED_MAX){++stat.stop;break;}
        if(prev!=model.updates){sync();prev=model.updates;}
        int h=rng()%b.d,l=rng()%(b.d-1);l+=l>=h;
        if(it%7==0){
            auto [lo,hi]=minmax_element(b.load.begin(),b.load.end());
            if(lo!=hi){h=hi-b.load.begin();l=lo-b.load.begin();}
        }else if(it%7==1&&lastA>=0)h=lastA,l=lastB;
        else if(it%3==0){
            for(int k=0;k<6;++k){
                int a=rng()%b.d,c=rng()%(b.d-1);c+=c>=a;
                if(abs(b.load[a]-b.load[c])>abs(b.load[h]-b.load[l]))h=a,l=c;
            }
        }
        if(H25_GORDER>=2 && b.d>=4 && it%5==2){
            vector<int> lo,hi;
            for(int a=0;a<b.d;++a){
                bool lower=false,upper=false;
                for(int c=0;c<b.d;++c){
                    int z=order.infer(a,c);
                    lower|=z==1;upper|=z==-1;
                }
                if(!lower)lo.push_back(a);
                if(!upper)hi.push_back(a);
            }
            if(!lo.empty()&&!hi.empty()){
                const int a=hi[rng()%hi.size()],c=lo[rng()%lo.size()];
                if(a!=c){h=a;l=c;++go_front;}
            }
        }
        // Opportunity queue: a live persistent pool with one proven side is
        // cheaper than a fresh two-sided certificate. Never trust it past a bag
        // version change; measured posterior yield is a priority, not a proof.
        if constexpr(H25_PAIR>0){
            if(b.d>=3&&it%7>=2&&it%3!=1){
                int A=-1,B=-1;double score=-1.;
                auto consider=[&](int a,int c){
                    if(a==c)return;
                    if(a>c)swap(a,c);
                    const auto& pp=pairs[a*b.d+c];
                    const bool alive=pp.i==b.version[a]&&pp.j==b.version[c];
                    if(alive&&pp.stale>=4&&(!H25_REFRESH||model.updates-pp.refreshed<H25_REFRESH))return;
                    const double gap=abs(b.load[a]-b.load[c]);
                    // If no candidate tape exists, don't equate an optimistic
                    // signed gap with a confirmed transferable move.
                    double value=(.0001+gap*gap*.16)/(alive?1+pp.stale:1.);
                    const bool measured=alive&&pp.yield>=0.&&!pp.node.empty();
                    if constexpr(H25_PAIR==4) {
                        // Same sampling and RNG as #2; gap-only control.
                    } else if constexpr(H25_PAIR==5){
                        if(measured){
                            const double remaining=pp.bestProofs==0?2.6:pp.bestProofs==1?1.3:.45;
                            value=max(value*.65,pp.yield/(remaining+.65*pp.stale));
                        }
                    } else if constexpr(H25_PAIR==6){
                        if(a!=min(h,l)||c!=max(h,l)){
                            if(!measured||pp.bestProofs<1)return;
                        }
                        if(measured)value=max(value,pp.yield/(pp.bestProofs>=1?1.:2.0)/(1.+pp.stale));
                    } else if(measured){
                        const double bonus=H25_PAIR==2?1.+pp.bestProofs:1.+.35*pp.bestProofs;
                        value=max(value*.4,pp.yield*bonus/(.95+.8*pp.stale));
                    }
                    if(value>score){score=value;A=a;B=c;}
                };
                consider(h,l);
                if(H25_PAIR==3){
                    for(int a=0;a<b.d;++a)for(int c=a+1;c<b.d;++c)consider(a,c);
                }else {
                    const int breadth=H25_PAIR>=2?18:8;
                    for(int k=0;k<breadth;++k){
                        int a=rng()%b.d,c=rng()%(b.d-1);c+=c>=a;consider(a,c);
                    }
                }
                if(A>=0&&(A!=min(h,l)||B!=max(h,l))){
                    h=A;l=B;++schedule;
                    cachedSchedule+=pairs[A*b.d+B].i==b.version[A]&&pairs[A*b.d+B].j==b.version[B];
                }
            }
        }
        if(h==l)continue;
        if(h>l)swap(h,l);
        auto& p=pairs[h*b.d+l];
        Set A=Set::from(b.group[h]),B=Set::from(b.group[l]);
        if(p.i==b.version[h]&&p.j==b.version[l]&&p.stale>=4){
            if(H25_REFRESH&&model.updates-p.refreshed>=H25_REFRESH){
                p.i=-1;p.stale=0;
            }else continue;
        }
        ++stat.visits;
        int di=H25_GORDER?order.infer(h,l):unknown;bool q=false;
        if(di==unknown){tie(di,q)=ask(A,B);if(q){++stat.oriented;if(H25_GORDER)++go_asks;}}
        else if(H25_GORDER)++go_hits;
        if(H25_GORDER&&di!=unknown)order.learn(h,l,di);
        if(!di||di==unknown)continue;
        const int vH=b.version[h],vL=b.version[l];
        if(di<0){swap(A,B);swap(h,l);}
        p.update(vH,vL,A,B);
        if(q){sync();prev=model.updates;}
        if(p.node.empty()){create(p,b,h,l,rng,rich,share,&model);p.refreshed=model.updates;}
        if(p.node.empty()){++p.stale;continue;}
        for(int j=0;j<p.size();++j)for(int side=0;side<2;++side){
            const uint64_t bit=1ull<<j;
            if((p.noT|p.noF)&bit)continue;
            if((side==0?p.T:p.F)&bit)continue;
            const auto [x,y]=expression(p,j,side);
            int s=book.infer(x,y);
            if(s!=unknown)mark(p,j,side,s,share);
        }
        bool moved=false;
        for(int step=0;step<=H25_DIRECT_LIMIT&&Clock::now()<stop;++step) {
            if(prev!=model.updates){sync();prev=model.updates;}
            const auto pr=price(p,b,model,parts);
            if constexpr(H25_PAIR>0){
                p.yield=0.;p.bestProofs=0;
                for(int j=0;j<p.size();++j){
                    const int known=int((p.T>>j)&1)+int((p.F>>j)&1);
                    const double gain=pr.merit[j]*(known==0?.6:known==1?1.:1.5);
                    if(gain>p.yield){p.yield=gain;p.bestProofs=known;}
                }
            }
            const uint64_t choices=p.T&p.F;
            if(choices){
                int best=-1;double score=-1.;
                for(auto v=choices;v;v&=v-1){
                    int j=countr_zero(v);
                    if(pr.merit[j]>score){score=pr.merit[j];best=j;}
                }
                assert(best>=0);++stat.good;
                assert(!((p.noT|p.noF)&(1ull<<best)));
                const Set P=p.node[best].p,Q=p.all.cut(P);
                if(H25_GORDER)order.inside(h,l);
                signedInstall(b,h,l,A,B,P,Q);
                moved=true;lastA=h;lastB=l;
                break;
            }
            if(step==H25_DIRECT_LIMIT||!scale.queries)break;
            auto pr1=pr;
            auto [j,side]=H25_LOOK&&p.size()>=4&&step+1<H25_DIRECT_LIMIT&&scale.queries>=2?
                aheadAsk(p,pr,model,b):H25_FASTASK?bestAskFast(p,pr):bestAsk(p,pr1);
            if(j<0){++stat.blanks;break;}
            auto [x,y]=expression(p,j,side);
            auto [sign,real]=ask(x,y);
            if(sign==unknown)break;
            const auto before=side==0?(p.T|p.noT):(p.F|p.noF);
            mark(p,j,side,sign,share);
            const auto after=side==0?(p.T|p.noT):(p.F|p.noF);
            if(real){++stat.asked;stat.shared+=max(0,popcount(after&~before)-1);}
            else ++stat.saved;
        }
        if(!moved){++p.stale;++stat.closed;}
    }
    if(H25_LOG)cerr<<"H25 remaining="<<scale.queries<<" total="<<total<<" policy="<<H25_POLICY<<" visits="<<stat.visits<<" commits="<<stat.realized<<" physical="<<stat.asked<<" orientation="<<stat.oriented
        <<" pools="<<stat.formed<<" candidates="<<stat.pool<<" shared="<<stat.shared<<" cache="<<stat.saved<<" stalls="<<stat.closed<<" blanks="<<stat.blanks<<" order_hits="<<go_hits<<" order_questions="<<go_asks<<" order_front="<<go_front<<" schedule="<<schedule<<" schedule_cache="<<cachedSchedule<<'\n';
    if(H25_LOG&&H25_PROJECT){auto t=projector.stat;
        cerr<<"H25 project="<<t.fit<<" project_used="<<t.used<<" base_bad="<<t.bad0<<" project_bad="<<t.bad1
            <<" forecast="<<t.eval<<" raw_right="<<t.old<<" repaired_right="<<t.repaired<<" flips="<<t.cross<<'\n';
    }
}
} // namespace shared25

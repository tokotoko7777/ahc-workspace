#ifndef H25_TWOBAG
#define H25_TWOBAG 0
#endif
#ifndef H25_D2_SHARE
#define H25_D2_SHARE 24
#endif

#ifndef H25_D2_FIXED
#define H25_D2_FIXED 0
#endif

#ifndef H25_FASTD2
#define H25_FASTD2 0
#endif

namespace two25{
using namespace std;
using cert::Set;
using cert::Book;
using cert::Clock;
using cert::unknown;
struct Move{Set x,y;double score;int t=unknown,r=unknown;};
struct Bits{int i,j;double gap;};
struct Stats{int attempts=0,found=0,q=0,stale=0,cases=0;} st;
void run(Balancer& b,Scale& s,Book& book,mt19937& rng,Clock::time_point stop,int type){
    assert(b.d==2&&s.model);
    auto& model=*s.model;
    const auto& C=model.C;
    cert::PositiveParts parts;
    int left=0,right=1;
    Set A=Set::from(b.group[left]),B=Set::from(b.group[right]);
    auto ask=[&](Set x,Set y){
        int q=book.infer(x,y);
        if(q!=unknown)return q;
        if(!s.queries||Clock::now()>=stop)return unknown;
        ++st.q;return s.cmp(x.cut(y).items(),y.cut(x).items());
    };
    const int initial=s.queries;
    int failures=0, seen=-1,changed=1;
    vector<Bits> pool;
    struct PriceSlot {Set x,y;double z;int stamp=0,t=0,r=0;};
    auto cache=H25_FASTD2?make_unique<PriceSlot[]>(2048):nullptr;
    int hit=0,miss=0;
    array<double,100> direction{};
    double OldGap=0., gv=0.;
    auto mass=[&](Set x){double v=0.;x.each([&](int i){v+=max(.0001,model.mean[i]);});return v;};
    for(int it=0;it<min(420,2*initial)&&s.queries>0&&Clock::now()<stop;++it){
        if(H25_D2_FIXED&&it>=H25_D2_FIXED)break;
        int ord=ask(A,B);
        if(!ord||ord==unknown)break;
        if(ord<0){swap(A,B);swap(left,right);changed=1;}
        if(changed||seen!=model.updates){
            direction.fill(0.);
            A.each([&](int i){for(int j=0;j<b.n;++j)direction[j]+=C[i][j];});
            B.each([&](int i){for(int j=0;j<b.n;++j)direction[j]-=C[i][j];});
            OldGap=mass(A)-mass(B);
            gv=0.;A.each([&](int i){gv+=direction[i];});B.each([&](int i){gv-=direction[i];});
            if(changed||model.updates>=seen+((type>=2)?3:1)){
                pool.clear();
                A.each([&](int i){
                    if(A.size()>1)pool.push_back({i,-1,model.mean[i]});
                    B.each([&](int j){pool.push_back({i,j,model.mean[i]-model.mean[j]});});
                });
                B.each([&](int j){if(B.size()>1)pool.push_back({-1,j,-model.mean[j]});});
                sort(pool.begin(),pool.end(),[](auto a,auto b){return tie(a.gap,a.i,a.j)<tie(b.gap,b.i,b.j);});
                seen=model.updates;
            }
            changed=0;
        }
        if(pool.empty())break;
        vector<Move> shortlist;
        constexpr int cut=10;
        auto by=[](const Move& a,const Move& b){return a.score>b.score;};
        auto calculate=[&](Set x,Set y){
            if(!x&&!y||(!y&&x==A)||(!x&&y==B))return tuple(-1.,0,0);
            const Set R=A.cut(x),S=B.cut(y);
            int a=book.infer(x,y),c=book.infer(R,S);
            if((a!=unknown&&a!=1)||(c!=unknown&&c!=1))return tuple(-1.,0,0);
            int dearth=(a==unknown)+(c==unknown);
            if(dearth>s.queries)return tuple(-1.,0,0);
            const double net=mass(x)-mass(y);
            double dCov=0.;x.each([&](int i){dCov+=direction[i];});y.each([&](int i){dCov-=direction[i];});
            const double vr=shared25::var(x,y,model);
            const double rem=OldGap-net,rr=max(1.e-7,gv+vr-2*dCov);
            const double P=parts.get(net,sqrt(vr),a,1)*parts.get(rem,sqrt(rr),c,1);
            const double variance=gv+4*(vr-dCov);
            const double cost=(OldGap-2*net)*(OldGap-2*net)+max(1.e-7,variance);
            const double q=P/(.5+dearth)+1.e-8/(1.e-7+cost);
            return tuple(dearth?q:1.e6+P,a,c);
        };
        auto take=[&](Set x,Set y){
            double val;int a,c;
            if constexpr(H25_FASTD2){
                const uint64_t bits=x.low^rotl(x.high,17)^rotl(y.low,34)^rotl(y.high,51);
                auto& slot=cache[cert::EdgeHash::mix(bits)&2047u];
                if(slot.stamp==it+1&&slot.x==x&&slot.y==y){
                    tie(val,a,c)=tuple(slot.z,slot.t,slot.r);++hit;
                }else{
                    tie(val,a,c)=calculate(x,y);
                    slot={x,y,val,it+1,a,c};++miss;
                }
            }else tie(val,a,c)=calculate(x,y);
            if(val<0.)return;
            if(int(shortlist.size())<cut||val>shortlist.front().score){
                if(int(shortlist.size())==cut){pop_heap(shortlist.begin(),shortlist.end(),by);shortlist.pop_back();}
                shortlist.push_back({x,y,val,a,c});push_heap(shortlist.begin(),shortlist.end(),by);
            }
        };
        auto sets=[&](Bits f,Bits g={-1,-1,0.}){
            Set x,y;
            for(int k:{f.i,g.i})if(k>=0)x.add(k);
            for(int k:{f.j,g.j})if(k>=0)y.add(k);
            return pair(x,y);
        };
        const double aim=.5*max(0.,OldGap);
        const int mid=lower_bound(pool.begin(),pool.end(),aim,[](const auto& a,double b){return a.gap<b;})-pool.begin();
        for(int k=max(0,mid-26);k<min<int>(pool.size(),mid+26);++k){auto [x,y]=sets(pool[k]);take(x,y);}
        const int k=min<int>(type>=2?64:33,pool.size());
        for(int j=0;j<k&&Clock::now()<stop;++j){
            const auto f=pool[j%4==0?rng()%pool.size():j*(pool.size()-1)/max(1,k-1)];
            const int j0=lower_bound(pool.begin(),pool.end(),aim-f.gap,[](auto f,double b){return f.gap<b;})-pool.begin();
            for(int i=max(0,j0-4);i<min<int>(pool.size(),j0+5);++i){
                const auto g=pool[i];if(f.i>=0&&f.i==g.i||f.j>=0&&f.j==g.j)continue;
                auto [x,y]=sets(f,g);take(x,y);
            }
            if(type>=2&&j%3==0&&pool.size()>=3){
                const Bits g=pool[rng()%pool.size()];if(f.i>=0&&f.i==g.i||f.j>=0&&f.j==g.j)continue;
                const int at=lower_bound(pool.begin(),pool.end(),aim-f.gap-g.gap,[](auto f,double b){return f.gap<b;})-pool.begin();
                for(int i=max(0,at-2);i<min<int>(pool.size(),at+3);++i){
                    const auto h=pool[i];if(h.i>=0&&(h.i==f.i||h.i==g.i)||h.j>=0&&(h.j==f.j||h.j==g.j))continue;
                    auto [x,y]=sets(f,g);if(h.i>=0)x.add(h.i);if(h.j>=0)y.add(h.j);take(x,y);
                }
            }
        }
        if(shortlist.empty()){
            if(++failures>=8)break;
            continue;
        }
        sort_heap(shortlist.begin(),shortlist.end(),by);
        const auto p=shortlist.front();
        const Set a=A.cut(p.x),c=B.cut(p.y);
        int t=p.t,r=p.r;
        ++st.attempts;
        if(t==unknown&&r==unknown&&mass(p.x)-mass(p.y)>OldGap*.5)r=ask(a,c);
        if(r!=unknown&&r<=0)continue;
        if(t==unknown)t=ask(p.x,p.y);
        if(t!=1)continue;
        if(r==unknown)r=ask(a,c);
        if(r!=1)continue;
        const Set P=a|p.y,Q=c|p.x;
        shared25::signedInstall(b,left,right,A,B,P,Q);
        A=P;B=Q;changed=1;++st.found;failures=0;
    }
    for(int i=0;i<b.n;++i)b.w[i]=max(.0001,model.mean[i]);
    b.load[left]=mass(A);b.load[right]=mass(B);
    if(H25_LOG)cerr<<"H25 two_realized="<<st.found<<" two_questions="<<st.q<<" two_attempt="<<st.attempts<<" two_price_hit="<<hit<<" two_price_miss="<<miss<<'\n';
}
} // namespace two25

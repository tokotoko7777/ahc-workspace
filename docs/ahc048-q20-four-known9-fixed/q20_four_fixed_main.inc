// Q20 support-4 real-format, fixed-work, unsubmitted research entry.
namespace q20fourfixed {
using namespace q20pool;

struct Foot {
    int H=0,V=0,M=0,F=0,B=0,E=0,peak=0,pending=0,reuse=0;
    int left=0,split=0,release=0,low=0,high=0;
};

Foot full_foot(const std::vector<Recipe>& tape,int K){
    Foot f;
    f.H=int(tape.size());
    std::array<int,MaxLanes> volume={};
    std::array<int,20> active={},poured={},supplied={};
    std::bitset<MaxLanes> used;
    active.fill(-1);
    for(const auto& rec:tape){
        valid(rec,K,Q);
        for(int i=0;i<rec.n;++i)supplied[rec.k[i]]+=rec.w[i];
        if(rec.n==1){++f.V;++poured[rec.k[0]];continue;}
        ++f.M;f.F+=(rec.n==4);
        std::array<int,8> slot={},pigment={},amount={};
        int n=0;
        const auto store_draw=[&](int c,int j,int u){
            need(0<=n&&n<8&&0<u&&u<=volume[j],"dry dose capacity");
            pigment[n]=c;slot[n]=j;amount[n++]=u;
        };
        for(int i=0;i<rec.n;++i){
            const int c=rec.k[i];
            int u=rec.w[i],old=active[c];
            if(old>=0){
                need(0<volume[old]&&volume[old]<Q,"dry old lot");
                if(u<=volume[old]){store_draw(c,old,u);continue;}
                store_draw(c,old,volume[old]);u-=volume[old];++f.B;
            }
            int j=0;
            while(j<MaxLanes&&volume[j])++j;
            need(j<MaxLanes,"dry no spare slot");
            f.reuse+=used.test(j);
            used.set(j);volume[j]=Q;active[c]=j;
            ++f.V;++poured[c];
            store_draw(c,j,u);
        }
        const int peak=int(std::count_if(volume.begin(),volume.end(),[](int x){return x>0;}));
        need(peak<=K+rec.n,"dry peak legality");
        f.peak=std::max(f.peak,peak);
        int pending=0;
        for(int d=0;d<n;++d){
            const int j=slot[d],c=pigment[d],u=amount[d],r=volume[j];
            int coarse=r/2;
            if(u%2){
                ++pending;
                if(r%2)++f.release;
                else {f.split+=4+(coarse>1);--coarse;}
            }
            const int part=u/2;
            need(0<u&&u<=r&&part<=coarse,"dry component amount");
            if(part){++pending;f.left+=1+(part<coarse);}
            volume[j]-=u;
            if(!volume[j]){
                ++f.E;
                if(active[c]==j)active[c]=-1;
            }
        }
        need(pending<=14,"dry pending upper");
        f.pending=std::max(f.pending,pending);
    }
    for(int c=0;c<K;++c){
        const int remain=active[c]>=0?volume[active[c]]:0;
        need(Q*poured[c]==supplied[c]+remain&&0<=remain&&remain<Q,"dry per-color supply");
    }
    f.low=f.H+f.V+f.left+f.split+f.release;
    f.high=f.low+3*f.reuse;
    need(f.H<=f.V&&f.V-f.H<K&&f.B<=f.E&&f.E<=f.M&&f.reuse<=f.E,"dry whole tape");
    return f;
}

int pending_high(const Finished& f){
    int z=0;
    for(const auto& t:f.trace)if(t.attach>=0)z=std::max(z,t.serve-t.attach);
    return z;
}
void check_exact(const Foot& f,const Finished& x,int T){
    const auto& m=x.m;
    need(x.H==f.H&&x.V==f.V&&m.mixed==f.M&&m.four==f.F&&m.w==f.B&&m.retired==f.E&&
         m.peak==f.peak&&m.reload==f.reuse&&m.left==f.left&&m.split==f.split&&m.release==f.release&&
         pending_high(x)==f.pending&&m.reset>=0&&x.O==f.low+m.reset&&
         x.O<=f.high&&x.O<=T&&x.O<=x.conservative_O&&m.pad==0,"dry prediction vs exact walls");
}
I64 squared_four(const std::vector<V>& p,V y,const Recipe& r){
    V z=y*(-Q);
    for(int i=0;i<r.n;++i)z=z+p[r.k[i]]*r.w[i];
    return dot(z,z);
}
constexpr I64 RootScale=1000000000000LL;
struct Roots {I128 low=0,hi=0;};
Roots roots_of(I64 squared){
    const U128 test=U128(squared)*RootScale*RootScale;
    U64 lo=0,hi=U64(1)<<63;
    need(U128(hi)*hi>test,"sqrt domain");
    while(hi-lo>1){
        const U64 m=lo+(hi-lo)/2;
        if(U128(m)*m<=test)lo=m;else hi=m;
    }
    return {I128(lo),I128(lo)+(U128(lo)*lo!=test)};
}
std::pair<I64,I64> full_cost(Roots r,int H,int V0,int D){
    constexpr I64 d=200*RootScale;
    const I64 mat=1+I64(D)*(V0-H);
    return {mat+I64((r.low+d/2)/d),mat+I64((r.hi+d/2-(r.low!=r.hi))/d)};
}
U64 fnv_board(const std::string& s) {
    U64 f=14695981039346656037ULL;
    for(unsigned char ch:s){f^=ch;f*=1099511628211ULL;}
    return f;
}

struct Proposal {
    int i;I64 orig;
    Pick answer;
    std::size_t catalogue=0;
    FourCounts work;
    U64 bound=0;
};
struct Try {
    int p=0,changes=0;
    const char* reason="empty";
    Foot foot;
    std::pair<I64,I64> cost={-1,-1};
    int O=-1,reset=-1;
    U64 fnv=0,draw=0;
    Budget::CapEvidence cap;
};
void try_line(const Try& a){
    const auto& f=a.foot;
    const auto& x=a.cap;
    std::cerr<<"TRY4 prefix="<<a.p<<" changes="<<a.changes<<" reason="<<a.reason
             <<" V="<<f.V<<" M="<<f.M<<" F="<<f.F<<" B="<<f.B<<" E="<<f.E
             <<" peak="<<f.peak<<" pending="<<f.pending<<" reuse="<<f.reuse
             <<" left="<<f.left<<" split="<<f.split<<" release="<<f.release
             <<" lower="<<f.low<<" upper="<<f.high<<" cost_lo="<<a.cost.first
             <<" cost_hi="<<a.cost.second<<" exact_O="<<a.O<<" reset="<<a.reset
             <<" board_fnv="<<a.fnv<<" draw="<<a.draw
             <<" cap_opcode="<<x.opcode<<" cap_wall="<<x.wall<<" cap_cell="<<x.cell
             <<" cap_O="<<x.ops<<" cap_H="<<x.served<<" cap_V="<<x.poured
             <<" cap_left="<<x.left<<" cap_split="<<x.split<<" cap_release="<<x.release
             <<" cap_reset="<<x.reset<<" cap_wraps="<<x.reserved_wraps
             <<" cap_visits="<<x.reserved_visits<<'\n';
}
void print_recipe4(const Recipe& r){
    std::cerr<<' '<<r.n;
    for(int j=0;j<r.n;++j)std::cerr<<' '<<r.k[j]<<' '<<r.w[j];
}
int run(int argc,char** argv){
    need(argc==3&&std::string_view(argv[1])=="--max-cups","usage: q20_four_fixed --max-cups 0|64|256");
    const std::string_view m=argv[2];
    need(m=="0"||m=="64"||m=="256","only frozen arm caps");
    const int max_cups=m=="0"?0:m=="64"?64:256;
    int n=0,K=0,H=0,T=0,D=0;
    need(bool(std::cin>>n>>K>>H>>T>>D)&&n==20&&1<=K&&K<=20&&
         1<=H&&H<=1000&&2*H<=T&&T<=64000&&10<=D&&D<=10000,"fixed scoreboard input domain");
    std::vector<V> p(K),y(H);
    for(auto& a:p)a=q20fixed::texel();
    for(auto& a:y)a=q20fixed::texel();
    std::string extra;
    need(!(std::cin>>extra),"excess input");
    Budget pure_budget;
    const Finished pure_result=render(direct_tape(p,y),K,T,MaxLanes,pure_budget,0);
    Outcome old;
    std::vector<Recipe> base_tape;
    std::string_view state="baseline_unavailable";
    try{
        base_tape=nearest_tape(p,y,20,old.b,old.s);
        old.raw=render(base_tape,K,T,MaxLanes,old.b,0);
        check_exact(full_foot(base_tape,K),*old.raw,T);
        old.status="complete";
    }catch(const Unavailable& e){
        old.raw.reset();old.status=e.reason;
    }catch(const std::runtime_error&){
        old.raw.reset();old.status="candidate_invalid";
    }
    const auto& base=chosen(old,pure_result);
    std::pair<I64,I64> base_cost={-1,-1},best_cost={-1,-1};
    std::vector<Proposal> props;
    std::vector<Try> tried;
    Counts dot_work;Budget four_work;
    std::optional<Finished> best_result;
    int best_prefix=0,best_changes=0;
    if(old.raw){
        state="retained";
        try{
            std::vector<int> order(H);
            std::iota(order.begin(),order.end(),0);
            std::vector<I64> d3(H);
            std::vector<Roots> orig(H);
            Roots total;
            for(int i=0;i<H;++i){
                d3[i]=squared_four(p,y[i],base_tape[i]);orig[i]=roots_of(d3[i]);
                total.low+=orig[i].low;total.hi+=orig[i].hi;
            }
            base_cost=best_cost=full_cost(total,H,base.V,D);
            std::sort(order.begin(),order.end(),[&](int a,int b){return std::pair{-d3[a],a}<std::pair{-d3[b],b};});
            for(int r=0;r<std::min(max_cups,H)&&d3[order[r]]>0;++r){
                const int i=order[r];auto cat=local4(p,y[i],base_tape[i]);
                FourCounts c;const auto prev=dot_work.bound_value;
                const auto x=nearest4(p,y[i],{d3[i],base_tape[i]},cat,four_work,dot_work,c);
                props.push_back({i,d3[i],x,cat.size(),c,dot_work.bound_value-prev});
            }

            // Ascending powers of two plus the last actual checked prefix if truncated.
            // All packages are compared to the immutable three-color reference, not last accepted.
            std::vector<int> schedule;
            if(!props.empty()){
                for(int j=1;j<int(props.size());j*=2)schedule.push_back(j);
                schedule.push_back(int(props.size()));
            }
            auto trial_tape=base_tape;
            int next=0,changes=0,seen=0;
            for(int cap0:schedule){
                Try tr;tr.p=cap0;
                while(next<cap0){
                    const auto& x=props[next++];
                    if(x.answer.d>=x.orig)continue;
                    need(x.answer.rec.n==4,"unchanged old support");
                    trial_tape[x.i]=x.answer.rec;
                    const auto to=roots_of(x.answer.d);
                    total.low+=to.low-orig[x.i].low;total.hi+=to.hi-orig[x.i].hi;
                    ++changes;
                }
                tr.changes=changes;
                if(changes==seen){tr.reason=changes?"duplicate":"empty";tried.push_back(tr);continue;}
                seen=changes;
                tr.foot=full_foot(trial_tape,K);
                need(tr.foot.F==changes,"unproposed four support");
                tr.cost=full_cost(total,H,tr.foot.V,D);
                if(tr.foot.low>T)tr.reason="coarse_over_T";
                else if(base_cost.first!=base_cost.second||tr.cost.first!=tr.cost.second)
                    tr.reason="ambiguous_round";
                else if(tr.cost.first>=base_cost.first)tr.reason="not_strict";
                else {
                    Budget work;
                    std::optional<Finished> fresh;
                    try{
                        fresh=render(trial_tape,K,T,MaxLanes,work,0);
                    }catch(const Unavailable& e){
                        need(e.reason=="operation_cap"&&tr.foot.high>T&&work.cap.ops==T,"inconsistent operation cut");
                        tr.reason="exact_over_T";tr.cap=work.cap;
                    }
                    tr.draw=work.ticks[Draw];
                    if(fresh){
                        check_exact(tr.foot,*fresh,T);
                        tr.reason="exact_complete";tr.O=fresh->O;tr.reset=fresh->m.reset;
                        tr.fnv=fnv_board(fresh->bytes);
                        if(tr.cost.first<best_cost.first){
                            best_cost=tr.cost;best_prefix=cap0;best_changes=changes;
                            best_result=std::move(fresh);
                        }
                    }
                }
                tried.push_back(tr);
            }
            if(best_result)state="selected";
            else if(!changes)state="no_strict_colour";
        }catch(const std::exception&){
            state="candidate_integrity_guard";
            best_result.reset();best_cost=base_cost;best_prefix=best_changes=0;
        }
    }
    const auto& final=best_result?*best_result:base;
    need(final.H==H&&final.O<=T&&final.m.pad==0,"only complete safe output");
    std::cout<<final.bytes;
    q20fixed::audit_trace(final,old,20,K,T,D);
    std::cerr<<"FOUR_FIXED state="<<state<<" requested="<<max_cups<<" searched="<<props.size()
             <<" prefix="<<best_prefix<<" changes="<<best_changes<<" rounds="<<tried.size()
             <<" base_fnv="<<fnv_board(base.bytes)<<" final_fnv="<<fnv_board(final.bytes)
             <<" base_V="<<base.V<<" base_O="<<base.O<<" base_lo="<<base_cost.first<<" base_hi="<<base_cost.second
             <<" final_lo="<<best_cost.first<<" final_hi="<<best_cost.second
             <<" probe_mix="<<four_work.ticks[Mix]<<" poly="<<dot_work.bound_value
             <<" clock_probes=0"<<'\n';
    for(int i=0;i<int(base.trace.size());++i){
        std::cerr<<"BASECUP4 "<<i;print_recipe4(base.trace[i].recipe);std::cerr<<'\n';
    }
    for(int j=0;j<int(props.size());++j){
        const auto& x=props[j];
        std::cerr<<"PROBE4 "<<j<<' '<<x.i<<' '<<x.orig<<' '<<x.answer.d<<' '
                 <<x.catalogue<<' '<<x.work.quads<<' '<<x.work.lines<<' '<<x.work.points<<' '<<x.bound;
        print_recipe4(x.answer.rec);std::cerr<<'\n';
    }
    for(const auto& a:tried)try_line(a);
    return 0;
}
} // namespace q20fourfixed

int main(int argc,char** argv) try {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    return q20fourfixed::run(argc,argv);
} catch(const q20pool::Unavailable& e){
    std::cerr<<"Q20_FOUR_FIXED_ERROR no finished legal fallback: "<<e.reason<<'\n';
    return 2;
} catch(const std::exception& e){
    std::cerr<<"Q20_FOUR_FIXED_ERROR "<<e.what()<<'\n';
    return 2;
}

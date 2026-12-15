    struct FState {
        std::array<uint8_t,256> food,body,loc,col;
        uint64_t bh=0,fh=0;
        uint16_t time=0;
        uint8_t k=0,p=0,h=0,e=0;
        uint8_t at(int i)const{return body[uint8_t(h+i)];}
        int len()const{return k;}
        int head()const{return at(0);}
    };
    struct CompactSearch {
        const Problem& z;
        static constexpr uint64_t poly=13787848793156543929ULL;
        std::array<uint64_t,257> pow{};
        std::array<std::array<uint64_t,8>,256> zz{};
        struct Step{int prev=-1;std::string op;};
        struct Child{FState s;int trace;double value;uint64_t seal;};
        std::vector<Step> ledger;
        int incumbent;
        std::string best;
        long long states=0,repairs=0,repair_wins=0,escaped=0,children=0,passes=0,recoveries=0,recovered=0;
        static uint64_t mix(uint64_t x){
            x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;x=(x^(x>>27))*0x94d049bb133111ebULL;
            return x^(x>>31);
        }
        CompactSearch(const Problem& p,int sc,std::string ops):z(p),incumbent(sc),best(std::move(ops)){
            pow[0]=1;for(int k=1;k<=256;++k)pow[k]=pow[k-1]*poly;
            for(int i=0;i<z.n*z.n;++i)for(int c=1;c<=z.c;++c)zz[i][c]=mix(4792123+17*i+c);
            ledger.reserve(60000);
        }
        FState root()const{
            FState s{};s.k=s.p=5;
            for(int i=0;i<z.n*z.n;++i){
                int v=z.initial.food[i];s.food[i]=v;s.fh^=zz[i][v];s.loc[i]=0;
            }
            for(int i=0;i<5;++i){
                const int x=(4-i)*z.n;s.body[i]=x;s.loc[x]=i;s.col[i]=1;
                s.bh+=uint64_t(1+x)*pow[i];
            }
            return s;
        }
        bool apply(FState& s,int d)const{
            const int x=z.adj[s.head()][d];
            if(x<0||x==s.at(1))return false;
            const int old=s.k,slot=s.loc[x],depth=uint8_t(slot-s.h);
            const int color=s.food[x],h=uint8_t(s.h-1);
            s.bh=s.bh*poly+1+x;
            if(color){
                s.col[s.k]=color;s.e+=(color!=z.goal[s.k]);
                if(s.p==s.k&&color==z.goal[s.k])++s.p;
                ++s.k;s.food[x]=0;s.fh^=zz[x][color];
            }else s.bh-=(uint64_t(s.at(old-1))+1)*pow[old];
            const bool bite=!color&&depth+2<old&&s.body[slot]==x;
            s.h=h;s.body[h]=x;s.loc[x]=h;
            if(bite){
                for(int i=depth+2;i<old;++i){
                    const int a=s.at(i),c=s.col[i];
                    s.fh^=zz[a][s.food[a]]^zz[a][c];
                    s.food[a]=c;s.bh-=(uint64_t(a)+1)*pow[i];s.e-=(c!=z.goal[i]);
                }
                s.k=depth+2;s.p=std::min(s.p,s.k);
            }
            ++s.time;
            return true;
        }
        int cost(const FState& s)const{return s.time+10000*(s.e+2*(z.m-int(s.k)));}
        uint64_t seal(const FState& s)const{
            uint64_t h=mix(s.bh+14712*s.k)^(s.fh+2171*s.p+78921*s.e);
            for(int i=s.p;i<s.k;++i)h^=mix(82117+17*i+s.col[i]);
            return h;
        }
        void record(const FState& s,int from,const std::string& tail={}){
            int r=cost(s);
            if(r>=incumbent)return;
            incumbent=r;
            best.clear();
            auto add=[&](const std::string& x){
                for(auto i=x.rbegin();i!=x.rend();++i)best+=letters[*i];
            };
            add(tail);
            for(int p=from;p>=0;p=ledger[p].prev)add(ledger[p].op);
            std::reverse(best.begin(),best.end());
            assert(best.size()==s.time);
        }
        struct Route{FState s;std::string op;double q;};
        std::array<uint8_t,256> release_time(const FState& s)const{
            std::array<uint8_t,256> r{};
            for(int i=s.k-1;i>=0;--i)r[s.at(i)]=s.k-i;
            return r;
        }
        int taxi(int a,int b)const{return std::abs(a/z.n-b/z.n)+std::abs(a%z.n-b%z.n);}
        // A cheap exact no-cut static BFS for access, or a short fallback to
        // nearest food. Occupied tail cells are allowed only after release.
        std::string nearest(const FState& s,int wanted,int rot,bool fallback,int* remaining=nullptr)const{
            const auto rel=release_time(s);
            std::array<int16_t,256> par;par.fill(-2);
            std::array<uint8_t,256> dir,q;
            int i=0,end=1,reach=0,second=-1,h=s.head();
            q[0]=h;par[h]=-1;
            for(;i<end;++i){
                const int at=q[i];
                for(int j=0;j<4;++j){
                    const int d=(j+rot)&3,x=z.adj[at][d];
                    if(x<0||par[x]!=-2||rel[x]>1||(i==0&&x==s.at(1)))continue;
                    par[x]=at;dir[x]=d;
                    if(s.food[x]){
                        if(s.food[x]==wanted||wanted<0){
                            std::string out;
                            for(int t=x;par[t]>=0;t=par[t])out.push_back(dir[t]);
                            std::reverse(out.begin(),out.end());
                            if(remaining)*remaining=end;return out;
                        }
                        if(second<0)second=x;
                    }else q[end++]=x;
                }
            }
            if(remaining)*remaining=end;
            if(!fallback||second<0)return {};
            std::string out;
            for(int t=second;par[t]>=0;t=par[t])out.push_back(dir[t]);
            std::reverse(out.begin(),out.end());return out;
        }
        double rank(const FState& s,int rot)const{
            if(s.k==z.m)return s.time;
            int space=0;
            const auto p=nearest(s,z.goal[s.k],rot,false,&space);
            const double scarcity=p.empty()?5.5+.08*(30-std::min(30,space)):.43*p.size();
            return s.time+scarcity-.027*std::min(40,space);
        }
        void target(const FState& start,int rot,int limit,int maxout,std::vector<Route>& out,bool time_search,bool per_direction,bool allow_other=false){
            if(start.k>=z.m)return;
            const auto rel=release_time(start);
            constexpr int LIMIT=20;
            const int wanted=z.goal[start.k];
            struct Prev{int16_t p;uint16_t key;uint8_t cell,depth,dir;};
            std::array<int16_t,(LIMIT+1)*1024> seen;
            const int dim=time_search?1024*(limit+1):1024;
            std::fill_n(seen.begin(),dim,-1);
            std::array<Prev,(LIMIT+1)*1024> queue;
            int size=1,head=0,first=-1;
            queue[0]={-1,0,uint8_t(start.head()),0,0};
            std::array<uint8_t,256> ends{};
            while(head<size&&int(out.size())<maxout){
                const Prev a=queue[head];
                if(a.depth>=limit|| (first>=0&&a.depth>=first+3))break;
                for(int j=0;j<4;++j){
                    const int d=(rot+j)&3,x=z.adj[a.cell][d],step=a.depth+1;
                    if(x<0||rel[x]>(time_search?step:1)||(head==0?x==start.at(1):d==(a.dir^1)))continue;
                    const int f=start.food[x];
                    if(f&&f!=wanted&&!allow_other)continue;
                    const int key=(time_search?step*1024:0)+x*4+d;
                    if(seen[key]>=0)continue;
                    seen[key]=size;
                    if(f){
                        const int mask=per_direction?1u<<d:15;
                        if(ends[x]&mask)continue;
                        std::string op(1,char(d));
                        for(int p=head;p>0;p=queue[p].p)op.push_back(queue[p].dir);
                        std::reverse(op.begin(),op.end());
                        FState s=start;
                        bool ok=true;
                        for(int y:op)if(!apply(s,y)||s.k<start.k){ok=false;break;}
                        if(ok&&s.k==start.k+1&&(f==wanted||allow_other)){
                            if(first<0)first=step;
                            ends[x]|=mask;out.push_back({s,std::move(op),rank(s,rot)});
                            if(int(out.size())>=maxout)break;
                        }
                    }else queue[size++]={int16_t(head),uint16_t(key),uint8_t(x),uint8_t(step),uint8_t(d)};
                }
                ++head;
            }
            states+=head;
        }
        void repair(const FState& s,int rot,std::vector<Route>& answers,int budget){
            ++repairs;const int pref=s.p,wanted=z.goal[s.p];
            struct Part{FState s;std::string moves;int merit;uint64_t h;};
            std::vector<Part> current{{s,{},0,seal(s)}},next;
            std::unordered_set<uint64_t> seen;
            int good=0;
            for(int depth=1;depth<=budget;++depth){
                for(const auto& a:current)for(int k=0;k<4;++k){
                    int d=(rot+k)&3;
                    FState b=a.s;
                    if(!apply(b,d)||b.p<pref||b.k>pref+3)continue;
                    uint64_t h=seal(b)+(b.p==pref&&b.fh==s.fh?231:0);
                    if(!seen.insert(h).second)continue;
                    auto ops=a.moves;ops+=char(d);
                    if(b.k==pref&&b.fh!=s.fh){
                        std::vector<Route> successors;
                        target(b,rot,12,3,successors,false,true);
                        for(auto &r:successors){r.op=ops+r.op;answers.push_back(std::move(r));}
                        if(!successors.empty()){++good;if(answers.size()>=8)break;}
                    }
                    if(b.k==pref+1&&b.p==b.k){
                        ++good;answers.push_back({b,std::move(ops),rank(b,rot)});continue;
                    }
                    int distance=100;
                    for(int x=0;x<z.n*z.n;++x)if(b.food[x]==wanted)distance=std::min(distance,taxi(x,b.head()));
                    int merit=7*distance+3*(b.k-pref);
                    if(b.fh!=s.fh&&b.k==pref)merit-=16;
                    next.push_back({b,std::move(ops),merit,h});
                }
                if(good>=3||next.empty()||answers.size()>=8)break;
                auto cmp=[](const Part& a,const Part& b){return a.merit!=b.merit?a.merit<b.merit:a.h<b.h;};
                if(next.size()>15){std::nth_element(next.begin(),next.begin()+15,next.end(),cmp);next.resize(15);}
                next.swap(current);next.clear();
            }
            escaped+=good>0;
        }
        void mend(const FState& s,int rot,std::vector<Route>& out,int repair_depth){
            ++recoveries;
            std::vector<Route> first;
            repair(s,rot,first,repair_depth);
            int count=0;
            for(auto& r:first){
                if(r.s.k!=s.k||r.s.e>=s.e)continue;
                std::vector<Route> second;
                target(r.s,rot,16,4,second,false,true);
                if(second.empty())target(r.s,rot,14,3,second,true,true);
                for(auto& x:second){
                    x.op=r.op+x.op;out.push_back(std::move(x));++count;
                }
                if(count>=8)break;
            }
            recovered+=(count>0);
        }
        void fast_tail(FState s,int trace,RNG& rnd,int mode,Clock::time_point limit,int cap=1400){
            std::string tail;
            int stall=0,low=cost(s);
            for(int i=0;i<cap&&s.k<z.m&&stall<120;++i){
                if(!(i&31)&&Clock::now()>=limit)break;
                const int d=rnd.next()%4;
                auto p=nearest(s,z.goal[s.k],d,true);
                if(p.empty()){
                    // A cut is legal here; only a bounds check or reverse
                    // is illegal. Evaluate immediate fallback on copied state.
                    int val=1<<30,q=-1;
                    for(int j=0;j<4;++j){
                        FState ss=s;int a=(j+d)&3;
                        if(!apply(ss,a))continue;
                        int sc=cost(ss)+rnd.next()%9000;
                        if(sc<val)val=sc,q=a;
                    }
                    if(q<0)break;
                    p.push_back(char(q));
                }
                for(int a:p){
                    if(!apply(s,a))break;
                    tail+=char(a);++stall;
                    if(cost(s)<low)low=cost(s),stall=0;
                    record(s,trace,tail);
                }
            }
        }
        struct Pivot{FState s;std::string prefix;};
        std::vector<Pivot> pivots(const std::string& input,int deep=false)const{
            FState s=root();std::vector<Pivot> q;
            std::string op;
            int best=5;
            for(char c:input){
                const int d=c=='U'?0:c=='D'?1:c=='L'?2:3;
                int prev=s.k;apply(s,d);op+=char(d);
                if(s.k>prev&&s.k==s.p&&s.p>best){
                    best=s.p;
                    q.push_back({s,op});
                }
            }
            if(q.size()>size_t(deep?10:6))q.erase(q.begin(),q.end()-(deep?10:6));
            return q;
        }

        void beam(int width,int strategy,int repair_depth,Clock::time_point deadline,RNG& rng,const Pivot* from=nullptr){
            ++passes;
            ledger.clear();
            FState beginning=from?from->s:root();
            int prefix_id=-1;
            if(from){ledger.push_back({-1,from->prefix});prefix_id=0;}
            std::vector<Child> band{{beginning,prefix_id,0,seal(beginning)}},next;
            for(int k=beginning.k;k<z.m&&!band.empty();++k){
                if(Clock::now()>=deadline)return;
                next.clear();
                int tries=0;
                std::unordered_set<uint64_t> unique;
                int repaired=0,mended=0;
                for(const auto &a:band){
                    if(!(++tries&3)&&Clock::now()>=deadline)return;
                    if(a.s.k!=k)std::abort();
                    int rot=rng.next()&3;
                    std::vector<Route> out;
                    target(a.s,rot,20,7,out,false,strategy!=2);
                    if(out.empty())target(a.s,rot,18,6,out,true,strategy!=2);
                    if(out.empty()&&repair_depth>0&&a.s.k==a.s.p&&repaired<5){
                        ++repaired;repair(a.s,rot,out,repair_depth);
                    }
                    if(strategy>=8&&a.s.p+1==a.s.k&&mended<3&&k>8){
                        ++mended;mend(a.s,rot,out,7);
                    }
                    if(strategy>=5&&out.size()<3){
                        std::vector<Route> alt;
                        target(a.s,rot,14,6,alt,false,true,true);
                        if(alt.empty())target(a.s,rot,12,3,alt,true,true,true);
                        for(auto& r:alt)out.push_back(std::move(r));
                    }
                    if(out.empty()&&(tries<=1||rng.next()%13==0)){
                        // Retain partial score when a perfect suffix cannot be extended.
                        fast_tail(a.s,a.trace,rng,0,deadline,240);
                    }
                    for(auto& r:out){
                        if(r.s.k!=k+1|| (strategy<5&&r.s.p!=r.s.k))std::abort();
                        auto h=seal(r.s);
                        if(!unique.insert(h).second)continue;
                        ++children;
                        int id=ledger.size();
                        record(r.s,a.trace,r.op);
                        ledger.push_back({a.trace,std::move(r.op)});
                        const double jitter=(rng.next()%1001)*.00021;
                        next.push_back({r.s,id,r.q+jitter+(strategy>=5?32.*r.s.e:0),h});
                    }
                }
                if(next.empty())break;
                auto better=[](const Child& a,const Child& b){return a.value!=b.value?a.value<b.value:a.seal<b.seal;};
                std::sort(next.begin(),next.end(),better);
                band.clear();
                std::array<uint8_t,256> hcount{};
                for(const auto &b:next){
                    if(strategy>2&&hcount[b.s.head()]>=2+width/28)continue;
                    ++hcount[b.s.head()];
                    band.push_back(b);
                    if(int(band.size())>=width)break;
                }
                if(k+1==z.m)return;
            }
        }
    };

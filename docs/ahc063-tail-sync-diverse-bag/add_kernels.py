from pathlib import Path
here=Path(__file__).resolve().parent
s=(here/'candidate.cpp').read_text()
def edit(a,b):
    global s
    assert s.count(a)==1,(a[:90],s.count(a))
    s=s.replace(a,b)
edit('#include <climits>','#include <climits>\n#include <string_view>')
edit('''#ifndef OPEN_BAG
#define OPEN_BAG 1
#endif''','''#ifndef OPEN_BAG
#define OPEN_BAG 0
#endif
#ifndef REPLAY_VIEW
#define REPLAY_VIEW 0
#endif
#ifndef DIVERSE_BAG
#define DIVERSE_BAG 0
#endif''')
edit('''        void record_value(int r,int time,int from,const std::string& tail){''','''        void record_value(int r,int time,int from,std::string_view tail,std::string_view prefix={}){''')
edit('''            auto add=[&](const std::string& x){
                for(auto i=x.rbegin();i!=x.rend();++i)best+=letters[*i];
            };
            add(tail);''','''            auto add=[&](std::string_view x){
                for(auto i=x.rbegin();i!=x.rend();++i)best+=letters[*i];
            };
            add(tail);add(prefix);''')
edit('''                plan.eaten.fill(INT_MAX);
                plan.at_last_cut=s.food;''','''                if(THIN_SYNC==1){plan.eaten.fill(INT_MAX);plan.at_last_cut=s.food;}''')
edit('''                    plan.stamps.push_back({s.bh,s.fh,t,cost(s)});
                    if(x>=0&&s.food[x])plan.eaten[x]=t;''','''                    plan.stamps.push_back({THIN_SYNC==1?s.bh:0,THIN_SYNC==1?s.fh:0,t,cost(s)});
                    if(THIN_SYNC==1&&x>=0&&s.food[x])plan.eaten[x]=t;''')
edit('''                    plan.at_last_cut=s.food;
                    plan.eaten.fill(INT_MAX);''','''                    if(THIN_SYNC==1){plan.at_last_cut=s.food;plan.eaten.fill(INT_MAX);}''')
edit('''            bool proven=t1>=p.no_cut;
#if defined(FORCE_EXACT_FOOD)''','''            bool proven=t1>=p.no_cut;
            int target=total+1;
            if(THIN_SYNC==2 && proven && !p.stamps.empty() && t1+8<=total && s.k==p.before[t1].k){
                // The old and candidate head coincide at the join. Only ticks
                // without food can evict old differing geometry. Compute the
                // first possible convergence directly, rather than hashing
                // every turn; if a cut occurs, abandon this certificate.
                int common=0;
                for(;common<s.k;++common){
                    const int u=t1-common;
                    const int x=u<0?(4+u)*z.n:p.before[u].head;
                    if(s.at(common)!=x)break;
                }
                const int free_prefix=t1-int(s.k)+int(s.k)-common;
                int hi=total-7,lo=t1;
                while(lo<hi){
                    const int m=(lo+hi)/2;
                    if(m-p.before[m].k>=free_prefix)hi=m;
                    else lo=m+1;
                }
                if(lo<=total-8)target=lo;
            }
            const auto prefix_len=suffix.size();
            const std::string_view all(p.path);
            auto take=[&](int value,int time,int through){
                if(REPLAY_VIEW)record_value(value,time,id,all.substr(t1,through-t1),std::string_view(suffix).substr(0,prefix_len));
                else{
                    suffix.append(p.path,through==t1?t1:through,0); // no-op, same string path below
                    record_value(value,time,id,suffix);
                }
            };
#if defined(FORCE_EXACT_FOOD)''')
edit('''                if(THIN_SYNC && i>=p.no_cut && total-i>=8 && !p.stamps.empty() &&
                  p.stamps[i].best_at-i+int(s.time)<=65535 && sync_replay(s,p,i,proven,drop,add)){''','''                const bool match=THIN_SYNC==2 ? (proven&&i==target) :
                    THIN_SYNC==1 && i>=p.no_cut && total-i>=8 && !p.stamps.empty() && sync_replay(s,p,i,proven,drop,add);
                if(match&&p.stamps[i].best_at-i+int(s.time)<=65535){''')
edit('''                        suffix.append(p.path,i,q.best_at-i);
                        record_value(value,s.time+q.best_at-i,id,suffix);''','''                        if(!REPLAY_VIEW)suffix.append(p.path,i,q.best_at-i);
                        take(value,s.time+q.best_at-i,q.best_at);''')
edit('''                suffix+=p.path[i];
                record(s,id,suffix);
            }
        }
        struct Replacement''','''                if(!REPLAY_VIEW)suffix+=p.path[i];
                const int value=cost(s);
                if(value<incumbent)take(value,s.time,i+1);
            }
        }
        struct Replacement''')
edit('''                    suffix.append(p.path,through==t1?t1:through,0); // no-op, same string path below
                    record_value(value,time,id,suffix);''','''                    record_value(value,time,id,suffix);''')
edit('''            const int rot=rng.next()&3;
            for(int layer=a;layer<=b;++layer){''','''            const int rot=rng.next()&3;
            std::array<int,16> bag_cells{};
            int bag_size=0;
            if(DIVERSE_BAG)for(int i=0;i<z.n*z.n;++i)if(bag[i])bag_cells[bag_size++]=i;
            for(int layer=a;layer<=b;++layer){''')
edit('''                    same_inventory_targets(c.s,bag,b-layer+1,anchor,(rot+(ix++>>2))&3,out,end);''','''                    if(DIVERSE_BAG)diverse_targets(c.s,bag,b-layer+1,anchor,(rot+(ix++>>2))&3,out,end);
                    else same_inventory_targets(c.s,bag,b-layer+1,anchor,(rot+(ix++>>2))&3,out,end);''')
edit('''                if(int(next.size())>width){
                    std::nth_element(next.begin(),next.begin()+width,next.end(),f);next.resize(width);
                }
                std::sort(next.begin(),next.end(),f);
                band.swap(next);
            }
            rollback_kept''','''                if(DIVERSE_BAG && int(next.size())>width){
                    // Group by the exact surviving bait subset. Keep pressure
                    // on objective without letting one geometry flood the beam.
                    std::sort(next.begin(),next.end(),f);
                    std::array<uint8_t,1024> counts{};
                    band.clear();
                    std::vector<int> deferred;
                    for(int i=0;i<int(next.size())&&int(band.size())<width;++i){
                        int mask=0;
                        for(int j=0;j<bag_size;++j)mask |= (next[i].s.food[bag_cells[j]]!=0)<<j;
                        if(counts[mask]++>=4)deferred.push_back(i);
                        else band.push_back(std::move(next[i]));
                    }
                    for(int j:deferred){
                        if(int(band.size())==width)break;
                        band.push_back(std::move(next[j]));
                    }
                    std::sort(band.begin(),band.end(),f);
                } else {
                    if(int(next.size())>width){
                        std::nth_element(next.begin(),next.begin()+width,next.end(),f);next.resize(width);
                    }
                    std::sort(next.begin(),next.end(),f);
                    band.swap(next);
                }
            }
            rollback_kept''')
start=s.index('        long long sync_steps')
s=s[:start]+'''        void diverse_targets(const FState& start,const std::array<uint8_t,256>& allowed,
              int left,int anchor,int rotate,std::vector<Route>& out,Clock::time_point cap) {
            const auto rel=release_time(start);
            const int want=z.goal[start.k];
            std::array<uint8_t,256> at{};
            bool has_want=false,found_want=false;
            if(left==1)has_want=start.food[anchor]==want;
            else for(int x=0;x<z.n*z.n;++x)has_want|=x!=anchor&&allowed[x]&&start.food[x]==want;
            for(int timed:{0,1}){
                struct Link {int16_t prev;uint8_t cell,dep,dir;};
                constexpr int limit=15, size=(limit+1)*1024;
                std::array<Link,size> q;
                std::array<uint8_t,size> seen;
                std::fill_n(seen.begin(),timed?size:1024,0);
                q[0]={-1,start.at(0),0,0};
                int n=1,cutoff=limit;
                for(int i=0;i<n&&out.size()<12;++i){
                    if(!(i&127)&&Clock::now()>=cap)return;
                    const auto a=q[i];const int t=a.dep+1;
                    if(t>cutoff)break;
                    for(int j=0;j<4;++j){
                        const int d=(rotate+j)&3,x=z.adj[a.cell][d];
                        if(x<0||rel[x]>(timed?t:1)||(!i?x==start.at(1):d==(a.dir^1)))continue;
                        const int f=start.food[x];
                        if(f && (!allowed[x]||((x==anchor)!=(left==1))||at[x]>=2))continue;
                        const int key=(timed?t*1024:0)+x*4+d;
                        if(seen[key])continue;
                        seen[key]=1;
                        if(!f){q[n++]={int16_t(i),uint8_t(x),uint8_t(t),uint8_t(d)};continue;}
                        if(timed&&has_want&&!found_want&&f!=want&&out.size()>=8)continue;
                        std::string op(1,char(d));
                        for(int k=i;k>0;k=q[k].prev)op.push_back(q[k].dir);
                        std::reverse(op.begin(),op.end());
                        auto state=start;bool ok=true;
                        for(int k=0;k<int(op.size());++k){
                            if(!apply(state,op[k])||state.k!=start.k+(k+1==int(op.size()))){ok=false;break;}
                        }
                        if(!ok)continue;
                        ++at[x];found_want|=f==want;
                        if(found_want||!has_want)cutoff=std::min(cutoff,t+5);
                        out.push_back({state,std::move(op),double(state.time)+41.*state.e});
                        if(out.size()==12)return;
                    }
                }
                if(found_want||(!has_want&&out.size()>=3)||Clock::now()>=cap)return;
            }
        }

''' + s[start:]
(here/'candidate.cpp').write_text(s)

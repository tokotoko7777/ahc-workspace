#ifndef AHC031_RAILS
#define AHC031_RAILS 15
#endif
#ifndef AHC031_RAIL_MS
#define AHC031_RAIL_MS 215
#endif
#ifndef AHC031_RAIL_GATE
#define AHC031_RAIL_GATE 1
#endif
namespace rails31{
using Clock=regimes::Clock;
constexpr int INF=1'000'000'000;
using V=vector<int>;
struct Rng{
    uint32_t s=135819531U;
    unsigned next(unsigned n){s^=s<<13;s^=s>>17;s^=s<<5;return s%n;}
};
struct Sheet{vector<V> ids, cuts;};
struct Stat{int layouts=0,rejects=0,kept=0,proposals=0,edit=0,dp=0,DPshort=0;Score gain=0;};
Stat stats;
int spare(const Solver&s){
    int a=INT_MAX;
    for(auto&v:s.area)a=min(a,s.H()*s.w-accumulate(v.begin(),v.end(),0));
    return a;
}
int reserve(const Solver& s){
    if constexpr(AHC031_RAILS==0)return 0;
    if(!AHC031_RAIL_GATE)return min(AHC031_RAIL_MS,AHC031_TOTAL_MS/2);
    int sl=spare(s),pad=s.n*max(1,s.H()/32);
    if(sl<=pad)return 0;
    if(sl<=max(8*pad,s.w*20))return min(AHC031_RAIL_MS/4,AHC031_TOTAL_MS/8);
    return min(AHC031_RAIL_MS,AHC031_TOTAL_MS/2);
}
V rewards(int H,int w,const V& a,const V& b){
    V v(H+1);
    for (auto p:{&a,&b})for(int x:*p)v[x]+=2*w;
    return v;
}
int wall_cost(int w,const V& lhs,const V& rhs){
    return w*(int(lhs.size()+rhs.size())-2*regimes::equal_count(lhs.data(),lhs.data()+lhs.size(),rhs.data(),rhs.data()+rhs.size()));
}
int penalty(const V& a,const V&cuts,int w,int H){
    assert(!a.empty()&&a.size()==cuts.size()+1);
    int val=0,p=0;
    for(int i=0;i<int(a.size());++i){
        int y=i<int(cuts.size())?cuts[i]:H;
        val+=100*max(0,a[i]-w*(y-p));p=y;
    }
    return val;
}
int unary(const V&a,const V&c,int w,int H,const V &reward,int degree){
    int v=penalty(a,c,w,H)+degree*w*c.size();
    for(int y:c)v-=reward[y];
    return v;
}
// O(k H). At each y the zero-loss predecessor prefix and the positive-loss
// affine window are disjoint and can be maintained independently.
pair<int,V> exact(const V& a,int w,int H,const V& reward,int degree,bool slow=false){
    const int k=a.size();
    if(k==1)return {100*max(0,a[0]-w*H),{}};
    V pred((H+1)*k),left(H+1,INF),right(H+1,INF),dq(H+1);
    left[0]=0;
    const int slope=100*w;
    for(int i=0;i<k;++i){
        int ceil=(a[i]+w-1)/w;
        fill(right.begin(),right.end(),INF);
        int front=0,tail=0,pref=INF,par=-1;
        for(int y=1;y<=H-(k-1-i);++y){
            int best=INF,q=-1;
            if(slow){
                for(int x=0;x<y;++x)if(left[x]!=INF){
                    int c=left[x]+100*max(0,a[i]-w*(y-x));
                    if(c<best)best=c,q=x;
                }
            }else{
                int x=y-ceil;
                if(x>=0&&left[x]<pref)pref=left[x],par=x;
                while(front<tail&&dq[front]<=x)++front;
                int z=y-1;
                if(z>x&&left[z]!=INF){
                    int val=left[z]+slope*z;
                    while(front<tail&&left[dq[tail-1]]+slope*dq[tail-1]>val)--tail;
                    dq[tail++]=z;
                }
                best=pref;q=par;
                if(front<tail){
                    int x=dq[front],v=left[x]+100*a[i]+slope*(x-y);
                    if(v<best||(v==best&&x<q))best=v,q=x;
                }
            }
            if(q>=0){
                right[y]=best+(i+1<k?degree*w-reward[y]:0);
                pred[i*(H+1)+y]=q;
            }
        }
        left.swap(right);
    }
    assert(left[H]!=INF);
    V c(k-1);
    for(int i=k-1,y=H;i>=0;--i){int q=pred[i*(H+1)+y];if(i)c[i-1]=q;y=q;}
    return {left[H],std::move(c)};
}
struct A {int i,z,val;};
V anchored(const V& a,int w,int H,const V& reward,const V& anchors,int degree){
    const int k=a.size(),q=k-1;
    V gap(k),low(q);int v=0;
    for(int j=0;j<k;++j){gap[j]=(a[j]+w-1)/w;v+=gap[j];if(j<q)low[j]=v;}
    if(!q)return {};
    if(v>H)return exact(a,w,H,reward,degree).second;
    if(v==H)return low;
    if(anchors.empty())return low;
    const int slack=H-v;
    if((slack+1)*q<=10*int(anchors.size())*q){
        auto cuts=maximize_ordered_cut_reward(H,gap,reward);return cuts.cuts;
    }
    struct Node{int prev,id,e,score;};
    vector<Node> nodes{{-1,-1,0,0}};
    V xs;
    for(int i=0;i<q;++i)for(int y:anchors)if(y>=low[i]&&y<=low[i]+slack)xs.push_back(y-low[i]);
    if(xs.empty())return low;
    sort(xs.begin(),xs.end());xs.erase(unique(xs.begin(),xs.end()),xs.end());
    V f(xs.size()+1);int winner=0;
    for(int i=0;i<q;++i){
        int at=nodes.size();
        for(int y:anchors)if(y>=low[i]&&y<=low[i]+slack){
            int e=y-low[i],k=int(lower_bound(xs.begin(),xs.end(),e)-xs.begin())+1,q=0;
            for(int j=k;j>0;j-=j&-j)if(nodes[f[j]].score>nodes[q].score)q=f[j];
            nodes.push_back({q,i,e,nodes[q].score+reward[y]});
            if(nodes.back().score>nodes[winner].score)winner=nodes.size()-1;
        }
        for(int j=at;j<int(nodes.size());++j){
            int k=int(lower_bound(xs.begin(),xs.end(),nodes[j].e)-xs.begin())+1;
            for(;k<int(f.size());k+=k&-k)if(nodes[j].score>nodes[f[k]].score)f[k]=j;
        }
    }
    V c=low,ds(q,-1);
    for(int t=winner;t>0;t=nodes[t].prev)ds[nodes[t].id]=nodes[t].e;
    for(int j=0,e=0;j<q;++j){if(ds[j]>=0)e=ds[j];c[j]+=e;}
    return c;
}
V values(const V&a,const V&ids){
    V v;v.reserve(ids.size());for(int i:ids)v.push_back(a[i]);return v;
}
int height_sum(const V& a,const V& id,int w) {
    int z=0;for(int x:id)z+=(a[x]+w-1)/w;
    return z;
}
V cheap_cut(const V& a,int w,int H){
    V c,ids(a.size());iota(ids.begin(),ids.end(),0);int b[50];
    regimes::deficiency(a,0,a.size(),w,H,b);
    for(int i=0,p=0;i+1<int(a.size());++i){p+=b[i];c.push_back(p);}
    return c;
}
V ordered(V x,bool mirror,int style){
    sort(x.begin(),x.end());if(mirror)reverse(x.begin(),x.end());
    if(style==1&&x.size()>=3)rotate(x.begin(),x.begin()+x.size()/2,x.end());
    if(style==2&&x.size()>=3){
        V v;for(int j=0,k=int(x.size())-1;j<=k;){v.push_back(x[k--]);if(j<=k)v.push_back(x[j++]);}x.swap(v);
    }
    return x;
}
int floorloss(int H,const V&a,const V& ids,int w){
    int sum=0;for(int j:ids)sum+=a[j];
    return 100*max(0,sum-H*w);
}
int sum_layout(const Solver&s,const V&w,const vector<Sheet>& days){
    int t=1;
    for(int d=0;d<s.d;++d)for(int j=0;j<int(w.size());++j){
        t+=penalty(values(s.area[d],days[d].ids[j]),days[d].cuts[j],w[j],s.H());
        if(d)t+=wall_cost(w[j],days[d-1].cuts[j],days[d].cuts[j]);
    }
    return t;
}
struct Setting{V widths;int scheme=0,style=0,invert=0;};
int fill(const V&a,const V&w,int H,V&load,Sheet& sheet,int variant,Rng&rng,const V* quotas=nullptr) {
    const int n=a.size(),g=w.size();
    load.assign(g,0);sheet.ids.assign(g,{});sheet.cuts.assign(g,{});
    V sum(g), perm(n);iota(perm.begin(),perm.end(),0);
    reverse(perm.begin(),perm.end());
    if(variant>=5)for(int i=1;i<n;++i){int j=i+int(rng.next(min(4,n-i)));swap(perm[i],perm[j]);}
    // Fill every rail initially but do not predetermine its final number of requests.
    for(int t=0;t<n;++t){
        int j=perm[t],choose=-1,left=n-t;
        int empty=count_if(sheet.ids.begin(),sheet.ids.end(),[](auto &x){return x.empty();});
        int best=INF;
        for(int k=0;k<g;++k){
            if(left==empty&&!sheet.ids[k].empty())continue;
            if(quotas&&int(sheet.ids[k].size())>=(*quotas)[k])continue;
            const int next=load[k]+(a[j]+w[k]-1)/w[k];
            const int over=max(0,next-H)*w[k]-max(0,load[k]-H)*w[k];
            const int spare=H-next;
            const int tie=(variant%5==0?abs(spare)*w[k]/4:
                variant%5==1?abs(spare)*w[k]/8+next*64:
                variant%5==2?next*64+abs(spare)*w[k]/32:
                variant%5==3?next*700:
                (H-load[k])*w[k]/8+next*80);
            int s=min(INF-1,over*800+tie);
            if(s<best)best=s,choose=k;
        }
        assert(choose>=0);
        sheet.ids[choose].push_back(j);
        load[choose]+=(a[j]+w[choose]-1)/w[choose];
        sum[choose]+=a[j];
    }
    auto score=[&](){
        int out=0;
        for(int k=0;k<g;++k){
            const int miss=max(0,load[k]-H);
            // Exact once there is integer overflow; ignore empty (no empties).
            if(miss){
                V v=values(a,sheet.ids[k]);out+=regimes::deficiency(v,0,v.size(),w[k],H);
            }
        }
        return out;
    };
    int cost=score();
    // Search fast rounded-load proposals, verify moves against area shortfall.
    for(int iter=0;iter<12&&cost>0;++iter){
        using T=tuple<int,int,int,int,int>;
        vector<T> cand;
        for(int k=0;k<g;++k)if(load[k]>H)
          for(int l=0;l<g;++l)if(l!=k){
            const int old=max(0,load[k]-H)*w[k]+max(0,load[l]-H)*w[l];
            for(int i=0;i<int(sheet.ids[k].size());++i)
              for(int j=-1;j<int(sheet.ids[l].size());++j){
                if(j<0&&(sheet.ids[k].size()==1||quotas))continue;
                int u=a[sheet.ids[k][i]],v=j<0?0:a[sheet.ids[l][j]];
                int K=load[k]+(v+w[k]-1)/w[k]-(u+w[k]-1)/w[k];
                int L=load[l]+(u+w[l]-1)/w[l]-(v+w[l]-1)/w[l];
                int n=(max(0,K-H)*w[k]+max(0,L-H)*w[l])-old;
                if(n<0)cand.emplace_back(n,k,l,i,j);
              }
          }
        if(cand.empty())break;
        sort(cand.begin(),cand.end());
        bool ok=false;
        for(int z=0;z<min(3,int(cand.size()));++z){
            auto [delta,k,l,i,j]=cand[z];
            auto A=sheet.ids[k],B=sheet.ids[l];
            if(j<0){sheet.ids[l].push_back(sheet.ids[k][i]);sheet.ids[k].erase(sheet.ids[k].begin()+i);}
            else swap(sheet.ids[k][i],sheet.ids[l][j]);
            int K=load[k],L=load[l];
            load[k]=height_sum(a,sheet.ids[k],w[k]);load[l]=height_sum(a,sheet.ids[l],w[l]);
            int now=score();
            if(now<cost){cost=now;ok=true;break;}
            swap(A,sheet.ids[k]);swap(B,sheet.ids[l]);load[k]=K;load[l]=L;
        }
        if(!ok)break;
    }
    return cost;
}
V fit(const V&a,const V&id,int w,int H,const V &prev,const V&next,int degree,bool full){
    const V act=values(a,id);
    if(act.size()==1)return {};
    const V r=rewards(H,w,prev,next);
    if(full){++stats.dp;return exact(act,w,H,r,degree).second;}
    V rr;set_union(prev.begin(),prev.end(),next.begin(),next.end(),back_inserter(rr));
    if(height_sum(a,id,w)<=H){++stats.DPshort;return anchored(act,w,H,r,rr,degree);}
    return cheap_cut(act,w,H);
}
bool edit_day(const Solver&s,const V&w,vector<Sheet>& all,int d,int steps,int style,Rng& rng,Clock::time_point stop,bool flexible){
    const int H=s.H(),G=w.size(),D=s.d,deg=(d>0)+(d+1<D);const auto&a=s.area[d];
    auto & cur=all[d];V zero,base(G);
    const auto&pr=d?all[d-1]:all[d];const auto&ne=d+1<D?all[d+1]:all[d];
    auto prev=[&](int j)->const V&{return d?pr.cuts[j]:zero;};
    auto next=[&](int j)->const V&{return d+1<D?ne.cuts[j]:zero;};
    vector<V> r;
    for(int j=0;j<G;++j){
        r.push_back(rewards(H,w[j],prev(j),next(j)));
        const auto seq=values(a,cur.ids[j]);
        base[j]=unary(seq,cur.cuts[j],w[j],H,r[j],deg);
    }
    bool change=false;
    for(int j=0;j<G&&Clock::now()<stop;++j){
        auto q=fit(a,cur.ids[j],w[j],H,prev(j),next(j),deg,true);
        int v=unary(values(a,cur.ids[j]),q,w[j],H,r[j],deg);
        if(v<base[j]){change=true;base[j]=v;cur.cuts[j]=std::move(q);}
    }
    if(!flexible)return change;
    for(int t=0;t<steps&&Clock::now()<stop;++t){
        int i=rng.next(G),j=rng.next(G-1);if(j>=i)++j;
        // A one-request transfer changes the legal cut count in BOTH strips.
        auto X=cur.ids[i],Y=cur.ids[j];
        int x=rng.next(X.size()),y=rng.next(Y.size()),mode=rng.next(4);
        if(mode<=1&&X.size()>1){Y.push_back(X[x]);X.erase(X.begin()+x);}
        else if(mode==2&&Y.size()>1){X.push_back(Y[y]);Y.erase(Y.begin()+y);}
        else swap(X[x],Y[y]);
        auto eval=[&](int k,V id){
            auto u=fit(a,id,w[k],H,prev(k),next(k),deg,false);
            return pair(unary(values(a,id),u,w[k],H,r[k],deg),std::move(u));
        };
        const int boundI=floorloss(H,a,X,w[i])+(deg?-deg*w[i]*int(X.size()-1):0);
        const int boundJ=floorloss(H,a,Y,w[j])+(deg?-deg*w[j]*int(Y.size()-1):0);
        if(boundI+boundJ>=base[i]+base[j])continue;
        X=ordered(std::move(X),i%2,style);Y=ordered(std::move(Y),j%2,style);
        auto z=eval(i,X),q=eval(j,Y);
        ++stats.proposals;
        if(z.first+q.first<base[i]+base[j]){
            cur.ids[i]=std::move(X);cur.ids[j]=std::move(Y);
            base[i]=z.first;base[j]=q.first;cur.cuts[i]=std::move(z.second);cur.cuts[j]=std::move(q.second);
            change=true;++stats.edit;
        }
    }
    return change;
}
vector<vector<Box>> build(const Solver&s,const V&w,const vector<Sheet>& all,bool transpose) {
    vector<vector<Box>> out(s.d,vector<Box>(s.n));
    for(int d=0;d<s.d;++d)for(int j=0,x=0;j<int(w.size());x+=w[j++]){
        for(int k=0,y=0;k<int(all[d].ids[j].size());++k){
            int e=k<int(all[d].cuts[j].size())?all[d].cuts[j][k]:s.H();
            out[d][all[d].ids[j][k]]=transpose?Box{x,y,x+w[j],e}:Box{y,x,e,x+w[j]};y=e;
        }
    }
    return out;
}
V widths(int n,int W,int setting,Rng&rng,const V&origin){
    int G=min(n,2+setting%6);
    V w(G,W/G);w.back()+=W%G;
    if(setting==0&&!origin.empty()&&origin.size()>=2)return origin;
    if(setting>0&&setting%9==0&&!origin.empty()&&origin.size()>=2)w=origin;
    G=w.size();
    if(setting>=4)for(int j=0;j<2*G;++j){
        int a=rng.next(G),b=rng.next(G-1);if(b>=a)++b;
        int v=min(w[a]-W/(4*G),1+int(rng.next(W/(G*2)+1)));
        if(v>0)w[a]-=v,w[b]+=v;
    }
    return w;
}
void search(const Solver& s,const Layout& l,const regimes::Plan&p,vector<vector<Box>>& output,Score& incumbent,Clock::time_point end){
    if(s.n<2)return;
    Rng rng;
    const Score before=incumbent;
    static const int need_ms=9;
    for(int trial=0;Clock::now()+chrono::milliseconds(need_ms)<end&&incumbent>1;++trial){
        const V w=widths(s.n,s.w,trial,rng,l.width);
        const int G=w.size(),H=s.H();
        auto cut=end-chrono::milliseconds(2);
        auto slot=min(cut,Clock::now()+chrono::milliseconds(trial%3==0?25:15));
        vector<Sheet> all(s.d);bool abandon=false;Score insuff=0;
        V load,quotas;
        for(int d=0;d<s.d;++d){
            if(Clock::now()>=slot){abandon=true;break;}
            const auto&a=s.area[d];
            int best=INT_MAX;
            for(int m=0;m<(trial%3==0?4:2);++m){
                Sheet tmp;int c=fill(a,w,H,load,tmp,(trial+m+trial/2)%8,rng,(AHC031_RAILS==14&&d)?&quotas:nullptr);
                if(c<best){best=c;all[d]=std::move(tmp);}
                if(!best)break;
            }
            if constexpr(AHC031_RAILS==14)if(!d)for(const auto&id:all[d].ids)quotas.push_back(id.size());
            insuff+=100LL*best;
            if(insuff+1>=incumbent){++stats.rejects;abandon=true;break;}
            for(int j=0;j<G;++j){
                all[d].ids[j]=ordered(std::move(all[d].ids[j]),j%2,(trial/4)%3);
                V empty;
                all[d].cuts[j]=fit(a,all[d].ids[j],w[j],H,d?all[d-1].cuts[j]:empty,empty,d>0,false);
            }
        }
        if(abandon)continue;
        ++stats.layouts;
        auto test=[&](){
            const auto v=sum_layout(s,w,all);
            if(v<incumbent){++stats.kept;incumbent=v;output=build(s,w,all,trial%2);}
        };
        test();
        for(int pass=0;pass<3&&Clock::now()<slot;++pass){
            for(int i=0;i<s.d&&Clock::now()<slot;++i){
                int d=pass%2?i:s.d-1-i;
                edit_day(s,w,all,d,trial%3==0?24:11,(trial/4)%3,rng,slot,(AHC031_RAILS==2||AHC031_RAILS==5));
            }
            test();
        }
    }
    stats.gain+=before-incumbent;
#ifdef AHC031_RAIL_STATS
    cerr<<"RAIL "<<stats.layouts<<' '<<stats.rejects<<' '<<stats.kept<<' '<<stats.proposals<<' '<<stats.edit<<' '<<stats.dp<<' '<<stats.DPshort<<' '<<stats.gain<<' '<<incumbent<<'\n';
#endif
}
}

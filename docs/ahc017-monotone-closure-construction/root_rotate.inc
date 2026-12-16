#ifndef AHC017_ROTATE
#define AHC017_ROTATE 0
#endif
#ifndef AHC017_ROTATE_COUNT
#define AHC017_ROTATE_COUNT 6
#endif
namespace rot17 {
struct Count{int epochs=0,changed=0,rebuilds=0,fork_guard=0,winner=0,legal_fallback=0;I64 score_delta=0;} stat;
std::vector<int> phase;
Sites participated;
int square(std::pair<int,int> a,std::pair<int,int> b){
    return (a.first-b.first)*(a.first-b.first)+(a.second-b.second)*(a.second-b.second);
}
Sites alternate(const Sites& old,const std::vector<I64>& change,
    const std::vector<std::pair<int,int>>& xy,const Graph& g,int mode){
    Sites out=old;
    std::vector<std::vector<int>> region(old.count);
    for(int i=0;i<g.n;++i){
        int k=0;for(int j=1;j<old.count;++j)
            if(square(xy[i],xy[old.source[j]])<square(xy[i],xy[old.source[k]]))k=j;
        region[k].push_back(i);
    }
    std::vector<int> order(old.count);
    std::iota(order.begin(),order.end(),0);
    if(mode==2){
        std::sort(order.begin(),order.end(),[&](int a,int b){return std::pair(change[a],a)<std::pair(change[b],b);});
    }else{
        std::sort(order.begin(),order.end(),[&](int a,int b){
            const int x=old.source[a],y=old.source[b];
            const auto u=xy[x],v=xy[y];
            const bool l=(u.first/200+u.second/160)%2==0,m=(v.first/200+v.second/160)%2==0;
            return std::pair(l,x)<std::pair(m,y);
        });
    }
    for(int i=0;i<AHC017_ROTATE_COUNT&&i<int(order.size());++i){
        const int j=order[i];
        const auto& cell=region[j];const int curr=old.source[j];
        if(cell.size()<4)continue;
        // Prefer a different central sample within the same geographic cell.
        // Keep all region weights fixed, so the objective is not merely
        // reweighted to a different density after the rotation.
        std::vector<std::pair<int,int>> score;
        for(int v:cell)if(!old.taken[v]&&v!=curr){
            int to=square(xy[curr],xy[v]);
            score.emplace_back(to,v);
        }
        if(score.empty())continue;
        std::sort(score.begin(),score.end());
        const auto at=(score.size()*2)/3;
        int v=score[at].second;
        out.taken[curr]=false;out.taken[v]=true;out.source[j]=v;
    }
    return out;
}
std::vector<int> guard(const Graph& g,const Sites& train,const std::vector<int>& initial,
                       const std::vector<int>& final,TP stop,SearchStats& stats){
    if(phase.empty())return guard_output(g,train,initial,final,stop,stats);
    if(phase==final){
        Sites all=train;
        for(int i=0;i<g.n;++i)all.taken[i]|=participated.taken[i];
        return guard_output(g,all,initial,final,stop,stats);
    }
    std::vector<int> ids;
    for(int i=0;i<g.n;++i)if(!train.taken[i]&&!participated.taken[i])ids.push_back(i);
    if(ids.empty())return initial;
    Distances base(g,initial),first(g,phase),second(g,final);
    const bool same=phase==initial;
    SearchRng rng{0x06f661145b18f0d1uLL};
    I64 p0=0,p1=0,p2=0;
    for(int k=0;k<int(ids.size())&&k<18&&SearchClock::now()<stop;++k){
        std::swap(ids[k],ids[k+rng.next()%(int(ids.size())-k)]);
        const int s=ids[k];I64 a=0,b=0,c=0;bool ok=true;
        for(int d=0;d<g.d;++d){
            if(SearchClock::now()>=stop){ok=false;break;}
            a+=base.full_sum(s,d);
            b+=same?0:first.full_sum(s,d);
            c+=second.full_sum(s,d);
        }
        if(!ok)break;
        ++stat.fork_guard;
        p0+=a;p1+=same?a:b;p2+=c;
    }
    stats.guard=stat.fork_guard;
    if(!stats.guard){++stat.legal_fallback;return initial;}
    stats.check_gain=p0-std::min({p0,p1,p2});
    if(p2<p0&&p2<=p1){stat.winner=2;return final;}
    if(p1<p0){stat.winner=1;return phase;}
    stat.winner=0;stats.used_fallback=1;return initial;
}
}

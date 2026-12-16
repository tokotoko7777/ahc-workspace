#ifndef AHC017_FRONTIER_LIVE
#define AHC017_FRONTIER_LIVE 1
#endif
#ifndef AHC017_FRONTIER_LIVE_PERIOD
#define AHC017_FRONTIER_LIVE_PERIOD 1
#endif
namespace broadlive17 {
struct Stats {
    int tries=0,chosen=0,committed=0,cut=0,deadline=0,roots=0,moved=0,staged=0;
    I64 benefit=0,edge_gain=0,ns=0;
} st;
struct Move {
    int source=-1,n=0;
    std::array<int,3> edge{},to{};
    I64 gain=0;
};
Move propose(const PathGuide& p,const Roads& r,const Sites& s,const std::vector<Tree>& t,
        Distances& sys,std::vector<int>& x,const std::vector<int>& load,
        I64 current_gain,TP until) {
    Move move;const int n=p.released_count;
    if(n<2||n>3)return move;
    const auto begin=SearchClock::now();
    if(!AHC017_FIXED_PROPOSALS&&begin>=until)return move;
    ++st.tries;
    const int src=p.release_src,menu=(1<<n)-1;
    auto reset=[&]{for(int i=0;i<n;++i)x[p.release_edges[i]]=src;};
    for(int i=0;i<n;++i){assert(x[p.release_edges[i]]==src);x[p.release_edges[i]]=-1;}
    I64 outgoing=0;
    ::Patch z;UpdateStats stats;
    for(int i=0;i<s.count;++i){
        const auto& old=t[src*s.count+i];
        bundle17::update(sys,old,src,p.release_edges.data(),n,nullptr,0,z,stats);
        assert(z.connected&&z.sum<=old.sum);
        outgoing+=I64(s.weight[i])*(old.sum-z.sum);++st.roots;
    }
    reset();
    const I64 gain_bound=outgoing-current_gain;
    if(gain_bound<=0){++st.cut;return move;}
    const auto selected=frontieraudit17::compute(r,s,sys.g,t,x,load,p.release_edges.data(),n,src,
      gain_bound,[&](int d,int mask,unsigned must,const I64* floor,I64 threshold,int* roots){
        if(!AHC017_FIXED_PROPOSALS&&SearchClock::now()>=until)return recvupper17::bad;
        int e[3],len=0;
        for(unsigned b=mask;b;b&=b-1){
            const int k=__builtin_ctz(b);e[len++]=p.release_edges[k];x[e[len-1]]=d;
        }
        I64 cost=0,remain=0;
        for(unsigned b=must;b;b&=b-1)remain+=floor[__builtin_ctz(b)];
        for(unsigned b=must;b;b&=b-1){
            const int i=__builtin_ctz(b);const auto& old=t[d*s.count+i];
            if(!AHC017_FIXED_PROPOSALS&&((i&3)==0)&&SearchClock::now()>=until){cost=recvupper17::bad;break;}
            if(len==1)sparse17::ledger(sys,old,d,-1,e[0],z,stats);
            else bundle17::update(sys,old,d,nullptr,0,e,len,z,stats);
            ++*roots;++st.roots;
            if(!z.connected){cost=recvupper17::bad;break;}
            const auto actual=I64(s.weight[i])*(z.sum-old.sum);
            assert(actual>=floor[i]);cost+=actual;remain-=floor[i];
            if(cost+remain>=threshold){cost=recvupper17::bad;break;}
        }
        reset();return cost;
      },2,p.release_local.data(),until);
    st.ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(SearchClock::now()-begin).count();
    if(!AHC017_FIXED_PROPOSALS&&SearchClock::now()>=until){++st.deadline;return move;}
    if(selected.cost>=gain_bound){++st.cut;return move;}
    ++st.chosen;move.source=src;move.n=n;move.gain=outgoing-selected.cost;
    unsigned assigned=0;
    for(int d=0;d<r.d;++d)for(unsigned b=selected.assigned[d];b;b&=b-1){
        const int k=__builtin_ctz(b);
        move.edge[k]=p.release_edges[k];move.to[k]=d;assigned|=1u<<k;
    }
    assert(assigned==unsigned(menu)&&move.gain>current_gain);
    return move;
}

bool commit(const Move& m,const Roads& r,const Sites& s,std::vector<Tree>& tree,Distances& sys,
    std::vector<int>& x,std::vector<int>& load,bundle17::Bucket& index,
    std::vector<unsigned>& epoch,std::vector<::Patch>& saved,TP stop,SearchStats& stats,
    I64& cost,std::vector<int>& best) {
    if(m.n<2)return false;
    const int n=m.n;
    std::array<int,4> days{m.source,-1,-1,-1};
    int nd=1;
    std::array<std::array<int,3>,4> edits{};
    std::array<int,4> num{n,0,0,0};
    auto undo=[&]{for(int i=0;i<n;++i)x[m.edge[i]]=m.source;};
    for(int i=0;i<n;++i){
        const int e=m.edge[i],d=m.to[i];assert(d!=m.source&&x[e]==m.source);
        int j=1;for(;j<nd&&days[j]!=d;++j){};
        if(j==nd)days[nd++]=d;
        edits[0][i]=e;edits[j][num[j]++]=e;x[e]=d;
    }
    I64 verified=0;
    for(int j=0;j<nd;++j) {
        const int d=days[j];
        if(j&&load[d]+num[j]>r.k){undo();return false;}
        for(int i=0;i<s.count;++i){
            if(!AHC017_FIXED_PROPOSALS&&(i&3)==0&&SearchClock::now()>=stop){undo();++st.deadline;return false;}
            auto& old=tree[d*s.count+i];auto& z=saved[j*s.count+i];
            if(num[j]==1)sparse17::ledger(sys,old,d,j?-1:edits[j][0],j?edits[j][0]:-1,z,stats.update);
            else bundle17::update(sys,old,d,j?nullptr:edits[j].data(),j?0:num[j],j?edits[j].data():nullptr,j?num[j]:0,z,stats.update);
            if(!z.connected){undo();++st.cut;return false;}
            verified+=I64(s.weight[i])*(z.sum-old.sum);++st.staged;
        }
    }
    if(!AHC017_FIXED_PROPOSALS&&SearchClock::now()>=stop){undo();++st.deadline;return false;}
    assert(verified==-m.gain&&verified<0);
    bundle17::Set changes;
    for(int i=0;i<n;++i)changes.add(m.edge[i],m.source,m.to[i]);
    index.move(changes);
    for(int j=0;j<nd;++j){
        const int d=days[j];load[d]+=j?num[j]:-num[j];++epoch[d];assert(load[d]>=0&&load[d]<=r.k);
        for(int i=0;i<s.count;++i)sys.commit(tree[d*s.count+i],saved[j*s.count+i]);
    }
    ++st.committed;st.moved+=n;st.benefit+=m.gain;
    ++stats.accepted;cost+=verified;best=x;return true;
}
}

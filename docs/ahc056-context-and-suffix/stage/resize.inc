namespace anchor56 {
struct Remapped { context56::Trace trace;int first=0,droppedRead=0; };
static vector<int> order_last(const context56::Trace& t,int n,bool axis){
    vector<int> last(n,-1),ids(n),rel(n);
    for(int i=0;i<int(t.step.size());++i)last[axis?t.step[i].q:t.step[i].c]=i;
    iota(ids.begin(),ids.end(),0);
    sort(ids.begin(),ids.end(),[&](int i,int j){return tie(last[i],i)>tie(last[j],j);});
    for(int i=0;i<n;++i)rel[ids[i]]=i;
    return rel;
}
static Remapped reorder(const context56::Trace& t,int C,int Q,int capC,int capQ) {
    const auto c=order_last(t,C,false),q=order_last(t,Q,true);
    Remapped out{t,0,0};
    for(int i=0;i<int(t.step.size());++i){
        auto& s=out.trace.step[i];s.c=c[s.c];s.q=q[s.q];
        if(s.c>=capC||s.q>=capQ){out.first=i+1;++out.droppedRead;}
    }
    return out;
}
} // namespace anchor56

namespace skip_proof30 {
struct Stats{int seen=0,proved=0,unknown=0;chrono::microseconds spent{};} u;
bool plausible(const terminal::Component& c){
    if(c.var.size()<7||c.cons.size()<2||c.cons.size()>16)return false;
    unsigned v=1;
    for(auto q:c.cons){
        const int t=min(q.remaining,popcount(q.variables)-q.remaining)+1;
        if(t<1||v>4096u/t)return false;
        v*=t;
    }
    return true;
}
shared_ptr<const signatures30::Exact> look(Solver& s,const terminal::Component& p,
                                           signatures30::Memo& book,Clock::time_point end) {
    if(!plausible(p))return book.get(s,p,end);
    const auto key=signatures30::cache_key(s,p);
    if(book.table.contains(key))return book.get(s,p,end);
    const auto start=Clock::now();
    const auto time=min(end,start+min(chrono::microseconds(1500),chrono::milliseconds(48)-u.spent));
    if(start>=time)return book.get(s,p,end);
    ++u.seen;
    const auto g=factor30::make(s,p);
    const auto z=predict30::nodes(g,AHC030_SIGNATURE_NODES,{4096,75000,time});
    u.spent+=chrono::duration_cast<chrono::microseconds>(Clock::now()-start);
    if(!z.known||z.nodes<=AHC030_SIGNATURE_NODES){
        u.unknown+=!z.known;
        return book.get(s,p,end);
    }
    ++u.proved;
    if constexpr(SKIP_PROOF_MODE==1)return book.get(s,p,end);
    auto x=make_shared<signatures30::Exact>();
    x->vars=p.var;x->nodes=AHC030_SIGNATURE_NODES+1;
    if(book.table.size()>=44)book.table.clear();
    book.table.emplace(key,x);
    return x;
}
void print(){cout<<"#SKIPPROOF "<<u.seen<<' '<<u.proved<<' '<<u.unknown<<' '<<u.spent.count()<<'\n';}
}

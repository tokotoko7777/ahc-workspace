namespace dense_live30 {
struct Stats{
    int attempts=0,fit=0,timeout=0,shape_reject=0,next=0,changed=0,extra=0;
    chrono::microseconds elapsed{};
};
Stats u;
bool gate(const terminal::Component& c) {
    if(c.var.size()<7||c.cons.size()<2||c.cons.size()>16)return false;
    uint32_t dim=1;
    for(auto a:c.cons){
        const int z=min(a.remaining,popcount(a.variables)-a.remaining)+1;
        if(z<1||dim>4096u/z)return false;
        dim*=z;
    }
    return true;
}
Clock::time_point quota(Clock::time_point end) {
    const auto left=chrono::milliseconds(64)-u.elapsed;
    return min(end,Clock::now()+min(left,chrono::microseconds(3200)));
}
void charge(Clock::time_point begin){
    u.elapsed+=chrono::duration_cast<chrono::microseconds>(Clock::now()-begin);
}
bool give(const Solver& s,const terminal::Component& c,signatures30::Weight& w,Clock::time_point hard) {
    if(!gate(c)){++u.shape_reject;return false;}
    const auto begin=Clock::now(),stop=quota(hard);
    if(begin>=stop)return false;
    ++u.attempts;
    const auto g=factor30::make(s,c);
    const auto a=dense30::solve(g,{4096,180000,stop});
    charge(begin);
    if(!a.complete||!a.count||Clock::now()>=hard){++u.timeout;return false;}
    ++u.fit;
    for(int i=0;i<int(g.v.size());++i){
        const auto& v=g.v[i];auto& prob=w[v.field];prob.assign(s.shapes[v.field].pos.size(),0.);
        for(int j=0;j<int(v.atoms.size());++j){
            const double r=a.mass[i][j]/(a.count*v.atoms[j].site.size());
            for(int k:v.atoms[j].site)prob[k]=r;
        }
    }
    return true;
}
void report(){
    cout<<"#DENSE "<<u.attempts<<' '<<u.fit<<' '<<u.timeout<<' '<<u.shape_reject<<' '
        <<u.next<<' '<<u.changed<<' '<<u.extra<<' '<<u.elapsed.count()<<'\n';
}
}

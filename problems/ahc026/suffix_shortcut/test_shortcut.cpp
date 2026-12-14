#define AHC026_UNIT
#include "shortcut.cpp"
using namespace boxes;

void completed_after(const Initial& a,const Plan& p,int n){
    assert(guard(a,p,n));
}
Plan make_plan_of(const Initial& init,vector<Op> ops,int n){
    Replay r(init);
    for(auto a:ops)assert(r.play(a));
    assert(r.next==n+1);
    return {std::move(ops),r.energy,true};
}
void exact_join(const Initial& a,const Plan& old,const Plan& edit,Witness w){
    Replay before(a),after(a);
    const int right=w.j+1-int(w.whole)-int(w.bounce);
    for(int i=0;i<w.j+1;++i)assert(before.play(old.ops[i]));
    for(int i=0;i<right;++i)assert(after.play(edit.ops[i]));
    assert(before.stacks==after.stacks&&before.next==after.next);
    assert(before.energy-after.energy==w.gain);
    assert(equal(old.ops.begin()+w.j+1,old.ops.end(),edit.ops.begin()+right,edit.ops.end()));
}

int main(){
    {
        Initial a{{1,4,3},{2},{}};
        auto orig=make_plan_of(a,{{4,2},{1,0},{3,3},{4,1},{2,0},{3,0},{4,0}},4);
        const auto w=find_shortcut(a,orig);
        assert(w.i==0&&w.j==2&&!w.whole&&!w.bounce&&w.gain==1);
        auto edit=replace(orig,w);
        exact_join(a,orig,edit,w);completed_after(a,edit,4);
    }
    {
        Initial a{{3},{1},{2}};
        auto orig=make_plan_of(a,{{3,2},{3,1},{1,0},{2,0},{3,0}},3);
        const auto w=find_shortcut(a,orig);
        assert(w.i==0&&w.j==1&&w.whole&&w.bounce&&w.gain==4);
        auto edit=replace(orig,w);
        exact_join(a,orig,edit,w);completed_after(a,edit,3);
    }
    {
        Initial a{{1,4,3},{2},{},{5}};
        auto orig=make_plan_of(a,{{4,2},{5,3},{1,0},{3,3},{4,1},{2,0},{3,0},{4,0},{5,0}},5);
        const auto w=find_shortcut(a,orig);
        // Wrong to move box 3 before the unrelated arrival of box 5.
        assert(w.i!=0||w.j!=3);
    }
    mt19937 rng(0x02620261);
    int checks=0,savings=0,partial=0,all=0,bounce=0;
    for(int t=0;t<640;++t){
        vector<int> ids(N);
        iota(ids.begin(),ids.end(),1);shuffle(ids.begin(),ids.end(),rng);
        Initial init(M);
        for(int i=0;i<N;++i)init[i/(N/M)].push_back(ids[i]);
        Replay r(init);
        vector<Op> orig;
        auto add=[&](int v,int to){orig.emplace_back(v,to);assert(r.play({v,to}));};
        for(int j=0;j<24;++j){
            int a=rng()%M;
            if(r.stacks[a].empty())continue;
            int b=rng()%(M-1);b+=b>=a;
            add(r.stacks[a][rng()%r.stacks[a].size()],b+1);
        }
        while(r.next<=N){
            const int v=r.next,a=r.stack_of[v];
            const auto& s=r.stacks[a];
            auto p=find(s.begin(),s.end(),v);
            if(p+1!=s.end())add(p[1],(a+1)%M+1);
            add(v,0);
        }
        Plan old{std::move(orig),r.energy,true};
        int prior=old.energy;
        for(int z=0;z<25;++z){
            const auto e=find_shortcut(init,old);
            if(e.i<0)break;
            auto next=replace(old,e);
            exact_join(init,old,next,e);
            assert(guard(init,next)&&next.energy<old.energy&&next.ops.size()<=old.ops.size());
            partial+=!e.whole;all+=e.whole;bounce+=e.bounce;
            ++checks;old=std::move(next);
        }
        savings+=prior-old.energy;
    }
    {
        Initial init(M);
        for(int v=1;v<=N;++v)init[(N-v)/(N/M)].push_back(v);
        const auto board=from_initial(init);
        Counters counted;
        const auto safe=bulk_portable(board);
        const auto interrupted=adaptive(board,Clock::now(),counted,0);
        assert(!interrupted.complete&&counted.deadline==1&&guard(init,safe));
        auto rejected=safe;rejected.ops.resize(CAP+1);
        assert(!guard(init,rejected));
        cout<<"Forced deadline and command-cap rejection kept the legal completed fallback.\n";
    }
    assert(partial>0&&all>0&&bounce>0);
    cout<<checks<<" exact rejoin states (partial "<<partial<<", whole "<<all<<", bounce "
        <<bounce<<"), saved "<<savings<<" energy across 640 synthetic plans; destination-touch fixture rejected\n";
}

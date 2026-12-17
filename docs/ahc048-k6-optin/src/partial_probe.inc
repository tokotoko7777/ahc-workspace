int main(){
    using namespace std;
    struct Synthetic{int n=20,k=6,h=1000,t=16006,d=10;vector<array<double,3>>tube,target;} s;
    k6::T x={k6::V{3000,0,0},k6::V{93000,0,0},k6::V{0,3000,0},k6::V{0,93000,0},k6::V{0,0,3000},k6::V{0,0,93000}};
    for(auto v:x)s.tube.push_back({v[0]/100000.,v[1]/100000.,v[2]/100000.});
    s.target.assign(1000,{.16,.16,.16});
    auto a=k6::prepare_plane(x);k6::PlaneLog work;
    const auto q=k6::plane_guarded(x,a,{16000,16000,16000},30,work,[](auto&){return true;});
    assert(q&&q->e==0&&q->w==k6::W({5,5,5,5,5,5}));
    const auto p=k6pilot48::build(s,k6pilot48::Clock::time_point::max(),true,true,k6::charge(work));
    assert(p.done==1&&p.trace.size()==1&&p.plan.ops.empty()&&p.score==LLONG_MAX&&p.stop=="counter-cap");
    auto past=k6pilot48::build(s,k6pilot48::Clock::time_point{},false,false);
    assert(past.done==0&&past.score==LLONG_MAX&&past.stop=="deadline-before-plan");
    ostringstream kept;
    auto* saved=cout.rdbuf(kept.rdbuf());
    assert(!k6pilot48::select(p,1,424242,"")&&!k6pilot48::select(p,2,424242,""));
    assert(!k6pilot48::select(past,1,424242,"")&&!k6pilot48::select(past,2,424242,""));
    cout.rdbuf(saved);assert(kept.str().empty());

    k6::T t={k6::V{16000,32000,0},k6::V{8000,16000,0},k6::V{8000,16000,0},
             k6::V{30000,60000,0},k6::V{21000,42000,0},k6::V{30000,60000,0}};
    k6pilot48::Endpoints gate(t);
    assert(gate.pure({1,0,0})==1&&gate.pure({8000,16000,0})==1&&gate.pure({30000,60000,0})==3&&
        gate.pure({60000,90000,0})==3&&gate.pure({13400,26800,0})==-1);
    auto verify=[&](k6::V g,int want){
        k6::PlaneLog w;
        const auto b=k6::plane_guarded(t,k6::prepare_plane(t),g,30,w,[](auto&){return true;});
        assert(b&&b->w[want]==30);
    };
    verify({1,0,0},1);verify({8000,16000,0},1);verify({30000,60000,0},3);verify({60000,90000,0},3);
    cout<<"partial_completed "<<p.done<<" cap "<<k6::charge(work)<<" charged "<<k6::charge(p.work)
        <<" no_substitution_arms 2x2 endpoint_ties 4\n";
}

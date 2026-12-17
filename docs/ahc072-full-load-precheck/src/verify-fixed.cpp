#pragma GCC optimize("O3")
#define main initial_tributaries_program
#include "initial.cpp"
#undef main
#include "full-load-screen.hpp"
struct Fixed {Collection value;int skipped=0;long long guard_us=0;};
Fixed evaluate(const Board&b,const Cluster&c,const State&key,const vector<Tape>&plans,
               const Collection& fixed, bool preflight){
    Fixed answer;
    answer.value.r=fixed.r;answer.value.length=fixed.length;
    full_load::Reach optimistic;
    if(preflight){
        auto t=clock();optimistic=full_load::precheck(b,key,c.home,all_sites(c).size());
        answer.guard_us=(clock()-t)*1000000LL/CLOCKS_PER_SEC;
    }
    for(int i=0;i<int(plans.size());++i){
        const auto& x=plans[i];
        if(!optimistic.possibly(x.point)){++answer.skipped;continue;}
        auto t=clock();
        auto r=split(b,c,x,x.point,key);
        answer.value.offer(std::move(r),i,t);
    }
    return answer;
}
bool same(const Moves& a,const Moves& b){
    if(a.size()!=b.size())return false;
    for(int i=0;i<int(a.size());++i)
        if(tie(a[i].v,a[i].k,a[i].dir,a[i].len)!=tie(b[i].v,b[i].k,b[i].dir,b[i].len))return false;
    return true;
}
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    if(argc!=3)return 2;
    ifstream inp(argv[1]);
    auto b=readBoard(inp);auto dd=distance_floor(b);auto c=choose(b,dd);
    auto key=boundary_target(b,c);auto suffix=complete(b,dd,key);
    Collection initial;
    initial.r=separate_legal_prefix(b,dd,c,key);initial.length=initial.r.seq.size();
    vector<Tape> options;
    if(c.color>=0){
        options=branch_tape(c,dd);
        for(int i=0;i<int(options.size());++i){
            auto t=clock();
            auto r=split(b,c,options[i],-1,key);
            initial.offer(std::move(r),i,t);
        }
    }
    auto A=evaluate(b,c,key,options,initial,false);
    auto B=evaluate(b,c,key,options,initial,true);
    assert(A.value.length==B.value.length&&A.value.valid==B.value.valid&&same(A.value.r.seq,B.value.r.seq));
    cout<<"INFO "<<all_sites(c).size()<<' '<<options.size()<<' '<<suffix.size()<<'\n';
    auto report=[&](int arm,const Collection& v,int skipped,long long us){
        cout<<"ARM "<<arm<<' '<<v.length<<' '<<v.count<<' '<<v.valid<<' '<<skipped<<' '
            <<v.w.graph<<' '<<v.w.states<<' '<<v.w.edges<<' '<<v.cpu_us<<' '<<us<<'\n';
        auto s=b.initial;assert(replay(b,s,v.r.seq)&&s==key&&replay(b,s,suffix)&&!remaining(s));
        ofstream writeTo(string(argv[2])+"."+to_string(arm));
        write(b,v.r.seq,writeTo);write(b,suffix,writeTo);
    };
    report(0,initial,0,0); report(1,A.value,A.skipped,A.guard_us);report(2,B.value,B.skipped,B.guard_us);
    return 0;
}

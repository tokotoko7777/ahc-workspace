from pathlib import Path
import hashlib,sys
s=Path('../high-transfer/solver.cpp').read_text()
assert hashlib.sha256(s.encode()).hexdigest()=='266f1260eb064794f039601e4705f46d6ee9ef42ef66036950bc97d317c121df'
# Generate a static D=2 dispatch. Every other branch remains identical in text.
header=Path('library/polar_joint.hpp').read_text()
header=header.replace('#pragma once\n','').replace('#ifndef FJ_PLAN\n#define FJ_PLAN 0\n#endif','#define FJ_PLAN 2')
header=header.replace('#ifndef D2_BANK\n#define D2_BANK 0\n#endif','#define D2_BANK '+str(int(sys.argv[1])))
header='// Trial source: https://github.com/tokotoko7777/ahc-workspace\n'+header
start='''#ifndef AHC025_CERT_TEST
int main() {'''
code='''namespace split025 {
int solve(int n,int q){
    using namespace std;
    using S=cert::Set;
    using P=polar::Piece<S>;
    cert::Book memory(q);Scale sc{nullptr,q,&memory};
    vector<P> v(n);
    for(int i=0;i<n;++i)v[i].pos.add(i);
    auto ask=[&](S a,S b){
        const bool forward=a<b;
        const auto key=forward?cert::Edge{a,b}:cert::Edge{b,a};
        auto it=memory.exact.find(key);
        if(it!=memory.exact.end())return forward?it->second:-it->second;
        return sc.cmp(a.items(),b.items());
    };
    polar::Search<S,decltype(ask)> search(ask,sc.queries);
    P best=search.run(std::move(v),3,6);
    assert(best.pos&&best.neg&&(best.pos|best.neg).size()==n);
    sc.memory=nullptr;
    while(sc.queries>0)sc.single(0,1);
    for(int i=0;i<n;++i)cout<<int(best.pos.contains(S::one(i)))<<(i+1<n?' ':'\\n');
    cout<<flush;
    return 0;
}
}
'''
key='    if(!(std::cin>>n>>d>>q)) return 1;'
assert s.count(start)==s.count(key)==1
s=s.replace(start,header+'\n'+code+'\n'+start).replace(key,key+'\n    if(d==2)return split025::solve(n,q);')
Path(sys.argv[2]).write_text(s)

from pathlib import Path
r=Path(__file__).resolve().parent.parent
old=(r/'src/incumbent.cpp').read_text()
a=old.index('void latent(')
b=old.index('\n#include <algorithm>',a)
core=old[a:b].strip()
core=core.replace('void latent(','void latent_probe(',1)
core=core.replace('std::vector<std::vector<std::array<int,2>>>* final_particles=nullptr) {',
                  'std::vector<std::vector<std::array<int,2>>>* final_particles=nullptr,int arm=0) {')
core=core.replace('    const int step_limit=panel?56:LATENT_STEPS;','')
core=core.replace('    for(int j=0;j<particles;++j){','''    for(int j=0;j<particles;++j){
        const int step_limit=panel?((arm>=1&&(j&1))?32:56):LATENT_STEPS;''')
core=core.replace('0.71f*it/step_limit','0.71f*it/(panel?56:step_limit)')
original=(r/'src/hub-wire.cpp').read_text()
a=original.index('namespace wire045 {')
b=original.index('G fixed_groups(',a)
feed=original[a:b].replace('    latent(m,&old.panel);\n    assert(old.panel.size()==8);\n','')+'\n}\n'
head='''#define AHC045_UNIT
#include <ctime>
#include "incumbent.cpp"
#include "../directedlibrary/conditional-ordinal-coordinate.hpp"
'''
main=r'''
int main(int argc,char** argv){
    using namespace wire045;
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Model m{.stop=certified_mst::Clock::now()+std::chrono::seconds(18)};
    if(!(std::cin>>m.n>>m.m>>m.budget>>m.limit>>m.width))return 1;
    m.sizes.resize(m.m);m.pos.resize(m.n);
    std::vector<ahc045_axis::BoundingBox> boxes(m.n);
    for(auto& s:m.sizes)std::cin>>s;
    for(int i=0;i<m.n;++i){
        auto& q=m.pos[i];std::cin>>q.lx>>q.rx>>q.ly>>q.ry;
        boxes[i]={{q.lx,q.ly},{q.rx,q.ry}};
    }
    m.measure();
    if(argc==2&&std::string(argv[1])=="plan"){
        auto g=m.groups();int marked=0;
        for(int s:m.sizes)if(2<=s&&s<=m.limit)marked+=s;
        const bool scope=marked*2>=m.n||m.limit>=7;
        std::vector<int> seen(m.n);
        std::vector<std::vector<int>> Q;
        auto t=certified_mst::Clock::now();
        if(scope)iq045::plan<IQ_PLAN>(m,g,iq045::budget(m),seen,t,m.stop,[&](const auto& w){Q.push_back(w);});
        std::cout<<Q.size()<<'\n';
        for(auto& s:Q){std::cout<<s.size();for(int u:s)std::cout<<' '<<u;std::cout<<'\n';}
        return 0;
    }
    EarlyObservation045 early;
    observe(m,early);
    assert(early.used>=3);
    ahc045_axis::AxisModel check(boxes,m.inequalities);
    for(int bag=0;bag<2;++bag){
        for(int k=0;k<3;++k){
            const int a=bag==0?k:2-k;
            auto beg=std::clock();
            auto panel=early.panel;
            latent_probe(m,&panel,certified_mst::Clock::time_point::max(),nullptr,a>0);
            const auto grad=std::clock();
            assert(panel.size()==8);
            ahc045_axis::DirectedStats work;
            if(a==2){
                ahc045_axis::AxisModel model(boxes,m.inequalities);
                for(int j=1;j<8;j+=2){
                    auto w=model.directed(panel[j],96);
                    work.focus+=w.focus;work.axis_probes+=w.axis_probes;work.proposals+=w.proposals;
                    work.bounds+=w.bounds;work.lengths+=w.lengths;work.checks+=w.checks;work.accept+=w.accept;
                }
            }
            auto end=std::clock();
            std::uint64_t bad=0,loss=0;
            for(auto& x:panel){auto [g,w]=check.loss(x);bad+=g;loss+=w;}
            const auto x=[&](auto d){return (1000000LL*d)/CLOCKS_PER_SEC;};
            std::cout<<bag<<' '<<a<<' '<<early.used<<' '<<check.comparison_count()<<' '
                <<x(grad-beg)<<' '<<x(end-beg)<<' '<<bad<<' '<<loss<<' '
                <<work.focus<<' '<<work.axis_probes<<' '<<work.proposals<<' '
                <<work.bounds<<' '<<work.lengths<<' '<<work.checks<<' '<<work.accept<<'\n';
        }
    }
}
'''
(r/'src/ordinal-short-probe.cpp').write_text(head+core+'\n'+feed+main)

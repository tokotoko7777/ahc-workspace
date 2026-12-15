from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'incumbent.cpp').read_text()
s=s.replace('#define AHC030_WORLD_CAP 60000','#define AHC030_WORLD_CAP 108000')
def sub(a,b):
 global s
 assert s.count(a)==1,a[:100]
 s=s.replace(a,b)
sub('using namespace std;','using namespace std;\nnamespace component30 {void report();}\nnamespace signatures30 {void print();}')
sub('  bool answer(const vector<int>& cells){','  bool answer(const vector<int>& cells){\n    component30::report();signatures30::print();')
sub('namespace posterior30 {',(p/'costtree.inc').read_text()+'\nnamespace posterior30 {')
sub('        if(fine){\n            vector<double> local','        weightedcut30::Answer exact;\n        int guess_group=best;\n        if constexpr(AHC030_WEIGHTED_CUT){\n            if(group_count<=AHC030_WEIGHTED_CUT_K&&b.live.size()<=240&&Clock::now()<stop)\n                exact=weightedcut30::select(b,s,can_guess,stop);\n        }\n        auto select_exact=[&](){\n            if(exact.group>=0){guess=true;guess_group=exact.group;}\n            else if(exact.cell>=0){\n                guess=false;\n                auto it=find_if(pool.begin(),pool.end(),[&](auto& q){return q.cs.size()==1&&q.cs[0]==exact.cell;});\n                if(it==pool.end())pool.emplace_back(vector<int>{exact.cell}),k=pool.size()-1;\n                else k=it-pool.begin();\n            }\n        };\n        if(fine){\n            vector<double> local')
sub('            double risk=blind;\n            guess=can_guess; bool got=false;','            double risk=blind;\n            guess=can_guess;\n            bool got=exact.cost<blind||(exact.cost<1e90&&!can_guess);\n            if(got){select_exact();risk=exact.cost;}')
sub('        }else if(can_guess&&b.group[best]>=(AHC030_POSTERIOR_VALUE==0?.65:.70))guess=true;','        }else if(exact.cost<1e90)select_exact();\n        else if(can_guess&&b.group[best]>=(AHC030_POSTERIOR_VALUE==0?.65:.70))guess=true;')
sub('            if(terminal::submit(s,b.masks[best],w))return true;\n            ++st.wrong;b.wrong(best);continue;','            if(terminal::submit(s,b.masks[guess_group],w))return true;\n            ++st.wrong;b.wrong(guess_group);continue;')
sub('void ask_survey(Solver& s,Belief& b,const Probe& q,const int total){\n    int y=s.survey(q.cs);',
    'void condition(Solver& s,Belief& b,const Probe& q,const int total,int y){')
sub('void trace() {','''void ask_survey(Solver& s,Belief& b,const Probe& q,const int total){
    const int y=s.survey(q.cs);condition(s,b,q,total,y);
}
void trace() {''')
a='''namespace terminal {
void improved(Solver& s,int mode,Clock::time_point stop){'''
sub(a,(p/'sample_search.inc').read_text()+'\n'+(p/'messages.inc').read_text()+'\n'+(p/'signatures.inc').read_text()+'\n'+a)
sub('    Work stats;\n    for(int iter=0;iter<s.L;++iter){',
    '''    Work stats;
    std::optional<component30::Model> early;
    signatures30::Memo book;
    const auto rich_end=min(stop,Clock::now()+chrono::milliseconds(AHC030_JOIN_GLOBAL_START));
    if constexpr(AHC030_COMPONENT_EARLY)
        if(s.m>=AHC030_EARLY_MIN_M)early.emplace(s,min(stop,Clock::now()+chrono::milliseconds(AHC030_EARLY_BUDGET)));
    for(int iter=0;iter<s.L;++iter){''')
sub('AHC030_WORLD_JOIN==2?15:8);','AHC030_WORLD_JOIN==2?AHC030_EXACT_JOIN_MS:8);')
sub('const int cap=s.shapes.size()==2?max(140000,AHC030_WORLD_CAP):AHC030_WORLD_CAP;',
    'const int cap=s.m==2?max(140000,AHC030_WORLD_CAP):(AHC030_COMPONENT_JOIN&&s.m<AHC030_SIGNATURE_MIN_M?60000:AHC030_WORLD_CAP);')

sub('''                const bool done=posterior30::decide(s,p,stats,stop);''',
    '''                if(early)for(const auto& f:early->surveys){
                    if(Clock::now()>=stop)break;
                    posterior30::condition(s,p,posterior30::Probe(f.cells),s.total,f.y);
                }
                if(early&&!early->rejected.empty())std::erase_if(p.live,[&](int h){return early->rejected.contains(p.w[h].w.support);});
                assert(!p.live.empty());
                const bool done=posterior30::decide(s,p,stats,stop);''')
sub('''        const int q=s.next_dig();
        if(q<0)break;
        s.dig(q);''',
    '''        if(early&&early->one(iter,comps)){if(early->solved)return;continue;}
        const int q=s.next_dig();
        if(q<0)break;
        s.dig(q);''')

sub('        for(auto& p:comps)process(s,p,stats,stop,true);',"""        vector<shared_ptr<const signatures30::Exact>> zs;
        signatures30::Weight weight(s.m);
        bool got_join=false;
        for(auto& p:comps){
            if(AHC030_COMPONENT_JOIN&&s.m>=AHC030_SIGNATURE_MIN_M){
                const auto end=min(rich_end,Clock::now()+chrono::milliseconds(AHC030_SIGNATURE_MS));
                const auto q=Clock::now()<end?book.get(s,p,end):std::shared_ptr<const signatures30::Exact>{};
                if(q)++signatures30::met.asked;
                if(q&&q->complete){
                    signatures30::hydrate(s,p,*q,stats,stop,true);
                    if(AHC030_COMPONENT_JOIN>=2)signatures30::probabilities(s,*q,weight);
                    ++signatures30::met.complete;got_join|=p.var.size()>1;
                }else{
                    ++signatures30::met.shortfall;process(s,p,stats,stop,true);
                }
                zs.push_back(q);
            }else process(s,p,stats,stop,true);
        }""")
sub('        auto pool=assemble(s,comps);',"""        if constexpr(AHC030_COMPONENT_JOIN>0&&AHC030_POSTERIOR)if(got_join&&s.m>=3){
            auto p=signatures30::expand(s,zs,AHC030_WORLD_CAP,min(stop,Clock::now()+chrono::milliseconds(AHC030_EXACT_JOIN_MS)));
            if(!p.w.empty()){
                ++signatures30::met.global;
                if(early){
                    for(const auto& f:early->surveys){
                        if(Clock::now()>=stop)break;
                        posterior30::condition(s,p,posterior30::Probe(f.cells),s.total,f.y);
                    }
                    if(!early->rejected.empty())std::erase_if(p.live,[&](int h){return early->rejected.contains(p.w[h].w.support);});
                }
                assert(!p.live.empty());
                if(!posterior30::decide(s,p,stats,stop)){posterior30::trace();backup(s,stats);}
                return;
            }
        }
        auto pool=assemble(s,comps);""")
sub('        const int q=s.next_dig();',"""        int q=s.next_dig();
        if constexpr(AHC030_COMPONENT_JOIN>=2)if(got_join){
            int t=signatures30::next(s,weight,jmust,jmay);if(t>=0)q=t,++signatures30::met.weighted;
        }""")
(p/'candidate.cpp').write_text(s)

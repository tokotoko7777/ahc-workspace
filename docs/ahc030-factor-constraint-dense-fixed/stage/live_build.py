import argparse,hashlib
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('--base',type=Path,default=Path('../ahc030_stop_policy_20261216/build/strong.cpp'))
p.add_argument('--out',type=Path,default=Path('run/live.cpp'))
a=p.parse_args()
r=a.base.read_bytes()
assert hashlib.sha256(r).hexdigest()=='af116d45042d308d66175f34932712106e9709231484ccb69dc81e3e7080efc3'
s=r.decode();base=Path(__file__).parent
def swap(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
s='#ifndef DENSE_LIVE_MODE\n#define DENSE_LIVE_MODE 0\n#endif\n'+s
swap('namespace component30 {void report();}', 'namespace component30 {void report();}\nnamespace dense_live30 {void report();}')
swap('component30::report();signatures30::print();', 'component30::report();signatures30::print();\n    if constexpr(DENSE_LIVE_MODE)dense_live30::report();')
k='namespace terminal {\nvoid improved(Solver& s,int mode,Clock::time_point stop){'
swap(k,'\n'.join((base/n).read_text() for n in ('factor.inc','dense.inc','live_hook.inc'))+'\n'+k)
swap('        bool got_join=false;','''        bool got_join=false,got_dense=false;
        signatures30::Weight dense_weight(s.m);
        vector<int> needs_dense;''')
swap('const auto q=Clock::now()<end?book.get(s,p,end):std::shared_ptr<const signatures30::Exact>{};', '''auto q=Clock::now()<end?book.get(s,p,end):std::shared_ptr<const signatures30::Exact>{};
                if constexpr(DENSE_LIVE_MODE==3){
                    if((!q||!q->complete)&&dense_live30::gate(p)){
                        const auto begin=Clock::now(),end=dense_live30::quota(rich_end);
                        if(begin<end){
                            ++dense_live30::u.attempts;
                            auto e=signatures30::meet(s,p,end,90000);
                            dense_live30::charge(begin);
                            if(e.complete){
                                ++dense_live30::u.fit;++dense_live30::u.extra;
                                q=make_shared<signatures30::Exact>(move(e));
                            }else ++dense_live30::u.timeout;
                        }
                    }
                }''')
swap('++signatures30::met.shortfall;process(s,p,stats,stop,true);','''++signatures30::met.shortfall;
                    if constexpr(DENSE_LIVE_MODE==1||DENSE_LIVE_MODE==2)
                        needs_dense.push_back(int(&p-comps.data()));
                    process(s,p,stats,stop,true);''')
swap('''        if(early&&early->one(iter,comps)){if(early->solved)return;continue;}
        int q=s.next_dig();''','''        if(early&&early->one(iter,comps)){if(early->solved)return;continue;}
        if constexpr(DENSE_LIVE_MODE==1||DENSE_LIVE_MODE==2)for(int i:needs_dense)
            got_dense|=dense_live30::give(s,comps[i],dense_weight,min(stop,rich_end));
        int q=s.next_dig();''')
swap('''        if(q<0)break;
        s.dig(q);
    }
    backup(s,stats);
}''','''        if constexpr(DENSE_LIVE_MODE==1||DENSE_LIVE_MODE==2)if(got_dense){
            for(int i=0;i<s.m;++i)if(!dense_weight[i].empty())weight[i]=move(dense_weight[i]);
            const int r=signatures30::next(s,weight,jmust,jmay);
            ++dense_live30::u.next;dense_live30::u.changed+=r>=0&&q!=r;
            if constexpr(DENSE_LIVE_MODE==2)if(r>=0)q=r;
        }
        if(q<0)break;
        s.dig(q);
    }
    backup(s,stats);
}''')
a.out.write_text(s)

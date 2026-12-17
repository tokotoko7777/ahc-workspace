from pathlib import Path
def read(f):return Path(f).read_text()
s=read('incumbent.cpp')
def once(old,new):
 global s
 assert s.count(old)==1, (old,s.count(old))
 s=s.replace(old,new)
once('#ifndef AHC025_CERT_TEST\nint main() {',read('library/merge-insertion-order.hpp').replace('#pragma once','')+'\n'+read('replay.inc')+'\n'+read('market.inc')+'''
#ifndef AHC025_CERT_TEST
int main(int argc,char**argv) {
#ifdef PIVOT_POLICY
    constexpr int mode=PIVOT_POLICY;
#else
    const int mode=argc==1?2:std::stoi(argv[1]);
#endif
    std::unique_ptr<Moments> tail;
    int bank=0;
''')
once('''    auto ordered=low?std::vector<std::vector<int>>{std::move(items)}:
        budgeted_order_buckets(std::move(items),q-reserve,askOrder,rng);''','''    std::vector<std::vector<int>> ordered;
    if(low) ordered.emplace_back(std::move(items));
    else if(!mode) ordered=budgeted_order_buckets(std::move(items),q-reserve,askOrder,rng);
    else {
        scale.memory=nullptr;
        ordered=pivot25::replay(std::move(items),q-reserve,askOrder,book,rng,mode);
        scale.memory=&book;
        assert(scale.queries==q-pivot25::audit.real);
        if(mode==1||mode>=4) {
            bank=std::max(0,pivot25::audit.synthetic-pivot25::audit.real);
            scale.queries-=bank;
            pivot25::audit.reserved=bank;
        }
    }''')
once('''          if(tri)multi025::run(b,scale,book,rng,stop);
          scale.model=nullptr;''','''          if(tri)multi025::run(b,scale,book,rng,stop);
          scale.model=nullptr;
          if(bank>0&&mode>=4)tail=std::move(model);''')
once('    cert::stats.used=cert::stats.remaining-scale.queries;', '''    if(bank>0&&tail&&mode>=4&&cert::Clock::now()<stop){
        const int extra=scale.queries;
        scale.queries=bank;
        scale.model=tail.get();
        const int prev=shared25::stat.realized;
        if(mode==4)shared25::run(b,scale,book,rng,stop);
        else pivot25::auction(b,scale,book,rng,stop,mode);
        scale.model=nullptr;
        pivot25::audit.used=bank-scale.queries;
        pivot25::audit.success=shared25::stat.realized-prev;
        scale.queries+=extra;
    }else scale.queries+=bank;
#ifdef PIVOT_LOG
    {auto a=pivot25::audit;
    std::cerr<<"PIVOT "<<mode<<" "<<a.real<<" "<<a.synthetic<<" "<<a.unsettled<<" "<<a.reserved<<" "<<a.used<<" "<<a.success<<" "<<a.probes<<" "<<scale.queries<<" "<<shared25::stat.realized<<"\\n";}
#endif
    cert::stats.used=cert::stats.remaining-scale.queries;''')
Path('study.cpp').write_text(s)

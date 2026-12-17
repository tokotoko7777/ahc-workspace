from pathlib import Path
from run import sha
s=Path('source/study.cpp').read_text()
src=Path('incumbent.cpp').read_text()
assert sha(src.encode())=='a040365864109aec4d063f9a13a16b5f5360aca14644517872844eb38d7db958'
def edit(x,o,n):
 assert x.count(o)==1,o
 return x.replace(o,n)
a=s.index('int main(int argc,char**argv) {')
b=s.index('    std::unique_ptr<Moments> tail;',a)
s=s[:a]+'int main() {\n'+s[b:]
a=s.index('#ifdef PIVOT_LOG');b=s.index('#endif',a)+len('#endif')
s=s[:a]+s[b:]
s=edit(s,'Query physical,cert::Book& book,mt19937& rng,int mode) {','Query physical,cert::Book& book,mt19937& rng) {')
a=s.index('    if(mode==3 && audit.unsettled)');b=s.index('    return buckets;',a)
s=s[:a]+s[b:]
s=edit(s,'    else if(!mode) ordered=budgeted_order_buckets(std::move(items),q-reserve,askOrder,rng);\n','')
s=edit(s,'ordered=pivot25::replay(std::move(items),q-reserve,askOrder,book,rng,mode);','ordered=pivot25::replay(std::move(items),q-reserve,askOrder,book,rng);')
s=edit(s,'if(mode==1||mode>=4) {','{')
s=edit(s,'if(bank>0&&mode>=4)tail=std::move(model);','if(bank>0)tail=std::move(model);')
s=edit(s,'if(bank>0&&tail&&mode>=4&&cert::Clock::now()<stop){','if(bank>0&&tail&&cert::Clock::now()<stop){')
s=edit(s,'''        if(mode==4)shared25::run(b,scale,book,rng,stop);
        else pivot25::auction(b,scale,book,rng,stop,mode);''','''        pivot25::auction(b,scale,book,rng,stop);''')
s=edit(s,'void auction(Balancer& b,Scale& sc,cert::Book& book,mt19937& rng,cert::Clock::time_point stop,int style)','void auction(Balancer& b,Scale& sc,cert::Book& book,mt19937& rng,cert::Clock::time_point stop)')
s=edit(s,'                if(style==6&&need>1)continue; // one-sided proofs only\n','')
Path('solver.cpp').write_text(s)
a=s.index('// The old schedule finishes first.');b=s.index('#ifndef AHC025_CERT_TEST',a)
r=s[:a]+s[b:]
a=r.index('        {\n            bank=std::max(0,pivot25::audit.synthetic')
b=r.index('    }\n    if(hinge::exact)',a)
r=r[:a]+r[b:]
a=r.index('    if(bank>0&&tail&&cert::Clock::now()<stop){')
b=r.index('    cert::stats.used=cert::stats.remaining-scale.queries;',a)
r=r[:a]+r[b:]
r=edit(r,'          if(bank>0)tail=std::move(model);\n','')
r=edit(r,'    std::unique_ptr<Moments> tail;\n    int bank=0;','')
Path('extension.cpp').write_text(r)
for name,t in [('oldwork',src),('strong',r)]:
 s=edit(t,'inline constexpr int volume=35;', 'inline constexpr int volume=48;')
 Path(name+'.cpp').write_text(s)

from pathlib import Path
import hashlib,argparse
p=argparse.ArgumentParser()
p.add_argument('--arm',choices=['solver','raw','oldwork','shadow','caponly','short','wide','scope'],default='solver')
p.add_argument('--out',type=Path);p.add_argument('--scope',default='low&&d>=3')
p.add_argument('--steps',type=int,default=550000)
p.add_argument('--width',type=int,default=44)
a=p.parse_args()
t=Path('incumbent.cpp').read_text()
assert hashlib.sha256(t.encode()).hexdigest()=='04700d76a901b392fb29d2d5f01a58d388975c67614b3fbceb315ca1adfaf412'
def put(x,y):
 global t
 assert t.count(x)==1,(x,t.count(x))
 t=t.replace(x,y)
if a.arm=='oldwork':
 put('rng,stop,75000);',f'rng,stop,({a.scope})?{a.steps}:75000);')
 if a.width!=44:put('constexpr int bound=44;',f'const int bound=({a.scope})?{a.width}:44;'.replace(a.scope,'b.d>=3'))
else:
 def read(path):return Path(path).read_text().replace('#pragma once\n','')
 add=read('library/gaussian_site.hpp')+'\n'+read('library/positive_hinge.hpp')+'\n'+read('production.inc')+'\n'
 if a.arm=='short':add=add.replace('size()%18','size()%36')
 if a.arm=='shadow':add=add.replace('inline EP ep;','inline EP ep; inline std::unique_ptr<Moments> shadow;')
 put('struct Scale {',add+'struct Scale {')
 put('    const bool low=q<10*n;',f'''    const bool low=q<10*n;
    hinge::active={a.scope};
    if(hinge::active){{hinge::ep.until=stop;hinge::ep.sites.reserve(q);}}''')
 if a.arm=='shadow':
  put('if(!memory->exact.contains(c))model->observe(l,r,result);','''if(!memory->exact.contains(c)){
                    if(hinge::active){
                        if(!hinge::shadow)hinge::shadow=std::make_unique<Moments>(*model);
                        hinge::ep.observe(*hinge::shadow,l,r,result);
                    }
                    model->observe(l,r,result);
                }''')
 elif a.arm!='caponly':
  put('if(!memory->exact.contains(c))model->observe(l,r,result);','''if(!memory->exact.contains(c)){
                    if(hinge::active)hinge::ep.observe(*model,l,r,result);
                    else model->observe(l,r,result);
                }''')
 if a.arm!='shadow':
  put('''            const double mg=m[a]-m[c],sg=sqrt(gv);''','''            const double mg=m[a]-m[c],sg=sqrt(gv);
            ahc::positive_hinge window;
            if(hinge::active)window.reset(mg,sg);''')
  code='''                if(hinge::active&&cost){
                    // EARLY
                    gain=hinge::price(window,gain,mt,mc,tv,cv,gv,gxt,prior,s,t);
                }
                double v=cost?gain/cost:1.e6+gain;'''
  if a.arm!='raw':
   code=code.replace('// EARLY','''// A cap can only lower the current independent priority.
                    // With a full heap, avoid all work on an already dominated offer.
                    if(shortl.size()==44) {
                        double upper=gain/cost;
                        if(a==pendingA&&c==pendingB)upper*=1.05;
                        if(upper<=shortl.front().value&&upper<=best.value)return;
                    }''')
  put('''                double v=cost?gain/cost:1.e6+gain;''',code)
 if a.arm=='wide':
  put('constexpr int bound=44;','const int bound=hinge::active?68:44;')
  put('if(shortl.size()==44)','if(shortl.size()==68)')
(a.out or Path(a.arm+'.cpp')).write_text(t)

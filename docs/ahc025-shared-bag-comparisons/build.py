#!/usr/bin/env python3
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'incumbent.cpp').read_text()
s='\n#ifndef H25_LEGACY_RESTART\n#define H25_LEGACY_RESTART 1\n#endif\n'+s
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
put('#ifndef AHC025_CERT_TEST',(p/'consistency_project.inc').read_text()+(p/'dense_risk.inc').read_text()+(p/'conditional_particles.inc').read_text()+(p/'shared_layers.inc').read_text().replace('@INSERT_LOOKAHEAD@',(p/'exact_lookahead.inc').read_text())+(p/'rebalance_calibration.inc').read_text()+(p/'two_bag_residual.inc').read_text()+(p/'multibag.inc').read_text()+(p/'initial_state.inc').read_text()+'\n#ifndef AHC025_CERT_TEST')
s='#ifndef H25_MULTI\n#define H25_MULTI 0\n#endif\n#ifndef H25_START_D\n#define H25_START_D 0\n#endif\n#ifndef H25_D2_TIMEBANK\n#define H25_D2_TIMEBANK 0\n#endif\n'+s
put('''          chain025::run(b,scale,book,rng,stop);
          scale.model=nullptr;''','''          const int endbank=H25_TWOBAG&&b.d==2?
              std::min(scale.queries,scale.queries*H25_D2_SHARE/100):0;
          const int tri=H25_MULTI&&b.d>=8?
              std::min(scale.queries, reserve*H25_MULTI/100):0;
          scale.queries-=endbank+tri;
          const auto oldstop=endbank?stop-std::chrono::milliseconds(H25_D2_TIMEBANK):stop;
          if constexpr(H25_POLICY){
              if(H25_START_D<=b.d)shared25::run(b,scale,book,rng,oldstop);
              else chain025::run(b,scale,book,rng,oldstop);
          }else chain025::run(b,scale,book,rng,oldstop);
          scale.queries+=endbank+tri;
          if(endbank)two25::run(b,scale,book,rng,stop,H25_TWOBAG);
          if(tri)multi025::run(b,scale,book,rng,stop);
          scale.model=nullptr;''')
put('''        if(path.size()<=1){++m.fail;continue;}
        int preferred=1;''','''        if constexpr(H25_LEGACY_RESTART>1){
            auto merit=[&](const vector<Partition>& p){
                double z=1e9;
                for(int i=1;i<int(p.size());++i)z=min(z,abs(p[i].transfer-target));
                return z;
            };
            double val=merit(path);
            for(int k=1;k<H25_LEGACY_RESTART;++k){
                if((k&3)==0 && cert::Clock::now()>=stop)break;
                auto x=(it+k)%3==1?compound(b,a,c,u,target,rng):stairs(b,a,c,u,target,rng,AHC025_CHAIN_MODE);
                const double w=merit(x);
                if(w<val){val=w;path=std::move(x);}
            }
        }
        if(path.size()<=1){++m.fail;continue;}
        int preferred=1;''')
put('''    cert::stats.ranks=q-scale.queries;''','''    std::unique_ptr<Moments> prepared25;
    if constexpr(H25_CALIB){
        if(!low){
            prepared25=std::make_unique<Moments>(b.w,ordered,d,AHC025_NOISE);
            scale.model=prepared25.get();
            project025::calibrate(b,scale,book,*prepared25,rng,stop,H25_CALIB);
            scale.model=nullptr;
        }
    }
    if constexpr(H25_START_REPLAN){
        if(!low&&d>=3){
            if(!prepared25)prepared25=std::make_unique<Moments>(b.w,ordered,d,AHC025_NOISE);
            init25::replan(b,*prepared25,rng,stop,70000,H25_START_REPLAN);
        }
    }
    cert::stats.ranks=q-scale.queries;''')
put('''          std::unique_ptr<Moments> model=std::make_unique<Moments>(b.w,ordered,d,AHC025_NOISE);''','''          auto model=prepared25?std::move(prepared25):std::make_unique<Moments>(b.w,ordered,d,AHC025_NOISE);''')
(p/'engine.cpp').write_text(s)

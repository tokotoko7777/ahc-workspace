#!/usr/bin/env python3
"""Minimal production diff to the 11-equivalent baseline. Only middle Q and D<=7 are active."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'incumbent.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(s.count(a),a)
 s=s.replace(a,b)
put('''void valueExchange(Balancer& b,Scale& scale,Book& book,Moments& model,mt19937& rng,Clock::time_point stop){''','''template<bool SaveComparisons=false>
void valueExchange(Balancer& b,Scale& scale,Book& book,Moments& model,mt19937& rng,Clock::time_point stop){''')
put('''            best={};
            while(!shortl.empty()){''','''            best={};
            // Price memo only for this unchanged state/round. Keep heap order
            // and proposal multiplicity exactly as before.
            struct Memo {int a=-1,b=-1;Set x,y;double v=0.;};
            array<Memo,128> mem;
            while(!shortl.empty()){''')
put('''                const double gain=JointGain::value(p.mt,p.mc,p.st,p.sc,p.corr,p.knownX,p.knownY,p.prior);
                const double v=gain/p.cost;''','''                auto calc=[&]{return JointGain::value(p.mt,p.mc,p.st,p.sc,p.corr,p.knownX,p.knownY,p.prior);};
                double gain;
                if constexpr(SaveComparisons){
                    const auto h=cert::EdgeHash{}(cert::Edge{p.x,p.y})^uint64_t(p.a*317+p.b*11);
                    auto& z=mem[h&127];
                    if(z.a==p.a&&z.b==p.b&&z.x==p.x&&z.y==p.y)gain=z.v;
                    else{gain=calc();z={p.a,p.b,p.x,p.y,gain};}
                }else gain=calc();
                const double v=gain/p.cost;''')
put('''        if(s==cert::unknown)s=ask(x,y);
        if(!s){pendingA=pendingB=-1;continue;}
        if(t==cert::unknown)t=ask(A,B);
        pendingA=pendingB=-1;
        if(!t||s!=t)continue;''','''        // G=T+C. If the proven sign of G contradicts the first
        // observed sign, the complementary sign cannot certify this move.
        // Uncertain values select the order only; they never prove a move.
        if(SaveComparisons&&s==cert::unknown&&t==cert::unknown&&pdir!=cert::unknown&&pdir*mc/sc<pdir*mt/st){
            t=ask(A,B);
            if(!t||t!=pdir){pendingA=pendingB=-1;continue;}
        }
        if(s==cert::unknown)s=ask(x,y);
        if(!s){pendingA=pendingB=-1;continue;}
        if(SaveComparisons&&t==cert::unknown&&pdir!=cert::unknown&&s!=pdir){
            pendingA=pendingB=-1;continue;
        }
        if(t==cert::unknown)t=ask(A,B);
        pendingA=pendingB=-1;
        if(!t||s!=t)continue;''')
put('''            forest025::valueExchange(b,scale,book,*calibrated,rng,stop);''','''            if(q>=3*n&&d<=7)forest025::valueExchange<true>(b,scale,book,*calibrated,rng,stop);
            else forest025::valueExchange<false>(b,scale,book,*calibrated,rng,stop);''')
(p/'candidate-minimal.cpp').write_text(s)

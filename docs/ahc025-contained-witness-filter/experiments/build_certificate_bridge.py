#!/usr/bin/env python3
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-gated.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
put('''#ifndef WB_GATED''','''#ifndef WB_BRIDGE
#define WB_BRIDGE 0
#endif
#ifndef WB_GATED''')
put('''conflict=0,unshifted=0;} stat;''','''conflict=0,unshifted=0,bridge_scanned=0,bridge_new=0,bridge_windows=0,bridge_recorded=0;} stat;''')
put('''void diag(const Balancer& b,const Moments& m,int step){''','''// Exact: G=T+C. If G>W(R)>=T, or G=W(R)>T, then C>0.
// Similarly below a higher T proves C<0. Applies only to full A/B measurements,
// not residual-only universal auxiliary masks. Assignment stays frozen in calibration.
void inferBridge(Book& book,const Line& z,int reply,const vector<Set>& G){
    if(!z.auxiliary)return;
    const int a=z.direction>0?z.a:z.c,c=z.direction>0?z.c:z.a;
    const int g=reply*z.direction;
    const Set A=G[a],B=G[c],R=z.R;
    assert(A.cut(B)==A&&A.cut(R)==A&&B.cut(R)==B);
    auto proof=[&](int i,Set y){
        const Set x=Set::one(i);
        if(A.size()==1&&!y)return;
        ++stat.bridge_scanned;
        // No move can be strictly good in this direction if T is nonpositive.
        if(book.infer(x,y)!=1)return;
        int f=book.infer(x,R|y);
        if(f==cert::unknown&&book.rankDag){
            R.each([&](int r){
                const bool le=(*book.rankDag)[r].contains(x);
                const bool ge=(*book.rankDag)[i].contains(Set::one(r));
                if(le){
                    if(!ge||R.size()+y.size()>1)f=-1;
                    else if(f==cert::unknown)f=0;
                }
            });
        }
        if(f==cert::unknown)return;
        int sign=0;
        if(g>=0&&f<=0&&(g>0||f<0))sign=1;
        if(g<=0&&f>=0&&(g<0||f>0))sign=-1;
        if(!sign)return;
        const Set left=A.cut(x),right=B.cut(y);
        const int existing=book.infer(left,right);
        assert(existing==cert::unknown||existing==sign);
        if(existing!=cert::unknown)return;
        ++stat.bridge_new;
        if constexpr(WB_BRIDGE>=2){
            book.remember(left,right,sign);++stat.bridge_recorded;
        }
    };
    int before=stat.bridge_new;
    for(int i:A.items()){
        proof(i,{});
        B.each([&](int j){proof(i,Set::one(j));});
    }
    stat.bridge_windows+=before!=stat.bridge_new;
}
void diag(const Balancer& b,const Moments& m,int step){''')
put('''        bounds.learn(bestLine,actual);++stat.used;''','''        bounds.learn(bestLine,actual);++stat.used;
        if constexpr(WB_BRIDGE){if(mode<=4)inferBridge(book,bestLine,actual,G);}''')
put('''<<" wb_raw="<<stat.unshifted<<''','''<<" wb_raw="<<stat.unshifted<<" wb_bridge_scanned="<<stat.bridge_scanned
                  <<" wb_bridge_new="<<stat.bridge_new<<" wb_bridge_windows="<<stat.bridge_windows
                  <<" wb_bridge_recorded="<<stat.bridge_recorded<<''')
(p/'engine-bridge.cpp').write_text(s)

#define CONTEXT56_EXTERNAL_MAIN
#include "engine.cpp"
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;p.read();
    const int len=p.positions.size(),band=max(2,int(sqrt(double(len))));
    const int upper=min(len,2+2*band);
    FlatCompile legacy(len);auto best=legacy.compile(p,1,0);
    WildCompile w(p.t);Road056 road(p);
    auto keep=[&](Program x){if(x.cost()<best.cost())best=move(x);};
    for(int q=max(2,band/2);q<=upper&&q+1<best.cost();q+=max(1,band/8)){
        keep(legacy.compile(p,q,2));
        keep(legacy.compile(p,q,3));
        keep(w.compile(p,q,2,&road));
    }
    for(int q=max(2,best.Q-3),hi=min(upper,best.Q+3);q<=hi;++q)
        keep(w.compile(p,q,2,&road));
    const auto z=context56::capture(p,best);assert(z.ok&&int(z.step.size())==len);
    p.print(best);
}

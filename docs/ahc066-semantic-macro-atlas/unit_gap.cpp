#define AHC066_NO_MAIN
#include "candidate.cpp"
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    World w;w.read(cin);
    if(w.m<8)return 0;
    uint32_t rng=9917883;
    long long trials=0,wins=0;
    for(string word:{"FFFF","FFRFFL","FFFFFRRFFFFFF"}){
        Nav nav(w,word);
        vector<int> o(w.m);iota(o.begin(),o.end(),0);
        for(int i=0;i<20;++i){
           for(int j=0;j<w.m;++j)swap(o[j],o[rn(rng)%w.m]);
           int begin=rn(rng)%(w.m-6),lo=begin+4,tail=lo+rn(rng)%(w.m-2-lo);
           array<int,6> slots{begin,begin+1,begin+2,tail,tail+1,tail+2},at;
           for(int j=0;j<6;++j)at[j]=o[slots[j]];
           sort(at.begin(),at.end());
           C ref=BIG;
           do{
             auto x=o;
             for(int j=0;j<6;++j)x[slots[j]]=at[j];
             ref=min(ref,nav.eval(x));
           }while(next_permutation(at.begin(),at.end()));
           vector<int> x;
           const C z=nav.gap_exact(o,slots,&x);
           assert(z==ref&&z==nav.eval(x));
           ++trials;wins+=z<nav.eval(o);
        }
    }
    cout<<trials<<' '<<wins<<'\n';
}

// Independent DP over all legal d values on small models.
#define main ahc075_solver_entry_unused
#include "main.cpp"
#undef main

i64 count_at(const vector<int>& cards,int k) {
    vector<i64> ways(k+1);
    ways[0]=1;
    for(int w:cards)for(int z=k;z>=w;--z)ways[z]+=ways[z-w];
    return accumulate(ways.begin(),ways.end(),0LL);
}
int main() {
    for(int i=0;i<=N;i++){
        choose_[i][0]=choose_[i][i]=1;
        for(int j=1;j<i;j++)choose_[i][j]=choose_[i-1][j-1]+choose_[i-1][j];
    }
    mt19937 rng(750555);
    int checked=0;
    for(int t=0;t<1500;++t) {
        const int n=4+rng()%11,m=rng()%min(n,5),h=rng()%(n-m+1),g=n-m-h;
        const int b=1+rng()%22,c=1+rng()%22,k=1+rng()%80;
        const i64 s=1+(rng()%((1<<n)-1));
        vector<int> cards;
        for(int i=0;i<n;++i)cards.push_back(i<m?1<<i:i<m+h?b:c);
        const i64 base=llabs(count_at(cards,k)-s);
        const Best a{s,base,k,m,h,b,c};
        i64 expected=base;
        for(int which=0;which<2;++which)if((which?g:h)>=2) {
            int at=m+(which?h:0),w=cards[at];
            for(int d=0;d<w;++d){
                auto trial=cards;trial[at]-=d;trial[at+1]+=d;
                expected=min(expected,llabs(count_at(trial,k)-s));
                ++checked;
            }
        }
        const auto r=trial_split(n,a);
        assert(r.error==expected);
        if(r.d){cards[r.start]-=r.d;cards[r.start+1]+=r.d;}
        assert(llabs(count_at(cards,k)-s)==expected);
    }
    cout<<"split OK: "<<checked<<" independent DP trials\n";
}

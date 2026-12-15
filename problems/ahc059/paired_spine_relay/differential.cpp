#define DIFFERENTIAL
#include "solver.cpp"
// No generator and no contest inputs required. A separate stack replayer verifies
// each modification, even when a card is transferred over an existing subtree.
void verify(const Relay& r,int expected){
    int board[C],stack[CAP],sp=0,last=0,total=0;
    std::memcpy(board,tag,sizeof board);
    for(int i=1;i<=r.n;++i){
        int x=r.a[i].x;assert(0<=x&&x<C);
        total+=std::abs(last/N-x/N)+std::abs(last%N-x%N);last=x;
        if(r.a[i].put){
            assert(sp>0&&board[x]==-1);board[x]=stack[--sp];
        }else{
            assert(board[x]>=0);
            stack[sp++]=board[x];board[x]=-1;
            if(sp>=2&&stack[sp-1]==stack[sp-2])sp-=2;
        }
    }
    for(int i=0;i<C;++i)assert(board[i]==-1);
    assert(sp==0&&total==expected&&r.n+total<=2*N*N*N);
}
// Brute all station/gap triples, using stack depth and top instead of classes.
// Incremental costs are recomputed by replay after every accepted transfer.
int brute(const Relay& r,int p,int mode){
    int k=r.at[p],b=mode>=6?k-1:std::min(k-1,r.at[mate[p]]),best=0;
    int left=r.a[k-1].x,right=r.a[k+1].x;
    int old=d(left,p)+d(p,right);
    int top[CAP],depth[CAP],st[CAP]{},sp=0;
    // Labels are unique pairs, so comparing depth and top is sufficient.
    for(int i=0;i<b;++i){
        if(i){
            int v=r.a[i].id+1;
            if(st[sp]==v)--sp;else st[++sp]=v;
        }
        top[i]=st[sp];depth[i]=sp;
    }
    for(int h=1;h<b;++h)for(int g=(mode&1)?0:h;g<=h;++g){
        if(top[g]!=top[h]||depth[g]!=depth[h]||top[g]==tag[p]+1)continue;
        int x=r.a[g].x,y=r.a[g+1].x,u=r.a[h].x,v=r.a[h+1].x;
        for(int j=1;j<=h;++j){
            int e=r.a[j].x;if(mode>=11?r.last[e]!=j:r.used[e])continue;
            int gap= g==h?d(x,p)+d(p,e)+d(e,y)-d(x,y)
                :d(x,p)+d(p,y)-d(x,y)+d(u,e)+d(e,v)-d(u,v);
            int gain=old-d(left,e)-d(e,right)-gap;
            if(gain>best)best=gain;
        }
    }
    return best;
}
int main(){
    epoch=Clock::now();
    Rng rng{72161827};
    long long proposals=0,pivots=0,folds=0,blocks=0,spines=0,trades=0,relays=0,far=0,exact=0;
    for(int n=0;n<100;++n){
        int perm[C];
        for(int i=0;i<C;++i)perm[i]=i;
        for(int i=C;i>=2;--i)swap2(perm[i-1],perm[rng.draw(i)]);
        for(int i=0;i<C;++i)mate[perm[i]]=perm[i^1],tag[perm[i]]=i/2;
        prep();
        Path path;path.init();Walk w;w.start(path);w.rnd.x=rng.get();
        for(int k=0;k<30000;++k){
            w.temp=k<5000?8.:k<18000?2.:.6;
            w.step(8);
        }
        proposals+=w.it;pivots+=w.accepts[0];folds+=w.accepts[1];blocks+=w.accepts[2];
        spines+=w.accepts[3];trades+=w.accepts[4];
        assert(objective(w.best.a)==w.record);
        for(int mode:{4,5,6,7,11}){
            Relay r;r.reset(w.best);verify(r,w.record);
            for(int i=0;i<C;++i){
                int p=perm[i];
                if((mode<11&&r.used[p])||r.split[tag[p]])continue;
                int free_slide=mode==11&&(i&1)&&i%37;auto t=r.choose(p,mode,free_slide);
                if(i%37==0){assert(brute(r,p,mode)==t.saving);++exact;}
                if(t.saving>0||(free_slide&&t.e>=0)){r.add(p,t);verify(r,w.record-r.saved);}
            }
            relays+=r.count;far+=r.distant;
        }
    }
    std::cout<<"boards=100 proposals="<<proposals<<" accepted_pivot="<<pivots<<" reversed_middle="<<folds
      <<" blocks="<<blocks<<" spines="<<spines<<" exchanges="<<trades<<" relay_commits="<<relays
      <<" nonadjacent="<<far<<" relay_optimum_checks="<<exact<<"\n";
}

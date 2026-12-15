#define DIFFERENTIAL
#include "research_core.cpp"
#include <array>
#include <iomanip>
#include <sstream>
#include <vector>
using namespace std;
void test_transform(){
    Rng rng{2384419172u};
    int A[C],B[C];
    long long robust=0,brute=0;
    for(int k=0;k<4800;++k){
        for(auto& x:A)x=rng.get()%3?rng.draw(45):INF;
        for(auto& x:B)x=rng.get()%4?rng.draw(45):INF;
        if(k%7==0)for(int i=0;i<C;++i)if(i!=k%C)B[i]=INF;
        if(k%23==0)fill_n(B,C,INF);
        int lambda=rng.draw(7);bool neq=rng.get()&1;
        auto t=Clock::now();auto q=station::select(A,B,lambda,neq);
        robust+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-t).count();
        t=Clock::now();auto d=station::select(A,B,lambda,neq,true);
        brute+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-t).count();
        assert(q.value==d.value&&q.x==d.x&&q.y==d.y);
    }
    cerr<<"4800 minima/ties exact, general grid transform "<<robust
        <<" ns vs all cell pairs "<<brute<<" ns\n";
}
int dense(const Relay& worker,int p){
    int k=worker.at[p],l=worker.a[k-1].x,r=worker.a[k+1].x;
    int gain=extra(l,p,r);
    if(!gain||k<3)return 0;
    int best=0,holding[C];
    fill_n(holding,C,1);
    for(int h=0;h<k-1;++h){
        if(h)holding[worker.a[h].x]=(worker.a[h].put?1:0);
        if(worker.cls[h]==tag[p]+1)continue;
        int next_x=worker.a[h+1].x,head=worker.a[h].x;
        int early=INF;
        for(int g=0;g<h;++g)if(worker.cls[g]==worker.cls[h])
            early=min(early,extra(worker.a[g].x,p,worker.a[g+1].x));
        bool unavailable[C]{};
        for(int i=h+1;i<k;++i)if(worker.a[i].put)unavailable[worker.a[i].x]=true;
        for(int e=0;e<C;++e)if(!holding[e]&&!unavailable[e]){
            int paid=min(early+extra(head,e,next_x),d(head,p)+d(p,e)+d(e,next_x)-d(head,next_x));
            best=max(best,gain-extra(l,e,r)-paid);
        }
    }
    return best;
}

int main(int argc,char** argv){
    epoch=Clock::now();ios::sync_with_stdio(false);cin.tie(nullptr);
    if(!read_input())return 1;
    int arm=argc>1?atoi(argv[1]):0;
    if(arm==3){test_transform();return 0;}
    Path p;p.init();warm(p,false,19891765,30000000);warm(p,true,66518751,30000000);
    Walk w;w.start(p);w.search(9,30000000,6000000);
    Relay r;r.reset(w.best);r.polish(11,30000000,271823);
    const int cost=r.cost();
    Rng rng{17327283};station::Measure m;
    if(arm==4){
        int checked=0,trips=0,carry_pos=0,tape_pos=0;
        w.start(w.best);w.temp=1.8;
        auto verify=[&](const Path& p){
            int deck[C],n=0;
            for(int i=1;i<=C;++i){
                const int x=p.a[i];
                if(n&&mate[x]==deck[n-1])--n;
                else deck[n++]=x;
            }
            assert(n==0);
        };
        for(int z=0;z<1200;++z){
            int l=1+rng.draw(C),u=w.cur.a[l],r0=w.idx[mate[u]];
            if(r0<l)swap2(r0,l);
            int hops=rng.draw(4);
            while(hops--&&r0<C&&w.idx[mate[w.cur.a[r0+1]]]>r0+1)r0=w.idx[mate[w.cur.a[r0+1]]];
            for(int q=l;q<=r0;++q)for(int rev=0;rev<=1;++rev){
                Path p=w.cur;
                if(q!=r0)std::rotate(p.a+l,p.a+q+1,p.a+r0+1);
                if(rev)std::reverse(p.a+l,p.a+r0+1);
                verify(p);
                assert(objective(p.a)-w.score==w.twist_delta(l,r0,q,rev));
                ++checked;
            }
            for(int a=0;a<640;++a)w.step(13);
        }
        Path base; base.init();
        Relay simple;simple.reset(base);
        carry::Stats co;
        for(int u=0;u<C;u+=3){
            const int v=nb[u][rng.draw(5)];
            if(tag[u]==tag[v])continue;
            auto q=carry::choose(simple,u,v,30000000,co);
            ++trips;
            if(q.saving>0){
                Relay copy;
                if(carry::use(simple,copy,u,v,q,objective(base.a))){
                    assert(repair::legal(copy)&&copy.cost()==simple.cost()-q.saving);
                    ++carry_pos;
                }
            }
        }
        rotate_tape::Stats ot;
        Path word=w.best;
        Relay testing;testing.reset(word);testing.polish(11,30000000,317236);
        const int before=testing.cost();
        tape_pos=rotate_tape::optimize(testing,word,30000000,rng,ot,3,5000);
        assert(tape_pos==before-testing.cost());
        verify(word);assert(repair::legal(testing));
        cerr<<"Rotation = "<<checked<<" intervals/cuts/orientations; 768000 legal local proposals; "
            <<"two-carry "<<carry_pos<<"/"<<trips<<" legal improvements; "
            <<"event tape "<<ot.accepts<<" accepts "<<ot.invalid<<" rejected "
            <<ot.gain<<" saved "<<ot.relay_span<<" intervals touching a relay\n";
    }else if(arm==2){
        int oracle=0,new_best=0,legal=0,options=0;
        for(int i=0;i<C&&oracle<60;++i){
            int u=rng.draw(C);
            if(r.split[tag[u]])continue;
            timed::Opt q[6];int n=timed::choose(r,u,q,6,0);
            int e=dense(r,u);
            assert(e==(n?q[0].ch.saving:0));
            ++oracle;
            if(n&&q[0].ch.saving>r.choose(u,11).saving)++new_best;
            for(int j=0;j<n;++j){
                Relay base=r;int before=base.cost();
                base.add(u,q[j].ch,true);
                assert(repair::legal(base)&&before-base.cost()==q[j].ch.saving);++legal;
            }
            options+=n;
        }
        int destroy=0,valid=0;
        for(int i=0;i<r.n&&destroy<48;++i)if(r.a[i].put){
            Relay q;++destroy;
            if(repair::detach(r,q,objective(w.best.a),r.a[i].card)){++valid;assert(repair::legal(q));}
        }
        cerr<<"Oracle = "<<oracle<<" timed_more "<<new_best<<" legal_trials "<<legal
          <<" options "<<options<<" detach "<<valid<<"/"<<destroy<<"\n";
    }else{
        station::Stations st(r);
        const auto t0=Clock::now();
        st.optimize(30000000,rng,m,true,60,arm==1);
        m.fast_us=chrono::duration_cast<chrono::microseconds>(Clock::now()-t0).count();
        assert(repair::legal(r));
    }
    r.emit();
    cerr<<"Moves = "<<r.cost()<<"\n"<<"timed="<<m.fast_us<<" checked="<<m.test
        <<" gain="<<cost-r.cost()<<" in_relay="<<r.count<<"\n";
}

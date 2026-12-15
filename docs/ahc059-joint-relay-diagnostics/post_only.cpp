#define DIFFERENTIAL
#include "research_core.cpp"
#include <vector>
using namespace std;
int main(int argc,char**argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    epoch=Clock::now();
    if(!read_input())return 1;
    const int mode=argc>1?atoi(argv[1]):3;
    const int budget=argc>2?atoi(argv[2]):30;
    struct Op{int x,p;bool put;};
    vector<Op> input;
    int board[C],deck[C],sp=0,x=0,count[C]{};
    for(int i=0;i<C;++i)board[i]=i;
    for(char ch;cin>>ch;){
        if(ch=='R')++x;
        else if(ch=='L')--x;
        else if(ch=='D')x+=N;
        else if(ch=='U')x-=N;
        else if(ch=='X'){
            assert(board[x]<0&&sp);
            input.push_back({x,deck[sp-1],true});board[x]=deck[--sp];
        }else{
            assert(ch=='Z'&&board[x]>=0);
            int p=board[x];input.push_back({x,p,false});++count[p];board[x]=-1;
            if(sp&&tag[deck[sp-1]]==tag[p])--sp;
            else deck[sp++]=p;
        }
    }
    assert(!sp&&input.size()<=C*2);
    Relay r;Path p;
    p.a[0]=S;p.a[C+1]=E;r.a[0]={S,-1,false,-1};
    int act=1,z=1;
    for(auto e:input){
        bool temp=e.put||count[e.p]>1;
        r.a[act++]={e.x,tag[e.p]+(temp?C/2:0),e.put,e.p};
        if(!e.put&&(--count[e.p]==0))p.a[z++]=e.p;
    }
    assert(z==C+1);
    r.n=act-1;r.a[act]={E,-1,false,-1};
    assert(repair::legal(r));
    int path=objective(p.a);
    repair::rebuild(r,path);
    int before=r.cost();
    Rng rng{716209638};station::Measure a;carry::Stats b;rotate_tape::Stats c;greedy::Meta q;repair_twist::Metrics rr;
    const int start=micros(),due=start+budget*1000;
    switch(mode){
        case 1: case 2: case 3: repair::evaluate(r,path,due,rng,a,mode);break;
        case 4: timed::optimize(r,path,due,rng,a);break;
        case 5: greedy::maximize(r,p,due,rng,q);break;
        case 7: carry::optimize(r,path,due,rng,b);break;
        case 13: {
            Relay t;t.reset(p);
            carry::optimize(t,path,start+budget*800,rng,b);
            t.polish(11,due);
            if(t.cost()<r.cost()){assert(repair::legal(t));r=t;}
            break;
        }
        case 12: repair_twist::optimize(r,p,due,rng,rr);break;
        case 9: case 10: case 11: rotate_tape::optimize(r,p,due,rng,c,mode-8);break;
    }
    assert(repair::legal(r));
    const int elapsed=micros()-start;
    r.emit();
    cerr<<"Moves = "<<r.cost()<<'\n'<<"before="<<before<<" mode="<<mode<<" delta="<<before-r.cost()
        <<" post_us="<<elapsed<<" station_pairs="<<a.test<<" joint_accepts="<<a.pair
        <<" repair_trials="<<a.repair_test<<" repair_gain="<<a.repair_gain<<" repair_accept="<<a.repair_accept
        <<" carry_checks="<<b.tested<<" carry_accepted="<<b.accepted<<" carry_gain="<<b.change
        <<" tape_moves="<<c.offers<<" tape_invalid="<<c.invalid<<" tape_accept="<<c.accepts
        <<" rescue_trials="<<rr.tested<<" rescue_shape="<<rr.shape<<" rescue_slot="<<rr.slot
        <<" rescue_stack="<<rr.stack<<" rescue_accept="<<rr.accepted<<" rescue_gain="<<rr.gain
        <<" tape_relay="<<c.relay_span<<" tape_gain="<<c.gain<<" global_calls="<<q.tries<<" global_gain="<<q.gain<<'\n';
}

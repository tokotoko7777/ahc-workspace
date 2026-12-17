#pragma GCC optimize("O3")
#define main initial_probe_included_entry
#include "initial.cpp"
#undef main
// With exactly 8 moved slimes, after combining the fixed subset any
// stationary slime at a prospective landing blocks that floor cell;
// a fully loaded tower needs only one-cell floor edges. This failure
// screen runs on the same completed subset and does not write a plan.
int empty_distance(const Board&b,const State&s,int from,int to){
    if(s[from].h||s[to].h)return -1;
    vector<int> d(b.cells,-1),q={from};d[from]=0;
    for(int i=0;i<int(q.size());++i){
        int v=q[i];
        if(v==to)return d[v];
        for(int k=0;k<4;++k){
            int j=b.at[v][k][1];
            if(j>=0&&d[j]==-1&&!s[j].h){d[j]=d[v]+1;q.push_back(j);}
        }
    }
    return -1;
}
int main(int argc,char**argv){
    if(argc!=2)return 2;
    ifstream f(argv[1]);const auto b=readBoard(f);
    auto dd=distance_floor(b);auto c=choose(b,dd);
    cout<<"arm,slot,loads,meeting,old_base_occupied,walls_only_distance,empty_distance,first_ready,merged,legal,"
        "first_moved_index,join_index,prefix_len,legs,bfs\n";
    if(c.color<0)return 0;
    const auto target=boundary_target(b,c);const auto n=all_sites(c).size();
    auto batch=branch_tape(c,dd);
    const auto ordered=orders(dd,all_sites(c),c.home);
    for(int a:{0,1,2,3})for(int i=0;i<int(batch.size());++i){
        const int p=a==0?ordered[i].second.back():a==1?-1:a==2?c.point:batch[i].point;
        const auto r=a==0?chain(b,c,ordered[i].second,target):split(b,c,batch[i],p,target);
        const int empty=(p>=0&&n==8)?empty_distance(b,target,p,c.home):-2;
        if(n==8&&p>=0&&empty==-1){
            // Arm 0's last-slime cell and a shared merge both have the full
            // initial 8-body cargo at this starting point for the final leg.
            assert(!r.ok);
        }
        cout<<a<<','<<i<<','<<n<<','<<p<<','<<(p<0?-1:target[p].h)<<','<<(p<0?-1:dd[p][c.home])
            <<','<<empty<<','<<(r.d.first_end>=0)<<','<<(r.d.join_step>=0)<<','<<r.ok
            <<','<<r.d.first_end<<','<<r.d.join_step<<','<<r.seq.size()<<','<<r.d.legs<<','<<r.d.work.graph<<'\n';
    }
}

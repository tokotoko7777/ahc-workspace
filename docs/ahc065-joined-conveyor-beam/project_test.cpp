#pragma GCC optimize("O3")
#define main ahc065_internal_entry
#include "candidate.cpp"
#undef main
static int adj(int a,int b){return abs(a/N-b/N)+abs(a%N-b%N);}
int main(){
    Engine e;
    RNG rng{657039112};
    int count=0,comp=0;
    for(int profile=0;profile<16;++profile){
        e.setup(profile);
        array<int,SZ> count_cell{};
        vector<vector<int>> g(SZ);
        for(int b=0;b<e.belt_count;++b){
            const int l=e.lengths[b];assert(l>=2);
            vector<int> v(e.belts[b].begin(),e.belts[b].begin()+l);
            assert(set<int>(v.begin(),v.end()).size()==v.size());
            for(int k=0;k<l;++k){
                const int p=v[k],q=v[(k+1)%l];assert(adj(p,q)==1);
                ++count_cell[p];g[p].push_back(q);g[q].push_back(p);
            }
        }
        assert(*max_element(count_cell.begin(),count_cell.end())==2);
        assert(*min_element(count_cell.begin(),count_cell.end())==2);
        array<int,SZ> d; d.fill(-1);d[EXIT]=0;
        queue<int> q;q.push(EXIT);
        while(!q.empty()){
            int p=q.front();q.pop();
            for(int b:g[p])if(d[b]<0)q.push(b),d[b]=1+d[p];
        }
        for(int p=0;p<SZ;++p)assert(e.dist[p]==d[p]);
        for(int test=0;test<36;++test){
            State s;
            iota(s.board.begin(),s.board.end(),0);
            mt19937 rd(rng.next());shuffle(s.board.begin(),s.board.end(),rd);
            for(int p=0;p<SZ;++p)s.position[s.board[p]]=p;
            int at=rng.next()%(SZ-12);auto view=e.observe(s,at);
            for(int rep=0;rep<110;++rep){
                int op=rng.next()%(2*e.belt_count);
                const auto old=s.board;
                auto ref=old;
                int b=op/2,dir=op&1?1:-1,l=e.lengths[b];
                const auto& ring=e.belts[b];
                for(int i=0;i<l;++i)ref[ring[(i+dir+l)%l]]=old[ring[i]];
                e.apply(s,op);view=e.shift(view,op);
                assert(s.board==ref);
                for(int p=0;p<SZ;++p)assert(s.position[ref[p]]==p);
                assert(view==e.observe(s,at));++count;
            }
            auto o=e.observe(s,at);auto u=o;
            Plan a;e.draw(o,a,rng);
            assert(a.len==d[u[0]]);
            State primitive=s;
            for(int i=0;i<a.len;++i)e.apply(primitive,a.a[i]);
            Engine::erase(primitive,at);
            e.lift(s,at,a);
            assert(s.board==primitive.board&&s.position==primitive.position);
            for(int b=0;b<e.belt_count;++b){
                State plain=s,fast=s;
                int d=int(rng.next()%61)-30;
                for(int i=0;i<abs(d);++i)e.apply(plain,2*b+(d>0));
                e.repeat(fast,b,d);
                assert(fast.position==plain.position&&fast.board==plain.board);
            }
            assert(s.position[at]==EMPTY&&s.board[EXIT]==EMPTY);
            auto w=e.observe(s,at);w[0]=EXIT;
            assert(w==o);++comp;
        }
    }
    cout<<"rotations="<<count<<" full macro="<<comp<<" layout variants=16\n";
}

#define AHC045_UNIT
#define ANCHOR_AUDIT
#include "../src/mix.cpp"
int main(){
 Model m;m.n=10;m.m=2;m.limit=4;m.width=10;m.budget=400;
 m.sizes={5,5};
 for(int u:std::array{100,290,50,70,80,300,110,310,330,350})
    m.pos.push_back({u,u,100,100});
 m.measure();
 auto G=anchored045::G{{0,1,2,3,4},{5,6,7,8,9}};
 auto E=std::vector<Edges>{{{0,1},{0,4},{4,3},{3,2}},{{5,6},{5,7},{7,8},{8,9}}};
 auto keep_G=G;auto keep_E=E;
 std::vector<unsigned char> blocked(2);
 auto kit=anchored045::mix_queries(m,G,E,{},m.stop,12);
 assert(std::find(kit.begin(),kit.end(),std::vector<int>{0,1,5,6})!=kit.end());
 m.qf_tape.push_back({1,{0,1,5,6},{{0,6},{1,5},{1,6}}});
 m.used=1;
 auto eval=[&](const auto& T){float d=0;for(auto& Z:T)for(auto [u,v]:Z)d+=m.length(u,v);return d;};
 float v0=eval(E);
 const int q0=m.used;
 std::vector<unsigned char> busy(m.n);
 auto target=m.stop;
 int seen=0,proven=0;
 blocked[0]=1;
 assert(anchored045::reduce_tape(m,G,E,blocked,busy,target,seen,proven)==0);
 assert(seen==0&&proven==0&&G==keep_G&&E==keep_E);
 blocked[0]=0;
 assert(anchored045::reduce_tape(m,G,E,blocked,busy,target,seen,proven)==1);
 assert(seen==1&&proven==1&&m.used==q0);
 assert(G[0]==std::vector<int>({0,2,3,4,6})&&G[1]==std::vector<int>({1,5,7,8,9}));
 assert(eval(E)==v0-360);
 std::cout<<"same 1-question transcript; cost "<<v0<<" -> "<<eval(E)<<", both cores preserved\n";
}

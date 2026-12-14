#pragma GCC optimize("O3")
#define AHC011_NO_MAIN
#include "submission.cpp"

int main(){
    // Inputs are official cases; target is a fixed, independently replayed
    // complete board from V1. Every successful route must restore that exact
    // color layout; there is no target quality difference to explain K.
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Grid g;if(!g.read())return 1;
    Board goal;
    for(int r=0;r<g.n;++r){string s;cin>>s;for(int c=0;c<g.n;++c){
        const char x=s[c];goal[r*g.n+c]=(x>='a'?x-'a'+10:x-'0');
    }}
    if(g.eval(goal).tree!=g.tail||!g.valid_stock(goal))throw runtime_error("fixture not a full tree");
    auto a=assign(g,goal);
    for(int m=0;m<4;++m){
        Restore builder(g,Clock::now()+chrono::seconds(2));
        auto result=builder.build(a,m);
        if(result==Restore::OK){
            Board b=g.input;int z=g.blank;
            for(char c:builder.path){
                const int d=find(MOVE,MOVE+4,c)-MOVE,k=g.adj[z][d];
                assert(k>=0);swap(b[z],b[k]);z=k;
            }
            assert(!memcmp(b.a,goal.a,g.m));
            assert(int(builder.path.size())<=g.t);
        }
        cout<<m<<','<<int(result)<<','<<builder.path.size()
            <<','<<builder.flex_switches<<','<<builder.flex_parities<<'\n';
    }
}

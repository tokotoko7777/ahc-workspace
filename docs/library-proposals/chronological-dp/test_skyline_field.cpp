#define main test_skyline_impl_main
#include "season_skyline_field.cpp"
#undef main
#include <random>
void link(Grid&g,int a,int b){g.adj[a].push_back(b);g.adj[b].push_back(a);}
int main(){
    mt19937 r(553014);
    uint64_t before=0,after=0,num=0,spare=0;
    int fields=0,improved=0;
    for(int k=0;k<380;++k){
        Grid g{};g.t=k%7==0?100:6+r()%28;g.w=2+r()%7;g.h=2+r()%6;g.n=g.w*g.h;g.r=(r()%g.h)*g.w;
        for(int v=0;v<g.n;++v){if(v%g.w)link(g,v,v-1);if(v>=g.w&&(v%g.w==0||r()%6>0))link(g,v,v-g.w);}
        for(int i=0;i<g.t*g.n;++i){int s=1+r()%(g.t-1);g.crops.push_back({s,s+1+int(r()%(g.t-s))});}
        Search s(g);s.s.load(s.calendar(3+r()%7,r()%4));
        ConnectedPhases a(s.s,true,false),b(s.s,true,true);a.audit();b.audit();
        for(int i=0;i<120;++i){
            const int v=s.nodes[r()%s.nodes.size()];const int old=a.score;
            vector<ConnectedPhases::Change> x,y;
            a.virtualWholeCell(v,x);b.virtualWholeCell(v,y);++fields;improved+=a.score>old;
            assert(a.score==b.score&&a.dates==b.dates&&x.size()==y.size());
            for(unsigned j=0;j<x.size();++j)assert(x[j].v==y[j].v&&x[j].d==y[j].d&&x[j].on==y[j].on);
            if(i%12==0){a.audit();b.audit();}
            if(i%3==0){a.undo(x,old);b.undo(y,old);}
        }
        before+=a.oldPredCalls;after+=b.skyPredCalls;num+=b.skyRecords;spare+=b.deletes;
    }
    cout<<fields<<" identical full cell calendars, "<<improved<<" strict improvements, "<<spare
        <<" cut checks; "<<before<<" -> "<<num<<" -> "<<after<<" candidate evaluations (not time)\n"<<flush;
    assert(fields==45600&&improved>4000&&3*after<2*before);
}

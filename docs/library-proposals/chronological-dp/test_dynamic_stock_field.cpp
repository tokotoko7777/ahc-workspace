#define main test_dynamic_impl_main
#include "season_dynamic_stock_field.cpp"
#undef main
#include <random>
void link(Grid&g,int a,int b){g.adj[a].push_back(b);g.adj[b].push_back(a);}
int main(){
    mt19937 r(214703);
    uint64_t dynamic=0,full=0,steady=0,improved=0;
    for(int k=0;k<180;++k){
        Grid g{};g.t=k%7==0?100:5+r()%23;g.w=2+r()%7;g.h=2+r()%6;g.n=g.w*g.h;g.r=(r()%g.h)*g.w;
        for(int v=0;v<g.n;++v){if(v%g.w)link(g,v,v-1);if(v>=g.w&&(v%g.w==0||r()%5>0))link(g,v,v-g.w);}
        for(int i=0;i<g.n*g.t;++i){int s=1+r()%(g.t-1);g.crops.push_back({s,s+1+int(r()%(g.t-s))});}
        Search s(g);s.s.load(s.calendar(3+r()%7,r()%4));
        ConnectedPhases a(s.s,true,k%2,false),b(s.s,true,k%2,true);a.audit();b.audit();
        for(int i=0;i<680;++i){
            const int old=a.score;
            vector<ConnectedPhases::Change> x,y;
            a.neighbor(3,x);b.neighbor(3,y);a.refresh();b.refresh();
            assert(a.score==b.score&&a.dates==b.dates&&x.size()==y.size());
            steady+=!x.empty();improved+=a.score>old;
            for(unsigned j=0;j<x.size();++j)assert(x[j].v==y[j].v&&x[j].d==y[j].d&&x[j].on==y[j].on);
            if(i%44==0){a.audit();b.audit();}
            if(i%3==0||a.score<old){a.undo(x,old);b.undo(y,old);}
        }
        auto x=a.solution(),y=b.solution();
        assert(x.size()==y.size());
        for(unsigned i=0;i<x.size();++i)assert(x[i].id==y[i].id&&x[i].p==y[i].p&&x[i].v==y[i].v);
        assert(a.dpCalls==b.dpCalls&&a.dpWins==b.dpWins);
        dynamic+=b.dynEdits;full+=a.fullBuilds;
    }
    cout<<"122400 exact full-calendar proposals, "<<steady<<" with edits, "<<improved
        <<" improve; "<<dynamic<<" incremental stock edits vs "<<full<<" previous full-row builds\n"<<flush;
    assert(steady>12000&&improved>1200&&dynamic>70000&&full>22000);
}

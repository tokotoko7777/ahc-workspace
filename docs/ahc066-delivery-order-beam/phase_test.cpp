#pragma GCC optimize("O3")
#include "engine.hpp"
C brute(const Nav& a,const Nav& b,const vector<int>& order,bool nested){
    const auto& w=a.w;
    vector<int> steps;
    for(int k:order){steps.push_back(w.loc[1+k]);steps.push_back(w.loc[1+w.m+k]);}
    const int s=steps.size(),V=w.V;
    vector<C> dj((s+1)*2*V,BIG);
    auto px=[&](int t,int phase,int p){return (2*t+phase)*V+p;};
    int root=px(0,0,a.root);
    dj[root]=code(a.len+2,a.len);
    priority_queue<pair<C,int>,vector<pair<C,int>>,greater<>> q;q.emplace(dj[root],root);
    const C change=code(encoded(a.word,b.word,nested).size()+2,b.len);
    while(!q.empty()){
       auto [v,state]=q.top();q.pop();if(v!=dj[state])continue;
       int p=state%V,ph=(state/V)%2,t=state/V/2;
       if(t==s)return v;
       auto relax=[&](int k,C z){if(z<dj[k]){dj[k]=z;q.emplace(z,k);}};
       auto& g=ph?b:a;
       for(int op=0;op<4;++op)
          relax(px(t,ph,g.g[p][op]),v+code(1,op==3?g.len:1));
       if(p/4==steps[t])relax(px(t+1,ph,p),v+code(1,1));
       if(!ph&&t>0)relax(px(t,1,b.g[p][3]),v+change);
    }
    return BIG;
}
World synth(uint32_t& seed){
    int n=3+rn(seed)%4,m=2+rn(seed)%3;
    vector<string> v(n,string(n-1,'0')),h(n-1,string(n,'1'));
    for(auto& r:h){
      r[rn(seed)%n]='0';
      for(char& c:r)if(rn(seed)%3==0)c='0';
    }
    vector<int> cells(n*n);iota(cells.begin(),cells.end(),0);
    mt19937 rr(rn(seed));shuffle(cells.begin(),cells.end(),rr);
    stringstream s;s<<n<<' '<<m<<" 6000\n";
    for(auto& z:v)s<<z<<'\n';for(auto& z:h)s<<z<<'\n';
    for(int i=0;i<m;++i)s<<cells[i]/n<<' '<<cells[i]%n<<' '<<cells[i+m]/n<<' '<<cells[i+m]%n<<'\n';
    World w;w.read(s);return w;
}
int main(){
    uint32_t seed=6692189;
    int tested=0, nested=0, improvement=0,nestedStrict=0,beam_verified=0;
    const vector<string> bank{"FF","FFF","FFFFFF","FFFFFFF","FRF","FLF","FFRFFF","RFLFR","FFFFRFFFF"};
    for(int i=0;i<400;++i){
       auto w=synth(seed);
       Nav a(w,bank[rn(seed)%bank.size()]),b(w,bank[rn(seed)%bank.size()]);
       vector<int> order(w.m);iota(order.begin(),order.end(),0);
       mt19937 g(rn(seed));shuffle(order.begin(),order.end(),g);
       C base=a.eval(order),first=BIG;
       for(int v:{0,1}){
          auto res=two(a,b,order,v);
          assert(!res.plan.cmd.empty());
          C k=code(res.plan.cmd.size(),res.plan.exp),oracle=brute(a,b,order,v);
          assert(k==oracle&&k<=base);
          if(!v)first=k;else{assert(k<=first);nestedStrict+=(k<first);}
          nested+=(res.reused>0);improvement+=(k<base);++tested;
       }
       a.order=order;a.best=base;
       a.task_beam(36,i%3,Clock::time_point::max());
       assert(a.best==a.eval(a.order)&&a.best<=base);
       auto exact=a.order;sort(exact.begin(),exact.end());
       for(int j=0;j<w.m;++j)assert(exact[j]==j);
       ++beam_verified;
    }
    cout<<"two-phase exact "<<tested<<"; better_than_first_dictionary="<<improvement
        <<"; nested_used="<<nested<<"; nesting improved exact="<<nestedStrict
        <<"; exact heading reconstruction of beam orders="<<beam_verified<<"\n";
}

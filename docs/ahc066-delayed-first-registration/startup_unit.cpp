
#define AHC066_DELAY 2
#define main submission_main
#include "candidate.cpp"
#undef main

World make_world(uint32_t& x) {
    const int n=6+rn(x)%3,m=4+rn(x)%4;
    vector<string> v(n,string(n-1,'0')),h(n-1,string(n,'0'));
    // Keep a deterministic spanning path; random lateral walls exercise
    // missing forward arcs and non-injective word transitions.
    for(int r=0;r<n-1;++r)for(int c=0;c<n;++c)
       if(c!=(r%2?n-1:0))h[r][c]='0'+(rn(x)%2);
    vector<int> off(n*n);iota(off.begin(),off.end(),0);
    for(int i=0;i<int(off.size());++i)swap(off[i],off[rn(x)%off.size()]);
    ostringstream o;o<<n<<' '<<m<<" 1500\n";
    for(auto& a:v)o<<a<<'\n';
    for(auto& a:h)o<<a<<'\n';
    for(int i=0;i<m;++i)o<<off[i]/n<<' '<<off[i]%n<<' '<<off[m+i]/n<<' '<<off[m+i]%n<<'\n';
    istringstream in(o.str());World w;w.read(in);return w;
}
vector<C> independent_graph(const World& w,const Nav& a,int first,bool after_only) {
    const int size=w.V,ball=w.loc[1+first],bin=w.loc[1+w.m+first];
    vector<C> d(6*size,BIG);
    priority_queue<pair<C,int>,vector<pair<C,int>>,greater<>> q;
    d[0]=0;q.push({0,0});
    while(!q.empty()){
       auto [h,i]=q.top();q.pop();if(h!=d[i])continue;
       const int stage=i/(2*size),on=i/size%2,u=i%size;
       auto add=[&](int t,int phase,int v,C e){
          int key=(t*2+phase)*size+v;
          if(h+e<d[key])d[key]=h+e,q.push({h+e,key});
       };
       if(stage==2)continue;
       for(int j=0;j<3;++j)add(stage,on,w.base[u][j],code(1,1));
       if(on)add(stage,1,w.at(u,a.word),code(1,a.len));
       if(!on&&(!after_only||stage==1))add(stage,1,w.at(u,a.word),code(a.len+2,a.len));
       if(u/4==(stage==0?ball:bin))add(stage+1,on,u,code(1,1));
    }
    return d;
}
array<int,3> exact_replay(const World& w,const string& s){
    vector<int> food(w.n*w.n,-1);
    for(int k=0;k<w.m;++k)food[w.loc[1+k]]=k;
    int held=-1,u=0,exp=0,pre=0,site=-1;
    string word,rec;bool rec_on=false,registered=false;
    auto play=[&](char c){
        if(c=='S'){swap(held,food[u/4]);if(!registered&&!rec_on)++pre;}
        else u=w.at(u,string(1,c));
        ++exp;
    };
    for(char c:s){
        if(c=='M'){
          if(site<0)site=u;
          if(rec_on){word=rec;rec.clear();registered=true;}
          rec_on=!rec_on;
        }else if(c=='P'){
          for(char t:word)play(t);
          if(rec_on)rec+=word;
        }else{
          play(c);if(rec_on)rec+=c;
        }
    }
    assert(held<0&&!rec_on&&registered);
    for(int i=0;i<w.m;++i)assert(food[w.loc[1+w.m+i]]==i);
    return {exp,pre,site};
}
int main(){
    uint32_t rng=66129437;int words=0,states=0,firsts=0,late_wins=0,delay_wins=0,routes=0;
    vector<double> times(2);uint64_t sumA=0,sumB=0;
    for(int b=0;b<240;++b){
       World w=make_world(rng);
       for(int j=0;j<4;++j){
          string s;
          int len=2+rn(rng)%15;
          for(int i=0;i<len;++i)s+="FFFFRL"[rn(rng)%6];
          Nav a(w,s);++words;
          const int k=rn(rng)%w.m;
          auto r=independent_graph(w,a,k,false);
          auto late=independent_graph(w,a,k,true);
          for(int i=0;i<w.V;++i){
             assert(conv(a.startup[i])+code(len+2,len)==r[w.V+i]);++states;
          }
          for(int p=0;p<4;++p){
             const int dest=w.idPose[4*(1+w.m+k)+p],ball=4*(1+k);
             C fast=a.initial_delivery(k,p),dst=r[5*w.V+dest];
             assert(fast==dst&&a.late_pickup(k,p)==late[5*w.V+dest]);++firsts;
             C early=BIG,deferred=BIG;
             for(int z=0;z<4;++z){
                early=min(early,conv(a.back(ball+z)[a.root])+code(len+4,len+2)+a.d(ball+z,4*(1+w.m+k)+p));
                deferred=min(deferred,a.first_pickup(ball+z)+code(2,2)+a.d(ball+z,4*(1+w.m+k)+p));
             }
             delay_wins+=(deferred<early);late_wins+=(fast<deferred);
          }
          vector<int> order(w.m);iota(order.begin(),order.end(),0);
          swap(order.front(),order[k]);
          Sol out;C cost=a.eval(order,&out);
          assert(!out.cmd.empty());auto [e,p,site]=exact_replay(w,out.cmd);
          assert(e==out.exp&&e==int(cost&EXMASK)&&p==out.pre_swaps&&site==out.reg_site);
          ++routes;
          auto t=Clock::now();
          a.install_later();
          for(int i=4;i<4*(w.m+1);++i)sumA+=a.first_pickup(i);
          times[0]+=chrono::duration<double>(Clock::now()-t).count();
          t=Clock::now();
          for(int i=4;i<4*(w.m+1);++i){
             C wz=BIG;
             for(int u=0;u<w.V;++u)wz=min(wz,code(w.plain[u]+len+2,w.plain[u]+len)+conv(a.back(i)[a.g[u][3]]));
             sumB+=wz;
          }
          times[1]+=chrono::duration<double>(Clock::now()-t).count();
       }
    }
    assert(sumA==sumB);
    cout<<"words "<<words<<" product states "<<states<<" delivery headings "<<firsts
        <<" before-pickup improvements over forced origin "<<delay_wins<<" after-pickup improvements "<<late_wins
        <<" valid traced routes "<<routes<<"\n"
        <<"root forms pairwise fixed hash "<<sumA<<" frontier_s "<<times[0]<<" per-dest_scanning_s "<<times[1]<<"\n";
}


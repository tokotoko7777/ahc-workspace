#ifndef AHC066_MS
#define AHC066_MS 510
#endif
#ifndef AHC066_ARM
#define AHC066_ARM 4
#endif
#ifndef AHC066_FIXED
#define AHC066_FIXED 0
#endif
struct Report {
    Sol best;
    int switches=0,nested=0,site=-1;
    string A="-",B="-";
    bool accept(Sol a,int at=-1,int reuse=0,string x="-",string y="-"){
       if(!a.cmd.empty()&&(a.cmd.size()<best.cmd.size()||(a.cmd.size()==best.cmd.size()&&a.exp<best.exp))){
          best=move(a);switches=(at>=0);nested=reuse;site=at;A=move(x);B=move(y);return true;
       }
       return false;
    }
};
vector<string> choices(const World& w,const string& lit){
  vector<string> ans;
  unordered_set<string> seen;
  auto add=[&](string s){
      if(s.size()>=2&&s.size()<=30&&seen.insert(s).second)ans.push_back(move(s));
  };
  auto ff=[](int x){return string(max(2,x),'F');};
  for(int k:{4,7,10,3,6,w.n-1,5,2,8,12,15,9,11,13,16,20})add(ff(k));
  for(char c:{'R','L'})for(int p:{2,3,4,6})for(int q:{2,4,6})add(ff(p)+c+ff(q));
  for(char c:{'R','L'})for(int p:{2,3,5})add(ff(p)+c+ff(p)+(c=='L'?'R':'L'));
  unordered_map<string,int> cnt;
  for(int i=0;i<int(lit.size());++i){
      for(int j=i;j<min(i+14,int(lit.size()))&&lit[j]!='S';++j)if(j-i>=2)++cnt[lit.substr(i,j-i+1)];
  }
  vector<pair<int,string>> freq;
  for(auto& [s,n]:cnt)if(n>=2)freq.emplace_back((n-1)*int(s.size()-1),s);
  ranges::sort(freq,greater<>());
  for(const auto& [k,s]:freq)add(s);
  return ans;
}
vector<int> phased_order(const Nav& a,const Nav& b,int cut){
    const World& w=a.w;
    vector<pair<int,int>> rank;
    for(int i=0;i<w.m;++i){
       int x=4*(1+i),y=4*(1+w.m+i);
       C l=BIG,r=BIG;
       for(int u=0;u<4;++u)for(int v=0;v<4;++v){
          l=min(l,a.d(x+u,y+v));r=min(r,b.d(x+u,y+v));
       }
       rank.push_back({int(l>>EC)-int(r>>EC),i});
    }
    sort(rank.begin(),rank.end());
    vector<char> use(w.m);
    for(int i=0;i<cut;++i)use[rank[i].second]=1;
    vector<int> ans;ans.reserve(w.m);
    for(int i:a.order)if(use[i])ans.push_back(i);
    for(int i:b.order)if(!use[i])ans.push_back(i);
    return ans;
}
string mutate_word(string w,uint32_t& rng,int kind){
   int p=rn(rng)%w.size();
   switch(kind%10){
     case 0: w.insert(w.begin()+p,'F');break;
     case 1: if(w.size()>2)w.erase(w.begin()+p);break;
     case 2: w[p]="FRL"[rn(rng)%3];break;
     case 3: w.insert(w.begin()+p,(rn(rng)&1)?'R':'L');break;
     case 4: w.insert(p,"FF");break;
     case 5: if(w.size()>3)w.erase(p,min(size_t(2),w.size()-p));break;
     case 6: rotate(w.begin(),w.begin()+p,w.end());break;
     case 7: reverse(w.begin(),w.end());break;
     case 8: w.insert(p,"RR");break;
     case 9: for(char& c:w)if(c!='F')c=(c=='R'?'L':'R');break;
   }
   return w;
}
int main(){
  ios::sync_with_stdio(false);cin.tie(nullptr);
  const auto begun=Clock::now();
  const auto stop=begun+chrono::milliseconds(AHC066_MS);
  string input((istreambuf_iterator<char>(cin)),{});
  if(input.empty())return 0;
  istringstream fi(input),li(input);
  World w;w.read(fi);
  legacy::Robot l;l.read(li);
  Report out;
  out.best=l.solve(Clock::time_point::max());
  const int before=out.best.cmd.size();
  if constexpr(AHC066_FIXED==1){
    for(char c:out.best.cmd)cout<<c<<'\n';
    cerr<<"case_score="<<before<<" exp="<<out.best.exp<<" before="<<before<<"\n";
    return 0;
  }
  auto lit=l.plain(true).commands;
  auto dict=choices(w,lit);
  vector<unique_ptr<Nav>> top;
  uint32_t x=21982191;
  int graphs=0,pairs=0,swinners=0,nestwins=0,beams=0,mutants=0;
  int nextDict=0;
  const auto switch_at=begun+chrono::milliseconds(AHC066_MS*54/100);
  auto navcmp=[](auto& a,auto& b){return pair{int((a->best&EXMASK)>C(a->w.T)),a->best}<pair{int((b->best&EXMASK)>C(b->w.T)),b->best};};
  auto submit=[&](Nav& a){
     Sol z;
     a.eval(a.order,&z);
     out.accept(move(z),-1,0,a.word,"-");
  };
  auto build=[&](int i,int effort){
     ++graphs;
     auto a=make_unique<Nav>(w,dict[i]);
     a->num=i;
     a->refine(rn(x),effort,stop);
     submit(*a);
     top.push_back(move(a));stable_sort(top.begin(),top.end(),navcmp);
     if(top.size()>7)top.pop_back();
  };
  const int initialCount=min(int(dict.size()),6);
  for(;nextDict<initialCount && (nextDict==0||Clock::now()<switch_at);++nextDict)
      build(nextDict,250);
  int oldRound=0;
  if constexpr(AHC066_ARM==0){
      for(;Clock::now()<stop;){
         if(nextDict<int(dict.size())&&oldRound%3!=1)build(nextDict++,430);
         else{
            auto& a=*top[oldRound%top.size()];
            a.refine(rn(x),950,stop);submit(a);
            stable_sort(top.begin(),top.end(),navcmp);
         }
         ++oldRound;
      }
  }else if constexpr(AHC066_ARM>=4){
      unordered_set<string> visited(dict.begin(),dict.begin()+nextDict);
      for(int trial=0;Clock::now()<stop;++trial){
         if(AHC066_ARM!=5&&!top.empty()&&trial%4==1){
           auto& a=*top[(trial/4)%min(size_t(5),top.size())];
           if constexpr(AHC066_ARM==7)a.refine(rn(x),950,stop);
           else {a.task_beam(12+14*((trial/4)%3),trial/4%3,stop);++beams;}
           a.refine(rn(x),230,stop);submit(a);
           stable_sort(top.begin(),top.end(),navcmp);
         }else if((AHC066_ARM==5||AHC066_ARM==6)&&trial%3==2){
           string s;bool ok=false;
           for(int rep=0;rep<24;++rep){
              s=mutate_word(top[rn(x)%min(size_t(7),top.size())]->word,x,(rep+trial)%10);
              if(s.size()>=2&&s.size()<=24&&visited.insert(s).second){ok=true;break;}
           }
           if(ok){dict.push_back(s);build(dict.size()-1,420);++mutants;}
         }else{
           while(nextDict<int(dict.size())&&!visited.insert(dict[nextDict]).second)++nextDict;
           if(nextDict<int(dict.size()))build(nextDict++,420);
           else {
              auto& a=*top[(trial/4)%top.size()];
              a.refine(rn(x),700,stop);submit(a);
              stable_sort(top.begin(),top.end(),navcmp);
           }
         }
      }
  }else{
      // Keep a little common order optimization, then pay for a possible
      // irreversible dictionary change across all service-waypoint gaps.
      while(nextDict<int(dict.size())&&Clock::now()<switch_at)build(nextDict++,420);
      vector<pair<int,int>> proposals;
      for(int sum=1;sum<=12;++sum)for(int a=0;a<int(top.size());++a){
         int b=sum-a;if(b<0||b>=int(top.size())||a==b)continue;
         proposals.emplace_back(a,b);
      }
      int trial=0;
      for(auto [i,j]:proposals){
        if(Clock::now()>=stop)break;
        auto& a=*top[i];auto& b=*top[j];
        int nested=AHC066_ARM>=2;
        // Both order seeds are considered; the switch DP itself minimizes
        // over every legal registration pose in each gap and over headings.
        for(int f=0;f<(AHC066_ARM==3?4:2);++f){
          if(Clock::now()>=stop)break;
          auto res=two(a,b,f==0?a.order:f==1?b.order:phased_order(a,b,(f==2?w.m/3:2*w.m/3)),nested);
          ++pairs;
          if(out.accept(move(res.plan),res.at,res.reused,a.word,res.at>=0?b.word:"-")){
              swinners+=(res.at>=0);nestwins+=res.reused>0;
          }
        }
        ++trial;
      }
      for(int i=0;Clock::now()<stop;++i){
        auto& a=*top[i%top.size()];a.refine(rn(x),900,stop);submit(a);
      }
  }
  assert(int(out.best.cmd.size())<=w.T&&out.best.exp<=w.T);
  cerr<<"case_score="<<out.best.cmd.size()<<" exp="<<out.best.exp<<" before="<<before
      <<" graphs="<<graphs<<" beams="<<beams<<" mutants="<<mutants<<" pairs="<<pairs<<" switched="<<out.switches<<" nested="<<out.nested
      <<" site="<<out.site<<" wordA="<<out.A<<" wordB="<<out.B<<" swinners="<<swinners<<" nestwins="<<nestwins<<"\n";
  for(char c:out.best.cmd)cout<<c<<'\n';
}

struct ServiceTable {
    struct Image {uint16_t pose,one=65535,two=65535;};
    string word;
    int count=0;
    vector<Image> image;
    ServiceTable(const World& w,string s):word(move(s)),image(w.V){
       count=std::count(word.begin(),word.end(),'S');
       assert(count<=2);
       for(int i=0;i<w.V;++i){
           int u=i,j=0;
           for(char c:word)if(c=='S'){
               if(j++==0)image[i].one=u/4;
               else image[i].two=u/4;
           }else u=w.base[u][CH.find(c)];
           image[i].pose=u;
       }
    }
};
struct ServiceTape {
    const PoseTape& t;
    vector<int> nswap,locations;
    array<vector<int>,2> where,stamp;
    array<vector<C>,3> dp;
    array<vector<int>,3> next;
    array<vector<uint8_t>,3> via;
    int epoch=0;
    long long trials=0;
    explicit ServiceTape(const PoseTape& base):t(base){
       const int n=t.lit.size();
       nswap.resize(n+1);
       for(int j=0;j<n;++j){
          if(t.lit[j]=='S')locations.push_back(t.pose[j]/4);
          nswap[j+1]=locations.size();
       }
       const int m=t.w.V*(locations.size()+1);
       for(int k=0;k<2;++k)where[k].resize(m),stamp[k].resize(m);
       for(int k=0;k<3;++k)dp[k].resize(n+1),next[k].resize(n+1),via[k].resize(n+1);
    }
    C run(const ServiceTable& a,const ServiceTable& b,Sol* out=nullptr,int* changes=nullptr,int* nested=nullptr){
       ++epoch;++trials;
       const array<const ServiceTable*,2> bank{&a,&b};
       const string nest=encoded(a.word,b.word,true);
       const array<string,2> record{"M"+a.word+"M","M"+nest+"M"};
       const array<C,2> pay{code(record[0].size(),a.word.size()),code(record[1].size(),b.word.size())};
       const int n=t.lit.size(),V=t.w.V;
       const int terminal=nswap.back()*V+t.pose.back();
       for(int j=0;j<3;++j)dp[j][n]=0;
       for(int j=0;j<2;++j)stamp[j][terminal]=epoch,where[j][terminal]=n;
       const auto dest=[&](int k,int i){
          const auto& x=bank[k]->image[t.pose[i]];
          const int stage=nswap[i], cnt=bank[k]->count;
          if(stage+cnt>int(locations.size()))return -1;
          if(cnt&&x.one!=locations[stage])return -1;
          if(cnt==2&&x.two!=locations[stage+1])return -1;
          return (stage+cnt)*V+x.pose;
       };
       for(int i=n-1;i>=0;--i){
          const int here=nswap[i]*V+t.pose[i];
          const array<int,2> to{dest(0,i),dest(1,i)};
          for(int k=2;k>=0;--k){
             C best=dp[k][i+1]+code(1,1);int pos=i+1,how=0;
             if(k && to[k-1]>=0 && stamp[k-1][to[k-1]]==epoch){
                const int j=where[k-1][to[k-1]];
                const C z=dp[k][j]+code(1,bank[k-1]->word.size());
                if(z<best)best=z,pos=j,how=1;
             }
             if(k<2&&to[k]>=0){
                int j=stamp[k][to[k]]==epoch?where[k][to[k]]:-1;
                if(to[k]==here&&(j<0||dp[k+1][i]<=dp[k+1][j]))j=i;
                if(j>=0&&dp[k+1][j]+pay[k]<best)best=dp[k+1][j]+pay[k],pos=j,how=2;
             }
             dp[k][i]=best;
             if(out)next[k][i]=pos,via[k][i]=how;
          }
          for(int k=0;k<2;++k)if(stamp[k][here]!=epoch||dp[k+1][i]<=dp[k+1][where[k][here]])
              stamp[k][here]=epoch,where[k][here]=i;
       }
       const C value=dp[0][0];
       if(out&&(value&EXMASK)<=C(t.w.T)&&(value>>EC)<=C(t.w.T)){
          string ans;int k=0,site=-1,ns=0,switch_id=-1;
          for(int i=0;i<n;){
             int j=next[k][i];
             switch(via[k][i]){
             case 0:ans+=t.lit[i];break;
             case 1:ans+='P';break;
             case 2:
                if(k==0)site=t.pose[i],ns=nswap[i];
                else switch_id=i;
                ans+=record[k++];
                break;
             }
             i=j;
          }
          assert(ans.size()==value>>EC);
          if(changes)*changes=switch_id;
          if(nested)*nested=switch_id<0?0:count(nest.begin(),nest.end(),'P');
          *out={move(ans),int(value&EXMASK),site,ns};
       }
       return value;
    }
};
vector<string> service_pool(const PoseTape& tape,const vector<string>& roots){
    vector<string> out;
    unordered_set<string> tried;
    auto add=[&](string q){if(q.size()>=3&&q.size()<=25&&tried.insert(q).second)out.push_back(move(q));};
    for(int j=0;j<min(12,int(roots.size()));++j){
       add(roots[j]+"S");add("S"+roots[j]);
    }
    unordered_map<string,int> hot;
    for(int i=0;i<int(tape.lit.size());++i){
         int seen=0;string word;
         for(int j=i;j<min(int(tape.lit.size()),i+18);++j){
             word+=tape.lit[j];seen+=tape.lit[j]=='S';
             if(seen>1)break;
             if(j-i>=2&&seen==1)++hot[word];
         }
    }
    vector<pair<int,string>> guess;
    for(auto& [s,n]:hot)if(n>1)guess.emplace_back((n-1)*int(s.size()-1),s);
    ranges::sort(guess,greater<>());
    for(int j=0;j<min(32,int(guess.size()));++j)add(std::move(guess[j].second));
    return out;
}

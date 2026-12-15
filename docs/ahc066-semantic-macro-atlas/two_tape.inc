struct TwoTape {
    const PoseTape& t;
    array<vector<C>,3> dp;
    array<vector<int>,3> jump;
    array<vector<uint8_t>,3> type;
    array<vector<int>,2> where,stamp;
    long long evals=0;
    explicit TwoTape(const PoseTape& tape):t(tape){
       const int n=t.lit.size()+1;
       for(int k=0;k<3;++k)dp[k].resize(n),jump[k].resize(n),type[k].resize(n);
       for(int k=0;k<2;++k)where[k].resize(t.w.V),stamp[k].resize(t.w.V);
    }
    C run(const vector<uint16_t>& A,const vector<uint16_t>& B,
          const string& a,const string& b,Sol* answer=nullptr,int* changed=nullptr,int* nested=nullptr){
       const auto enc=encoded(a,b,true);
       const array<const vector<uint16_t>*,2> maps{&A,&B};
       const array<int,2> expanded{int(a.size()),int(b.size())};
       const array<string,2> record{"M"+a+"M","M"+enc+"M"};
       const array<C,2> pay{code(record[0].size(),expanded[0]),code(record[1].size(),expanded[1])};
       const C move=code(1,1);
       const int n=t.lit.size();
       int sep=1;
       for(int k=0;k<2;++k){fill(stamp[k].begin(),stamp[k].end(),0);where[k][t.pose.back()]=n;stamp[k][t.pose.back()]=sep;}
       for(int k=0;k<3;++k)dp[k][n]=0;
       for(int i=n-1;i>=0;--i){
          const int src=t.pose[i];
          for(int k=2;k>=0;--k){
             C best=dp[k][i+1]+move;int nx=i+1,kind=0;
             if(k&&t.lit[i]!='S'){
                const int dst=(*maps[k-1])[src];
                if(stamp[k-1][dst]==sep){
                    int j=where[k-1][dst];
                    const C x=dp[k][j]+code(1,expanded[k-1]);
                    if(x<best)best=x,nx=j,kind=1;
                }
             }
             if(k<2){
                const int dst=(*maps[k])[src];
                int j=t.lit[i]!='S'&&stamp[k][dst]==sep?where[k][dst]:-1;
                if(src==dst&&(j<0||dp[k+1][i]<=dp[k+1][j]))j=i;
                if(j>=0&&dp[k+1][j]+pay[k]<best)best=dp[k+1][j]+pay[k],nx=j,kind=2;
             }
             dp[k][i]=best;
             if(answer)jump[k][i]=nx,type[k][i]=kind;
          }
          if(t.lit[i]=='S')++sep;
          for(int k=0;k<2;++k)if(stamp[k][src]!=sep||dp[k+1][where[k][src]]>=dp[k+1][i]){
              where[k][src]=i;stamp[k][src]=sep;
          }
       }
       ++evals;
       const C best=dp[0][0];
       if(answer&&(best&EXMASK)<=C(t.w.T)&&(best>>EC)<=C(t.w.T)){
           string out;int k=0,swaps=0,site=-1,switch_pos=-1,carry=0;
           for(int i=0;i<n;){
               const int j=jump[k][i],kind=type[k][i];
               if(kind==0)out+=t.lit[i],carry+=t.lit[i]=='S';
               if(kind==1)out+='P';
               if(kind==2){
                   out+=record[k];
                   if(!k){site=t.pose[i];swaps=carry;}
                   else switch_pos=i;
                   ++k;
               }
               i=j;
           }
           assert(out.size()==best>>EC);
           if(changed)*changed=switch_pos;
           if(nested)*nested=switch_pos<0?0:count(enc.begin(),enc.end(),'P');
           *answer={std::move(out),int(best&EXMASK),site,swaps};
       }
       return best;
    }
};

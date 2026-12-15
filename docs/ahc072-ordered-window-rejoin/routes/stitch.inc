  vector<Move> stitch(span<const vector<Move>> traces,Stats& st)const{
     struct Edge {int to;Move m;};
     struct Check {Packed stack;vector<Edge> arcs;};
     const auto ar=patch_map();
     array<int8_t,V> h{};for(int c=0;c<K;++c)h[homes[c]]=c+1;
     Packed first{},empty{};
     for(int i=0;i<s;++i)if(g0[i]>=0)first[i]=g0[i]+1;
     auto hash=[](int u,uint32_t x){
        uint64_t t=uint64_t(x)<<9|u;
        t=(t^(t>>30))*0xbf58476d1ce4e5b9ull;t=(t^(t>>27))*0x94d049bb133111ebull;
        return t^(t>>31);
     };
     vector<Check> a;
     size_t cap=2;for(const auto& x:traces)cap+=x.size();
     a.reserve(cap);
     unordered_map<uint64_t,vector<int>> v;v.reserve(cap);
     auto add=[&](uint64_t k,const Packed& x){
        auto& z=v[k];
        for(int id:z)if(a[id].stack==x){++st.join_shared;return id;}
        const int id=a.size();z.push_back(id);a.push_back({x,{}});return id;
     };
     uint64_t s1=0,s2=0;
     for(int p=0;p<s;++p){s1^=hash(p,first[p]);s2^=hash(p,empty[p]);}
     const int source=add(s1,first),goal=add(s2,empty);
     int best0=INT_MAX;
     for(const auto& t:traces){
        if(t.empty())continue;
        int now=source;uint64_t z=s1;auto board=first;
        for(auto m:t){
           int i=m.p,j=ar[i][m.d][m.z-1];
           z^=hash(i,board[i])^hash(j,board[j]);
           actual_apply(board,m,ar,h);
           z^=hash(i,board[i])^hash(j,board[j]);
           const int next=add(z,board);
           a[now].arcs.push_back({next,m});
           now=next;
        }
        assert(now==goal&&board==empty);
        best0=min(best0,int(t.size()));
     }
     if(best0==INT_MAX)return {};
     st.join_nodes+=a.size();
     vector<int> visit(a.size(),-1);
     vector<Move> prev(a.size());
     vector<int> q{source};q.reserve(a.size());visit[source]=source;
     for(int i=0;i<int(q.size())&&visit[goal]<0;++i){
        int u=q[i];
        for(const auto& x:a[u].arcs)if(visit[x.to]<0){
           visit[x.to]=u;prev[x.to]=x.m;q.push_back(x.to);
        }
     }
     assert(visit[goal]>=0);
     vector<Move> out;
     for(int p=goal;p!=source;p=visit[p])out.push_back(prev[p]);
     reverse(out.begin(),out.end());
     assert(int(out.size())<=best0);
     st.join_gain+=best0-out.size();
     return out;
  }
  vector<Move> branch_patch(const vector<Move>& root,Clock::time_point e,Stats& st)const{
     const auto t=Clock::now();
     const auto d0=t+(e-t)*43/100,d1=t+(e-t)*79/100;
     vector<Move> a=patch_retime(root,d0,st,-1,722553);
     vector<Move> b=patch_retime(root,d1,st,-1,900641);
     const vector<Move> left[2]={move(a),move(b)};
     auto best=stitch(left,st);
     if(Clock::now()<e){
       auto alt=patch_retime(best,e,st,-1,1043112);
       if(alt.size()<best.size())best=move(alt);
     }
     return best;
  }

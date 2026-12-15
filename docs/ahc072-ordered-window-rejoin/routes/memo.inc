  // Cache scope = same start ground and same list of <=8 optional pickups.
  // Board occupancy with mask removed is the only dynamic BFS dependency.
  struct WindowMemo {
     array<int8_t,V> index;
     unordered_map<uint64_t,ParityReach> parity;
     unordered_map<int,Sheet> home;
     Stats& st;
     WindowMemo(const Route& points,Stats& s):st(s) {
        index.fill(-1);parity.reserve(72);home.reserve(16);
        for(int i=0;i<int(points.size());++i){assert(i<8);index[points[i]]=i;}
     }
     unsigned bit(int p)const {assert(index[p]>=0);return 1u<<index[p];}
     template<class F>
     const ParityReach& reach(int p,int end,int payload,int condition,unsigned removed,F make){
        const uint64_t k=uint64_t(p) | (uint64_t(end+1)<<9) | (uint64_t(payload>=8)<<18)
            | (uint64_t(condition+2)<<19) | (uint64_t(removed)<<21);
        if(auto it=parity.find(k);it!=parity.end()){++st.bfs_hit;return it->second;}
        ++st.bfs_miss;
        return parity.emplace(k,make()).first->second;
     }
     template<class F>
     const Sheet& back(int h,unsigned removed,F make){
        const int key=h+(removed<<9);
        if(auto it=home.find(key);it!=home.end()){++st.bfs_hit;return it->second;}
        ++st.bfs_miss;
        return home.emplace(key,make()).first->second;
     }
  };

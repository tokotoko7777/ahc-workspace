  long long proposals3=0,taken3=0;
  bool redirect(WeightedSequenceTreap& path,int a,uint32_t select){
    const int i=path.rank(a);
    if(i+3>=v)return false;
    int g=near[a][gen()%near[a].size()];
    int j=path.rank(g);
    if(j<i+2||j>=v-1)return false;
    const int x=path.at(i+1),y=path.at(j-1);
    ++proposals3;
    if(select&1){
      // Original ... a X Y tail; new ... a reverse(Y) X tail.
      const int tail=path.at(j+1);
      for(int g2:near[x]){
        const int k=path.rank(g2);
        if(k<=i+1||k>=j)continue;
        if(adjacent(path.at(k-1),tail)&&path.replace_positive({i+1,k,j+1,false,true})){
          ++taken3;return true;
        }
      }
    }else{
      // First edge a -> Y is set. Candidate final edges are native king moves.
      const bool rx=(select>>1)&1;
      for(int g2:near[rx?y:x]){
        const int k=path.rank(g2);
        if(k<j||k>=v-1)continue;
        if(adjacent(rx?x:y,path.at(k+1))&&path.replace_positive({i+1,j,k+1,rx,false})){
          ++taken3;return true;
        }
      }
    }
    return false;
  }

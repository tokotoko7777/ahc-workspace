  static optional<pair<uint32_t,uint32_t>> predecessor(uint32_t u,uint32_t v,int z,int cu,int cv,
                                                        int removed_u,int removed_v,int moved){
     const int ku=level(u),gv=level(v),k=ku+removed_u,end=gv+removed_v;
     if(removed_u<0||removed_v<0||(!cu&&removed_u)||(!cv&&removed_v)
        ||end>8||k+moved>8||moved>end||moved<max(1,removed_v)||z>k+1)return nullopt;
     uint32_t a=u,b=v;
     for(int i=0;i<removed_u;++i)a|=uint32_t(cu)<<(4*(ku+i));
     for(int i=0;i<removed_v;++i)b|=uint32_t(cv)<<(4*(gv+i));
     for(int i=0;i<moved;++i)a|=((b>>(4*(end-i-1)))&15u)<<(4*(k+i));
     const int stay=end-moved;
     b&=(uint32_t(1)<<(4*stay))-1;
     if((cu&&int(a>>(4*(k+moved-1)))==cu)
        ||(cv&&stay&&int(b>>(4*(stay-1)))==cv))return nullopt;
     return pair{a,b};
  }

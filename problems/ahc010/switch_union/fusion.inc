// Board graph lives on track segments. A tile with two bent segments has
// four active ports in either rotation, but couples them differently.
// Its switch can join two *different* closed cycles with exactly additive size.
struct Meter {
  array<int,2*N> id, length, end1, end2;
  array<int,2*N> parent, mass, head, mark;
  array<int,N> next, root_ref, switches;
  int cnt=0, flips=0, actual=0, actual_second=0;

  void pieces(Board& b){
    id.fill(-1); cnt=0; actual=actual_second=0;
    for(int i=0;i<N;++i)for(int j=0;j<geo.size[b.orientation[i]];++j){
      int s=2*i+j;
      if(id[s]>=0) continue;
      int n=1,a=-1,z=-1;
      id[s]=cnt;
      int last=s,cur=b.edges[s][0];
      while(cur>=0 && cur!=s){
        id[cur]=cnt; ++n;
        auto ns=b.edges[cur]; int next=ns[ns[0]==last];
        last=cur; cur=next;
      }
      if(cur<0){
        a=last;last=s;cur=b.edges[s][1];
        while(cur>=0){
          id[cur]=cnt; ++n;
          auto ns=b.edges[cur]; int next=ns[ns[0]==last];
          last=cur; cur=next;
        }
        z=last;
      }else{
        if(n>=actual)actual_second=actual,actual=n;
        else actual_second=max(actual_second,n);
      }
      length[cnt]=n;end1[cnt]=a;end2[cnt]=z;++cnt;
    }
  }
  int find(int a){
    while(parent[a]!=a){parent[a]=parent[parent[a]];a=parent[a];}
    return a;
  }
  static double open_value(int len,int a,int z){
    a/=2; z/=2;
    return .97*len-.7*(abs(a/W-z/W)+abs(a%W-z%W));
  }
  template<bool Fuse>
  pair<double,int> evaluate(Board& b){
    pieces(b);flips=0;
    int sq=0,links=0,maxloop=actual;
    double dominant=0;
    for(int x=0;x<cnt;++x){
      int n=length[x];
      sq+=n*n;links+=n-(end1[x]>=0);
    }
    if constexpr(!Fuse) {
      dominant=1.04*actual;
      for(int x=0;x<cnt;++x)if(end1[x]>=0){
        dominant=max(dominant,open_value(length[x],end1[x],end2[x]));
      }
    } else {
      for(int x=0;x<cnt;++x){parent[x]=x;mass[x]=length[x];head[x]=-1;mark[x]=-1;}
      for(int v=0;v<N;++v) if(geo.size[b.orientation[v]]==2){
        int x=id[2*v],y=id[2*v+1];
        if(x==y||end1[x]>=0||end1[y]>=0)continue;
        x=find(x);y=find(y);
        if(x==y)continue;
        if(mass[x]<mass[y])swap(x,y);
        sq+=2*mass[x]*mass[y];parent[y]=x;mass[x]+=mass[y];
        maxloop=max(maxloop,mass[x]);
        switches[flips++]=v;
      }
      dominant=1.04*maxloop;
      int used=0;
      for(int v=0;v<N;++v) if(geo.size[b.orientation[v]]==2){
        int x=id[2*v],y=id[2*v+1];
        if((end1[x]>=0)==(end1[y]>=0))continue;
        if(end1[x]<0)swap(x,y); // x is open, y is in a closed island.
        next[used]=head[x];head[x]=used;root_ref[used++]=find(y);
      }
      // Different open paths need not realize their potential at once;
      // only the maximum of these virtual path lengths is used.
      for(int x=0;x<cnt;++x) if(end1[x]>=0){
        int n=length[x];
        for(int j=head[x];j>=0;j=next[j]){
          int r=root_ref[j];
          if(mark[r]!=x){mark[r]=x;n+=mass[r];}
        }
        dominant=max(dominant,open_value(n,end1[x],end2[x]));
      }
    }
    return {dominant+.00065*sq+.035*links,maxloop};
  }

  array<int,N> materialize(const Board& b) const{
    auto r=b.rotation;
    for(int i=0;i<flips;++i)r[switches[i]]^=1;
    return r;
  }
};

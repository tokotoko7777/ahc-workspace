// Same queue order as packing (distance, vertex); a vertex is inserted once
// and then decreased in place. Unit costs are strictly positive.
struct FixedQueue {
  int tree[CELL_COUNT+1],pos[CELL_COUNT],key[CELL_COUNT],used=0;
  void clear(){
    used=0;
    for(int i=0;i<CELL_COUNT;++i)pos[i]=0;
  }
  bool empty() const {return used==0;}
  void push(int k,int v){
    key[v]=k;
    int at=pos[v];
    if(!at)at=++used;
    while(at>1&&key[tree[at/2]]>k){
      tree[at]=tree[at/2];pos[tree[at]]=at;at/=2;
    }
    tree[at]=v;pos[v]=at;
  }
  int pop(){
    int out=tree[1],v=tree[used--];pos[out]=0;
    if(!used)return out;
    int at=1,x=key[v];
    while(2*at<=used){
      int next=2*at;
      if(next<used&&key[tree[next+1]]<key[tree[next]])++next;
      if(key[tree[next]]>=x)break;
      tree[at]=tree[next];pos[tree[at]]=at;at=next;
    }
    tree[at]=v;pos[v]=at;
    return out;
  }
};

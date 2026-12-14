// g++ -std=c++23 stable_merge_test.cpp -o stable_merge_test
#define AHC015_NO_MAIN
#include "stable_merge.cpp"
#include <cstring>
#include <stdexcept>
void need(bool ok,const char* message){if(!ok)throw runtime_error(message);}
constexpr int ri[4]={-1,1,0,0},ci[4]={0,0,-1,1};
bool identical(const Board& x,const Board& y){return memcmp(x.a,y.a,T)==0;}
Board settle(Board b,int d){
  bool changed=true;
  while(changed){
    changed=false;
    for(int r=0;r<N;++r)for(int c=0;c<N;++c){
      const int x=r+ri[d],y=c+ci[d],p=r*N+c;
      if(b.a[p]&&x>=0&&x<N&&y>=0&&y<N&&!b.a[x*N+y]){
        swap(b.a[p],b.a[x*N+y]);changed=true;
      }
    }
  }
  return b;
}
struct Label {int group[T]{},size[T]{},groups=0;};
Label label_ref(const Board& b,int color){
  Label g;
  for(int p=0;p<T;++p)if(b.a[p]==color&&!g.group[p]){
    int root=++g.groups;
    int q[T],tail=0;
    g.group[p]=root;q[tail++]=p;
    for(int head=0;head<tail;++head){
      int from=q[head],r=from/N,c=from%N;
      for(int d=0;d<4;++d){
        int rr=r+ri[d],cc=c+ci[d],target=rr*N+cc;
        if(rr>=0&&rr<N&&cc>=0&&cc<N&&b.a[target]==color&&!g.group[target]){
          g.group[target]=root;q[tail++]=target;
        }
      }
    }
    g.size[root]=tail;
  }
  return g;
}
int ref_merger(const Label& g,int p){
  int r=p/N,c=p%N,seen[4]{},n=0,res=0,sum=0;
  for(int d=0;d<4;++d){
    int x=r+ri[d],y=c+ci[d];
    if(x<0||x>=N||y<0||y>=N)continue;
    int id=g.group[x*N+y];
    if(id==0||find(seen,seen+n,id)!=seen+n)continue;
    seen[n++]=id;res+=2*sum*g.size[id];sum+=g.size[id];
  }
  return res;
}
int explicit_merge(const Board& b,int color,int& ranks,int& competing){
  const auto labels=label_ref(b,color);
  bool stable[4];
  for(int d=0;d<4;++d)stable[d]=identical(settle(b,d),b);
  int result=0;
  for(int q=0;q<T;++q)if(!b.a[q]){
    Board placed=b;placed.a[q]=color;
    int best=0,distinct=0;
    for(int d=0;d<4;++d)if(stable[d]){
      const auto next=settle(placed,d);
      int found=-1;
      for(int p=0;p<T;++p){
        if(b.a[p])need(next.a[p]==b.a[p],"old candies changed under a stable tilt");
        else if(next.a[p]){need(found<0,"two newly occupied cells");found=p;}
      }
      need(found>=0,"lost the new candy");
      int gain=ref_merger(labels,found);
      if(gain)++distinct;
      best=max(best,gain);
    }
    ++ranks;competing+=distinct>=2;
    result+=best;
  }
  return result;
}
int main(){
  {
    Board b;b.a[0]=b.a[2]=1;
    need(stable_merge_sum(encode(b),1)==20,"column reach must weigh all 10 empty ranks");
    need(stable_merge_sum(encode(b),2)==0,"next color fusion");
  }
  int ranks=0,competing=0;
  {
    Board b;
    for(int r=0;r<4;++r)for(int c=0;c<4-r;++c)b.a[r*N+c]=2;
    for(int p:{3,12,30,21})b.a[p]=1;
    int want=explicit_merge(b,1,ranks,competing);
    need(competing>0&&stable_merge_sum(encode(b),1)==want,"competing row and column are max, not sum");
  }
  Rng rng{5705279183029401ULL};
  int positive=0,total=0;
  for(int k=0;k<480;++k){
    Board b;
    if(k%3==0){
      int len=N-rng.next()%4;
      for(int r=0;r<N;++r){
        if(k%2)len=max(0,len-int(rng.next()%4));
        for(int c=0;c<len;++c)b.a[r*N+c]=1+rng.next()%3;
      }
    } else {
      int filled=rng.next()%T;
      for(int i=0;i<filled;++i)place(b,rng.rank(T-i),1+rng.next()%3);
      if(k%3==1)b=tilt(b,rng.next()%4);
    }
    for(int d=0;d<4;++d)need(identical(settle(b,d),tilt(b,d)),"tilt differs from repeated unit settling");
    int official_sq=0;
    for(int c=1;c<=3;++c){
      auto g=label_ref(b,c);
      for(int i=1;i<=g.groups;++i)official_sq+=g.size[i]*g.size[i];
      const int a=explicit_merge(b,c,ranks,competing);
      const int z=stable_merge_sum(encode(b),c);
      need(a==z,"analytic stable join differs from per-rank simulation");
      ++total;positive+=z>0;
    }
    need(official_sq==raw_value(b,99),"score vs independent component traversal");
  }
  cout<<"480 boards / 1920 tilts / "<<total<<" contact computations, "<<ranks
      <<" empty-rank replays, "<<competing<<" ranks with competing joins; "
      <<positive<<" positive random color-states; 2 regression fixtures passed\n";
}


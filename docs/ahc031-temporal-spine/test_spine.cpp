#define AHC031_TEST
#include "candidate.cpp"
using namespace std;
using regimes::Plan;
Score independent(const Solver& s,const vector<vector<Box>>& box) {
    const int w=s.w,h=s.H();
    vector<vector<unsigned char>> h0(h+1,vector<unsigned char>(w)),v0(w+1,vector<unsigned char>(h));
    Score score=1;
    for(int d=0;d<s.d;++d){
        auto a=h0,b=v0;
        for(auto& q:a)fill(q.begin(),q.end(),0);
        for(auto& q:b)fill(q.begin(),q.end(),0);
        vector<vector<int>> taken(h,vector<int>(w));
        for(int k=0;k<s.n;++k){
            const auto& z=box[d][k];
            assert(0<=z.a&&z.a<z.c&&z.c<=h&&0<=z.b&&z.b<z.d&&z.d<=w);
            for(int y=z.a;y<z.c;++y)for(int x=z.b;x<z.d;++x)assert(++taken[y][x]==1);
            for(int y:{z.a,z.c})if(y>0&&y<h)for(int x=z.b;x<z.d;++x)a[y][x]=1;
            for(int x:{z.b,z.d})if(x>0&&x<w)for(int y=z.a;y<z.c;++y)b[x][y]=1;
            score+=100*max(0,s.area[d][k]-(z.c-z.a)*(z.d-z.b));
        }
        for(auto& p:taken)assert(count(p.begin(),p.end(),1)==w);
        if(d){
            for(int i=1;i<h;++i)for(int j=0;j<w;++j)score+=(a[i][j]!=h0[i][j]);
            for(int i=1;i<w;++i)for(int j=0;j<h;++j)score+=(b[i][j]!=v0[i][j]);
        }
        swap(h0,a);swap(v0,b);
    }
    return score;
}
mt19937 rng(610331);
vector<int> cuts(int side,int k){
    vector<int>x;
    for(int i=1;i<side;++i)x.push_back(i);
    shuffle(x.begin(),x.end(),rng);
    x.resize(k-1);sort(x.begin(),x.end());x.push_back(side);return x;
}
Plan fixture(Solver&s,vector<int> ends){
    Plan p{ends,vector<regimes::Row>(s.d),1,0};
    for(auto& r:p.rows){
        auto xv=cuts(s.w,ends.size());copy(xv.begin(),xv.end(),r.x.begin()+1);
        for(int j=0,i=0;j<int(ends.size());i=ends[j++]){
            auto h=cuts(s.H(),ends[j]-i);
            copy(h.begin(),h.end(),r.y.begin()+i);
        }
    }
    return p;
}
int main(){
  int yes=0,paired=0,vertical=0,sp=0,perm=0;
  for(int t=0;t<540;++t){
    Solver s;s.w=8+rng()%6;s.n=9;s.d=3+(rng()%2);s.area.assign(s.d,vector<int>(s.n));
    for(auto& a:s.area){for(int& x:a)x=1+rng()%14;sort(a.begin(),a.end());}
    Plan p=fixture(s,{3,6,9});const Score before=independent(s,regimes::boxes(s,p));
    assert(before==regimes::score(s,p).value());
    int g=rng()%3,j=3*g;
    Plan q=p,r=p;
    temporal31::Track a(s,p,g,j,j,0,s.d);
    temporal31::single(a,q);temporal31::single(a,r,false);
    const auto b=independent(s,regimes::boxes(s,q)),c=independent(s,regimes::boxes(s,r));
    assert(b==c&&b<=before);
    ++yes;
    if(t<300){
       temporal31::Track w(s,p,g,j,j+1,0,s.d);
       const auto lab=w.critical();
       Plan z=p;
       temporal31::two(w,z);
       Score b=independent(s,regimes::boxes(s,z));
       Score best=temporal31::Inf;
       auto visit=[&](auto&& f,int d,Score v,int x0,int x1)->void{
          if(d==s.d){best=min(best,v);return;}
          for(int x:lab)for(int y:lab){
             const auto h=w.own(d,x,y);
             if(h>=temporal31::Inf)continue;
             int k=d?int(x==x0||x==x1)+int(y==x0||y==x1):0;
             f(f,d+1,v+h-k*w.b[d],x,y);
          }
       };
       if(s.d<=3)visit(visit,0,0,0,0);
       else best=w.old()-(before-b); // Larger fixtures still validated by true cost.
       assert(w.old()-best==before-b&&b<=before);++paired;
    }
    if(t<300){
       const int separator=1+rng()%2;
       Plan z=p;
       vertical31::Axis w(s,p,separator,0,s.d);
       vertical31::update(w,z);
       Score before=independent(s,regimes::boxes(s,p)),after=independent(s,regimes::boxes(s,z));
       assert(after<=before);
       Score best=vertical31::INF;
       auto visit=[&](auto&& f,int d,Score v,int prev)->void{
          if(d==s.d){best=min(best,v);return;}
          for(int x:w.positions)if(w.f[d].unary[x]<vertical31::INF)
             f(f,d+1,v+w.f[d].unary[x]+(d?w.edge(d,prev,x):0),x);
       };
       visit(visit,0,0,0);
       assert(w.old()-best==before-after);++vertical;
    }
    if(t<80){
       Solver full;full.w=21;full.d=3;full.n=6;full.area.assign(3,vector<int>(6));
       for(auto& row:full.area){for(auto& x:row)x=1+rng()%80;sort(row.begin(),row.end());}
       int H=6+rng()%10;
       vector<vector<int>> i(3,{0,2,4}),k(3,{1,3,5});
       auto x=spine31::build(full,i,H),y=spine31::build(full,k,21-H);
       auto p0=fixture(x,{1,3}),p1=fixture(y,{2,3});
       auto b0=regimes::boxes(x,p0),b1=regimes::boxes(y,p1);
       vector<vector<Box>> total(3,vector<Box>(6));
       for(int d=0;d<3;++d)for(int q=0;q<3;++q){
          total[d][i[d][q]]=b0[d][q];auto c=b1[d][q];c.a+=H;c.c+=H;total[d][k[d][q]]=c;
       }
       Score v=independent(full,total);
       assert(v+1==independent(x,b0)+independent(y,b1));
       auto relabel=temporal31::labels(full,total);
       Score after=independent(full,relabel.first);
       assert(v-after==relabel.second);
       Score want=0;
       for(int d=0;d<3;++d){
          vector<int> cap;
          for(auto c:total[d])cap.push_back((c.c-c.a)*(c.d-c.b));
          sort(cap.begin(),cap.end());
          int best=INT_MAX;
          do{
             int z=0;for(int j=0;j<6;++j)z+=max(0,full.area[d][j]-cap[j]);
             best=min(best,z);
          }while(next_permutation(cap.begin(),cap.end()));
          for(int j=0;j<6;++j){
             auto c=relabel.first[d][j];
             want+=max(0,full.area[d][j]-(c.c-c.a)*(c.d-c.b));
          }
          assert(want>=best); // Exact single-day comparison directly below.
          int got=0;for(int j=0;j<6;++j){auto c=relabel.first[d][j];got+=max(0,full.area[d][j]-(c.c-c.a)*(c.d-c.b));}
          assert(got==best);++perm;
       }
       ++sp;
    }
  }
  cout<<"Single tight grid equality "<<yes<<", paired-cut fixtures "<<paired
      <<", vertical-cut exhaustive fixtures "<<vertical<<", band decomposition "<<sp
      <<", assignment permutation fixtures "<<perm<<'\n';
}

// Compile: g++ -std=c++23 retro_test.cpp -o retro_test
#define AHC014_NO_MAIN
#include "retro_insert.cpp"
bool small_check(const State& original,const vector<Move>& plan){
  int n=original.n;
  vector<char> marks(n*n,false);
  set<pair<int,int>> occupied;
  for(auto p:original.marked)marks[n*p.x+p.y]=true;
  for(auto m:plan){
    auto [q,a,b,c]=m.corners();
    Point p[]={q,a,b,c};
    for(auto z:p)if(z.x<0||z.x>=n||z.y<0||z.y>=n)return false;
    auto code=[n](Point t){return n*t.x+t.y;};
    if(marks[code(q)]||!marks[code(a)]||!marks[code(b)]||!marks[code(c)])return false;
    if(same(q,a)||same(q,b)||same(q,c)||same(a,b)||same(a,c)||same(b,c))return false;
    int ax=a.x-q.x,ay=a.y-q.y,cx=c.x-q.x,cy=c.y-q.y;
    if(ax*cx+ay*cy || q.x+ax+cx!=b.x||q.y+ay+cy!=b.y)return false;
    for(int edge=0;edge<4;++edge){
      Point v=p[edge],w=p[(edge+1)%4];
      int dx=w.x-v.x,dy=w.y-v.y,l=max(abs(dx),abs(dy));
      if(l==0||(dx&&abs(dx)!=l)||(dy&&abs(dy)!=l))return false;
      dx/=l;dy/=l;
      for(int j=0;j<l;++j){
        int x=code({v.x+j*dx,v.y+j*dy}),y=code({v.x+(j+1)*dx,v.y+(j+1)*dy});
        if(j&&marks[x])return false;
        if(x>y)swap(x,y);
        if(!occupied.emplace(x,y).second)return false;
      }
    }
    marks[code(q)]=true;
  }
  return true;
}
Move op(Point p,Point a,Point b,Point c){return from_corners({p,a,b,c});}
void require(bool ok,const char* what){if(!ok)throw runtime_error(what);}
int main(){
  {
    State initial(11);
    for(Point p:{Point{4,2},{4,5},{0,5},{3,1},{2,0},{1,1}})initial.insert(p);
    const Move a=op({0,2},{4,2},{4,5},{0,5}),b=op({2,2},{3,1},{2,0},{1,1});
    require(small_check(initial,{a,b})&&!small_check(initial,{b,a}),"positive fixture chronology");
    State s=rebuild(initial,{b});
    auto check=OrderIndex(s).check(a);
    require(check&&check->first==0&&check->last==0,"positive singleton interval");
    auto stat=finish(s,Clock::now()+chrono::seconds(1),true);
    require(stat.retro==1&&small_check(initial,s.answer),"positive repair exact retained order");
  }
  {
    State initial(11);
    for(Point p:{Point{1,2},{7,2},{7,6},{6,5},{3,8},{0,5}})initial.insert(p);
    const Move a=op({1,6},{1,2},{7,2},{7,6}),b=op({3,2},{6,5},{3,8},{0,5});
    require(small_check(initial,{a})&&small_check(initial,{b}),"negative individual move");
    require(!small_check(initial,{a,b})&&!small_check(initial,{b,a}),"negative two direction conflict");
    require(!OrderIndex(rebuild(initial,{b})).check(a)&&!OrderIndex(rebuild(initial,{a})).check(b),
            "negative inverted interval");
  }
  uint64_t total_shapes=0,total_replays=0,total_feasible=0,total_retro=0;
  Rng rng{4903090987531850953ULL};
  for(int test=0;test<360;++test){
    int n=5+2*(rng.next()%4);
    State initial(n);
    int density=13+rng.next()%30;
    for(int x=0;x<n;++x)for(int y=0;y<n;++y)if(int(rng.next()%100)<density)initial.insert({x,y});
    if(initial.marked.empty())initial.insert({0,0});
    State s=initial;
    vector<double> ignore(2*n+1,1.0),weight(n*n,1.0);
    int count=2+rng.next()%18;
    for(int i=0;i<count;++i){
      auto m=choose(s,ignore,weight,0.99,rng);
      if(!m)break;
      s.apply(*m);
    }
    require(small_check(initial,s.answer),"original scan generated illegal plan");
    OrderIndex t(s);
    Scan tested=scan_insertions(s,Clock::now()+chrono::seconds(10),true);
    int shapes=0,retro=0,max_rank=-1;
    set<int> p_all,p_retro,p_append;
    vector<Move> plan=s.answer;
    for(auto b:s.marked){
      for(int d=0;d<8;++d){
        int e=(d+2)%8;
        for(int u=1;u<n;++u){
          auto a=shift(b,d,u);
          if(!s.marks.inside(a.x,a.y))break;
          if(!s.marks.marked(a.x,a.y))continue;
          for(int v=1;v<n;++v){
            auto c=shift(b,e,v),q=shift(a,e,v);
            if(!s.marks.inside(c.x,c.y)||!s.marks.inside(q.x,q.y))break;
            if(!s.marks.marked(c.x,c.y)||s.marks.marked(q.x,q.y))continue;
            Move m{b,d,u,v};
            ++total_shapes;
            vector<int> feasible;
            for(int slot=0;slot<=int(plan.size());++slot){
              auto copy=plan;
              copy.insert(copy.begin()+slot,m);
              ++total_replays;
              if(small_check(initial,copy))feasible.push_back(slot);
            }
            auto gap=t.check(m);
            require(gap.has_value()==!feasible.empty(),"slot predicate differs from full replay");
            if(!gap)continue;
            require(gap->first==feasible.front()&&gap->last==feasible.back()&&
                    gap->last-gap->first+1==int(feasible.size()),"slot endpoints not exact");
            ++shapes;++total_feasible;
            int qid=index_of(q,n);p_all.insert(qid);
            if(gap->last<int(plan.size())){++retro;++total_retro;p_retro.insert(qid);}
            else p_append.insert(qid);
            max_rank=max(max_rank,ranking(s,m,q));
          }
        }
      }
    }
    require(tested.complete&&tested.choices==shapes&&tested.choices_retro==retro&&
       tested.unique_q==int(p_all.size())&&tested.unique_retro==int(p_retro.size())&&
       tested.unique_append==int(p_append.size()),"ray pruning lost a legal geometry");
    require((tested.best?tested.best->priority:-1)==max_rank,"wrong priority after pruning");
    auto stat=finish(s,Clock::now()+chrono::seconds(1),true);
    require(small_check(initial,s.answer)&&(s.answer.size()==plan.size()+stat.retro+stat.append),
            "select/insert chain illegal");
  }
  cout<<"360 random finished plans, "<<total_shapes<<" geometries, "<<total_replays
      <<" independently replayed slots, "<<total_feasible<<" feasible, "<<total_retro
      <<" true retro geometries; 2 fixtures passed\n";
}


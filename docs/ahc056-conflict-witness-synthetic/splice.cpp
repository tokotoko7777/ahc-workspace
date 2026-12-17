#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;

struct Rule {
  int write, next, dir;
  bool operator==(const Rule&) const = default;
};
struct Program {
  int C, Q;
  vector<int> init;
  map<pair<int,int>,Rule> tab;
  bool operator==(const Program&) const = default;
};
struct Event {
  int t, p, dest, c, q, before, after;
  Rule a;
  bool operator==(const Event&) const = default;
};

constexpr string_view DIR = "DURLS";
constexpr int di[]{1,-1,0,0,0}, dj[]{0,0,1,-1,0};
int direction(char c) {
  auto i=DIR.find(c);
  if (i==string_view::npos) throw runtime_error("direction");
  return int(i);
}
struct Grid {
  string name;
  int H,W,T;
  vector<string> right,down;
  vector<int> target;
  map<string,Program> programs;
  vector<array<int,5>> edge;
  vector<vector<int>> distance;
  vector<int> prefix;
  int get(int i,int j) const { return i*W+j; }
  int area() const { return H*W; }
  void setup() {
    edge.resize(area());
    for (int r=0;r<H;r++) for(int c=0;c<W;c++) {
      int p=get(r,c);
      edge[p].fill(p);
      if(r+1<H&&down[r][c]=='0') edge[p][0]=p+W;
      if(r>0&&down[r-1][c]=='0') edge[p][1]=p-W;
      if(c+1<W&&right[r][c]=='0') edge[p][2]=p+1;
      if(c>0&&right[r][c-1]=='0') edge[p][3]=p-1;
    }
    distance.assign(target.size(),vector<int>(area(),INT_MAX));
    prefix.resize(target.size());
    for(size_t k=0;k<target.size();++k) {
      auto &d=distance[k];
      queue<int> frontier;
      d[target[k]]=0; frontier.push(target[k]);
      while(!frontier.empty()){
        int p=frontier.front(); frontier.pop();
        for(int q:edge[p]) if(d[q]==INT_MAX) {
          d[q]=d[p]+1; frontier.push(q);
        }
      }
      if(k) {
        if(d[target[k-1]]==INT_MAX) throw runtime_error("targets disconnected");
        prefix[k]=prefix[k-1]+d[target[k-1]];
      }
    }
  }
};

Program read_program(istream&in,int n) {
  int L;
  Program s;
  in>>s.C>>s.Q>>L;
  s.init.resize(n);
  for(int& c:s.init) in>>c;
  for(int ri=0;ri<L;ri++) {
    int c,q,a,ss;
    char d;
    in>>c>>q>>a>>ss>>d;
    if(!s.tab.emplace(pair{c,q},Rule{a,ss,direction(d)}).second)
      throw runtime_error("duplicate rule");
  }
  return s;
}
vector<Grid> load(istream& in) {
  int n; in>>n;
  vector<Grid> all(n);
  for(Grid& g:all){
    in>>g.name>>g.H>>g.W>>g.T;
    g.right.resize(g.H); g.down.resize(g.H-1);
    for(auto& s:g.right) in>>s;
    for(auto& s:g.down) in>>s;
    int K,L; in>>K;
    for(int k=0;k<K;k++){
      int r,c; in>>r>>c;
      g.target.push_back(g.get(r,c));
    }
    in>>L;
    while(L--){
      string key; in>>key;
      auto p=read_program(in,g.area()); g.programs.emplace(key,p);
    }
    g.setup();
  }
  if(!in) throw runtime_error("input");
  return all;
}

bool internally_legal(const Grid& g,const Program& s){
  if(s.C<1||s.Q<1||int(s.init.size())!=g.area()) return false;
  for(int c:s.init) if(c<0||c>=s.C) return false;
  for(auto [k,r]:s.tab)
    if(k.first<0||k.first>=s.C||k.second<0||k.second>=s.Q||
       r.write<0||r.write>=s.C||r.next<0||r.next>=s.Q||r.dir<0||r.dir>=5)
      return false;
  return true;
}
optional<vector<Event>> replay(const Grid&g,const Program&s) {
  if(!internally_legal(g,s)) return nullopt;
  vector<Event> events;
  vector<int> board=s.init;
  int p=g.target.front(),q=0,k=1;
  while(k<int(g.target.size())&&int(events.size())<g.T) {
    int c=board[p];
    auto it=s.tab.find({c,q});
    if(it==s.tab.end()) return nullopt;
    Rule a=it->second;
    int dest=g.edge[p][a.dir], k1=k+(dest==g.target[k]);
    events.push_back({int(events.size()),p,dest,c,q,k,k1,a});
    board[p]=a.write; q=a.next; p=dest; k=k1;
  }
  if(k!=int(g.target.size())) return nullopt;
  return events;
}
Event map_q_to_zero(Event e) {
  e.q=0;
  e.a.next=0;
  return e;
}
struct Mode {
  string name;
  vector<int> open;
  bool fixed_route=false, fixed_labels=false;
  int force4=-1, cap=10000;
  bool expected=false;
};
bool is_open(const Mode&m,int t) {
  return find(m.open.begin(),m.open.end(),t)!=m.open.end();
}
bool is_boundary(const Mode&m,int t,int length) {
  return t==0||t==length||is_open(m,t)!=is_open(m,t-1);
}
tuple<int,int,int> at(const Grid&g,const vector<Event>&path,int t,bool project) {
  if(t<int(path.size())) {
    auto e=path[t];
    return {e.p,project?0:e.q,e.before};
  }
  if(path.empty()) return {g.target.front(),0,1};
  auto e=path.back();
  return {e.dest,project?0:e.a.next,e.after};
}
bool contract(const Grid&g,const Mode&m,const Program&old,const vector<Event>&b,
              const Program&candidate,const vector<Event>&path) {
  if(candidate.C!=old.C||candidate.Q!=1||candidate.Q>=old.Q||candidate.init!=old.init||
     path.size()!=b.size()||int(path.size())!=g.prefix.back()) return false;
  for(int t=0;t<=int(path.size());t++){
    if(is_boundary(m,t,int(path.size()))&&at(g,path,t,false)!=at(g,b,t,true)) return false;
    if(t==int(path.size())) break;
    auto &e=path[t]; auto o=map_q_to_zero(b[t]);
    if(!is_open(m,t)&&e!=o) return false;
    if(m.fixed_route&&tie(e.p,e.dest)!=tie(o.p,o.dest)) return false;
    if(m.fixed_labels&&tie(e.c,e.q,e.a.write,e.a.next)!=tie(o.c,o.q,o.a.write,o.a.next))
      return false;
    if(t==4&&m.force4>=0&&e.a.write!=m.force4) return false;
  }
  return true;
}

struct Search {
  const Grid&g;
  const Program&old;
  const vector<Event>&base;
  Mode m;
  vector<int> board;
  map<pair<int,int>,Rule> rules;
  vector<Event> prefix;
  optional<Program> found;
  int nodes=0, new_rule=0, rollbacks=0, rejected_edge=0, rejected_labels=0,
      rejected_exterior=0, rejected_bound=0;
  bool cut=false, contradiction=false;
  void dfs(int p,int q,int k) {
    if(cut||found) return;
    if(nodes==m.cap){ cut=true; return; }
    ++nodes;
    const int t=int(prefix.size()), n=int(base.size());
    if(is_boundary(m,t,n)&&tuple{p,q,k}!=at(g,base,t,true)) {
      ++rejected_bound; return;
    }
    if(t==n){
      if(k==int(g.target.size())){
        Program s{old.C,1,old.init,rules};
        auto output=replay(g,s);
        if(!output||*output!=prefix||!contract(g,m,old,base,s,*output))
          throw runtime_error("internal trajectory mismatch");
        found=std::move(s);
      }
      return;
    }
    if(k>=int(g.target.size())) { ++rejected_bound; return; }
    int c=board[p];
    Event projected=map_q_to_zero(base[t]);
    if(!is_open(m,t)&&(c!=projected.c||p!=projected.p||q!=projected.q||
                       k!=projected.before)){
      ++rejected_exterior; return;
    }
    if(m.fixed_labels&&(c!=projected.c||q!=projected.q)){
      ++rejected_labels; return;
    }
    pair<int,int> key{c,q};
    auto use=[&](Rule a,bool bind){
      int np=g.edge[p][a.dir];
      if(np==p||g.distance[k][np]>=INT_MAX-1||
         g.distance[k][np]+1!=g.distance[k][p]||
         (m.fixed_route&&(p!=projected.p||np!=projected.dest))){
        ++rejected_edge; return;
      }
      int nk=k+(np==g.target[k]);
      Event e{t,p,np,c,q,k,nk,a};
      if(!is_open(m,t)&&e!=projected){ ++rejected_exterior; return; }
      if((m.fixed_labels&&(a.write!=projected.a.write||a.next!=projected.a.next))||
         (t==4&&m.force4>=0&&a.write!=m.force4)){
        ++rejected_labels; return;
      }
      if(bind){
        if(!rules.emplace(key,a).second) throw runtime_error("rebind");
        ++new_rule;
      }
      prefix.push_back(e);
      board[p]=a.write;
      dfs(np,a.next,nk);
      board[p]=c;
      prefix.pop_back();
      if(bind){
        if(rules.erase(key)!=1) throw runtime_error("erase");
        ++rollbacks;
      }
    };
    auto it=rules.find(key);
    if(it!=rules.end()) {
      Rule a=it->second;
      use(a,false);
    } else {
      for(int dir=0;dir<4&&!found&&!cut;dir++)
        for(int paint=0;paint<old.C&&!found&&!cut;paint++)
          use({paint,0,dir},true);
    }
  }
  void run() {
    for(int t=0;t<int(base.size());++t) if(!is_open(m,t)){
      const Event e=map_q_to_zero(base[t]);
      auto [it,ins]=rules.emplace(pair{e.c,e.q},e.a);
      if(!ins&&it->second!=e.a) { contradiction=true; return; }
    }
    const auto pins=rules;
    board=old.init;
    dfs(g.target.front(),0,1);
    if(board!=old.init||rules!=pins||!prefix.empty()||rollbacks!=new_rule)
      throw runtime_error("rollback violated");
  }
};
void dump(ostream&out,const string&label,const Program& p) {
  out<<label<<" "<<p.C<<" "<<p.Q<<" "<<p.tab.size()<<"\n";
  for(int c:p.init) out<<c<<" ";
  out<<"\n";
  for(auto [k,a]:p.tab)
    out<<k.first<<" "<<k.second<<" "<<a.write<<" "<<a.next<<" "<<DIR[a.dir]<<"\n";
}
int main(int argc,char**argv){
  ios::sync_with_stdio(false); cin.tie(nullptr);
  if(argc!=4) throw runtime_error("fixtures runs programs");
  ifstream in(argv[1]); ofstream stats(argv[2]), sol(argv[3]);
  const auto tests=load(in);
  const auto &g=tests.at(0), &w=tests.at(1);
  const auto& old=g.programs.at("old");
  const auto b=replay(g,old);
  if(!b||b->size()!=7||g.prefix!=vector<int>{0,2,3,5,7})
    throw runtime_error("paper baseline malformed");
  const auto wall3=replay(w,w.programs.at("shortest"));
  const auto wall4=replay(w,w.programs.at("blocked_then_moves"));
  if(w.prefix.back()!=3||!wall3||wall3->size()!=3||!wall4||wall4->size()!=4||
     wall4->at(0).dest!=wall4->at(0).p||
     wall4->at(1).c!=1||wall4->at(1).q!=1)
    throw runtime_error("wall fixture");
  const vector<Mode> modes{
    {"joint",{3,4,6},false,false,-1,10000,true},
    {"fixed_route",{3,4,6},true},
    {"fixed_labels",{3,4,6},false,true},
    {"first_window_only",{3,4}},
    {"forced_bridge_conflict",{3,4,6},false,false,2},
    {"no_window",{}},
    {"cap0",{3,4,6},false,false,-1,0},
    {"cap5",{3,4,6},false,false,-1,5},
    {"cap7",{3,4,6},false,false,-1,7}
  };
  stats<<"arm\tstatus\tnodes\tnew_rule\trollbacks\tedge_reject\tlabel_reject\texterior_reject\tboundary_reject\tC\tQ\tsteps\n";
  sol<<modes.size()<<"\n";
  for(const Mode&m:modes){
    Search e{g,old,*b,m};
    e.run();
    string status=e.found?"found":e.cut?"capped":e.contradiction?"pin_conflict":"exhausted";
    auto best=old;
    if(e.found) best=*e.found;
    auto check=replay(g,best);
    if(!check||e.found.has_value()!=m.expected||
       e.cut!=(m.cap<=7)||e.contradiction!=(m.name=="no_window"))
      throw runtime_error("unexpected result "+m.name);
    if(e.found) {
      if(!contract(g,m,old,*b,best,*check)||best!=g.programs.at("paper_target"))
        throw runtime_error("wrong paper solution");
    } else if(best!=old||*check!=*b) throw runtime_error("lost protected old");
    if((m.cap==5||m.cap==7)&&e.new_rule==0) throw runtime_error("cut before assigning");
    stats<<m.name<<"\t"<<status<<"\t"<<e.nodes<<"\t"<<e.new_rule<<"\t"<<e.rollbacks
         <<"\t"<<e.rejected_edge<<"\t"<<e.rejected_labels<<"\t"<<e.rejected_exterior
         <<"\t"<<e.rejected_bound<<"\t"<<best.C<<"\t"<<best.Q<<"\t"<<check->size()<<"\n";
    dump(sol,m.name,best);
  }
  if(!stats||!sol) throw runtime_error("output");
}

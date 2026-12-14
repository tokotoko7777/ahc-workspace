namespace pair_pruning {
using Swap=std::pair<int,int>;
using Clock=std::chrono::steady_clock;
using Deadline=Clock::time_point;
struct Stats {
  int scans=0,swept=0,local_tests=0,pairs=0,disjoint=0,equal_final=0,late_singles=0;
  int audits=0,capped=0;
  std::int64_t candidates=0,blocked=0;
};
struct Order {
  std::vector<Swap> arcs;
  std::vector<std::vector<int>> incident;
  explicit Order(int n,const std::vector<Swap>& arcs):arcs(arcs),incident(n){
    for(int i=0;i<int(arcs.size());++i){
      const auto [a,b]=arcs[i];incident[a].push_back(i);incident[b].push_back(i);
    }
  }
  template<class Board> bool good(const Board& b,int e) const{
    const auto [u,v]=arcs[e];return b[u]<b[v];
  }
  template<class Board> bool valid_at(const Board& b,int v) const{
    for(int e:incident[v])if(!good(b,e))return false;
    return true;
  }
  template<class Board> bool valid(const Board& b) const{
    for(int e=0;e<int(arcs.size());++e)if(!good(b,e))return false;
    return true;
  }
};
inline bool touches(Swap s,int x){return s.first==x || s.second==x;}
inline bool overlap(Swap a,Swap b){return touches(a,b.first)||touches(a,b.second);}

std::vector<Swap> final_swaps(int n,const std::vector<Swap>& moves){
  std::vector<int> at(n);std::iota(at.begin(),at.end(),0);
  std::vector<Swap> out(moves.size());
  for(int i=int(moves.size())-1;i>=0;--i){
    const auto [a,b]=moves[i];out[i]=std::minmax(at[a],at[b]);
    std::swap(at[a],at[b]);
  }
  return out;
}

template<class Board>
void apply(Board& b,Swap s){std::swap(b[s.first],b[s.second]);}
template<class Board>
Board replay(const Board& input,const std::vector<Swap>& moves,int drop_a=-1,int drop_b=-1,
             const std::vector<unsigned char>* alive=nullptr){
  auto out=input;
  for(int i=0;i<int(moves.size());++i) if(i!=drop_a&&i!=drop_b&&(!alive||(*alive)[i]))apply(out,moves[i]);
  return out;
}
template<class Board>
bool valid2(const Order& o,const Board& b,Swap a){
  return o.valid_at(b,a.first)&&o.valid_at(b,a.second);
}

struct PairFound {int i=-1,j=-1;Swap a{},b{};};
template<class Board>
PairFound find_pair(const Order& o,Board& final,std::vector<Swap> const& ps,
                    Deadline end,Stats& sts,bool overlap_only=false){
  ++sts.scans;
  int m=ps.size();
  std::vector<std::vector<int>> hits(final.size());
  for(int i=0;i<m;++i){
    hits[ps[i].first].push_back(i);hits[ps[i].second].push_back(i);
  }
  std::vector<int> bad;
  bad.reserve(12);
  for(int i=0;i<m;++i){
    if((i&15)==0&&Clock::now()>=end){++sts.capped;return {};}
    ++sts.swept;
    const auto a=ps[i];bad.clear();
    apply(final,a);
    for(int w:{a.first,a.second})
      for(int e:o.incident[w])if(!o.good(final,e))bad.push_back(e);
    int seed=-1;std::size_t best=0;
    for(int e:bad){
      const auto [x,y]=o.arcs[e];
      const auto size=hits[x].size()+hits[y].size();
      if(seed<0||size<best){seed=e;best=size;}
    }
    // final currently represents deletion of i only. Only a later displaced
    // transposition touching every newly invalid edge can repair it.
    auto try_j=[&](int j) {
      const auto b=ps[j];
      ++sts.candidates;
      if(overlap_only&&!overlap(a,b))return false;
      for(int edge:bad){
        const auto [x,y]=o.arcs[edge];
        if(!touches(b,x)&&!touches(b,y)){++sts.blocked;return false;}
      }
      ++sts.local_tests;
      apply(final,b);
      const bool ok=valid2(o,final,a)&&valid2(o,final,b);
      apply(final,b);
      return ok;
    };
    if(seed<0){
      // Exhaustive fallback for a snapshot that is not one-swap-minimal.
      for(int j=i+1;j<m;++j){
        if((j&63)==0&&Clock::now()>=end){apply(final,a);++sts.capped;return {};}
        if(try_j(j)){apply(final,a);return {i,j,a,ps[j]};}
      }
    }else{
      const auto [x,y]=o.arcs[seed];
      auto left=std::upper_bound(hits[x].begin(),hits[x].end(),i);
      auto right=std::upper_bound(hits[y].begin(),hits[y].end(),i);
      const auto le=hits[x].end(),re=hits[y].end();
      while(left!=le||right!=re){
        int j=std::min(left==le?m:*left,right==re?m:*right);
        if(left!=le&&*left==j)++left;
        if(right!=re&&*right==j)++right;
        if((sts.candidates&63)==0&&Clock::now()>=end){apply(final,a);++sts.capped;return {};}
        if(try_j(j)){apply(final,a);return {i,j,a,ps[j]};}
      }
    }
    apply(final,a);
  }
  return {};
}

template<class Board>
int singles(const Order& o,const Board& input,Board& final,std::vector<Swap>& sequence,
            Deadline end,Stats& stats){
  int reduced=0;
  for(int pass=0;pass<32&&Clock::now()<end;++pass){
    const auto before=sequence;
    const auto prev=final;
    std::vector<unsigned char> alive(before.size(),1);
    std::size_t cursor=before.size();
    bool inconsistent=false;
    const auto k=prune_swaps_by_suffix(int(input.size()),sequence,[&](int a,int b){
      const auto i=--cursor;
      if(inconsistent)return false;
      const Swap s{a,b};apply(final,s);
      if(!valid2(o,final,s)){apply(final,s);return false;}
      alive[i]=0;
      const auto check=replay(input,before,-1,-1,&alive);
      ++stats.audits;
      if(check!=final||!o.valid(check)){
        inconsistent=true;apply(final,s);return false;
      }
      return true;
    });
    if(inconsistent){sequence=before;final=prev;break;}
    reduced+=int(k);
    if(!k)break;
  }
  return reduced;
}

template<class Board>
void polish(const Order& o,const Board& input,Board& final,std::vector<Swap>& sequence,
            Deadline deadline,Stats& stats){
  while(Clock::now()<deadline){
    auto tr=final_swaps(int(input.size()),sequence);
    const auto move=find_pair(o,final,tr,deadline,stats);
    if(move.i<0)break;
    auto predicted=final;
    apply(predicted,move.a);apply(predicted,move.b);
    auto check=replay(input,sequence,move.i,move.j);
    ++stats.audits;
    if(predicted!=check||!o.valid(check))break;
    if(!overlap(move.a,move.b))++stats.disjoint;
    if(move.a==move.b)++stats.equal_final;
    ++stats.pairs;
    sequence.erase(sequence.begin()+move.j);
    sequence.erase(sequence.begin()+move.i);
    final=std::move(check);
    stats.late_singles+=singles(o,input,final,sequence,deadline,stats);
  }
}
} // namespace pair_pruning

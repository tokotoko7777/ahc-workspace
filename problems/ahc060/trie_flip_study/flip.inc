  // Alternative selection only on irreversible-flip dispatches.
  // Preserve old preference as a control; alternatives share actual complete
  // word, arrival directed edge and changed tree only if those all match.
  array<Rated,6> pool{};
  int flip_arms=0, lookups=0, vetoes=0, additional=0, delayed=0, used_look=0;
  void keep_option(const Path& p,int quality){
    const int n=arm==4?int(pool.size()):2;
    if(arm<2||dispatch%12||p.cost()>DEPTH)return;
    int worst=-1;
    for(int i=0;i<n;++i){
      auto& q=pool[i];
      if(q.quality!=INT_MIN&&q.path.prev==p.prev&&q.path.at==p.at&&q.path.word==p.word&&q.path.flip==p.flip){
        if(quality>q.quality)q={p,quality};
        return;
      }
      if(worst<0||q.quality<pool[worst].quality)worst=i;
    }
    // The best unflipped candidate has a protected slot.
    if(p.flip<0)worst=0;
    else{
      worst=1;
      for(int i=2;i<n;++i)if(pool[i].quality<pool[worst].quality)worst=i;
    }
    if(quality>pool[worst].quality)pool[worst]={p,quality};
  }
  void patch(Path& p,int steps,Clock::time_point cutoff){
    if(arm<2||dispatch%12||!novelty(p)||!steps||Clock::now()>=cutoff)return;
    if(pool[1].quality==INT_MIN||pool[0].quality==INT_MIN)return;
    ++flip_arms;
    auto refine=[&](const Path& a)->int{
      const int budget=min(DEPTH,t-int(answer.size())-a.cost());
      if(budget<=0||Clock::now()>=cutoff)return FixedOracle::BIG;
      ++lookups;
      auto undo=trie.temporary(unpack(a.word),a.at);
      if(a.flip>=0)red[a.flip]=true;
      auto q=oracle.solve(a.prev,a.at,red,trie,budget,3200);
      if(a.flip>=0)red[a.flip]=false;
      trie.undo(undo);
      used_look+=q.checks;
      if(!q.exact)return FixedOracle::BIG;
      return min(FixedOracle::BIG,a.cost()+q.len);
    };
    int value=refine(p);
    if(value>=FixedOracle::BIG)return;
    Path chosen=p;
    int best=value;
    for(const auto& q:pool){
      if(q.quality==INT_MIN||same_start(q.path,p))continue;
      if(arm==2&&q.path.flip>=0)continue;
      int k=refine(q.path);
      // Preserve whiteness unless buying near-term savings. In ordinary
      // two-way mode demand 2 actions to spend; allow saving a flip on a tie
      // only in the explicit conservative arm.
      if(k>=FixedOracle::BIG)continue;
      int margin=q.path.flip>=0&&chosen.flip<0?2:1;
      if(arm==3&&q.path.flip<0&&chosen.flip>=0)margin=0;
      if(k+margin<=best){best=k;chosen=q.path;}
    }
    if(!same_start(chosen,p)){
      ++applied;
      if(chosen.flip<0&&p.flip>=0)++vetoes;
      if(chosen.flip>=0&&p.flip<0)++additional;
      if(chosen.cost()>p.cost())++delayed;
      alt_steps+=value-best;
      p=chosen;
    }
  }

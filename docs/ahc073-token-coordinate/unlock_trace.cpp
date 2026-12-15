#define main solver_main
#include "candidate.cpp"
#undef main
int main(){
  const auto start=Clock::now(),end=start+chrono::milliseconds(BUDGET_MS);
  ios::sync_with_stdio(false);cin.tie(nullptr);
  auto p=make_unique<Problem>();p->read();
  auto best=p->solve(start+chrono::milliseconds(BUDGET_MS*(100-TUNE_SHARE)/100));
  best=p->strategy(move(best),end-chrono::milliseconds(BUDGET_MS/12),TUNE_MODE);
  const int before=best.cost;
  p->unlock(best,end);
  assert(before>=best.cost);
  p->write(best);
  cerr<<"moves="<<best.cost<<" before_unlock="<<before<<" after_unlock="<<best.cost
      <<" unlock_sweeps="<<p->st.unlock_sweeps<<" coordinate_gain="<<p->st.unlock_gain
      <<" pin_gain="<<p->st.repair_gain<<" pin_kept="<<p->st.repair_kept
      <<" usec="<<chrono::duration_cast<chrono::microseconds>(Clock::now()-start).count()<<'\n';
  return 0;
}


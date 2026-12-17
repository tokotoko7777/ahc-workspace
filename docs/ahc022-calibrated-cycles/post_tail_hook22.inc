
#if AHC022_POST_TAIL && AHC022_DIP_MODE==1
#ifdef AHC022_POST_TAIL_FIXED
    const auto postStop=Steady::time_point::max();
#else
    const auto postStop=std::min(stop,Steady::now()+std::chrono::milliseconds(AHC022_POST_MS));
#endif
    if(s>220){
    const auto post=addPostTail(h,loc,P,offs,U.field,U.scaled,a,b,s,amp,postStop);
    U.minratio=post.weak/std::max(1e-12,b.weakest);
    U.debt_ratio=post.row_debt/b.debt;
    }
#endif

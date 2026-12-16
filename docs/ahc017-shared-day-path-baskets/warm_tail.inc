#ifndef AHC017_WARM_TAIL
#define AHC017_WARM_TAIL 0
#endif
#ifndef AHC017_WARM_TAIL_PERCENT
#define AHC017_WARM_TAIL_PERCENT 78
#endif
#ifndef AHC017_WARM_TAIL_BUDGET
#define AHC017_WARM_TAIL_BUDGET 32
#endif
namespace warmtail17 {
struct Stats {
    int trials=0,placed=0,fail=0,collocated=0,nonadj=0,estimated=0,expired=0,exact_day=0;
    I64 cost=0;
} prof;
}

#ifndef AHC017_OPEN_STAGE_PROBE
#define AHC017_OPEN_STAGE_PROBE 0
#endif
namespace staged17 {
struct Counters {int swaps=0,repeated=0,repeated_B=0,checks=0,absent=0,new_absent=0,unaffected=0;I64 ns=0;} stat;
struct Seen{
    unsigned epoch=0;
    int day=-1,last=-1;
    unsigned partners=0;
};
}

#ifndef AHC017_DEST_PREFIX
#define AHC017_DEST_PREFIX 0
#endif
namespace dstprefix17 {
struct Value {
    uint32_t epoch=0;
    uint8_t done=0,disconnected=0;
    I64 sum=0;
};
struct Stats {int hit=0,shortcuts=0,exact_return=0,rebuild=0,steps=0;} stat;
}

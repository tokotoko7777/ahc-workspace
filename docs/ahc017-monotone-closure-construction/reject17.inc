#ifndef AHC017_REJECT_CACHE
#define AHC017_REJECT_CACHE 0
#endif
namespace reject17 {
struct Entry {uint64_t key=0;uint32_t a=0,b=0;};
struct Stats{int tested=0,reused=0,written=0,different_root=0;I64 skipped_estimate=0;} stats;
struct Cache{
    static constexpr std::size_t count=1u<<17;
    std::unique_ptr<Entry[]> cells;
    explicit Cache(bool active):cells(active?std::make_unique<Entry[]>(count):nullptr) {}
    static uint64_t get_key(const Proposal& p) {
        const int da=p.da,db=p.db;
        assert(p.a>=0&&p.a<8192&&p.b>=0&&p.b<8192&&da>=0&&da<32&&db>=0&&db<32);
        if(p.swap&&p.b<p.a)return 1ull+(uint64_t(p.b)<<24)+(uint64_t(p.a)<<11)+(uint64_t(db)<<6)+(uint64_t(da)<<1)+uint64_t(1);
        return 1ull+(uint64_t(p.a)<<24)+(uint64_t(p.b)<<11)+(uint64_t(da)<<6)+(uint64_t(db)<<1)+uint64_t(p.swap);
    }
    static std::pair<int,int> days(const Proposal& p) {
        return p.swap&&p.b<p.a?std::pair(p.db,p.da):std::pair(p.da,p.db);
    }
    Entry& slot(uint64_t key) {
        key^=key>>23;key*=0x9e3779b97f4a7c15ull;key^=key>>37;
        return cells[key&(count-1)];
    }
};
}

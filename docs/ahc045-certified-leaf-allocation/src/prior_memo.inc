    // Valid exactly while the public prior coordinates and original grouping are immutable.
    // An original city determines its source group, so (departing,arriving) identifies its entire side.
    struct PriorMemo {
        static constexpr unsigned shift=17,nslots=1U<<(32-shift);
        std::vector<uint32_t> tag;
        std::unique_ptr<std::array<int,8>[]> val;
        int hit=0,miss=0;
        std::array<int,8> get(uint32_t key,Batch& bank,const std::vector<int>& ids) {
            if(ids.size()==1)return {};
            if(tag.empty()){
                tag.resize(nslots);val.reset(new std::array<int,8>[nslots]);
            }
            ++key;
            auto z=(key*0x9e3779b1U)>>shift;
            // Nominal fixed catalog < 2*3400 distinct keys. Bound overflow if changed later.
            for(int retry=0;retry<80;++retry,z=(z+1)&(nslots-1)){
                if(tag[z]==key){++hit;return val[z];}
                if(!tag[z]){++miss;tag[z]=key;return val[z]=bank.mst(ids);}
            }
            ++miss;return bank.mst(ids);
        }
    } prior_memo;
    const Batch* cached_bank=nullptr;
    template<bool fast>
    std::pair<std::array<int,8>,std::array<int,8>> priorSide(
            Batch& s,const std::vector<int>& a,const std::vector<int>& b,const Move& x) {
        if constexpr(fast){
            if(x.a2<0&&cached_bank==&s)return {
                prior_memo.get(x.a*m.n+x.b,s,a),prior_memo.get(x.b*m.n+x.a,s,b)};
        }
        return {s.mst(a),s.mst(b)};
    }

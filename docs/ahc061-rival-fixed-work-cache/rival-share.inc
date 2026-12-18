    struct RivalGeometry {
        Mask valid=0,our=0,empty=0,one=0,full=0;
        bool operator==(const RivalGeometry&) const = default;
        std::array<Mask,5> categories()const{
            const Mask enemy=valid&~(our|empty);
            return {empty,our&~full,one,enemy&~one,full};
        }
    };
    RivalGeometry see_rival(const Compact& b,int p,Mask valid)const{
        const Mask our=valid&b.mine[p],empty=valid&b.unclaimed;
        return {valid,our,empty,valid&~(our|empty)&b.one,our&b.full};
    }
    struct RivalFrame {
        Mask conn=0;
        RivalGeometry key{};
        Greedy response{};
        int epoch=0;
    };
    long long rival_asks=0,rival_avoided_trace=0,rival_avoided_bfs=0,rival_populated=0;
    bool conn_saved(const Compact& b,int p,Mask c) const {
        return (c&bit(b.piece[p])) && !(c&~b.mine[p]) && !(grow(c)&b.mine[p]&~c);
    }
    Greedy share_rival(const Compact& b,int p,int model,double r1,double r2,double noise,RivalFrame& saved,int epoch) {
        ++rival_asks;
        const bool match=saved.epoch==epoch;
        Mask cc;
        if(match&&conn_saved(b,p,saved.conn)){cc=saved.conn;++rival_avoided_bfs;}
        else cc=connected(b,p);
        Mask valid=(cc|grow(cc))&all&(~b.occupied|bit(b.piece[p]));
        const auto key=see_rival(b,p,valid);
        if(match&&saved.key==key){++rival_avoided_trace;return saved.response;}
        Greedy fresh=opponent_for(p,model,r1,r2,noise,valid,key.categories());
        if(!match){
            saved={cc,key,fresh,epoch};
            ++rival_populated;
        }
        return fresh;
    }

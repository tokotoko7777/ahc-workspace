    using U=__uint128_t;
    static constexpr U lane=~U(0)/255;
    static constexpr U pivot=64*lane;
    static constexpr U top=128*lane;
    static bool ge(U a,U b){return (((a|top)-b)&top)==top;}
    static bool contains(Set v,Set q){return !q.cut(v);}
    struct Fact {U s;bool strict;};
    struct Request {unsigned mask;bool one;double weight;int refs;};
    // Every node carries a signed residue x_i >= 0.  In this routine only, roots
    // are sorted in non-decreasing ORDER; mass(mask) = C + sum_i mask[i]*x_i.
    // Pack suffix counts into bytes. Suffix dominance in every byte is enough
    // for a non-negative linear form. A strict observed sign stays strict after
    // adding any such form, even for ties/zero items.
    bool tail(const V& roots,P& best,int mode){
        int n=roots.size(),lim=1<<n;assert(2<=n&&n<=14);
        unsigned all=lim-1;
        ++st.tails;
        std::vector<U> cnt(lim);
        unsigned K=0;
        for(int i=0;i<n;++i){
            auto x=roots[i];
            if(contains(best.pos,x.pos)&&contains(best.neg,x.neg))K|=1u<<i;
            else assert(contains(best.neg,x.pos)&&contains(best.pos,x.neg));
            for(int j=0;j<(1<<i);++j)
                cnt[j+(1<<i)]=cnt[j]+(lane & ((U(1)<<(8*(i+1)))-1));
        }
        std::vector<P> cuts(lim);
        for(int i=0;i<n;++i)cuts[0].pos=cuts[0].pos|roots[i].neg,cuts[0].neg=cuts[0].neg|roots[i].pos;
        for(unsigned a=1;a<=all;++a){
            const auto& r=roots[std::countr_zero(a)];
            auto prev=cuts[a&(a-1)];
            cuts[a]={prev.pos.cut(r.neg)|r.pos,prev.neg.cut(r.pos)|r.neg};
        }
        assert(cuts[K].pos==best.pos && cuts[K].neg==best.neg);
        auto pack=[&](unsigned x,unsigned y){return pivot+cnt[x]-cnt[y];};
        std::vector<Fact> known;
        auto remember=[&](unsigned x,unsigned y,int sign){
            if(sign>=0)known.push_back({pack(x,y),sign>0});
            if(sign<=0)known.push_back({pack(y,x),sign<0});
        };
        if(mode>=4){
            // Lift any answered sign expressible in this exact set of oriented
            // roots. Partial overlaps and fractional coefficients are ignored.
            for(auto [a,b,sign]:pool){
                unsigned plus=0,minus=0;
                for(int i=0;i<n&&(a||b);++i){
                    auto r=roots[i];
                    if(contains(a,r.pos)&&contains(b,r.neg)){
                        a=a.cut(r.pos);b=b.cut(r.neg);plus|=1u<<i;
                    }else if(contains(b,r.pos)&&contains(a,r.neg)){
                        b=b.cut(r.pos);a=a.cut(r.neg);minus|=1u<<i;
                    }
                }
                if(!a&&!b)remember(plus,minus,sign),++st.oldSigns;
            }
        }
        // Return 1 strict greater, 0 weak greater, -1 unknown. This is never
        // used to infer a strict relation merely from a sorted tie.
        auto proof=[&](unsigned x,unsigned y){
            U t=pack(x,y);int z=ge(t,pivot)?0:-1;
            for(auto j=known.rbegin();j!=known.rend();++j)
                if(ge(t,j->s)){if(j->strict)return 1;z=0;}
            return z;
        };
        auto askCut=[&](unsigned a,unsigned b){
            auto [u,v]=cuts[a].compare_complete(cuts[b]);
            ++st.signs;
            int sign=cmp(u,v);remember(a,b,sign);return sign;
        };
        std::vector<unsigned> left;
        // Drop all-empty/all-full: weights are nonnegative and residues alone
        // cannot benefit from putting every one on the same side.
        for(unsigned a=lim/2;a<all;++a)left.push_back(a);
        std::vector<double> proxy(lim,0.);
        for(int i=0;i<n;++i){
            double step=1./(n-i);
            for(int j=0;j<(1<<i);++j)
                proxy[j+(1<<i)]=proxy[j]+step+(i?proxy[1<<(i-1)]:0.);
        }
        for(int stage=0;stage<2*lim&&budget>0;++stage){
            ++st.steps;
            std::vector<unsigned> survive;
            std::vector<Request> need;
            unsigned next=0;double near=1e300;
            auto closeness=[&](unsigned a){return std::abs(2*proxy[a]-proxy[all]);};
            for(unsigned a:left){
                ++st.scanned;
                unsigned b=all^a;
                if(proof(a,K)>=0||proof(b,K)>=0){++st.deduced;continue;}
                survive.push_back(a);
                const bool x=proof(K,a)>0,y=proof(K,b)>0;
                if(x&&y){
                    if(closeness(a)<near)next=a,near=closeness(a);
                }else {
                    if(!x)need.push_back({a,y,closeness(a),0});
                    if(!y)need.push_back({b,x,closeness(a),0});
                }
            }
            left.swap(survive);
            if(next){
                // We have strictly improved even if no query remains for more
                // work. Enforce a known orientation before writing the result.
                unsigned alt=all^next;int sign;
                if(proof(next,alt)>=0)sign=1;
                else if(proof(alt,next)>=0)sign=-1;
                else ++st.orient,sign=askCut(next,alt);
                K=sign<0?alt:next;
                best=cuts[K];++st.strict;++st.updates;
                if(!sign){++st.perfect;return true;}
                continue;
            }
            if(need.empty())break;
            unsigned probe=need[0].mask;
            double score=-1e99;
            const int stride=std::max(1,int(need.size())/64);
            for(auto &r:need){
                int pos=0,neg=0;
                if(mode>=5){
                    for(int j=0;j<int(need.size());j+=stride){
                        auto t=need[j];
                        pos+=ge(cnt[r.mask],cnt[t.mask])*(t.one?3:1);
                        neg+=ge(cnt[t.mask],cnt[r.mask]);
                    }
                }
                double strength=mode>=5?std::min(pos,neg)+.05*(pos+neg):0.;
                const double val=strength+1.2*r.one-r.weight/(1.+proxy[all])+.001*proxy[r.mask];
                if(val>score)score=val,probe=r.mask;
            }
            askCut(K,probe);++st.leafs;
        }
        return false;
    }

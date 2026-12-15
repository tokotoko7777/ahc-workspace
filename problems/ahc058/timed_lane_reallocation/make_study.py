#!/usr/bin/env python3
"""Deterministically apply the reviewed AHC058 optimizations to the frozen prior."""
from pathlib import Path
import sys
here=Path(__file__).resolve().parent
s=(here/'prior.cpp').read_text()
def cut(a,b,value):
    global s
    i=s.index(a)
    j=s.index(b,i)
    s=s[:i]+value+s[j:]
cut('    static long long combination(int n, int k) {','    // TODO: 以後強化しない',r'''    static long long combination(int n,int k) {
        static const auto bin=[]{
            array<array<long long,5>,501> c{};
            for(int i=0;i<=500;++i){
                c[i][0]=1;
                if(i)for(int j=1;j<=4;++j)c[i][j]=c[i-1][j-1]+c[i-1][j];
            }
            return c;
        }();
        return cwise(bin,n,k);
    }
    static long long cwise(const array<array<long long,5>,501>& bin,int n,int k) {
        assert(0<=n&&n<=500&&0<=k&&k<=4);
        return bin[n][k];
    }
    struct Price {
        i128 value{};
        array<array<i128,IDS>,LEVELS> derivative{};
    };
    Price frozen_prices(const State& s) const {
        array<long long,4> bin{};
        for(int l=0;l<4;++l)bin[l]=combination(s.turns,l+1);
        Price price{};
        price.value=s.apples;
        for(int j=0;j<IDS;++j){
            array<i128,4> tail{};
            tail[3]=s.count[3][j]*bin[3]*production[j];
            for(int l=2;l>=0;--l)
                tail[l]=s.count[l][j]*bin[l]*production[j]+s.power[l+1][j]*tail[l+1];
            i128 prefix=1;
            for(int l=0;l<4;++l) {
                price.derivative[l][j]=prefix*tail[l];
                prefix*=s.power[l][j];
            }
            price.value+=s.power[0][j]*tail[0];
        }
        return price;
    }

''')
cut('        i128 value = state.apples;\n        for (int id = 0; id < IDS; ++id) value = add',
    '    // TODO: 2手目だけ絞り込む',r'''        const auto price=frozen_prices(state);
        if (state.turns == 0) return price.value;
        i128 gain=0;
        for(int code=0;code<IDS*LEVELS;++code){
            const long long payment=upgrade_cost(state,code);
            if(state.apples>=payment)
                gain=max(gain,price.derivative[code/IDS][code%IDS]-payment);
        }
        return price.value+gain;
    }

''')
old='''            const i128 before = future_production(id, state);
            ++state.power[level][id];
            const i128 after = future_production(id, state);
            --state.power[level][id];
            const i128 gain = after - before - payment;'''
assert s.count(old)==1
s=s.replace(old,'            const i128 gain = prices.derivative[level][id] - payment;')
s=s.replace('        best_gain.fill(-VALUE_LIMIT);','        best_gain.fill(-VALUE_LIMIT);\n        const auto prices=frozen_prices(state);')
s=s[:s.rindex('int main() {')]
s=s.replace('#define AHC058_BLOCK_TRIALS 340','#define AHC058_BLOCK_TRIALS 10000000')
s+=(here/'extension.inc').read_text()
if len(sys.argv)>2:
    mode=int(sys.argv[2])
    assert mode in (0,1,2,3,4,5,6,7)
    before='#define AHC058_STUDY_MODE 0'
    assert s.count(before)==1
    s=s.replace(before,f'#define AHC058_STUDY_MODE {mode}')
Path(sys.argv[1]).write_text(s)

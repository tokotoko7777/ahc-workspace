#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace batch_mask {
using Bits=__uint128_t; // two 64-bit words in GNU C++; q up to 128
inline constexpr Bits low(int n) {
    assert(0<=n&&n<=128);
    if(n==128)return ~Bits(0);
    return (Bits(1)<<n)-1;
}
struct Summary {
    Bits starts=0;
    std::uint64_t units=0,positive=0;
    int phase=0;
    friend bool operator==(const Summary&,const Summary&)=default;
};
class Algebra {
    int q_;
    Bits all_;
public:
    constexpr explicit Algebra(int q):q_(q),all_(low(q)){assert(q>0);}
    constexpr int capacity() const{return q_;}
    constexpr Summary identity() const{return {all_,0,0,0};}
    constexpr bool contains(Bits mask,int r)const{
        assert(0<=r&&r<q_);return bool((mask>>r)&1);
    }
    constexpr Bits unadvance(Bits mask,int phase)const{
        assert(0<=phase&&phase<q_);
        if(!phase)return mask&all_;
        return ((mask>>phase)|(mask<<(q_-phase)))&all_;
    }
    constexpr Summary leaf(int use)const{
        assert(use>=0);
        const int lo=use>q_?0:(use==0?q_:q_-use+1);
        return {low(lo),std::uint64_t(use),std::uint64_t(use>0),use%q_};
    }
    constexpr Summary concat(const Summary& a,const Summary& b)const{
        int z=a.phase+b.phase;if(z>=q_)z-=q_;
        return {a.starts&unadvance(b.starts,a.phase),a.units+b.units,a.positive+b.positive,z};
    }
    constexpr bool take(int& r,int k)const{
        assert(0<=r&&r<q_&&k>=0);
        if(k>q_-r)return false;
        r+=k;if(r==q_)r=0;
        return true;
    }
    constexpr bool advance(int& r,const Summary& s)const{
        if(!contains(s.starts,r))return false;
        r+=s.phase;if(r>=q_)r-=q_;
        return true;
    }
};
class Tree{
    Algebra f_;
    std::size_t n_,pow2_=1;
    std::vector<Summary> tree_;
public:
    Tree(int q,const std::vector<int>& xs):f_(q),n_(xs.size()){
        while(pow2_<n_)pow2_*=2;
        tree_.assign(2*pow2_,f_.identity());
        for(std::size_t i=0;i<n_;++i)tree_[pow2_+i]=f_.leaf(xs[i]);
        for(std::size_t i=pow2_-1;i;i--)tree_[i]=f_.concat(tree_[2*i],tree_[2*i+1]);
    }
    const Algebra& algebra()const{return f_;}
    Summary all()const{return tree_[1];}
    Summary range(std::size_t l,std::size_t r)const{
        assert(l<=r&&r<=n_);
        Summary A=f_.identity(),B=A;
        for(l+=pow2_,r+=pow2_;l<r;l/=2,r/=2){
            if(l&1)A=f_.concat(A,tree_[l++]);
            if(r&1)B=f_.concat(tree_[--r],B);
        }
        return f_.concat(A,B);
    }
    void set(std::size_t i,int value){
        assert(i<n_);
        i+=pow2_;tree_[i]=f_.leaf(value);
        while(i>>=1)tree_[i]=f_.concat(tree_[2*i],tree_[2*i+1]);
    }
};
}  // namespace batch_mask

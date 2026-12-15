#pragma once
// Source technique based on own library:
// https://github.com/tokotoko7777/ahc-workspace/blob/369761882afe4a63f254cb9752a8563ce55f1697/library/orthogonal-slide-grid.hpp
// The plain GNU C++23 command leaves std::vector::operator[] calls out of line
// in this program. Use raw views in hot loops, without changing addition order.
class OrthogonalSlideGrid {
    int h_,w_;
    std::vector<unsigned char> wall_;
public:
    struct Stop {int p[4];};
private:
    std::vector<Stop> stop_;
    void row(int r) {
        const auto* w=wall_.data();auto* s=stop_.data();
        const int base=r*w_,end=base+w_;
        int left=base,right=end-1;
        for(int v=base;v<end;++v) {
            if(w[v])left=v+1,s[v].p[0]=v;else s[v].p[0]=left;
        }
        for(int v=end-1;v>=base;--v) {
            if(w[v])right=v-1,s[v].p[1]=v;else s[v].p[1]=right;
        }
    }
    void col(int c) {
        const auto* w=wall_.data();auto* s=stop_.data();
        const int end=c+h_*w_;
        int up=c,down=end-w_;
        for(int v=c;v<end;v+=w_) {
            if(w[v])up=v+w_,s[v].p[2]=v;else s[v].p[2]=up;
        }
        for(int v=end-w_;v>=c;v-=w_) {
            if(w[v])down=v-w_,s[v].p[3]=v;else s[v].p[3]=down;
        }
    }
public:
    OrthogonalSlideGrid(int h,int w,const std::vector<unsigned char>& wall)
        :h_(h),w_(w),wall_(wall),stop_(h*w) {
        assert(h>0 && w>0 && int(wall.size())==h*w);
        for(int r=0;r<h_;++r)row(r);
        for(int c=0;c<w_;++c)col(c);
    }
    const unsigned char* wall_data() const {return wall_.data();}
    const Stop* stop_data() const {return stop_.data();}
    bool blocked(int v) const {return wall_data()[v];}
    const int (&destinations(int v) const)[4] {return stop_data()[v].p;}
    void set_blocked(int v,bool blocked) {
        assert(0<=v&&v<h_*w_);
        auto* w=wall_.data();
        if(bool(w[v])==blocked)return;
        w[v]=blocked;row(v/w_);col(v%w_);
    }
    template<class Real>
    void redistribute(const std::vector<Real>& p,std::vector<Real>& next) const {
        assert(&p!=&next && p.size()==stop_.size() && next.size()==p.size());
        const auto* w=wall_data();const auto* s=stop_data();const auto* src=p.data();
        auto* dst=next.data();const int n=h_*w_;
        // fill is expressed as a plain pointer loop so libc/GCC can lower it.
        for(int v=0;v<n;++v)dst[v]=Real(0);
        for(int v=0;v<n;++v)if(!w[v]&&src[v]!=Real(0)) {
            const Real q=Real(.25)*src[v];
            const auto& a=s[v].p;
            dst[a[0]]+=q;dst[a[1]]+=q;dst[a[2]]+=q;dst[a[3]]+=q;
        }
    }
};

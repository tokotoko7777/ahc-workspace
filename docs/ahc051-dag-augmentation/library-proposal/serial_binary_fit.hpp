#pragma once
#include <array>
#include <cassert>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

// Candidate generic component. Max/min weighted output probability when
// passage requires passing two tests in succession. Each test can transpose
// its output, making its probability p or (1-p). The two rows may coincide.
// The tests are conditionally independent given the input class.
template<std::size_t Classes>
class SerialBinaryFit {
public:
    struct Choice {
        int a=0,b=0;     // indexes of the probability rows
        bool invert_a=false,invert_b=false;
        double value=0;  // sum_c gradient[c] * q_a[c] * q_b[c]
    };
    explicit SerialBinaryFit(const std::vector<std::array<double,Classes>>& rows)
        : center_(rows.size()){
        assert(!rows.empty());
        const int k=rows.size();
        products_.reserve(std::size_t(k)*(k+1)/2);
        for(int i=0;i<k;++i)for(std::size_t c=0;c<Classes;++c)
            center_[i][c]=rows[i][c]-.5;
        for(int i=0;i<k;++i)for(int j=i;j<k;++j){
            std::array<double,Classes> z{};
            for(std::size_t c=0;c<Classes;++c)z[c]=center_[i][c]*center_[j][c];
            products_.push_back(z);
        }
    }
    std::pair<Choice,Choice> extrema(const std::array<double,Classes>& gradient)const {
        const int k=center_.size();
        double midpoint=0.;for(double g:gradient)midpoint+=g;
        midpoint*=.25;
        std::vector<double> v(k);
        for(int i=0;i<k;++i)v[i]=.5*dot(center_[i],gradient);
        Choice lo{0,0,false,false,std::numeric_limits<double>::infinity()};
        Choice hi{0,0,false,false,-std::numeric_limits<double>::infinity()};
        const auto eval=[&](int i,int j,bool a,bool b,double z){
            if(z<lo.value)lo={i,j,a,b,z};
            if(z>hi.value)hi={i,j,a,b,z};
        };
        auto row=products_.begin();
        for(int i=0;i<k;++i)for(int j=i;j<k;++j,++row){
            const double z=dot(*row,gradient),a=v[i],b=v[j];
            eval(i,j,false,false,midpoint+a+b+z);
            eval(i,j,false,true, midpoint+a-b-z);
            eval(i,j,true, false,midpoint-a+b-z);
            eval(i,j,true, true, midpoint-a-b+z);
        }
        return {lo,hi};
    }
private:
    std::vector<std::array<double,Classes>> center_,products_;
    static double dot(const std::array<double,Classes>& a,const std::array<double,Classes>& b){
        double z=0.;for(std::size_t i=0;i<Classes;++i)z+=a[i]*b[i];return z;
    }
};

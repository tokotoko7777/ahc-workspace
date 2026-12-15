#pragma GCC optimize("O3")
#define AHC047_TEST
#include "incumbent.cpp"
#include "all_start_affine.hpp"

using namespace std;

vector<double> small_dp(const string& labels,const vector<double>& prob,int span,const string& pattern) {
    const int n=labels.size(),k=pattern.size();
    vector<double> out(n);
    if(!k)return vector<double>(n,1.);
    if(span<k)return out;
    vector<string> prefix;
    for(int i=0;i<k;++i)prefix.push_back(pattern.substr(0,i));
    auto advance=[&](int p,char c) {
        string next=prefix[p]+c;
        if(next.ends_with(pattern))return k;
        int i=k-1;
        while(!next.ends_with(prefix[i]))--i;
        return i;
    };
    for(int start=0;start<n;++start) {
        const int a=advance(0,labels[start]);
        if(a==k) {out[start]=1.;continue;}
        vector<double> mass(n*k),next(n*k);
        mass[start*k+a]=1.;
        for(int t=1;t<span;++t) {
            fill(next.begin(),next.end(),0.);
            for(int i=0;i<n;++i)for(int z=0;z<k;++z)if(mass[i*k+z]!=0)
                for(int j=0;j<n;++j)if(prob[i*n+j]>0) {
                    const double q=mass[i*k+z]*prob[i*n+j];
                    const int b=advance(z,labels[j]);
                    if(b==k)out[start]+=q;
                    else next[j*k+b]+=q;
                }
            mass.swap(next);
        }
    }
    return out;
}

int main() {
    {
        vector<double> p(144);
        for(int u=0;u<4;++u) {p[u*12]=.99;p[u*12+u+1]=.01;}
        for(int u=4;u<10;++u)p[u*12+4+(u-3)%6]=1.;
        p[10*12+10]=p[11*12+11]=1.;
        const string label="aaaaabcdefaa";
        const auto a=affine_hits::all_starts(label,p,1'000'000,"abcdef");
        assert(abs(a[0]-.00985106863)<5e-11&&abs(a[3]-.01975254824)<5e-11);
        for(int i=4;i<10;++i)assert(a[i]>1-1e-10);
        assert(a[10]==0.&&a[11]==0.);
        assert(affine_hits::all_starts(label,p,0,"")[10]==1.);
        assert(affine_hits::all_starts(label,p,0,"f")[9]==0.);
        assert(affine_hits::all_starts(label,p,1,"f")[9]==1.);
        cout<<setprecision(15)<<"fixture "<<a[0]<<' '<<a[3]<<' '<<a[4]<<' '<<a[11]<<'\n';
    }
    mt19937 rng(47'152'026);
    const int trials=2800;
    double err=0;
    uint64_t starts=0;
    for(int tr=0;tr<trials;++tr) {
        const int n=1+rng()%10,k=rng()%8,span=rng()%51;
        string label(n,'a'),pattern(k,'a');
        const int chars=1+rng()%6;
        for(auto& c:label)c=char('a'+rng()%chars);
        for(auto& c:pattern)c=char('a'+rng()%chars);
        vector<double> P(n*n);
        for(int i=0;i<n;++i) {
            int rest=100;
            const int z=1+rng()%n;
            for(int d=1;d<z;++d) {
                int a=rng()%(rest+1);rest-=a;
                P[i*n+rng()%n]+=a*.01;
            }
            P[i*n+rng()%n]+=rest*.01;
        }
        const auto actual=affine_hits::all_starts(label,P,span,pattern);
        const auto truth=small_dp(label,P,span,pattern);
        for(int i=0;i<n;++i) {
            err=max(err,abs(actual[i]-truth[i]));
            assert(abs(actual[i]-truth[i])<1e-12);
            ++starts;
        }
    }
    cout<<"small exact cases="<<trials<<" starts="<<starts<<" max_error="<<err<<'\n';
    vector<pair<string,vector<double>>> models;
    vector<string> words;
    constexpr int sets=100;
    for(int t=0;t<sets;++t) {
        string label="abcdefabcdef",word(6+rng()%7,'a');
        shuffle(label.begin(),label.end(),rng);
        for(char& c:word)c='a'+rng()%6;
        vector<double> P(144);
        for(int i=0;i<12;++i) {
            int rest=100, edges=3+rng()%7;
            for(int k=1;k<edges;++k) {
                int x=rng()%(rest+1);rest-=x;
                P[i*12+rng()%12]+=x*.01;
            }
            P[i*12+rng()%12]+=rest*.01;
        }
        models.emplace_back(label,std::move(P));words.push_back(word);
    }
    vector<vector<double>> legacy(sets,vector<double>(12)),all(sets);
    double dur_old=0,dur_new=0,max_diff=0;
    constexpr int rep=7;
    for(int j=0;j<rep;++j)for(int run=0;run<2;++run) {
        const auto before=Clock::now();
        if((run^j)&1) {
            for(int i=0;i<sets;++i) {
                auto& [l,p]=models[i];
                all[i]=affine_hits::all_starts(l,p,1000000,words[i]);
            }
            dur_new+=chrono::duration<double>(Clock::now()-before).count();
        } else {
            for(int i=0;i<sets;++i) {
                auto& [l,p]=models[i];
                for(int k=0;k<12;++k)legacy[i][k]=markov_pattern_probability(l,p,k,1000000,words[i]);
            }
            dur_old+=chrono::duration<double>(Clock::now()-before).count();
        }
    }
    for(int i=0;i<sets;++i)for(int k=0;k<12;++k) {
        auto d=abs(legacy[i][k]-all[i][k]);
        assert(d<3e-9);
        max_diff=max(max_diff,d);
    }
    cout<<"large fixed words="<<sets<<" starts="<<sets*12<<" repetitions="<<rep
        <<" old_s="<<dur_old<<" new_s="<<dur_new<<" max_diff="<<max_diff<<'\n';
}

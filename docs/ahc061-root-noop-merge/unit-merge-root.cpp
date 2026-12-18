#define AHC061_DIFFERENTIAL
#include "merge-root.cpp"
#include <random>
#include <tuple>
#include <bit>
State replay_root(const Problem& p,const State& old,const std::array<int,8>& moves,bool include0){
    std::array<unsigned,100> target{};
    for(int i=include0?0:1;i<p.M;++i)target[moves[i]]|=1u<<i;
    State out=old;
    for(int i=0;i<100;++i){
        if(!target[i])continue;
        const int o=old.owner[i],l=old.level[i];
        int a=-1;
        if(o>=0&&(target[i]&(1u<<o)))a=o;
        else if(std::has_single_bit(target[i]))a=std::countr_zero(target[i]);
        if(a<0)continue;
        if(a==o)out.level[i]=std::min(l+1,p.U),out.piece[a]=i;
        else if(l<=1)out.owner[i]=a,out.level[i]=1,out.piece[a]=i;
        else --out.level[i];
    }
    return out;
}
bool same(const State& a,const State& b){return a.owner==b.owner&&a.level==b.level&&a.piece==b.piece;}
int main(){
    std::mt19937 rng(4520781);long long asks=0,positive=0,one=0,plural=0,unchanged=0,rook=0,boards=0;
    for(int h=0;h<560;++h){
        Problem p;p.N=10;p.M=2+h%7;p.U=1+h%5;p.T=100;p.s.owner.fill(-1);
        for(int i=0;i<100;++i){
            p.V[i]=1+int(rng()%20000);
            const int row=i/10,col=i%10;
            if(row)p.adjacent[i].push_back(i-10);if(row<9)p.adjacent[i].push_back(i+10);
            if(col)p.adjacent[i].push_back(i-1);if(col<9)p.adjacent[i].push_back(i+1);
        }
        for(int j=0;j<p.M;++j){
            int a=41+j;
            p.s.piece[j]=a;p.s.owner[a]=j;p.s.level[a]=1;
        }
        for(int turn=0;turn<60;++turn){
            ++boards;const auto b=p.compact(p.s);
            for(int k=0;k<p.M;++k)p.choices[k]=p.allowed(p.s,k);
            for(int sample=0;sample<3;++sample){
                std::array<int,8> a;
                int focus=p.choices[0][rng()%p.choices[0].size()];
                for(int k=1;k<p.M;++k){const auto& l=p.choices[k];a[k]=l[rng()%l.size()];
                    if(sample!=0&&std::binary_search(l.begin(),l.end(),focus)&&rng()%4!=0)a[k]=focus;}
                const auto zero=p.root_zero(b,a);
                const auto common=replay_root(p,p.s,a,false);
                for(int c:p.choices[0]){
                    a[0]=c;
                    bool inert=zero.inert(b,c,p.U),matches=same(common,replay_root(p,p.s,a,true));
                    assert(inert==matches);++asks;positive+=inert;
                    if(b.owner[c]!=0){int hit=0,sole=-1;for(int k=1;k<p.M;++k)if(a[k]==c)++hit,sole=k;
                       if(hit==1&&sole!=b.owner[c]){++one;assert(!inert);}
                       if(hit>=2){++plural;assert(inert);}
                    }else if(c==b.piece[0]){
                        if(b.level[c]==p.U)++unchanged;else ++rook;
                    }
                }
            }
            std::array<int,8> a;
            for(int k=0;k<p.M;++k){const auto& l=p.choices[k];a[k]=l[rng()%l.size()];}
            p.s=replay_root(p,p.s,a,true);
        }
    }
    assert(positive>10000&&one>10000&&plural>100&&unchanged>1000&&rook>1000);
    std::cout<<"board "<<boards<<" candidates "<<asks<<" exact-no-effect "<<positive<<" one-nonowner "<<one
             <<" plural "<<plural<<" max-stay "<<unchanged<<" nonmax-stay "<<rook<<"\n";
}

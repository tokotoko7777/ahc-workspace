#pragma GCC optimize("O3")
#include "connectivity_certificate.hpp"
#include <array>
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <random>
#include <iostream>
using namespace std;
using Board=array<unsigned,49>;
constexpr bool adjacent(int x,int y){return abs(x/7-y/7)+abs(x%7-y%7)==1;}
bool full(const Board& board,unsigned p){
    int head=0,tail=0,q[49];bool seen[49]={};
    int n=0;
    for(int i=0;i<49;i++) if(board[i]==p){
        if(!n)q[tail++]=i,seen[i]=true;
        ++n;
    }
    while(head<tail){
        int v=q[head++];
        for(int z:{v-7,v+7,v-1,v+1})
            if(z>=0&&z<49&&adjacent(v,z)&&board[z]==p&&!seen[z])
                seen[z]=true,q[tail++]=z;
    }
    return n>0&&tail==n;
}
int main(){
    mt19937 rng(16319286);
    Board board{};
    ahc::connectivity_certificate cert;
    uint64_t calls=0,skips=0,rollback=0,both=0,detach=0;
    auto verify=[&](){
        for(unsigned p=0;p<5;p++){
            const bool actual=full(board,p);
            ++calls;
            if(cert.known(p)) {assert(actual);++skips;}
            cert.record(p,actual);
        }
    };
    for(int i=0;i<100000;i++){
        if(i%64==0){
            for(int a=0;a<49;a++)board[a]=(a/7)*5/7;
            cert={};
        }
        verify();
        Board changed=board;auto snapshot=cert;
        for(int j=1+rng()%6;j>0;j--){
            int k=rng()%49;
            if(rng()%4){
                int neighbor=k+array{-7,7,-1,1}[rng()%4];
                if(neighbor>=0&&neighbor<49&&adjacent(k,neighbor))
                    changed[k]=board[neighbor];
            }else changed[k]=rng()%5;
        }
        unsigned lost=0,isolated=0,gained=0;
        for(int k=0;k<49;k++)if(board[k]!=changed[k]){
            unsigned p=changed[k];
            lost|=1u<<board[k];gained|=1u<<p;
            bool attached=false;
            for(int j:{k-7,k+7,k-1,k+1})
                attached|=j>=0&&j<49&&adjacent(j,k)&&board[j]==p;
            if(!attached)isolated|=1u<<p;
        }
        // Reordering loss and isolated-gain notifications must not matter.
        cert.commit(lost,isolated);
        auto reverse=snapshot;
        reverse.commit(0,isolated);reverse.commit(lost,0);
        assert(cert.mask()==reverse.mask());
        assert(!(cert.mask()&(lost|isolated)));
        both+=bool(gained&lost);detach+=bool(isolated);
        swap(board,changed);
        verify();
        if(rng()%4==0){
            board=changed;cert=snapshot;++rollback;verify();
        }
    }
    assert(skips>0&&detach>0&&rollback>0&&both>0);
    cout<<"queries "<<calls<<" reusable "<<skips<<" simultaneous_gain_loss "<<both
        <<" detached "<<detach<<" rollback "<<rollback<<"\n";
}

#pragma GCC optimize("O3")
// Fixed-work physical audit. External plan file in the local harness contains
// only precomputed public queries, not answers. Row-major completion is shared.
#include <bits/stdc++.h>
using namespace std;
int main(int argc,char**argv){
    ios::sync_with_stdio(false); cin.tie(nullptr);
    if(argc!=2) return 2;
    int n,m,total=0; double e;
    if(!(cin>>n>>m>>e)) return 2;
    for(int i=0;i<m;++i) {
        int k;cin>>k;total+=k;
        for(int j=0,y,x;j<k;++j) cin>>y>>x;
    }
    const int L=n*n;
    vector<int> seen(L,-1);
    int sum=0,ops=0;
    auto act=[&](char opcode,const vector<int>&v){
        assert(!v.empty()&&++ops<=2*L);
        cout<<opcode<<' '<<v.size();
        for(int q:v)cout<<' '<<q/n<<' '<<q%n;
        cout<<endl;
        int ans;
        if(!(cin>>ans)||ans<0)exit(3);
        if(opcode=='q'&&v.size()==1){
            assert(seen[v[0]]<0);
            seen[v[0]]=ans;sum+=ans;
        }
        return ans;
    };
    ifstream fin(argv[1]);
    int h;if(!(fin>>h)||h<0||h>3)return 2;
    for(int i=0;i<h;++i){
        int k;fin>>k;
        if(k<1||k>L)return 2;
        vector<int> v(k);
        for(int& q:v) if(!(fin>>q)||q<0||q>=L) return 2;
        if(!is_sorted(v.begin(),v.end())||adjacent_find(v.begin(),v.end())!=v.end()) return 2;
        const int r=act('q',v);cout<<"#PREFIX "<<i<<' '<<r<<endl;
    }
    for(int q=0;q<L&&sum<total;++q)if(seen[q]<0)act('q',{q});
    if(sum!=total)return 2;
    vector<int> found;
    for(int q=0;q<L;++q)if(seen[q]>0)found.push_back(q);
    if(act('a',found)!=1)return 3;
}

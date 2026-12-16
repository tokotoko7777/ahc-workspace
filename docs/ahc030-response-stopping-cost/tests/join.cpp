#define AHC030_TEST
#include "joined-arm.cpp"
int main(){
    mt19937 rng(7030030);
    int checked=0;
    for(int it=0;it<1500;++it){
        Solver s;
        s.n=4;s.L=16;s.m=2+rng()%5;s.shapes.resize(s.m);
        vector<int> truepos;
        for(auto& a:s.shapes){
            a.active_count=2+rng()%4;
            for(int k=0;k<a.active_count;++k){
                Placement p;
                for(int j=0;j<s.L;++j)if(rng()%4==0)p.mask.set(j),p.cells.push_back(j),++a.cover[j];
                a.pos.push_back(p);
            }
            truepos.push_back(rng()%a.active_count);
        }
        vector<terminal::Component> comps(1+rng()%2);
        for(int f=0;f<s.m;++f)comps[f%comps.size()].var.push_back(f);
        for(auto& b:comps){
            int n=0;
            for(int c=0;c<4;++c)if(rng()%2){
                unsigned fields=0;int ans=0;
                for(int f:b.var)if(rng()%4!=0){
                    fields|=1u<<f;ans+=s.shapes[f].pos[truepos[f]].mask[c];
                }
                if(fields)b.cons.push_back({c,ans,fields});
            }
        }
        vector<shared_ptr<const signatures30::Exact>> data;
        for(const auto& c:comps){
            data.push_back(make_shared<signatures30::Exact>(signatures30::meet(s,c,Clock::now()+chrono::seconds(1))));
            assert(data.back()->complete);
        }
        vector<vector<Placement>> all;
        auto recurse=[&](auto&& dfs,int f)->void{
            if(f==s.m){
                for(const auto& cc:comps)for(const auto& d:cc.cons){
                    int sum=0;
                    for(int h=0;h<s.m;++h)if((d.variables>>h)&1)sum+=s.shapes[h].pos[truepos[h]].mask[d.cell];
                    if(sum!=d.remaining)return;
                }
                vector<Placement> p;
                for(int h=0;h<s.m;++h)p.push_back(s.shapes[h].pos[truepos[h]]);
                all.push_back(move(p));return;
            }
            for(int j=0;j<s.shapes[f].active_count;++j){
                truepos[f]=j;dfs(dfs,f+1);
            }
        };
        recurse(recurse,0);assert(!all.empty());
        for(int q=0;q<s.L;++q){
            vector<vector<Mask>> groups(s.m+1);
            for(const auto& w:all){
                int r=0;Mask mask;
                for(const auto& a:w)r+=a.mask[q],mask|=a.mask;
                groups[r].push_back(mask);
            }
            auto d=joinstop30::project(s,data,q,Clock::now()+chrono::seconds(1));
            assert(d);
            for(int r=0;r<=s.m;++r){
                assert(d->at[r].n==groups[r].size());
                if(groups[r].empty())continue;
                Mask any,each;each.set();
                for(const auto& z:groups[r])any|=z,each&=z;
                assert(d->at[r].maybe==any&&d->at[r].always==each);
            }
            if((it+q)%49==0)assert(!joinstop30::project(s,data,q,Clock::now()-chrono::seconds(1)));
            ++checked;
        }
    }
    cout<<checked<<" exact count/union/intersection projections vs full assignment enumeration\n";
}

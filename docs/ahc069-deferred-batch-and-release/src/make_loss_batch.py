from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'relocation-snapshot.cpp').read_text()
s=s.replace('int contact=0;};','int contact=0;long long loss=0;};')
s=s.replace('P build(Pro& p,const Region& r,int c){\n    P ans;ans.reg=r;ans.contact=c;',
            'P build(Pro& p,const Region& r,int c,long long loss){\n    P ans;ans.reg=r;ans.contact=c;ans.loss=loss;')
s=s.replace('std::vector<P> pick(Pro& p,int group,Stats& s){\n    const auto& g=p.groups[group];const int period=g.worst;',
       '''std::vector<P> pick(Pro& p,int group,Stats& s,long long pay_loss){
    const auto& g=p.groups[group];const long long cur=p.exact(g,g.worst);
    std::array<long long,128> price;price.fill(-1);
    price[g.worst]=0;''')
s=s.replace('struct Short{Region r;int val;};','struct Short{Region r;int val;long long loss;};')
s=s.replace('''        if(r.length>period)continue;
        ++s.cells_scan;''','''        const int l=std::max(g.worst,r.length);
        if(price[l]<0)price[l]=cur-p.exact(g,l);
        const long long loss=price[l];
        if(loss>pay_loss)continue;
        ++s.cells_scan;''')
s=s.replace('''        if(item.size()==3&&item.back().val>score)continue;''','''        const auto merit=std::pair{-loss,score};
        const auto rank=[&](const Short& a){return std::pair{-a.loss,a.val};};
        if(item.size()==3&&rank(item.back())>merit)continue;''')
s=s.replace('if(last->val>=score)continue;','if(rank(*last)>=merit)continue;')
s=s.replace('return a.val<score;','return rank(a)<merit;')
s=s.replace('item.insert(loc,{r,score});','item.insert(loc,{r,score,loss});')
s=s.replace('[](const auto& a,const auto& b){return a.val>b.val;}','[](const auto& a,const auto& b){return std::pair{-a.loss,a.val}>std::pair{-b.loss,b.val};}')
s=s.replace('build(p,a.r,a.val)','build(p,a.r,a.val,a.loss)')
s=s.replace('''    return ans;
}
static bool greedy''','''    std::stable_sort(ans.begin(),ans.end(),[](const P& a,const P& b){return a.loss<b.loss;});
    return ans;
}
static long long greedy''')
s=s.replace('''    std::array<int,4> put{};
    do{''','''    std::array<int,4> put{};
    long long best=-1;
    do{''',1)
s=s.replace('''            if(i==n)return true;''','''            if(i==n){
                long long value=0;for(int k=0;k<n;++k)value+=x[z[k]][put[k]].loss;
                if(best<0||value<best)best=value;
            }''',1)
s=s.replace('''    return false;
}
static small_disjoint::Verdict<4> joint''','''    return best;
}
static small_disjoint::Verdict<4> joint''')
s=s.replace('''    for(int j=0;j<n;++j)y[j].resize(x[j].size());''','''    for(int j=0;j<n;++j){
        y[j].resize(x[j].size());
        for(int k=0;k<int(x[j].size());++k)y[j][k].reward=-x[j][k].loss;
    }''')
s=s.replace('small_disjoint::solve<4>(y,n,18000,true)','small_disjoint::solve<4>(y,n,18000,false)')
s=s.replace('lists[i]=pick(p,r.who[i],stat);stat.sites+=lists[i].size();',
             'lists[i]=pick(p,r.who[i],stat,r.bound-std::min(choice_g,choice_e)-1);stat.sites+=lists[i].size();')
s=s.replace('''        const bool had=greedy(lists,r.n);''','''        const long long old_loss=greedy(lists,r.n);
        const bool had=old_loss>=0;''')
s=s.replace('if(had)choice_g=std::max(choice_g,r.bound);','if(had)choice_g=std::max(choice_g,r.bound-old_loss);')
s=s.replace('choice_e=std::max(choice_e,r.bound);','choice_e=std::max(choice_e,r.bound+witness.reward);')
s=s.replace('''            std::array<U,50> taken{};''','''            std::array<U,50> taken{};long long tested_loss=0;''')
s=s.replace('int(c.size())==a.size&&w.reg.length<=a.worst&&free_region(p,w.reg)','int(c.size())==a.size&&free_region(p,w.reg)')
s=s.replace('assert(p.exact(a,a.worst)==p.exact(a,std::max(a.worst,w.reg.length)));',
             'tested_loss+=p.exact(a,a.worst)-p.exact(a,std::max(a.worst,w.reg.length));')
s=s.replace('''            }
        }
        stat.greedy_only''','''            }
            assert(-tested_loss==witness.reward);
        }
        stat.greedy_only''')
assert 'static long long greedy' in s and 'pay_loss' in s and 'tested_loss==witness.reward' in s
(p/'relocation-weighted-snapshot.cpp').write_text(s)

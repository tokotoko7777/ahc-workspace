struct PoseTape {
    string lit;
    vector<uint16_t> pose;
    const World& w;
    vector<int> at, stamp;
    vector<C> on, off;
    long long checks=0;
    PoseTape(const World& world,const string& source):lit(expand_repr(source)),w(world),
        at(world.V),stamp(world.V),on(lit.size()+1),off(lit.size()+1){
        pose.resize(lit.size()+1);
        for(int i=0;i<int(lit.size());++i){
            char c=lit[i];
            const int a=c=='S'?3:int(CH.find(c));
            assert(a<4);
            pose[i+1]=world.base[pose[i]][a];
        }
    }
    // Exact in the fixed pose trace, with lexicographic (keys, expansion).
    // Each indexed suffix candidate reaches the same pose before the next S.
    C optimize(const vector<uint16_t>& moves,const string& word,Sol* ans=nullptr){
        const int n=lit.size();
        const int len=word.size();
        const C pay=code(1,1),play=code(1,len),reg=code(len+2,len);
        int phase=1;
        std::fill(stamp.begin(),stamp.end(),0);
        at[pose.back()]=n;stamp[pose.back()]=phase;
        on[n]=off[n]=0;
        vector<int> use,install;
        if(ans)use.assign(n,-1),install.assign(n,-1);
        for(int i=n-1;i>=0;--i){
            const int src=pose[i],dst=moves[src];
            on[i]=on[i+1]+pay;
            off[i]=off[i+1]+pay;
            int j=lit[i]!='S'&&stamp[dst]==phase?at[dst]:-1;
            if(j>=0&&on[i]>on[j]+play){
                on[i]=on[j]+play;if(ans)use[i]=j;
            }
            // A registration fixing the current pose can start before even
            // the very next swap. It never consumes that swap.
            if(src==dst&&(j<0||on[i]<=on[j]))j=i;
            if(j>=0&&off[i]>on[j]+reg){off[i]=on[j]+reg;if(ans)install[i]=j;}
            if(lit[i]=='S')++phase;
            if(stamp[src]!=phase||on[at[src]]>=on[i])at[src]=i,stamp[src]=phase;
        }
        ++checks;
        if(ans&&(off[0]&EXMASK)<=C(w.T)&&(off[0]>>EC)<=C(w.T)){
            string out;
            int phase=0,site=-1,swaps=0;
            for(int i=0;i<n;){
                if(!phase&&install[i]>=0){
                    out+="M"+word+"M";
                    site=pose[i];swaps=count(out.begin(),out.end(),'S');i=install[i];phase=1;
                }else if(phase&&use[i]>=0){out+='P';i=use[i];}
                else out+=lit[i++];
            }
            assert(out.size()==off[0]>>EC);
            *ans={move(out),int(off[0]&EXMASK),site,swaps};
        }
        return off[0];
    }
};
vector<string> semantic_pool(const World& w,const string& lit,const vector<string>& roots,uint32_t& seed){
    vector<string> out=roots;
    unordered_map<string,int> sub;
    const int n=lit.size();
    // Counts are only proposal ordering. Membership in the real DP is semantic.
    for(int i=0;i<n;++i){
        int t=i;string s;
        for(;t<min(n,i+16)&&lit[t]!='S';++t){
            s+=lit[t];
            if(s.size()>=3)++sub[s];
        }
    }
    vector<pair<int,string>> survey;
    survey.reserve(sub.size());
    for(auto& [s,c]:sub)survey.emplace_back(c*min(8,int(s.size()))+min(4,(int)s.size()),s);
    ranges::sort(survey,greater<>());
    for(int j=0;j<min(360,int(survey.size()));++j)out.push_back(move(survey[j].second));
    for(int k=0;k<min(9,int(roots.size()));++k)if(roots[k].size()>2)for(int q=0;q<10;++q){
        const auto& s=roots[k];
        string t=mutate_word(s,seed,q);
        if(t.size()>=2&&t.size()<=30)out.push_back(move(t));
    }
    return out;
}

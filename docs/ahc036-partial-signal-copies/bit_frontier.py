from pathlib import Path
def transform(s):
    key='    std::vector<State> history{{-1,-1,0,0,{}}};'
    s=s.replace(key, '''#ifdef AHC036_BIT_FRONTIER
    // A one-copy hop from v goes to the union of all components touching v.
    // Record witnesses only for the block and ancestor selected by the final itinerary.
    static constexpr int WORDS=10;
    using Mask=std::array<uint64_t,WORDS>;
    if(n>64*WORDS)return abandon();
    int W=(n+63)/64;
    std::vector<Mask> touches(blocks.size()),reach(n),members(blocks.size());
    for(int b=0;b<(int)blocks.size();++b)
        for(int u:blocks[b].cities)members[b][u>>6]|=uint64_t(1)<<(u&63);
    for(int v=0;v<n;++v)for(int b:contact[v]){
        touches[b][v>>6]|=uint64_t(1)<<(v&63);
        for(int j=0;j<W;++j)reach[v][j]|=members[b][j];
    }
#endif
'''+key)
    key='            for(int b:contain[goal])goal_block[b]=t;'
    s=s.replace(key,'''#ifdef AHC036_BIT_FRONTIER
            Mask visited{};
            for(int v:queue)visited[v>>6]|=uint64_t(1)<<(v&63);
            const int gw=goal>>6;
            const uint64_t gb=uint64_t(1)<<(goal&63);
            for(int begin=0;begin<int(queue.size())&&next.empty();){
                if(Clock::now()>=due)return abandon();
                const int end=queue.size();
                bool terminal=false;
                for(int j=begin;j<end&&!terminal;++j)terminal=(reach[queue[j]][gw]&gb)!=0;
                if(terminal){
                    Mask layer{};
                    for(int j=begin;j<end;++j){
                        int v=queue[j];layer[v>>6]|=uint64_t(1)<<(v&63);
                    }
                    for(int b:contain[goal]){
                        int u=-1;
                        for(int w=0;w<W;++w)if(const uint64_t inter=layer[w]&touches[b][w]){
                            u=64*w+__builtin_ctzll(inter);break;
                        }
                        if(u<0)continue;
                        std::vector<std::pair<int,int>> path{{b,goal}};
                        while(prior[u]>=0){
                            path.emplace_back(-2-prior[u],u);
                            u=prior[u];
                        }
                        std::reverse(path.begin(),path.end());
                        next.push_back(history.size());
                        history.push_back({b,root[u],u,goal,std::move(path)});
                    }
                }else{
                    for(int j=begin;j<end;++j){
                        const int v=queue[j];
                        if(stats)++stats->scanned;
                        for(int w=0;w<W;++w){
                            uint64_t unused=reach[v][w]&~visited[w];
                            visited[w]|=unused;
                            while(unused){
                                const int u=64*w+__builtin_ctzll(unused);
                                prior[u]=v;queue.push_back(u);unused&=unused-1;
                            }
                        }
                    }
                }
                begin=end;
            }
#else
'''+key)
    key='''        }
        if(next.empty())return abandon();
        if(stats){'''
    s=s.replace(key,'''#endif
'''+key)
    key='''        for(auto [b,v]:s.enter){
            if(result.actions.size()==100000)return abandon();'''
    s=s.replace(key,'''        for(auto [b,v]:s.enter){
#ifdef AHC036_BIT_FRONTIER
            if(b<=-2){
                int u=-2-b;
                assert(u==current);
                for(int c:contact[u])if(members[c][v>>6]&(uint64_t(1)<<(v&63))){
                    b=c;break;
                }
                if(b<0)return abandon();
            }
#endif
            if(result.actions.size()==100000)return abandon();''')
    return s

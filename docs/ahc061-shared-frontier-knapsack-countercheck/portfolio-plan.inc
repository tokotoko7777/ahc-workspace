    static constexpr int PORT_BUDGET=9;
    using BudgetTree=portfolio::Forest<101,PORT_BUDGET>;
    struct GroundPlan{
        int move=-1,kind=0,estimate=BudgetTree::BAD,old_estimate=BudgetTree::BAD,rank=-1;
        int paid=0,shared_gates=0,opportunities=0,spent=0,max_rival_count=0;
        double safe=0.;
        std::array<int16_t,100> parent{},cost{};
        std::array<int,100> priority{};
        std::array<uint8_t,100> goal{};
        Mask planned=0;
    };
    double survival(const std::array<Prob,8>& probs,int a)const{
        double no=1.;
        for(int p=1;p<M;++p)no*=1.-probs[p][a];
        return no;
    }
    bool portfolio_tree(const Compact& b,const std::array<Prob,8>& pr,BudgetTree& tree,int type,
                         std::array<int,100>& dist,std::array<Mask,8>& foes)const{
        const auto home=connected(b,0),our=legal(b,0);
        if(!home||!our||M<3)return false;
        const Mask do_not_enter=b.occupied&~bit(b.piece[0]);
        Mask opponent=0;for(int j=1;j<M;++j){foes[j]=legal(b,j);opponent|=foes[j];}
        std::array<uint8_t,100> col{},stable{};
        for(int a=0;a<100;++a){
            const auto z=bit(a);
            col[a]=b.owner[a]==0?0:b.owner[a]==8?1:b.level[a];
            stable[a]=(opponent&z)?1:0;
        }
        constexpr int INF=999999;
        dist.fill(INF);
        std::array<int,100> parent;parent.fill(-2);
        std::priority_queue<std::pair<int,int>,std::vector<std::pair<int,int>>,std::greater<>> queue;
        for(Mask x=home;x;){
            const int a=pull(x);dist[a]=0;parent[a]=100;queue.emplace(0,a);
        }
        Mask settled=0;
        while(!queue.empty()){
            const auto [d,a]=queue.top();queue.pop();
            const Mask za=bit(a);
            if(dist[a]!=d||settled&za)continue;
            if(d>PORT_BUDGET*16+56)break;
            settled|=za;
            for(Mask q=grow(za)&all&~(settled|do_not_enter);q;){
                const int v=pull(q);
                const int jitter= type&&col[v]>0 ?
                    (stable[v]?5+int((our&bit(v))?(1.-survival(pr,v))*6.:0.):0) : 0;
                const int key=d+16*col[v]+jitter;
                if(key<dist[v]){dist[v]=key;parent[v]=a;queue.emplace(key,v);}
            }
        }
        tree.node[100]={-1,0,0,0,0};
        const int top=b.score[lead(b.score)];
        if(top<=0)return false;
        for(Mask q=settled;q;){
            const int a=pull(q),o=b.owner[a],lv=b.level[a];
            const Mask z=bit(a);
            const bool shared=stable[a];
            int availability=!type?1000:((our&z)&&shared?
                 std::clamp(int(1000.*survival(pr,a)),500,1000):shared?760:1000);
            int value=0,units=0,unit=0;
            if(o==0){
                units=U-lv;
                unit=(type&&shared ? 760 : 1000)*V[a];
            }else{
                const int pressure=o==8?0:180+int(230.*b.score[o]/top);
                value=(availability+availability*pressure/1000)*V[a];
                units=U-1;
                unit=(shared?std::min(850,availability):availability)*V[a];
            }
            tree.node[a]={parent[a],int(col[a]),value,units,unit};
        }
        return tree.go();
    }
    GroundPlan plan_ground(const Compact& b,const std::vector<std::pair<double,int>>& ranks,
                           const std::array<Prob,8>& pr,int type)const{
        GroundPlan out;
        BudgetTree tree;
        std::array<int,100> dist;
        std::array<Mask,8> foes{};
        if(!portfolio_tree(b,pr,tree,type,dist,foes))return out;
        const int high=b.score[lead(b.score)];
        auto score_first=[&](int a){
            if(b.owner[a]==0){
                if(b.level[a]<U)return tree.forced_upgrade[a];
                // In the static model relocation at saturation spends an
                // otherwise idle action; no unlock occurs via existing home.
                return *std::max_element(tree.down[100].begin(),tree.down[100].end()-1);
            }
            return tree.forced_node[a];
        };
        int best=BudgetTree::BAD;
        unsigned limit=0;
        for(unsigned k=0;k<ranks.size();++k){
            const int a=ranks[k].second;
            if((b.owner[a]==0&&b.level[a]>=U)||tree.node[a].parent==-2)continue;
            const double no=survival(pr,a);
            if(no<.78)continue;
            int shared=0;double leading=0.;
            for(int j=1;j<M;++j){
                shared+=(foes[j]&bit(a))!=0;
                if(b.score[j]>=.90*high)leading+=pr[j][a];
            }
            if(shared&&leading>=.20)continue;
            const int v=score_first(a);
            if(v>best){
                best=v;limit=k;out.safe=no;out.max_rival_count=shared;
            }
        }
        if(best==BudgetTree::BAD)return out;
        const int a=ranks[limit].second;
        BudgetTree::Certificate c;
        if(!tree.reconstruct(c,a,b.owner[a]==0)||c.value!=best)return out;
        out.move=a;out.kind=type;out.estimate=best;out.spent=c.spent;out.rank=limit;
        for(unsigned k=0;k<std::min<std::size_t>(8,ranks.size());++k)
            out.old_estimate=std::max(out.old_estimate,score_first(ranks[k].second));
        for(int j=0;j<100;++j)if(c.selected[j]){
            const auto n=tree.node[j];
            out.parent[j]=n.parent;
            out.cost[j]=n.cost;
            out.goal[j]=uint8_t((b.owner[j]==0?b.level[j]:1)+c.upgrades[j]);
            out.priority[j]=n.reward+n.unit_reward*c.upgrades[j];
            out.planned|=bit(j);
            out.paid+=n.cost>0;out.opportunities+=(n.reward>0||n.unit_reward*c.upgrades[j]>0);
        }
        // Distance 0 ties among owned islands are ordered by parent discovery
        // in Dijkstra, so compute ancestor aggregations explicitly.
        for(Mask t=out.planned;t;){
            const int v=pull(t);
            const auto n=tree.node[v];
            const int direct=n.reward+n.unit_reward*c.upgrades[v];
            if(!direct)continue;
            for(int u=out.parent[v],l=0;u<100&&l++<100;u=out.parent[u]){
                assert(u>=0&&c.selected[u]);
                out.priority[u]+=direct;
            }
        }
        std::array<int,100> shared{};
        for(Mask x=out.planned;x;){
            const int v=pull(x);
            const auto u=out.parent[v];
            if(u<100&&out.priority[v]>0)++shared[u];
        }
        for(Mask x=out.planned;x;){
            const int v=pull(x);
            out.shared_gates+=(out.cost[v]>0&&shared[v]>=2);
        }
        return out;
    }
    int follow_ground(const Compact& b,const GroundPlan& plan,const std::array<Greedy,8>& foe)const{
        Mask contested=0;
        // Only geometry that a real player can read, never the sampled
        // simultaneous opponent requests or their hidden coefficient values.
        for(int j=1;j<M;++j)contested|=foe[j].legal_mask;
        const Mask mine=connected(b,0);
        Mask exposure=legal(b,0)&plan.planned&~contested;
        int best=-1,action=-1;
        for(;exposure;){
            const auto a=pull(exposure);int val=0;
            if(b.owner[a]==0){
                if(b.level[a]>=plan.goal[a]||b.level[a]>=U)continue;
                val=V[a]*1000;
            }else{
                const int needed=b.owner[a]==8?1:b.level[a];
                // If rivals repaired or captured an expected cheap cell
                // the contingent plan never forces a longer commitment.
                if(needed>plan.cost[a]||plan.cost[a]<=0)continue;
                const int parent=plan.parent[a];
                if(parent<100&&!(mine&bit(parent)))continue;
                val=plan.priority[a]/needed;
            }
            if(val>best)best=val,action=a;
        }
        return action;
    }


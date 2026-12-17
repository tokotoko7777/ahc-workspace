    // Spend a small fixed number of moves on violated predicates, rather than
    // sweeping over every city. The target relation is exact for a unique
    // endpoint; all currently satisfied relations remain active.
    DirectedStats directed(std::vector<Point>& x,int max_orders)const{
        DirectedStats out;
        std::vector<int> d(edges_.size()),scratch(edges_.size()),low(edges_.size()),high(edges_.size());
        const auto length=[&](int u,int v){
            return isqrt(sq(x[u][0]-x[v][0])+sq(x[u][1]-x[v][1]));
        };
        for(int i=0;i<int(edges_.size());++i){const auto [u,v]=edges_[i];d[i]=length(u,v);}
        std::vector<std::pair<int,int>> bad;
        auto gap=[&](int c){const auto [a,b,t]=comparisons_[c];return d[b]+t-d[a];};
        for(int i=0;i<int(comparisons_.size());++i){
            const int g=gap(i);
            if(g>0){bad.emplace_back(-g,i);out.initial_loss+=g;}
        }
        out.initial_bad=bad.size();
        const int target_count=std::min<int>(max_orders,bad.size());
        if(target_count<int(bad.size()))std::nth_element(bad.begin(),bad.begin()+target_count,bad.end());
        bad.resize(target_count);
        std::sort(bad.begin(),bad.end());
        Domain dom(0,-1);
        std::vector<std::pair<int,int>> ranges;
        for(auto [_,k]:bad){
            if(gap(k)<=0)continue;
            ++out.focus;
            const auto [a,b,t]=comparisons_[k];
            struct Option {int v,e,z;bool want_lower;int need;int sort_diff;};
            std::array<Option,8> short_list{};
            int count=0;
            for(bool lower:{true,false}){
                const auto move=edges_[lower?a:b],stay=edges_[lower?b:a];
                const int e=lower?a:b,need=lower?d[b]+t:d[a]-t;
                for(int v:{move.a,move.b}){
                    if(v==stay.a||v==stay.b)continue;
                    const int u=move.a^move.b^v;
                    for(int z=0;z<2;++z){
                        const int H=boxes_[v].high[z],L=boxes_[v].low[z],P=x[v][z];
                        if(L>=H)continue;
                        const int dc=x[v][z^1]-x[u][z^1];
                        dom.reset(L,H);
                        if(lower)dom.require_at_least(x[u][z],dc,need);
                        else dom.require_at_most(x[u][z],dc,need);
                        dom.ranges_into(ranges);
                        int dist=1<<28;
                        for(auto [i,j]:ranges)dist=std::min(dist,std::abs(std::clamp(P,i,j)-P));
                        if(dist<(1<<28))short_list[count++]={v,e,z,lower,need,dist};
                    }
                }
            }
            std::sort(short_list.begin(),short_list.begin()+count,[](const auto& i,const auto& j){
                return std::tie(i.sort_diff,i.v,i.z,i.e)<std::tie(j.sort_diff,j.v,j.z,j.e);
            });
            for(int o=0;o<std::min(count,2);++o){
                const auto c=short_list[o];const int v=c.v,z=c.z,other=z^1;
                ++out.axis_probes;
                const int current=x[v][z];
                dom.reset(boxes_[v].low[z],boxes_[v].high[z]);
                for(int e:incident_edges_[v]){low[e]=0;high[e]=20001;}
                if(c.want_lower)low[c.e]=c.need;else high[c.e]=c.need;
                auto endpoint=[&](int e){const auto q=edges_[e];return q.a^q.b^v;};
                int old_bad=0,old_loss=0;
                for(int j:incidence_[v]){
                    ++out.bounds;
                    const auto [A,B,D]=comparisons_[j>>2];
                    const int g=d[B]+D-d[A];
                    if(g>0){++old_bad;old_loss+=g;continue;}
                    if((j&3)==3){
                        const int p=endpoint(B),q=endpoint(A);
                        dom.require_order(x[p][z],x[p][other]-x[v][other],
                                          x[q][z],x[q][other]-x[v][other],D);
                    }else if(j&1)low[A]=std::max(low[A],d[B]+D);
                    else high[B]=std::min(high[B],d[A]-D);
                    if(dom.empty())break;
                }
                if(dom.empty())continue;
                for(int e:incident_edges_[v]){
                    const int u=endpoint(e),off=x[u][other]-x[v][other];
                    dom.require_at_most(x[u][z],off,high[e]);
                    dom.require_at_least(x[u][z],off,low[e]);
                    if(dom.empty())break;
                }
                dom.ranges_into(ranges);
                int best=current,dist=1<<28,backup=current;
                for(auto [u,v2]:ranges)if(int x2=std::clamp(current,u,v2);std::abs(x2-current)<dist){
                    best=x2;dist=std::abs(x2-current);backup=(u+v2)/2;
                }
                if(dist==(1<<28))continue;
                bool accepted=false;
                for(int y:{best,backup}){
                    if(y==current||(accepted&&y==best))continue;
                    ++out.proposals;
                    for(int e:incident_edges_[v]){
                        const int u=endpoint(e);
                        scratch[e]=isqrt(sq(y-x[u][z])+sq(x[v][other]-x[u][other]));
                        ++out.lengths;
                    }
                    bool protected_ok=true;
                    int nbad=0,loss=0;
                    for(int j:incidence_[v]){
                        ++out.checks;
                        const auto [A,B,D]=comparisons_[j>>2];
                        const int g=((j&2)?scratch[B]:d[B])+D-((j&1)?scratch[A]:d[A]);
                        if(g<=0)continue;
                        if(d[B]+D<=d[A] || (j>>2)==k){protected_ok=false;break;}
                        ++nbad;loss+=g;
                    }
                    if(protected_ok&&std::pair{nbad,loss}<std::pair{old_bad,old_loss}){
                        x[v][z]=y;
                        for(int e:incident_edges_[v])d[e]=scratch[e];
                        ++out.accept;
                        accepted=true;break;
                    }
                    if(best==backup)break;
                }
                if(accepted)break;
            }
        }
        for(int i=0;i<int(comparisons_.size());++i)if(int g=gap(i);g>0){++out.final_bad;out.final_loss+=g;}
        assert(out.final_bad<=out.initial_bad);
        return out;
    }

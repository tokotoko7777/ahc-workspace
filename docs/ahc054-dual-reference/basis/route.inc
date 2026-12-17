// A deletion-only provisional map cannot improve any competing path.
// Keep the canonical shortest suffix until a new wall lies on it.
struct RouteFictional {
    using MotionTrace=FastFictional::MotionTrace;
    static constexpr int CAP=42*42;
    const Problem& p;
    int w,area,start,goal;
    array<int,4> delta;
    int16_t dist[CAP],blocked[CAP],fifo[CAP],pad[CAP],seq[CAP],offset[CAP];
    int stamp[CAP],time=0,head=0,len=0;
    char known[CAP],open[CAP],rays[CAP];
    long long visits=0,ray_visits=0,path_reused=0,path_hit=0,rebuilds=0,revealed_walls=0;
    explicit RouteFictional(const Problem& p):p(p),w(p.n+2),area(w*w),delta{-w,w,-1,1}{
        for(int i=0;i<p.n*p.n;++i)pad[i]=(i/p.n+1)*w+(i%p.n+1);
        start=pad[p.start];goal=pad[p.goal];
    }
    void flood(int v,int stop=-1){
        memcpy(dist,blocked,area*sizeof(dist[0]));
        int t=1;fifo[0]=v;dist[v]=0;
        for(int i=0;i<t;++i){
            int at=fifo[i],d=dist[at]+1;
            if(at==stop)break;
            ++visits;
#define AHC054_ROUTE_DIR(q) if(dist[q]==-1){dist[q]=d;fifo[t++]=q;}
            AHC054_ROUTE_DIR(at-w) AHC054_ROUTE_DIR(at+w) AHC054_ROUTE_DIR(at-1) AHC054_ROUTE_DIR(at+1)
#undef AHC054_ROUTE_DIR
        }
    }
    bool rebuild(int pos,int target){
        ++rebuilds;
        flood(target,pos);
        head=0;len=0;++time;
        if(dist[pos]<0)return false;
        assert(pos!=target);
        while(pos!=target){
            int chosen=-1;
            int here=dist[pos];
            for(int dv:delta)if(dist[pos+dv]==here-1){chosen=pos+dv;break;}
            if(chosen<0)abort();
            stamp[chosen]=time;offset[chosen]=len;seq[len++]=chosen;pos=chosen;
        }
        return true;
    }
    int evaluate(const vector<char>& cells,const vector<int>& order,Clock::time_point deadline,
        const vector<char>* initial=nullptr,int initial_pos=-1,int initial_target=-1,
        FastFictional::Checkpoint* unused=nullptr,int at_step=-1,bool fast=true,
        MotionTrace* trace=nullptr,int cursor=0){
        assert(!unused && at_step<0 && fast);
        fill_n(known,area,3);fill_n(blocked,area,-2);fill_n(open,area,0);
        fill_n(rays,area,0);fill_n(stamp,area,0);
        time=0;head=0;len=0;
        for(int i=0;i<p.n*p.n;++i){known[pad[i]]=0;blocked[pad[i]]=-1;open[pad[i]]=cells[i];}
        known[start]=1;
        int pos=start,target=-1,at=cursor;
        if(trace){trace->seen_at.assign(area,INT_MAX);trace->seen_at[start]=-1;}
        if(initial){
            pos=pad[initial_pos];target=initial_target>=0?pad[initial_target]:-1;
            for(int i=0;i<p.n*p.n;++i){
                known[pad[i]]=(*initial)[i];
                if((*initial)[i]==2)blocked[pad[i]]=-2;
                if((*initial)[i])assert(cells[i]==((*initial)[i]==1));
            }
            if(target>=0&&!known[target]){if(!rebuild(pos,target))target=-1;}
        }
        for(int step=0;step<60000;++step){
            if(pos==goal)return step;
            if(step%64==0&&Clock::now()>=deadline)return -1;
            if(trace){trace->position.push_back(pos);trace->target.push_back(target);trace->cursor.push_back(at);}
            const int previous_target=target;
            bool hit=false,changed=false;
            if(!rays[pos]){
                rays[pos]=1;
                for(int dv:delta)for(int u=pos+dv;known[u]!=3;u+=dv){
                    ++ray_visits;
                    if(trace&&trace->seen_at[u]==INT_MAX)trace->seen_at[u]=step;
                    if(open[u])known[u]=1;
                    else{
                        if(known[u]!=2){
                            ++revealed_walls;changed=true;
                            known[u]=2;blocked[u]=-2;
                            if(len>head&&stamp[u]==time&&offset[u]>=head)hit=true;
                        }
                        break;
                    }
                }
            }
            if(hit)++path_hit;
            bool reused=false;
            if(known[goal]){
                if(target!=goal||hit||head>=len){
                    target=goal;
                    if(!rebuild(pos,target))return -2;
                } else reused=true;
            }else{
                if(target>=0&&!known[target]&&hit){
                    if(!rebuild(pos,target))target=-1;
                } else if(target>=0&&!known[target]&&head<len)reused=true;
                if(target<0||known[target]||head>=len){
                    flood(pos);
                    while(at<int(order.size())&&(known[pad[order[at]]]||dist[pad[order[at]]]<0))++at;
                    if(at==int(order.size()))return -2;
                    target=pad[order[at++]];
                    if(!rebuild(pos,target))return -2;
                }
            }
            if(reused&&changed&&previous_target==target)++path_reused;
            if(head>=len||!open[seq[head]])return -2;
            pos=seq[head++];
        }
        return -1;
    }
};

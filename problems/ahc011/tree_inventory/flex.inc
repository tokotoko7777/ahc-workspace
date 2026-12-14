    void change_goal(int j,int identity){
        const int k=home[identity],v=want[j];
        if(k==j)return;
        want[j]=identity;want[k]=v;home[identity]=j;home[v]=k;
    }
    Status place_flexible(int ga,int gb,int order){
        // Reverse BFS starts at every legal finishing blank location. The two
        // tracked positions are interchangeable by color only at the start.
        const bool pair=gb>=0;
        if(live[ga]==want[ga]&&(!pair||live[gb]==want[gb]))return place(ga,gb,order);
        const int c0=g.input[want[ga]],c1=pair?g.input[want[gb]]:-1;
        int n0=0,n1=0,first[16],ua=-1,ub=-1;
        std::fill_n(first,16,-1);
        for(int j=0;j<m;++j)if(!locked[j]){
            const int k=g.input[live[j]];n0+=k==c0;n1+=k==c1;
            if(j!=ga&&j!=gb&&j!=g.tail&&ua<0){
                const int y=g.input[want[j]];
                if(first[y]<0)first[y]=j;
                else{ua=j;ub=first[y];}
            }
        }
        if(n0==1&&(!pair||n1==1))return place(ga,gb,order);
        auto encode=[&](int a,int b,int h){return pair?(a*m+b)*m+h:a*m+h;};
        ++stamp;queue.clear();
        for(int k=0;k<m;++k)if(!locked[k]&&k!=ga&&k!=gb){
            const int s=encode(ga,gb,k);queue.push_back(s);mark[s]=stamp;last[s]=-1;
        }
        int target=-1,lab0=-1,lab1=-1;bool repair=false;
        const int want0=want[ga],want1=pair?want[gb]:-1;
        for(size_t i=0;i<queue.size();++i){
            if((i&511)==0 && Clock::now()>=stop)return DEADLINE;
            const int q=queue[i];int a=q/m,b=-1,h=q%m;
            if(pair){b=a%m;a/=m;}
            if(h==blank && g.input[live[a]]==c0 && (!pair||g.input[live[b]]==c1)){
                const int x=live[a],y=pair?live[b]:-1;
                bool odd=x!=want0;
                if(pair){const int prev_b=(want1==x?want0:want1);odd^=y!=prev_b;}
                if(!odd||ua>=0){target=q;lab0=x;lab1=y;repair=odd;break;}
            }
            for(int j=0;j<4;++j){
                const int d=(order+j)&3, k=g.adj[h][d];
                if(k<0||locked[k])continue;
                int id=encode(a==k?h:a,b==k?h:b,k);
                if(mark[id]==stamp)continue;
                mark[id]=stamp;last[id]=q;via[id]=d^2;queue.push_back(id);
            }
        }
        if(target<0)return PAIR_UNREACHABLE;
        flex_switches+=(lab0!=want0)+(pair&&lab1!=want1);
        change_goal(ga,lab0);if(pair)change_goal(gb,lab1);
        if(repair){change_goal(ua,want[ub]);++flex_parities;}
        while(last[target]>=0){move_blank(via[target]);target=last[target];}
        assert(live[ga]==want[ga]&&(!pair||live[gb]==want[gb]));
        locked[ga]=true;if(pair)locked[gb]=true;
        return int(path.size())>g.t+64?DISTANCE_BUDGET:OK;
    }

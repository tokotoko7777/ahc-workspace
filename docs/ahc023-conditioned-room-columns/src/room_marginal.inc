static std::vector<R23Slot> laneMarginal23(const Calendar23& C,int cell,int lo,int hi,
           const Phases& up,const Phases& down,const std::vector<int>& draft,
           const std::vector<int>& available,int price) {
    if(lo>hi)return {};
    int latest[101]{},dp[101]{},selected[101]{},start[101]{};
    int last=0,childP=0,childH=0;
    for(int p=lo;p<=hi;++p){if(!up.plant.has(p))last=p;latest[p]=last;}
    for(int d=1;d<=hi;++d){
        if(down.plant.has(d))childP=d;
        if(d>=lo){
            selected[d]=-1;dp[d]=dp[d-1];
            if(!up.harvest.has(d)){
                int unused[101]{},pending=0,S=0,base=d*C.B;
                for(int s=1;s<d;++s){
                    pending+=draft[base+s];
                    int n=available[s*C.B+d],served=std::min(n,pending);
                    pending-=served;unused[s]=n-served;
                }
                for(int s=d-1;s>=1;--s){if(unused[s])S=s;unused[s]=S;}
                const int lower=std::max({lo,childP,childH+1});
                for(int seed:C.ends[d]){
                    if(!available[seed])continue;
                    const int p=latest[C.s(seed)];
                    if(p<lower||p>=d)continue;
                    const int take=unused[p];
                    if(!take)continue;
                    const int label=take*C.B+d;
                    const int val=dp[p-1]+64*(d-take+1)-price/(1+available[label]);
                    if(val>dp[d]||(val==dp[d]&&selected[d]>=0&&p>start[d])){
                        dp[d]=val;selected[d]=label;start[d]=p;
                    }
                }
            }
        }
        if(down.harvest.has(d))childH=d;
    }
    std::vector<R23Slot> out;
    for(int d=hi;d>=lo;){
        if(selected[d]<0){--d;continue;}
        out.push_back({selected[d],cell,start[d]});
        d=start[d]-1;
    }
    std::reverse(out.begin(),out.end());return out;
}

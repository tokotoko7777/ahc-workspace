        struct Pivot{FState s;std::string prefix;};
        std::vector<Pivot> pivots(const std::string& input,int deep=false)const{
            FState s=root();std::vector<Pivot> q;
            std::string op;
            int best=5;
            for(char c:input){
                const int d=c=='U'?0:c=='D'?1:c=='L'?2:3;
                int prev=s.k;apply(s,d);op+=char(d);
                if(s.k>prev&&s.k==s.p&&s.p>best){
                    best=s.p;
                    q.push_back({s,op});
                }
            }
            if(q.size()>size_t(deep?10:6))q.erase(q.begin(),q.end()-(deep?10:6));
            return q;
        }

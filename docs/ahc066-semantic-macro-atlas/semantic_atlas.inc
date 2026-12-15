struct SemanticAtlas {
    const World& w;
    unordered_map<string,vector<uint16_t>> transforms;
    unordered_map<uint64_t,vector<string>> representatives;
    array<int,1600> max_ff{};
    int cap_ff=1;
    long long maps=0,prefix_moves=0,eq_checks=0,duplicates=0,shorter=0;
    SemanticAtlas(const World& ww):w(ww){
        for(int v=0;v<w.V;++v){
            int u=v;
            while(w.base[u][0]!=u){++max_ff[v];u=w.base[u][0];}
            cap_ff=max(cap_ff,max_ff[v]);
        }
        transforms.reserve(3000);
    }
    string normalize(string_view text)const{
        string s;
        for(size_t i=0;i<text.size();){
            if(text[i]=='F'){
                size_t j=i;while(j<text.size()&&text[j]=='F')++j;
                s.append(min(size_t(cap_ff),j-i),'F');i=j;
            }else{
                int d=0;
                while(i<text.size()&&text[i]!='F'){assert(text[i]=='R'||text[i]=='L');d+=text[i++]=='R'?1:3;}
                switch(d%4){case 1:s+='R';break;case 2:s+="RR";break;case 3:s+='L';}
            }
        }
        return s;
    }
    const vector<uint16_t>& apply(const string& s){
        auto it=transforms.find(s);
        if(it!=transforms.end())return it->second;
        vector<uint16_t> arr(w.V);
        int upto=0;
        // Longest prefix already cached. No new intermediate maps needed.
        for(int i=int(s.size())-1;i>0;--i){
            auto j=transforms.find(s.substr(0,i));
            if(j!=transforms.end()){upto=i;arr=j->second;break;}
        }
        if(!upto)iota(arr.begin(),arr.end(),uint16_t(0));
        prefix_moves+=upto; ++maps;
        for(int j=upto;j<int(s.size());++j){
            const int z=CH.find(s[j]);
            assert(z<3);
            for(int i=0;i<w.V;++i)arr[i]=w.base[arr[i]][z];
        }
        return transforms.emplace(s,move(arr)).first->second;
    }
    static uint64_t fingerprint(const vector<uint16_t>& m){
        uint64_t h=0x9e3779b185ebca87ULL;
        for(int x:m)h=(h^uint64_t(x+1))*0x100000001b3ULL;
        return h;
    }
    bool fresh(const string& s){
        const auto& map=apply(s);
        auto& group=representatives[fingerprint(map)];
        for(string& prior:group){
            ++eq_checks;
            if(apply(prior)!=map)continue;
            if(prior.size()<=s.size()){++duplicates;return false;}
            prior=s;++shorter;return true;
        }
        group.push_back(s);
        return true;
    }
};

    std::vector<int> multi_selected;
    if constexpr(D2_UNION>=2){
        if(!combo.empty()&&SB_LATE!=3){
            std::vector<int> left(m.m,-1),right(m.m,-1),full_left(m.m,-1),full_right(m.m,-1);
            std::vector<unsigned char> active(moves.size(),0);
            int paid=0;
            for(int i:chosen){
                auto z=moves[i];
                const bool pay=requery(z);
                if(pay&&paid>=quota)continue;
                paid+=pay;active[i]=1;left[z.A]=right[z.B]=i;
            }
            std::stable_sort(combo.begin(),combo.end(),[&](int i,int j){return full_cache[i].score>full_cache[j].score;});
            for(int i:combo){
                auto &z=full_cache[i];
                if(full_left[z.A]>=0||full_left[z.A2]>=0||full_right[z.B]>=0)continue;
                std::array<int,3> conflict={left[z.A],left[z.A2],right[z.B]};
                std::sort(conflict.begin(),conflict.end());
                float lost=0;int cnt=0;
                for(int j=0;j<3;++j)if(conflict[j]>=0&&(j==0||conflict[j]!=conflict[j-1])){
                    lost+=moves[conflict[j]].score;cnt+=requery(moves[conflict[j]]);
                }
                if(z.score<=lost||(D2_UNION_REQUERY&&paid-cnt>=quota))continue;
                for(int j:conflict)if(j>=0&&active[j]){
                    auto t=moves[j];active[j]=0;left[t.A]=right[t.B]=-1;paid-=requery(t);
                }
                full_left[z.A]=full_left[z.A2]=full_right[z.B]=i;paid+=D2_UNION_REQUERY!=0;
                multi_selected.push_back(i);
            }
            if(!multi_selected.empty()){
                // Only fill forced-free vertices; disjoint earlier exchanges are preserved.
                for(int i=0;i<(int)moves.size();++i)if(!active[i]){
                    auto z=moves[i];
                    if(left[z.A]>=0||right[z.B]>=0||full_left[z.A]>=0||full_right[z.B]>=0)continue;
                    if(requery(z)&&paid>=quota)continue;
                    active[i]=1;left[z.A]=right[z.B]=i;paid+=requery(z);
                }
                chosen.clear();
                for(int i=0;i<(int)moves.size();++i)if(active[i])chosen.push_back(i);
            }
        }
    }

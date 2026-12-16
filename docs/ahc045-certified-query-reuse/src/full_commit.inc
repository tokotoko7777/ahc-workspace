    for(int i:multi_selected){
        auto& z=full_cache[i];
        assert(g[z.A].size()==1&&g[z.A2].size()==1&&z.A!=z.A2&&g[z.A][0]==z.city&&g[z.A2][0]==z.city2);
        int x=std::find(g[z.B].begin(),g[z.B].end(),z.in_pair)-g[z.B].begin();
        int y=std::find(g[z.B].begin(),g[z.B].end(),z.in_pair2)-g[z.B].begin();
        assert(x<(int)g[z.B].size()&&y<(int)g[z.B].size()&&x!=y);
        auto tree=z.tree;
        if constexpr(D2_UNION_REQUERY>0){
            if(m.used>=end_total||C::now()+std::chrono::milliseconds(2)>=m.stop)continue;
            auto trial=g[z.B];trial[x]=z.city;trial[y]=z.city2;
            tree=m.query(trial,false,false);++certs;
        }
        if constexpr(SB_LATE==1||SB_LATE==3){
#if defined(AHC045_DIAGNOSTIC) || defined(AHC045_LATE_AUDIT)
            if constexpr(D2_UNION_REQUERY==0)std::cerr<<"D2INDUCED "<<z.B<<' '<<z.query_id<<'\n';
            std::cerr<<"LATEACTION "<<z.A<<' '<<z.B<<' '<<z.city<<' '<<z.in_pair<<' '<<g[z.B].size()<<" 4\n";
            std::cerr<<"LATEACTION "<<z.A2<<' '<<z.B<<' '<<z.city2<<' '<<z.in_pair2<<' '<<g[z.B].size()<<" 4\n";
#endif
            std::swap(g[z.A][0],g[z.B][x]);std::swap(g[z.A2][0],g[z.B][y]);
            known[z.B]=std::move(tree);known[z.A].clear();known[z.A2].clear();
            applied+=2;free_applied+=D2_UNION_REQUERY==0;++duals_applied;
        }
    }

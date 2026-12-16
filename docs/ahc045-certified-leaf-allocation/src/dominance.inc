    void pair_certificates(std::vector<Choice>& a,Batch& qbank){
        auto sorted=m.inequalities;std::sort(sorted.begin(),sorted.end());
        int positive=0,veto=0,promote=0,would_veto=0;
        const float floor=0.013f*m.width+2;
        for(auto &p:a){
            auto z=p.x;
            if(z.a2>=0)continue;
            if(g[z.B].size()==1){std::swap(z.A,z.B);std::swap(z.a,z.b);}
            if(g[z.A].size()!=1||g[z.B].size()!=2)continue;
            const int b=g[z.B][0]==z.b?g[z.B][1]:g[z.B][0];
            const int old=m.edge(b,z.b),fresh=m.edge(b,z.a);
            const bool good=std::binary_search(sorted.begin(),sorted.end(),std::pair{old,fresh});
            const bool bad=std::binary_search(sorted.begin(),sorted.end(),std::pair{fresh,old});
            assert(!(good&&bad)); // Canonical tied edges still have one strict lexicographic order.
            if(good)++positive;
            if(bad){++veto;would_veto+=p.score>floor;
                if constexpr(SB_CERT_CAND==1||SB_CERT_CAND==2)p.score=-1e8;
            }
            if(good){
                const auto& x=qbank.get(b,z.b);const auto& y=qbank.get(b,z.a);
                int v=0;for(int i=0;i<(int)qbank.xy.size();++i)v+=std::max(0,int(x[i])-int(y[i]));
                const float safe=0.74f*v/qbank.xy.size()+0.18f*p.lo+0.08f*z.rough;
                promote+=(p.score<=floor&&safe>floor);
                if constexpr(SB_CERT_CAND==2)p.score=std::max(p.score,safe);
            }
        }
#ifdef AHC045_DIAGNOSTIC
        std::cerr<<"PAIRBOUND "<<positive<<' '<<veto<<' '<<promote<<' '<<would_veto<<'\n';
#endif
    }

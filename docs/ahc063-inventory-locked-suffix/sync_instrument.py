from pathlib import Path
s=Path("publication/candidate.cpp").read_text()
s=s.replace("        bool window_reorder(const Plan& p,", """        long long sync_joins=0,sync_exact=0,sync_suffix_steps=0,sync_skippable=0,sync_exact_early=0;
        void record_certified(int value,int turn,int trace,const std::string& suffix) {
            if(value>=incumbent)return;
            incumbent=value;best.clear();
            for(auto it=suffix.rbegin();it!=suffix.rend();++it)best+=letters[*it];
            for(int j=trace;j>=0;j=ledger[j].prev)
                for(auto it=ledger[j].op.rbegin();it!=ledger[j].op.rend();++it)best+=letters[*it];
            std::reverse(best.begin(),best.end());
            assert(int(best.size())==turn);
        }
        bool compatible(const FState& a,const FState& b)const{
            if(a.k!=b.k||a.bh!=b.bh||a.fh!=b.fh||a.food!=b.food)return false;
            for(int k=0;k<a.k;++k)if(a.at(k)!=b.at(k))return false;
            return true;
        }
        bool window_reorder(const Plan& p,""")
s=s.replace("            const int basecost=incumbent;\n            ledger.clear();", """            const int basecost=incumbent;
            FState old=start;
            for(int t=start.time;t<t1;++t)if(!apply(old,p.path[t]))std::abort();
            const int stop_at=p.path.size(),suffix_len=stop_at-t1;
            std::vector<FState> aligned(1,old);
            int last_bite=-1;
            for(int t=t1;t<stop_at;++t) {
                const int len=old.k;
                if(!apply(old,p.path[t]))std::abort();
                if(old.k<len)last_bite=t;
                aligned.push_back(old);
            }
            std::vector<int> minimum(suffix_len+1,cost(aligned.back()));
            std::vector<int> best_index(suffix_len+1,suffix_len);
            for(int i=suffix_len-1;i>=0;--i) {
                const int value=cost(aligned[i]);
                if(value<=minimum[i+1]) minimum[i]=value,best_index[i]=i;
                else minimum[i]=minimum[i+1],best_index[i]=best_index[i+1];
            }
            ledger.clear();""")
s=s.replace("""                            for(int i=t1;i<int(p.path.size());++i) {
                                if(!apply(s,p.path[i]))break;
                                suffix+=p.path[i];
                                record(s,id,suffix);
                            }""","""                            ++sync_joins;
                            int predicted=100000000,from=-1,actual=100000000;
                            for(int i=t1;i<int(p.path.size());++i) {
                                if(from<0&&i>last_bite&&compatible(s,aligned[i-t1])){
                                    from=i;predicted=minimum[i-t1]+int(s.time)-int(aligned[i-t1].time)
                                       +10000*(int(s.e)-int(aligned[i-t1].e));
                                    actual=cost(s);++sync_exact;
                                    sync_exact_early+=(i==t1);
#ifdef AHC063_FAST_SYNC
                                    int future=best_index[i-t1]+t1;
                                    suffix.append(p.path,i,future-i);
                                    record_certified(predicted,int(s.time)+future-i,id,suffix);
                                    sync_skippable+=int(p.path.size())-i;
                                    from=-1;
                                    break;
#endif
                                }
                                if(!apply(s,p.path[i]))break;
                                ++sync_suffix_steps;
                                if(from>=0){actual=std::min(actual,cost(s));++sync_skippable;}
                                suffix+=p.path[i];
                                record(s,id,suffix);
                            }
                            if(from>=0&&predicted!=actual)std::abort();""")
# Do not let internal timing decide the set of test windows.
s=s.replace("const auto lim=std::min(end,Clock::now()+std::chrono::milliseconds(21));",
            "const auto lim=end;")
Path("run").mkdir(exist_ok=True)
Path("run/sync_diagnostic_source.cpp").write_text(s)
p=Path("publication/fixed_probe.cpp").read_text().replace('"candidate.cpp"','"sync_diagnostic_source.cpp"')
p=p.replace('    for(char d:engine.best)',r"""    std::cerr<<"sync "<<engine.sync_joins<<' '<<engine.sync_exact<<' '<<engine.sync_exact_early<<' '
             <<engine.sync_suffix_steps<<' '<<engine.sync_skippable<<'\n';
    for(char d:engine.best)""")
# The embedded source text should contain the C++ escaped newline, not a literal newline.
Path("run/sync_probe.cpp").write_text(p)


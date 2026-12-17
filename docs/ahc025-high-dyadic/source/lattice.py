# Executed by scale.py. Keep the old eligibility and prices unless explicitly named.
rep('    anchors=arm=="anchors";','''    if(arm=="mix"||arm=="cut"||arm=="tape"||arm=="broadcut")cross_side=true;
    anchors=arm=="anchors"||arm=="cut"||arm=="broadcut"||arm=="mix";''')
rep('    if(exact||scale||cross_side)arm="both";','''    if(arm=="mix")exact=scale=warm=true;
    if(exact||scale||cross_side||arm=="tapewide")arm="both";''')
rep('    vector<uint64_t> above,below;','''    vector<uint64_t> above,below;
    array<uint64_t,64> complementAbove{},complementBelow{};
    unsigned ordinary=0;
''')
rep('    int shared=0, saved=0, predicted=0, testA=0, testB=0, closed=0, blanks=0, trueGood=0, stop=0;', '''    int shared=0, saved=0, predicted=0, testA=0, testB=0, closed=0, blanks=0, trueGood=0, stop=0;
    int extras=0,physicalExtras=0,extraYesNo=0,crossMarks=0,crossCalls=0,strictPools=0,extraMoves=0;''')
rep('    if(!share)Z=pivot;','''    if(!share)Z=pivot;
    if(hinge::cross_side&&share){
        uint64_t other=((side==0)==(sign>0))?p.complementBelow[j]:p.complementAbove[j];
        auto &ok=side?p.T:p.F,&bad=side?p.noT:p.noF;
        if(other){
            ++stat.crossCalls;
            if(sign>0){assert(!(bad&other));stat.crossMarks+=popcount(other&~ok);ok|=other;}
            else{assert(!(ok&other));stat.crossMarks+=popcount(other&~bad);bad|=other;}
        }
    }''')
rep('    const int limit=rich?35:22;', '''    const int limit=rich?(hinge::high_name=="tapewide"||hinge::high_name=="tape"?39:35):22;''')
rep('    const int n=p.size();\n    p.above.resize(n);p.below.resize(n);','''    p.ordinary=p.size();
    // Subsets of the two bags are ordered by counts among the k heaviest
    // items for all k. The pointwise max of two such count curves is another
    // legal subset. One H>join answer certifies H heavier than both operands.
    vector<int> ordered;
    bool strict=hinge::cross_side;
    if(strict){
        ordered=p.all.items();
        sort(ordered.begin(),ordered.end(),[&](int a,int b0){return b.rank[a]>b.rank[b0];});
        for(int k=1;k<int(ordered.size());++k)
            if(b.rank[ordered[k-1]]==b.rank[ordered[k]])strict=false;
        stat.strictPools+=strict;
    }
    if(hinge::anchors&&strict&&posterior&&p.size()>=2) {
        const int ns=min(p.size(),hinge::high_name=="broadcut"?9:5);
        struct Gate {Set z;double price;int a,b;};
        array<Gate,200> qs;int nq=0;
        const double hh=b.load[h];
        for(int i=0;i<ns;++i)for(int j=i+1;j<ns;++j)for(int side=0;side<2;++side){
            const Set x=p.node[i].p,y=side?p.all.cut(p.node[j].p):p.node[j].p;
            // Charge the common prefix once. Join and meet are complementary
            // endpoints for the opposite pair of the two cuts.
            int balance=0;
            Set upper=chain025::intersection(x,y);
            const Set apart=(x|y).cut(upper);
            for(int id:ordered){
                const auto bit=Set::one(id);
                if(!apart.contains(bit))continue;
                const bool taken=x.contains(bit);
                if((taken&&balance>=0)||(!taken&&balance<=0))upper.add(id);
                balance+=taken?1:-1;
            }
            if(upper==x||upper==y)continue;
            Set lower=chain025::intersection(x,y)|((x|y).cut(upper));
            for(Set cut:{upper,p.all.cut(lower)}){
                if(!cut||cut==p.H||cut==p.L||cut==p.all)continue;
                const double z=total(cut,b);
                const double v=forest025::contrastVar(p.H.cut(cut),cut.cut(p.H),*posterior);
                const double margin=(hh-z)/sqrt(v);
                if(margin< -2.||margin>3.)continue;
                double utility=exp(-.56*(margin-.25)*(margin-.25))/(1+.035*(i+j));
                Set normal=z<half?p.all.cut(cut):cut;
                if(nq<int(qs.size()))qs[nq++]={normal,utility,i,j};
            }
        }
        sort(qs.begin(),qs.begin()+nq,[](auto x,auto y){return x.price>y.price;});
        const int extraLimit=hinge::high_name=="broadcut"?8:4;
        for(int j=0;j<nq&&p.size()<int(p.ordinary)+extraLimit;++j){
            const auto u=qs[j].z;
            if(any_of(p.node.begin(),p.node.end(),[&](auto& v){return v.p==u;}))continue;
            p.node.push_back({u,abs(total(u,b)-half)});++stat.extras;
        }
    }
    const int n=p.size();
    p.above.resize(n);p.below.resize(n);
    if(hinge::cross_side){
        fill_n(p.complementAbove.begin(),n,0ull);fill_n(p.complementBelow.begin(),n,0ull);
        // P_i > complement(P_j) iff P_j > complement(P_i). This can
        // propagate a T observation into F, and vice versa.
        for(int i=0;i<n;++i)for(int j=i;j<n;++j) {
            auto x=p.node[i].p,y=p.all.cut(p.node[j].p);
            if(chain025::strictly_heavier(x,y,b.rank)){
                p.complementBelow[i]|=1ull<<j;p.complementBelow[j]|=1ull<<i;
            }else if(chain025::strictly_heavier(y,x,b.rank)){
                p.complementAbove[i]|=1ull<<j;p.complementAbove[j]|=1ull<<i;
            }
        }
    }''')
rep('''            const uint64_t yes=side?A:B,no=side?B:A;
            from|=yes;''','''            const uint64_t yes=side?A:B;
            uint64_t no=side?B:A;
            from|=yes;
            if(hinge::cross_side){
                other|=translate(side?p.complementAbove[j]:p.complementBelow[j]);
                no|=translate(side?p.complementBelow[j]:p.complementAbove[j]);
            }''')
rep('''            const auto before=side==0?(p.T|p.noT):(p.F|p.noF);
            mark(p,j,side,sign,share);''','''            const auto before=side==0?(p.T|p.noT):(p.F|p.noF);
            const int oldCount=popcount(p.T|p.noT)+popcount(p.F|p.noF);
            mark(p,j,side,sign,share);
            if(real&&j>=int(p.ordinary)){
                ++stat.physicalExtras;
                stat.extraYesNo+=popcount(p.T|p.noT)+popcount(p.F|p.noF)-oldCount;
            }''')
rep('                signedInstall(b,h,l,A,B,P,Q);','''                stat.extraMoves+=best>=int(p.ordinary);
                signedInstall(b,h,l,A,B,P,Q);''')
rep('    if(H25_LOG)cerr<<"H25 remaining=', '''    if(hinge::cross_side)cerr<<"H25C "<<stat.formed<<' '<<stat.strictPools<<' '<<stat.asked<<' '
        <<stat.extras<<' '<<stat.physicalExtras<<' '<<stat.extraYesNo<<' '<<stat.crossCalls<<' '
        <<stat.crossMarks<<' '<<stat.realized<<' '<<stat.extraMoves<<'\\n';
    if(H25_LOG)cerr<<"H25 remaining=''')

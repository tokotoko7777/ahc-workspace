namespace pre25 {
struct CompareWindow{Set a,b,c,d;};
// Exact difference between assigning S to H (and U\S to L) and T to H:
// E(S)-E(T) = 2 (W(S\T)-W(T\S))
//                 * (W(H∪(S∩T))-W(L∪(U\(S∪T)))).
// Both contrasts have disjoint operands. Third bags are unchanged.
CompareWindow window_compare(Set H,Set L,Set U,Set S,Set T){
    return {S.cut(T),T.cut(S),H|(S.cut(S.cut(T))),L|U.cut(S|T)};
}
void windows(Balancer& b,Moments& m,Scale& s,cert::Book& book,int budget,Clock::time_point stop,
             vector<int>& fixed,int rule){
    const int d=b.d,n=b.n;
    auto order1=order(m);
    vector<Set> a(d);vector<int> gs(d);iota(gs.begin(),gs.end(),0);
    vector<double> w(d);
    for(int g=0;g<d;++g){a[g].add(order1[g]);w[g]=m.mean[order1[g]];}
    auto diff=[&](Set x,Set y){
        double u=0.;
        x.each([&](int i){u+=m.mean[i];});y.each([&](int i){u-=m.mean[i];});return u;
    };
    for(int p=d;p<n;){
        stable_sort(gs.begin(),gs.end(),[&](int x,int y){return w[x]<w[y];});
        if(Clock::now()>=stop||p+2>=n){
            int x=order1[p++];a[gs[0]].add(x);w[gs[0]]+=max(.0001,m.mean[x]);continue;
        }
        const int width=min(n-p,rule==23?4:3);
        Set U;for(int i=0;i<width;++i)U.add(order1[p+i]);
        // Pick two currently light candidate bags; no item in U has been allocated.
        // Comparing alternatives changes both simultaneously and always preserves nonemptiness.
        const int h=gs[0],l=gs[1];
        vector<pair<double,Set>> guesses;
        for(int mask=0;mask<(1<<width);++mask){
            Set x;for(int j=0;j<width;++j)if(mask>>j&1)x.add(order1[p+j]);
            const Set L=a[h]|x,R=a[l]|U.cut(x);
            const double z=diff(L,R);
            guesses.emplace_back(z*z+variance(m,L,R),x);
        }
        sort(guesses.begin(),guesses.end());
        Set taken=guesses.front().second, base=taken;
        ++count.placed;
        if(rule!=21)for(int i=1;i<min(4,int(guesses.size()));++i){
            const Set t=guesses[i].second;
            const auto [x,y,g,k]=window_compare(a[h],a[l],U,t,taken);
            int sx=book.infer(x,y),gx=book.infer(g,k);
            if(sx==0||gx==0)continue;
            if((sx==cert::unknown)+(gx==cert::unknown)>budget)continue;
            if(!spend(s,book,x,y,budget,sx) || !sx)continue;
            if(!spend(s,book,g,k,budget,gx))continue;
            if(sx*gx<0)taken=t;
        }
        count.changes+=(taken!=base);
#ifdef P25_WINDOW_AUDIT
        std::cout<<"#w "<<p<<' '<<width;
        for(Set v:{a[h],a[l],U,base,taken})std::cout<<' '<<v.low<<' '<<v.high;
        for(int i=0;i<min(4,int(guesses.size()));++i)
            std::cout<<' '<<guesses[i].second.low<<' '<<guesses[i].second.high;
        std::cout<<'\n';
#endif
        a[h]=a[h]|taken;a[l]=a[l]|U.cut(taken);
        for(int k=0;k<d;++k){w[k]=0.;a[k].each([&](int i){w[k]+=max(.0001,m.mean[i]);});}
        p+=width;
    }
    sync(b,m,move(a));
}
}

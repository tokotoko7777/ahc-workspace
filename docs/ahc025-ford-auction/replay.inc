namespace pivot25 {
using namespace std;
struct Audit { int real=0,synthetic=0,unsettled=0,reserved=0,used=0,success=0,probes=0; } audit;
template<class Query>
vector<vector<int>> replay(vector<int> ids,int capacity,Query physical,cert::Book& book,mt19937& rng,int mode) {
    const int n=ids.size();
    assert(capacity>=ahc::merge_insertion_bound(n));
    // The new physical queries do not touch Book. Its exact hot set and
    // insertion order are constructed by replaying the previous *singletons*.
    const auto facts=ahc::merge_insertion_order(n,physical);
    audit.real=facts.calls;
    auto old=[&](int i,int j) {
        ++audit.synthetic;
        int v=facts.compare(i,j);
        book.remember(cert::Set::one(i),cert::Set::one(j),v);
        return v;
    };
    auto buckets=budgeted_order_buckets(std::move(ids),capacity,old,rng);
    for(auto& g:buckets)
        for(int i:g)if(facts.compare(i,g[0])!=0){++audit.unsettled;break;}
    if(mode==3 && audit.unsettled) {
        // A separate diagnostic: refine only incomplete buckets. Stable within ties.
        vector<vector<int>> out;
        for(auto& g:buckets){
            stable_sort(g.begin(),g.end(),[&](int i,int j){return facts.compare(i,j)<0;});
            for(int i:g){
                if(out.empty()||facts.compare(i,out.back().front()))out.emplace_back();
                out.back().push_back(i);
            }
        }
        return out;
    }
    return buckets;
}
}

// On the balanced residual, capacity[d] is exactly a count of interchangeable
// slots. Repeating the column gives the identical feasible objective.
namespace dense17 {
std::vector<int> assign(const std::vector<std::vector<I64>>& fee,const std::vector<int>& cap){
    const int n=fee.size(),d=cap.size();
    std::vector<int> slot;
    slot.reserve(n);
    for(int j=0;j<d;++j)for(int k=0;k<cap[j];++k)slot.push_back(j);
    assert(int(slot.size())==n);
    I64 big=1;
    for(int i=0;i<n;++i){
        I64 row=-1;
        for(int j:slot)if(fee[i][j]<batch17::forbid)row=std::max(row,fee[i][j]);
        if(row<0)return {};
        big+=row;
    }
    assert(big<std::numeric_limits<I64>::max()/4);
    std::vector<std::vector<I64>> expanded(n,std::vector<I64>(n));
    for(int i=0;i<n;++i)for(int j=0;j<n;++j)expanded[i][j]=fee[i][slot[j]]<batch17::forbid?fee[i][slot[j]]:big;
    auto answer=hungarian_minimum_assignment(expanded);
    for(int i=0;i<n;++i){
        answer[i]=slot[answer[i]];
        if(fee[i][answer[i]]>=batch17::forbid)return {};
    }
    return answer;
}
}

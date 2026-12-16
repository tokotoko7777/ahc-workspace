from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-repriced.cpp').read_text()
x=s.index('namespace batch17 {')
s=s[:x]+(p/'own_lib_hungarian.inc').read_text()+'\n'+s[x:]
a=s.index('std::vector<int> assign(const std::vector<std::vector<I64>>& price')
b=s.index('long long micro(TP p)',a)
s=s[:a]+'''std::vector<int> assign(const std::vector<std::vector<I64>>& fee,const std::vector<int>& cap){
    const int n=fee.size(),d=cap.size();
    std::vector<int> slot;slot.reserve(n);
    for(int j=0;j<d;++j)for(int k=0;k<cap[j];++k)slot.push_back(j);
    assert(int(slot.size())==n);
    I64 big=1;
    for(int i=0;i<n;++i){
        I64 row=-1;
        for(int j:slot)if(fee[i][j]<forbid)row=std::max(row,fee[i][j]);
        if(row<0)return {};
        big+=row;
    }
    assert(big<std::numeric_limits<I64>::max()/4);
    std::vector<std::vector<I64>> expanded(n,std::vector<I64>(n));
    for(int i=0;i<n;++i)for(int j=0;j<n;++j)expanded[i][j]=fee[i][slot[j]]<forbid?fee[i][slot[j]]:big;
    auto answer=hungarian_minimum_assignment(expanded);
    for(int i=0;i<n;++i){
        answer[i]=slot[answer[i]];
        if(fee[i][answer[i]]>=forbid)return {};
    }
    return answer;
}
'''+s[b:]
s=s.replace('namespace batch17 {','''#ifndef AHC017_DENSE_SHADOW
#define AHC017_DENSE_SHADOW 0
#endif
namespace batch17 {''',1)
s=s.replace('if(arm!=7)base=std::move(next);','if(arm!=7&&!AHC017_DENSE_SHADOW)base=std::move(next);')
(p/'engine-dense.cpp').write_text(s)

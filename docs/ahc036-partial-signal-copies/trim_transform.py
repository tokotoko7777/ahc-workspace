def trim_transform(s):
    s=s.replace('std::vector<int> layout() const', 'std::vector<int> layout(const std::vector<char>* keep=nullptr) const')
    s=s.replace('for(const auto& p:paths) for(int a:p) {','for(const auto& p:paths) for(int a:p) {\n            if(keep && !(*keep)[a])continue;')
    return s

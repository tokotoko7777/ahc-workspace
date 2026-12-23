// 057  切り取る広告語
#include "library/aho-corasick.hpp"
#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  string s;
  int n;
  cin >> s >> n;
  AhoCorasick<3> ac;
  V w(n), len(n);
  for (int i = 0; i < n; i++) {
    string a;
    cin >> a >> w[i];
    V p;
    for (char c : a) p.push_back(c - 'a');
    len[i] = p.size();
    ac.add(p, i);
  }
  ac.build();
  V dp(s.size() + 1);
  int state = 0;
  for (int i = 1; i <= int(s.size()); i++) {
    state = ac.advance(state, s[i - 1] - 'a');
    dp[i] = dp[i - 1];
    for (int j : ac.matches(state)) dp[i] = max(dp[i], dp[i - len[j]] + w[j]);
  }
  cout << dp.back() << endl;
}
